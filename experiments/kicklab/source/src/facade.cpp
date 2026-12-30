// SPDX-License-Identifier: AGPL-3.0-or-later
#include "facade.hpp"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <limits>
#include <random>
#include <set>

namespace lab {
namespace fs = std::filesystem;
using Clock = std::chrono::steady_clock;
namespace {
constexpr uint32_t White = 0xf2f1ef, Ice = 0xa9dcff, Grey = 0x3a3a3d, Dark = 0x2a2a2d, Red = 0xe8536b;
constexpr int KickPages = 6;
struct Scale {
    const char* name;
    std::vector<int> steps;
};
const std::vector<Scale>& scales() {
    static const std::vector<Scale> all = {{"Chromatique", {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}},
                                           {"Mineure", {0, 2, 3, 5, 7, 8, 10}},
                                           {"Majeure", {0, 2, 4, 5, 7, 9, 11}},
                                           {"Mineure harm.", {0, 2, 3, 5, 7, 8, 11}},
                                           {"Dorienne", {0, 2, 3, 5, 7, 9, 10}},
                                           {"Phrygienne", {0, 1, 3, 5, 7, 8, 10}},
                                           {"Locrienne", {0, 1, 3, 5, 6, 8, 10}},
                                           {"Penta mineure", {0, 3, 5, 7, 10}},
                                           {"Blues", {0, 3, 5, 6, 7, 10}},
                                           {"Par tons", {0, 2, 4, 6, 8, 10}},
                                           {"Diminuée", {0, 2, 3, 5, 6, 8, 9, 11}},
                                           {"Quintes", {0, 7}}};
    return all;
}
struct Speed {
    double value;
    const char* name;
};
constexpr std::array<Speed, 9> Speeds = {{{.25, "x1/4"},
                                          {.5, "x1/2"},
                                          {2. / 3., "x2/3"},
                                          {.75, "x3/4"},
                                          {1., "x1"},
                                          {4. / 3., "x4/3"},
                                          {1.5, "x3/2"},
                                          {2., "x2"},
                                          {4., "x4"}}};
constexpr std::array<double, 11> CurveBars = {.25, .5, 1., 2., 3., 4., 6., 8., 12., 16., 32.};
constexpr double MostLevel = 1.25;
std::string percent(double value) {
    return std::to_string(int(std::lround(value * 100.))) + " %";
}
std::string decimal(double value, int digits, const char* unit = "") {
    char text[48];
    std::snprintf(text, sizeof text, "%.*f%s", digits, value, unit);
    return text;
}
std::string signedDecimal(double value, int digits, const char* unit = "") {
    return (value > 0. ? "+" : "") + decimal(value, digits, unit);
}
std::string levelText(double level) {
    return level <= 0. ? "Muet" : signedDecimal(40. * std::log10(level), 1, " dB");
}
std::string panText(double pan) {
    const int place = int(std::lround(pan * 100.));
    return !place ? "Centre" : (place < 0 ? "G " : "D ") + std::to_string(std::abs(place));
}
std::string barsText(double bars) {
    return bars < 1. ? "1/" + std::to_string(int(std::lround(1. / bars))) + " mes." : decimal(bars, 0, " mes.");
}
template <class T, size_t N> int nearest(const std::array<T, N>& values, double wanted) {
    int best = 0;
    for (size_t i = 0; i < N; ++i)
        if (std::abs(double(values[i]) - wanted) < std::abs(double(values[size_t(best)]) - wanted))
            best = int(i);
    return best;
}
int turned(int value, int way, int count) {
    return count <= 0 ? 0 : ((value + way) % count + count) % count;
}
std::string letterOf(int track) {
    return std::string(1, char('A' + track));
}
std::string cut(const std::string& text, size_t letters) {
    size_t at = 0, count = 0;
    while (at < text.size() && count < letters) {
        ++at;
        while (at < text.size() && (text[at] & 0xc0) == 0x80)
            ++at;
        ++count;
    }
    return text.substr(0, at);
}
// Every new pad of KICK holds two effects that are switched off: they are free places.
bool freeInsert(const InsertState& insert) {
    return insert.effect == InsertEffect::None ||
           (insert.bypass && insert.parameters == defaultInsertState(insert.effect).parameters &&
            (insert.effect == InsertEffect::Lowpass || insert.effect == InsertEffect::PurestDrive));
}
std::string lower(std::string text) {
    for (auto& letter : text)
        letter = char(std::tolower(static_cast<unsigned char>(letter)));
    return text;
}
} // namespace

uint32_t Facade::trackColour(int track) {
    static constexpr std::array<uint32_t, Tracks> colours = {0xfad62c, 0xe8536b, 0x4cd9b8, 0x7ba6ff,
                                                             0xff9a4d, 0xc78bff, 0x9be15d, 0xd9d9d9};
    return colours[size_t(std::clamp(track, 0, Tracks - 1))];
}

Facade::Facade(Rack& r, FacadeHost& h) : rack(r), host(h), shown(std::make_unique<Snapshot>()) {
    reset();
}
Facade::~Facade() = default;
void Facade::reset() {
    renew();
    trial = {};
    for (auto& notes : held)
        notes = {};
    heldOrder.clear();
    down.fill(false);
    memory = {};
    undone.clear();
    redone.clear();
    captured = {};
    lastTarget = {};
    current = 0;
    depth = TrackLevel;
    stop = page = chosenPad = 0;
    mode = View::Plug;
    shift = lockLatch = recordArmed = padNotes = false;
    encoderRole = stripRole = Button::Count;
    heldStep = -1;
    soundList = {};
    stale = true;
    read(true);
    for (int index = 0; index < Tracks; ++index)
        memory[size_t(index)].pads = isKit(index) ? PadMode::Pads : PadMode::Keys;
    pads = memory[0].pads;
    if (!isKit(0))
        useLane();
}
void Facade::say(const std::string& text, double seconds) {
    renew();
    words = text;
    messageAt = Clock::now();
    wordsUntil = messageAt + std::chrono::milliseconds(int(seconds * 1000.));
}

// Reading --------------------------------------------------------------------------
void Facade::read(bool all) {
    tracks = rack.settings();
    status = rack.status();
    if (all || stale || !engine().refreshRuntimeSnapshot(*shown))
        engine().snapshotInto(*shown);
    stale = false;
}
bool Facade::isKit(int track) const {
    const auto& settings = tracks[size_t(track)];
    const auto& id = settings.source.id;
    return settings.instrument == Instrument::DrumKit || (id.size() > 4 && id.compare(id.size() - 4, 4, ".kit") == 0);
}
uint32_t Facade::colour() const {
    return depth == MasterLevel ? White : frozen() ? Ice : trackColour(current);
}
std::string Facade::noteName(int note) {
    static const char* const names[] = {"Do", "Do#", "Ré", "Mib", "Mi", "Fa", "Fa#", "Sol", "Lab", "La", "Sib", "Si"};
    note = std::clamp(note, 0, 127);
    return std::string(names[note % 12]) + " " + std::to_string(note / 12 - 2);
}
std::string Facade::padName(int pad) const {
    if (isKick(current)) {
        const auto& name = shown->names[size_t(pad)];
        const bool empty = shown->paths[size_t(pad)].empty();
        auto text = empty ? "Vide" : name;
        if (const auto dot = text.rfind('.'); dot != std::string::npos && dot + 5 > text.size() && dot > 0)
            text.resize(dot);
        // "01-Kick" is the first pad of a kit, not a name.
        if (text.size() > 3 && std::isdigit(static_cast<unsigned char>(text[0])) &&
            std::isdigit(static_cast<unsigned char>(text[1])) && (text[2] == '-' || text[2] == '_' || text[2] == ' '))
            text = text.substr(3);
        return text;
    }
    return "Pad " + std::to_string(pad + 1);
}
int Facade::noteOf(int pad) const {
    const auto& me = memory[size_t(current)];
    if (pads == PadMode::Pads && isKit(current))
        return 36 + pad;
    const auto& steps = scales()[size_t(me.scale)].steps;
    const int count = int(steps.size());
    return std::clamp((me.octave + 1) * 12 + me.root + (pad / count) * 12 + steps[size_t(pad % count)], 0, 127);
}
MelodyNotes Facade::chordOf(int pad) const {
    const auto& me = memory[size_t(current)];
    // Degrees, four progressions of four chords, or one kind of chord on every note.
    static constexpr std::array<int, Pads> progressions = {0, 5, 2, 6, 0, 3, 4, 0, 0, 6, 5, 4, 0, 2, 3, 5};
    MelodyNotes notes = NoMelodyNotes;
    if (me.chordMode == 2) {
        static constexpr std::array<std::array<int, 4>, 8> kinds = {{{0, 3, 7, -1},
                                                                    {0, 4, 7, -1},
                                                                    {0, 3, 7, 10},
                                                                    {0, 4, 7, 11},
                                                                    {0, 2, 7, -1},
                                                                    {0, 5, 7, -1},
                                                                    {0, 7, 12, -1},
                                                                    {0, 3, 6, 9}}};
        const int root = noteOf(pad);
        const auto& kind = kinds[size_t(std::clamp(me.chord, 0, 7))];
        for (size_t voice = 0; voice < notes.size(); ++voice)
            if (kind[voice] >= 0)
                notes[voice] = root + kind[voice];
    } else {
        const auto& steps = scales()[size_t(me.scale)].steps;
        const int count = int(steps.size()), degree = me.chordMode == 1 ? progressions[size_t(pad)] : pad;
        const int voices = me.chord == 1 ? 4 : 3;
        for (int voice = 0; voice < voices; ++voice) {
            const int at = degree + voice * (count >= 7 ? 2 : 1);
            notes[size_t(voice)] = (me.octave + 1) * 12 + me.root + (at / count) * 12 + steps[size_t(at % count)];
        }
    }
    for (int turn = 0; turn < me.inversion; ++turn) {
        int* lowest = nullptr;
        for (auto& note : notes)
            if (note >= 0 && (!lowest || note < *lowest))
                lowest = &note;
        if (lowest)
            *lowest += 12;
    }
    for (auto& note : notes)
        if (note > 127)
            note = -1;
    return notes;
}
// Each pad of KICK has its own melody; the other instruments have one.
void Facade::useLane() {
    engine().selectMelodyTrack(isKick(current) ? chosenPad : -1);
    stale = true;
}
// Before anything is played on a track, STEP takes the commonest note of its pattern.
void Facade::adoptNote() {
    if (!used(current) || here().played || !melodic() || isKit(current))
        return;
    std::array<int, 128> count{};
    for (int step = 0; step < sequence().playedSteps(); ++step)
        sequence().editMelody().forMelodyNotes(step, [&](int note, const StepEvent&) { ++count[size_t(std::clamp(note, 0, 127))]; });
    const auto most = std::max_element(count.begin(), count.end());
    if (*most)
        here().notes = {int(most - count.begin())};
}
std::vector<int> Facade::writtenNotes() const {
    if (!melodic())
        return {};
    if (isKit(current) && !isKick(current))
        return {36 + chosenPad};
    return memory[size_t(current)].notes;
}
bool Facade::eventAtStep(int step, StepEvent& event) const {
    if (step < 0 || step >= sequence().bars * Steps)
        return false;
    if (!melodic()) {
        if (!sequence().drum[size_t(chosenPad)][step])
            return false;
        event = sequence().drumEvents[size_t(chosenPad)][step];
        return true;
    }
    for (const int note : writtenNotes())
        if (const auto* found = sequence().editMelody().melodyEvent(step, note)) {
            event = *found;
            return true;
        }
    return false;
}
int Facade::padsOfPattern(int index) const {
    return filled(shown->sequences[size_t(index)]);
}
bool Facade::filled(const SequenceData& pattern) {
    const int steps = pattern.bars * Steps;
    for (const auto& lane : pattern.drum)
        for (int step = 0; step < std::min(steps, int(lane.size())); ++step)
            if (lane[step])
                return true;
    const auto notes = [&](const MelodyLane& lane) {
        for (int step = 0; step < std::min(steps, int(lane.melody.size())); ++step)
            if (lane.melody[step] >= 0)
                return true;
        return !lane.harmony.empty();
    };
    if (notes(pattern))
        return true;
    for (const auto& lane : pattern.trackMelodies)
        if (notes(lane.notes))
            return true;
    return !pattern.audioRegions.empty();
}

// The chain ----------------------------------------------------------------------------
std::vector<Facade::Stop> Facade::stops() {
    std::vector<Stop> all;
    if (depth == MasterLevel) {
        static const std::array<std::pair<const char*, Picture>, 4> names = {{{"GÉNÉRAL", Picture::Macro},
                                                                             {"ÉGALISEUR", Picture::Eq},
                                                                             {"COMPRESSEUR", Picture::Drive},
                                                                             {"LIMITEUR", Picture::Drive}}};
        for (int index = 0; index < masterPages(); ++index) {
            Stop item;
            item.kind = Stop::Master;
            item.insert = index;
            item.name = names[size_t(index)].first;
            item.picture = int(names[size_t(index)].second);
            all.push_back(item);
        }
        return all;
    }
    if (!used(current)) {
        all.emplace_back();
        return all;
    }
    if (depth == PadLevel && isKick(current)) {
        Stop pad;
        pad.kind = Stop::PadPage;
        pad.name = padName(chosenPad);
        pad.pageCount = KickPages;
        all.push_back(pad);
        const auto& edit = shown->edits[size_t(chosenPad)];
        for (int slot = 0; slot < InsertSlots; ++slot) {
            const auto& insert = edit.inserts[size_t(slot)];
            if (freeInsert(insert))
                continue;
            Stop item;
            item.kind = Stop::Insert;
            item.insert = slot;
            item.name = insertEffectName(insert.effect);
            item.picture = int(Picture::Drive);
            item.on = !insert.bypass && !edit.insertsBypass;
            item.pageCount = std::max(1, (insertParameterCount(insert.effect) + 7) / 8);
            all.push_back(item);
        }
        if (all.size() <= size_t(InsertSlots))
            all.emplace_back();
        return all;
    }
    const auto addDevice = [&](const std::shared_ptr<Device>& device, int slot) {
        const auto& pages = device->pages();
        int last = -1;
        for (int index = 0; index < int(pages.size()); ++index) {
            const auto& one = pages[size_t(index)];
            if (one.sectionIndex != last) {
                last = one.sectionIndex;
                Stop item;
                item.kind = Stop::Section;
                item.slot = slot;
                item.section = last;
                item.device = device;
                item.name = one.section;
                item.picture = int(one.picture);
                item.on = device->on;
                item.pageCount = 0;
                all.push_back(item);
            }
            all.back().pages.push_back(index);
            ++all.back().pageCount;
        }
    };
    if (isKick(current)) {
        Stop kit;
        kit.kind = Stop::Kit;
        kit.slot = -1;
        kit.name = "KICK";
        kit.pageCount = 4;
        all.push_back(kit);
    } else if (const auto source = rack.device(current, -1))
        addDevice(source, -1);
    else if (!frozen()) {
        Stop sample;
        sample.kind = Stop::Sample;
        sample.slot = -1;
        sample.name = "SAMPLER";
        sample.pageCount = KickPages;
        all.push_back(sample);
    }
    for (int slot = 0; slot < ChainSlots; ++slot)
        if (const auto effect = rack.device(current, slot))
            addDevice(effect, slot);
    if (rack.chainLength(current) < ChainSlots && !frozen()) {
        Stop empty;
        empty.slot = rack.chainLength(current);
        all.push_back(empty);
    }
    if (all.empty())
        all.emplace_back();
    return all;
}
Facade::Stop Facade::stopHere() {
    const auto all = stops();
    stop = std::clamp(stop, 0, int(all.size()) - 1);
    page = std::clamp(page, 0, std::max(0, all[size_t(stop)].pageCount - 1));
    return all[size_t(stop)];
}
std::string Facade::stopName(const Stop& item) const {
    if (item.kind == Stop::Section && item.device && item.section >= 0 && item.name != item.device->info().name &&
        item.device->pages().size() > 1)
        return item.device->info().name + " · " + item.name;
    return item.kind == Stop::Empty ? "Place libre" : item.name;
}
void Facade::moveStop(int way) {
    if (mode != View::Plug && mode != View::Pages && mode != View::Channel)
        open(View::Plug);
    const int count = int(stops().size());
    stop = std::clamp(stop + way, 0, count - 1);
    page = 0;
}

// Knobs --------------------------------------------------------------------------------
Facade::Knob Facade::number(const std::string& label, const std::string& value, double ratio, std::function<void(double)> slide) {
    Knob knob;
    knob.label = label;
    knob.value = value;
    knob.ratio = std::clamp(ratio, 0., 1.);
    knob.slide = std::move(slide);
    return knob;
}
Facade::Knob Facade::choice(const std::string& label, const std::string& value, double ratio, std::function<void(int)> step) {
    Knob knob;
    knob.label = label;
    knob.value = value;
    knob.ratio = std::clamp(ratio, 0., 1.);
    knob.step = std::move(step);
    return knob;
}
double Facade::lockedValue(MotionTarget target) const {
    if (heldStep < 0)
        return std::numeric_limits<double>::quiet_NaN();
    const auto motion = rack.motion(current);
    for (const auto& lock : motion.locks[size_t(shown->sequence)])
        if (lock.step == heldStep && lock.target == target)
            return lock.value;
    return std::numeric_limits<double>::quiet_NaN();
}
Facade::Knob Facade::deviceKnob(const std::shared_ptr<Device>& device, int parameter, const std::string& label) {
    Knob knob;
    if (!device || parameter < 0 || parameter >= device->parameters())
        return knob;
    knob.label = label;
    knob.target = {device->uid(), parameter};
    double value = device->get(parameter);
    if (const double lock = lockedValue(knob.target); !std::isnan(lock)) {
        value = lock;
        knob.locked = true;
    }
    knob.value = device->text(parameter, value);
    knob.ratio = value;
    const auto target = knob.target;
    const int steps = device->steps(parameter);
    const auto put = [this, device, parameter, target, label](double next) {
        next = std::clamp(next, 0., 1.);
        lastTarget = target;
        lastName = label;
        motionKnob(target, next);
        if (heldStep < 0)
            device->set(parameter, next);
        host.changed();
    };
    if (steps > 1)
        knob.step = [value, steps, put](int way) {
            const double last = steps - 1;
            put(std::clamp(std::round(value * last) + way, 0., last) / last);
        };
    else
        knob.slide = [value, put](double turns) { put(value + turns); };
    return knob;
}
void Facade::editPad(const std::function<void(PadEdit&)>& job) {
    auto edit = engine().padEdit(chosenPad);
    job(edit);
    engine().setEdit(chosenPad, edit);
    stale = true;
    host.changed();
}
Facade::Knob Facade::padKnob(PadLockParameter parameter, const char* label) {
    const auto& edit = shown->edits[size_t(chosenPad)];
    Knob knob;
    knob.label = label ? label : padLockName(parameter);
    knob.target = {PadTarget + chosenPad, int(parameter)};
    double units = padLockValue(edit, parameter);
    if (heldStep >= 0)
        for (const auto& lock : sequence().padLocks)
            if (lock.step == heldStep && lock.pad == chosenPad && lock.parameter == int(parameter)) {
                units = lock.value;
                knob.locked = true;
            }
    knob.value = padLockText(parameter, units);
    knob.ratio = padLockRatio(parameter, units);
    const double ratio = knob.ratio;
    const auto target = knob.target;
    knob.slide = [this, parameter, ratio, target, name = knob.label](double turns) {
        const double next = std::clamp(ratio + turns, 0., 1.), value = padLockUnits(parameter, next);
        lastTarget = target;
        lastName = name;
        if (heldStep >= 0 && !melodic()) {
            heldStepUsed = true;
            engine().setPadLock(shown->sequence, heldStep, chosenPad, parameter, value);
            stale = true;
            host.changed();
            return;
        }
        motionKnob(target, next);
        editPad([&](PadEdit& edit) {
            switch (parameter) {
            case PadLockParameter::Pitch: edit.semitones = std::round(value * 10.) / 10.; break;
            case PadLockParameter::Start: edit.start = std::min(value, edit.end - .001); break;
            case PadLockParameter::End: edit.end = value; break;
            case PadLockParameter::Level: edit.gain = value; break;
            case PadLockParameter::Attack: edit.attack = value; break;
            case PadLockParameter::Hold: edit.hold = value; break;
            case PadLockParameter::Decay: edit.decay = value; break;
            case PadLockParameter::Sustain: edit.sustain = value; break;
            case PadLockParameter::Release: edit.release = value; break;
            case PadLockParameter::Cutoff:
                edit.cutoffHz = value;
                if (edit.voiceFilter == VoiceFilter::Off)
                    edit.voiceFilter = VoiceFilter::LowPass;
                break;
            case PadLockParameter::Resonance: edit.resonance = value; break;
            case PadLockParameter::FilterDepth: edit.filterDepth = value; break;
            case PadLockParameter::PitchDepth: edit.pitchDepth = std::round(value * 10.) / 10.; break;
            default: break;
            }
        });
    };
    return knob;
}
Facade::Knobs Facade::padKnobs(int which) {
    using P = PadLockParameter;
    Knobs knobs;
    const auto edit = shown->edits[size_t(chosenPad)];
    const auto time = [&](const char* label, double value, double PadEdit::*field, EnvelopeSettings PadEdit::*group = nullptr,
                          double EnvelopeSettings::*part = nullptr) {
        const double ratio = std::cbrt(std::clamp(value, 0., 1.));
        return number(label, decimal(value * 1000., 0, " ms"), ratio, [this, ratio, field, group, part](double turns) {
            const double next = std::pow(std::clamp(ratio + turns, 0., 1.), 3.);
            editPad([&](PadEdit& e) { (group ? (e.*group).*part : e.*field) = next; });
        });
    };
    const auto span = [&](const char* label, double value, double low, double high, const std::string& text,
                          double PadEdit::*field) {
        const double ratio = (value - low) / (high - low);
        return number(label, text, ratio, [this, ratio, low, high, field](double turns) {
            const double next = low + std::clamp(ratio + turns, 0., 1.) * (high - low);
            editPad([&](PadEdit& e) { e.*field = next; });
        });
    };
    switch (which) {
    case 0: {
        const double fine = edit.semitones - std::round(edit.semitones);
        const bool reverse = shown->layers[size_t(chosenPad)][0].reverse;
        knobs = {padKnob(P::Level, "VOLUME"),
                 span("PANORAMA", edit.pan, -1., 1., panText(edit.pan), &PadEdit::pan),
                 padKnob(P::Pitch, "HAUTEUR"),
                 number("ACCORD FIN", signedDecimal(fine * 100., 0, " ct"), fine + .5,
                        [this, fine](double turns) {
                            const double next = std::clamp(fine + turns * .5, -.49, .49);
                            editPad([&](PadEdit& e) { e.semitones = std::round(e.semitones) + next; });
                        }),
                 padKnob(P::Start),
                 padKnob(P::End),
                 choice("SENS", reverse ? "Envers" : "Avant", reverse,
                        [this, reverse](int) {
                            for (int layer = 0; layer < PadLayers; ++layer)
                                engine().setLayerReverse(chosenPad, layer, !reverse);
                            stale = true;
                            host.changed();
                        }),
                 choice("COUPE GROUPE", edit.chokeGroup < 0 ? "Aucun" : std::to_string(edit.chokeGroup + 1),
                        (edit.chokeGroup + 1) / 8., [this](int way) {
                            editPad([&](PadEdit& e) { e.chokeGroup = std::clamp(e.chokeGroup + way, -1, 7); });
                        })};
        break;
    }
    case 1:
        knobs = {padKnob(P::Attack),
                 padKnob(P::Hold),
                 padKnob(P::Decay),
                 padKnob(P::Sustain),
                 padKnob(P::Release),
                 padKnob(P::PitchDepth, "CHUTE HAUT."),
                 time("TEMPS HAUT.", edit.pitchEnvelope.decay, nullptr, &PadEdit::pitchEnvelope, &EnvelopeSettings::decay),
                 span("FONDU", edit.fadeMs, 0., 20., decimal(edit.fadeMs, 1, " ms"), &PadEdit::fadeMs)};
        break;
    case 2: {
        static const char* const names[] = {"Aucun", "Passe-bas", "Passe-haut", "Passe-bande"};
        knobs = {choice("TYPE", names[int(edit.voiceFilter)], int(edit.voiceFilter) / 3.,
                        [this](int way) {
                            editPad([&](PadEdit& e) {
                                e.voiceFilter = VoiceFilter(std::clamp(int(e.voiceFilter) + way, 0, 3));
                            });
                        }),
                 padKnob(P::Cutoff),
                 padKnob(P::Resonance),
                 padKnob(P::FilterDepth, "ENVELOPPE"),
                 time("ENV ATTAQUE", edit.filterEnvelope.attack, nullptr, &PadEdit::filterEnvelope, &EnvelopeSettings::attack),
                 time("ENV CHUTE", edit.filterEnvelope.decay, nullptr, &PadEdit::filterEnvelope, &EnvelopeSettings::decay),
                 span("LFO FILTRE", edit.lfoFilter, 0., 1., percent(edit.lfoFilter), &PadEdit::lfoFilter),
                 {}};
        break;
    }
    case 3: {
        static const char* const names[] = {"Aucun", "Sinus", "Triangle", "Carré", "Dent de scie"};
        const double rate = std::log(edit.lfoRate / .1) / std::log(200.);
        knobs = {choice("ONDE", names[std::clamp(edit.lfoShape, 0, 4)], edit.lfoShape / 4.,
                        [this](int way) { editPad([&](PadEdit& e) { e.lfoShape = std::clamp(e.lfoShape + way, 0, 4); }); }),
                 number("VITESSE", decimal(edit.lfoRate, 2, " Hz"), rate,
                        [this, rate](double turns) {
                            const double next = .1 * std::pow(200., std::clamp(rate + turns, 0., 1.));
                            editPad([&](PadEdit& e) { e.lfoRate = next; });
                        }),
                 span("VERS HAUTEUR", edit.lfoPitch, 0., 12., decimal(edit.lfoPitch, 1), &PadEdit::lfoPitch),
                 span("VERS FILTRE", edit.lfoFilter, 0., 1., percent(edit.lfoFilter), &PadEdit::lfoFilter),
                 span("VERS NIVEAU", edit.lfoLevel, 0., 1., percent(edit.lfoLevel), &PadEdit::lfoLevel),
                 span("VERS PLACE", edit.lfoPan, 0., 1., percent(edit.lfoPan), &PadEdit::lfoPan),
                 {},
                 {}};
        break;
    }
    case 4: {
        static const char* const picks[] = {"Chacun son tour", "Vélocité", "Au hasard"};
        layerAt = std::clamp(layerAt, 0, PadLayers - 1);
        const auto layer = shown->layers[size_t(chosenPad)][size_t(layerAt)];
        const auto range = [this, layer](int start, int end) {
            engine().setLayerVelocityRange(chosenPad, layerAt, start, end);
            stale = true;
            host.changed();
        };
        knobs = {choice("COUCHE", std::to_string(layerAt + 1) + " / 4", layerAt / 3.,
                        [this](int way) { layerAt = std::clamp(layerAt + way, 0, PadLayers - 1); }),
                 number("SON", layer.loaded ? cut(layer.name, 14) : "Vide", 0., nullptr),
                 choice("VÉL. BASSE", std::to_string(layer.velocityStart), layer.velocityStart / 127.,
                        [=](int way) { range(std::clamp(layer.velocityStart + way, 1, layer.velocityEnd), layer.velocityEnd); }),
                 choice("VÉL. HAUTE", std::to_string(layer.velocityEnd), layer.velocityEnd / 127.,
                        [=](int way) {
                            range(layer.velocityStart, std::clamp(layer.velocityEnd + way, layer.velocityStart, 127));
                        }),
                 choice("SENS", layer.reverse ? "Envers" : "Avant", layer.reverse,
                        [this, layer](int) {
                            engine().setLayerReverse(chosenPad, layerAt, !layer.reverse);
                            stale = true;
                            host.changed();
                        }),
                 choice("CHOIX", picks[std::clamp(int(edit.layerPlay), 0, 2)], int(edit.layerPlay) / 2.,
                        [this](int way) {
                            editPad([&](PadEdit& e) { e.layerPlay = LayerPlayType(std::clamp(int(e.layerPlay) + way, 0, 2)); });
                        }),
                 {},
                 {}};
        break;
    }
    default: {
        static const char* const plays[] = {"Entier", "Tant que tenu", "Au premier coup"};
        knobs = {choice("LECTURE", plays[std::clamp(int(edit.samplePlay), 0, 2)], int(edit.samplePlay) / 2.,
                        [this](int way) {
                            editPad([&](PadEdit& e) {
                                e.samplePlay = SamplePlayType(std::clamp(int(e.samplePlay) + way, 0, int(SamplePlayType::NoteOn)));
                            });
                        }),
                 choice("AU TEMPO", edit.loopSync ? "Oui" : "Non", edit.loopSync,
                        [this](int) { editPad([](PadEdit& e) { e.loopSync = !e.loopSync; }); }),
                 choice("TEMPO DU SON", decimal(edit.sourceBpm, 0), (edit.sourceBpm - 40.) / 200.,
                        [this](int way) { editPad([&](PadEdit& e) { e.sourceBpm = std::clamp(e.sourceBpm + way, 40., 240.); }); }),
                 choice("ÉTIRER", edit.warp ? "Oui" : "Non", edit.warp,
                        [this](int) { editPad([](PadEdit& e) { e.warp = !e.warp; }); }),
                 choice("COUPÉ", edit.mute ? "Oui" : "Non", edit.mute,
                        [this](int) { editPad([](PadEdit& e) { e.mute = !e.mute; }); }),
                 choice("COULEUR", std::to_string(edit.color + 1), edit.color / double(PadColors - 1),
                        [this](int way) { editPad([&](PadEdit& e) { e.color = turned(e.color, way, PadColors); }); }),
                 choice("EFFETS", edit.insertsBypass ? "Coupés" : "Actifs", !edit.insertsBypass,
                        [this, edit](int) {
                            engine().setInsertsBypass(chosenPad, !edit.insertsBypass);
                            stale = true;
                        }),
                 {}};
    }
    }
    return knobs;
}
Facade::Knobs Facade::insertKnobs(int slot, int which) {
    Knobs knobs;
    const auto& insert = shown->edits[size_t(chosenPad)].inserts[size_t(slot)];
    const int count = insertParameterCount(insert.effect);
    for (int index = 0; index < 8 && which * 8 + index < count; ++index) {
        const int parameter = which * 8 + index;
        const double value = insert.parameters[size_t(parameter)];
        std::string label = insertParameterName(insert.effect, parameter);
        for (auto& letter : label)
            letter = char(std::toupper(static_cast<unsigned char>(letter)));
        knobs[size_t(index)] = number(label, percent(value), value, [this, slot, parameter, value](double turns) {
            engine().setInsertParameter(chosenPad, slot, parameter, std::clamp(value + turns, 0., 1.));
            stale = true;
            host.changed();
        });
    }
    return knobs;
}
Facade::Knobs Facade::masterKnobs(int which) {
    using M = MasterControl;
    auto& conductor = rack.conductor();
    const auto& master = shown->masterFx;
    const auto stage = [&](MasterStage wanted) {
        const bool on = master.enabled[size_t(wanted)];
        return choice("ACTIF", on ? "Oui" : "Non", on, [this, &conductor, wanted, on](int) {
            conductor.setMasterStage(wanted, !on);
            stale = true;
            host.changed();
        });
    };
    const auto control = [&](const char* label, M wanted, const char* unit, int digits = 1) {
        const double value = master.values[size_t(wanted)];
        return number(label, decimal(masterControlUnits(wanted, value), digits, unit), value,
                      [this, &conductor, wanted, value](double turns) {
                          conductor.setMasterControl(wanted, std::clamp(value + turns, 0., 1.));
                          stale = true;
                          host.changed();
                      });
    };
    Knobs knobs;
    switch (which) {
    case 0: {
        const double volume = shown->volume, tempo = shown->playbackTempo();
        const int swing = sequence().swing;
        static const char* const metronome[] = {"Non", "En lecture", "En enregistrant", "Toujours"};
        const auto click = shown->metronome;
        knobs[0] = number("VOLUME", percent(volume), volume, [this, &conductor, volume](double turns) {
            conductor.setVolume(std::clamp(volume + turns, 0., 1.));
            stale = true;
            host.changed();
        });
        knobs[1] = choice("TEMPO", decimal(tempo, 1), (tempo - 40.) / 200., [this, tempo](int way) { changeTempo(tempo + way); });
        knobs[2] = choice("TEMPO FIN", decimal(tempo, 1), std::fmod(tempo, 1.), [this, tempo](int way) { changeTempo(tempo + way * .1); });
        knobs[3] = choice("SWING", std::to_string(swing) + " %", (swing - 50) / 25., [this, swing](int way) {
            for (int track = 0; track < Tracks; ++track)
                if (used(track))
                    rack.engine(track).setSequenceSwing(std::clamp(swing + way, 50, 75));
            stale = true;
            host.changed();
        });
        knobs[4] = choice("MÉTRONOME", metronome[int(click.mode)], int(click.mode) / 3., [this, &conductor, click](int way) {
            auto next = click;
            next.mode = MetronomeMode(std::clamp(int(click.mode) + way, 0, 3));
            conductor.setMetronome(next);
            stale = true;
        });
        knobs[5] = number("MÉTRO. NIVEAU", percent(click.level), click.level, [this, &conductor, click](double turns) {
            auto next = click;
            next.level = std::clamp(click.level + turns, 0., 1.);
            conductor.setMetronome(next);
            stale = true;
        });
        knobs[6] = choice("DÉCOMPTE", click.countInBars ? std::to_string(click.countInBars) + " mes." : "Non", click.countInBars / 4.,
                          [this, &conductor, click](int way) {
                              auto next = click;
                              next.countInBars = std::clamp(click.countInBars + way, 0, 4);
                              conductor.setMetronome(next);
                              stale = true;
                          });
        break;
    }
    case 1:
        knobs = {stage(MasterStage::Eq), control("GRAVE", M::Low, " dB"), control("MÉDIUM", M::Mid, " dB"),
                 control("FRÉQ. MÉD.", M::MidFrequency, " Hz", 0), control("AIGU", M::High, " dB"), {}, {}, {}};
        break;
    case 2:
        knobs = {stage(MasterStage::Compressor), control("SEUIL", M::Threshold, " dB"), control("RAPPORT", M::Ratio, " : 1"),
                 control("ATTAQUE", M::Attack, " ms"), control("RELÂCHE", M::Release, " ms", 0), {}, {}, {}};
        break;
    default:
        knobs = {stage(MasterStage::Limiter), control("POUSSER", M::LimiterGain, " dB"), control("PLAFOND", M::Ceiling, " dB"),
                 control("RELÂCHE", M::LimiterRelease, " ms", 0), stage(MasterStage::Gain), control("ENTRÉE", M::InputGain, " dB"),
                 {}, {}};
        knobs[4].label = "GAIN ACTIF";
    }
    return knobs;
}
Facade::Knobs Facade::plugKnobs(const Stop& item) {
    Knobs knobs;
    switch (item.kind) {
    case Stop::Master: return masterKnobs(item.insert);
    case Stop::PadPage:
    case Stop::Sample: return padKnobs(page);
    case Stop::Insert: return insertKnobs(item.insert, page);
    case Stop::Kit: // the sixteen levels, then the sixteen pitches
        for (int index = 0; index < 8; ++index) {
            const int pad = (page % 2) * 8 + index;
            const auto edit = shown->edits[size_t(pad)];
            const auto which = page < 2 ? PadLockParameter::Level : PadLockParameter::Pitch;
            const double units = padLockValue(edit, which), ratio = padLockRatio(which, units);
            knobs[size_t(index)] = number(cut(padName(pad), 14), padLockText(which, units), ratio, [=](double turns) {
                const double next = padLockUnits(which, std::clamp(ratio + turns, 0., 1.));
                auto changed = engine().padEdit(pad);
                (which == PadLockParameter::Level ? changed.gain : changed.semitones) = next;
                engine().setEdit(pad, changed);
                stale = true;
                host.changed();
            });
        }
        return knobs;
    case Stop::Section: {
        const auto& shownPage = item.device->pages()[size_t(item.pages[size_t(std::min(page, item.pageCount - 1))])];
        for (int index = 0; index < 8; ++index)
            if (shownPage.parameters[size_t(index)] >= 0)
                knobs[size_t(index)] =
                    deviceKnob(item.device, shownPage.parameters[size_t(index)], shownPage.labels[size_t(index)]);
        const auto motion = rack.motion(current);
        for (auto& knob : knobs) {
            if (!knob)
                continue;
            for (const auto& curve : motion.curves)
                knob.moving = knob.moving || (curve.on && curve.data && curve.target == knob.target);
            knob.moving = knob.moving || (motion.lfo.depth != 0. && motion.lfo.target == knob.target);
        }
        return knobs;
    }
    default: return knobs;
    }
}

// Motion written by hand ---------------------------------------------------------------------
double Facade::patternPhase(double bars) const {
    return std::fmod(rack.quarters() / (4. * std::max(.25, bars)), 1.);
}
void Facade::motionKnob(MotionTarget target, double value) {
    if (heldStep >= 0 && target.device < PadTarget) {
        heldStepUsed = true;
        rack.editMotion(current, [&](TrackMotion& motion) {
            auto& locks = motion.locks[size_t(shown->sequence)];
            for (auto& lock : locks)
                if (lock.step == heldStep && lock.target == target) {
                    lock.value = value;
                    return;
                }
            if (locks.size() < size_t(MaxStepLocks))
                locks.push_back({heldStep, target, value, false});
        });
        return;
    }
    if (down[size_t(Button::Macro)]) {
        usedHold = true;
        if (macroKnob != target.parameter) {
            macroKnob = target.parameter;
            macroStart = target.device >= PadTarget ? value : rack.targetBase(current, target);
        }
        const double low = macroStart;
        rack.editMotion(current, [&](TrackMotion& motion) {
            auto& macro = motion.macros[size_t(macroAt)];
            if (macro.name.empty())
                macro.name = lastName.empty() ? "MACRO " + std::to_string(macroAt + 1) : lastName;
            for (auto& way : macro.ways)
                if (way.target == target) {
                    way.low = low;
                    way.high = value;
                    return;
                }
            if (macro.ways.size() < size_t(MacroWays))
                macro.ways.push_back({target, low, value});
        });
        say("Macro " + std::to_string(macroAt + 1) + " : " + lastName + ", de " + percent(low) + " à " + percent(value) + ".");
        return;
    }
    if (!down[size_t(Button::Auto)] || target.device >= PadTarget)
        return;
    usedHold = true;
    rack.editMotion(current, [&](TrackMotion& motion) {
        int found = -1;
        for (int index = 0; index < CurveLanes && found < 0; ++index)
            if (motion.curves[size_t(index)].target == target)
                found = index;
        for (int index = 0; index < CurveLanes && found < 0; ++index)
            if (!motion.curves[size_t(index)].target && !motion.curves[size_t(index)].data)
                found = index;
        if (found < 0)
            return;
        auto& curve = motion.curves[size_t(found)];
        if (curve.locked)
            return;
        CurveData data;
        if (curve.data && curve.target == target)
            data = *curve.data;
        else {
            data.fill(float(value));
            curve.bars = std::max(1, sequence().bars);
        }
        curve.target = target;
        curve.on = true;
        if (shown->playing) {
            const int at = int(patternPhase(curve.bars) * CurvePoints) % CurvePoints;
            const int from = recordingLane == found ? point : at;
            // Everything since the last movement, so that no old point stays between.
            for (int index = from, guard = 0; guard < CurvePoints; index = (index + 1) % CurvePoints, ++guard) {
                data[size_t(index)] = float(value);
                if (index == at)
                    break;
            }
            point = at;
        } else
            data.fill(float(value));
        recordingLane = lane = found;
        curve.data = std::make_shared<const CurveData>(data);
    });
}
void Facade::eraseMotion(MotionTarget target) {
    rack.editMotion(current, [&](TrackMotion& motion) {
        for (auto& list : motion.locks)
            list.erase(std::remove_if(list.begin(), list.end(), [&](const auto& lock) { return lock.target == target; }), list.end());
        for (auto& curve : motion.curves)
            if (curve.target == target)
                curve = {};
        if (motion.lfo.target == target)
            motion.lfo = {};
        for (auto& scene : motion.scenes)
            scene.values.erase(std::remove_if(scene.values.begin(), scene.values.end(),
                                              [&](const auto& value) { return value.target == target; }),
                               scene.values.end());
    });
    host.changed();
}
std::string Facade::targetLabel(MotionTarget target) {
    if (!target)
        return "—";
    const auto text = rack.targetText(current, target);
    for (int slot = -1; slot < ChainSlots; ++slot)
        if (const auto device = rack.device(current, slot); device && device->uid() == target.device)
            for (const auto& one : device->pages())
                for (int knob = 0; knob < PageKnobs; ++knob)
                    if (one.parameters[size_t(knob)] == target.parameter)
                        return one.labels[size_t(knob)];
    return text.parameter;
}
// The last knob that moved, the strip, then the knobs of the module on the screen.
std::vector<MotionTarget> Facade::targetChoices() {
    std::vector<MotionTarget> all{{}, {StripTarget, 0}, {StripTarget, 1}};
    if (lastTarget)
        all.insert(all.begin() + 1, lastTarget);
    const auto item = stopHere();
    if (item.kind == Stop::Section)
        for (const int index : item.pages)
            for (const int parameter : item.device->pages()[size_t(index)].parameters)
                if (parameter >= 0 && all.size() < 200)
                    all.push_back({item.device->uid(), parameter});
    if (isKick(current) || item.kind == Stop::Sample)
        for (int parameter = 0; parameter < int(PadLockParameter::Drift); ++parameter)
            all.push_back({PadTarget + chosenPad, parameter});
    std::vector<MotionTarget> unique;
    for (const auto& target : all)
        if (std::find(unique.begin(), unique.end(), target) == unique.end())
            unique.push_back(target);
    return unique;
}
MotionTarget Facade::usualTarget() {
    if (lastTarget)
        return lastTarget;
    for (int slot = -1; slot < ChainSlots; ++slot)
        if (const auto device = rack.device(current, slot))
            for (const auto& one : device->pages())
                if (one.picture == Picture::Filter)
                    for (int knob = 0; knob < PageKnobs; ++knob)
                        if (const int parameter = one.parameters[size_t(knob)]; parameter >= 0 && !device->steps(parameter))
                            return {device->uid(), parameter};
    return {StripTarget, 0};
}
MotionTarget Facade::nextTarget(MotionTarget now, int way) {
    const auto all = targetChoices();
    const auto found = std::find(all.begin(), all.end(), now);
    const int at = found == all.end() ? 0 : int(found - all.begin());
    return all[size_t(std::clamp(at + way, 0, int(all.size()) - 1))];
}

// Gestures ---------------------------------------------------------------------------------------
void Facade::knob(int index, double turns) {
    renew();
    if (index < 0 || index > 7 || !std::isfinite(turns) || turns == 0.)
        return;
    words.clear(); // the hand wants to see the knobs
    read();
    const auto screens = compose();
    const auto& knob = screens.knobs[size_t(index)];
    if (!knob)
        return;
    if (down[size_t(Button::Erase)]) {
        usedHold = true;
        if (knob.target) {
            eraseMotion(knob.target);
            say("Mouvement effacé : " + knob.label + ".");
        }
        return;
    }
    if (frozen() && depth == TrackLevel && mode == View::Plug)
        return;
    if (knob.slide)
        knob.slide(shift ? turns * .1 : turns);
    else if (knob.step) {
        // Forty-five thousandths of a turn for one entry of a list.
        auto& rest = travel[size_t(index)];
        rest += turns / .045;
        const int steps = int(rest);
        rest -= steps;
        if (steps)
            knob.step(steps);
    }
    stale = true;
    read();
}
void Facade::touch(int index, bool finger) {
    renew();
    touched = finger ? index : touched == index ? -1 : touched;
    if (index >= 0 && index < 8)
        travel[size_t(index)] = 0.;
}
void Facade::strip(double position) {
    renew();
    read();
    if (position < 0.) {
        if (stripRole == Button::Pitch)
            rack.setWheel(current, 0, .5);
        point = mode == View::Curves && curveTab == 0 ? point : point;
        recordingLane = -1;
        return;
    }
    position = std::clamp(position, 0., 1.);
    if (mode == View::Curves) {
        touchCurve(position);
        return;
    }
    if (mode == View::Step && stepTab == 3) {
        rack.editMotion(current, [&](TrackMotion& motion) { motion.blend = position; });
        return;
    }
    switch (stripRole) {
    case Button::Pitch: rack.setWheel(current, 0, position); break;
    case Button::Mod: rack.setWheel(current, 1, position); break;
    case Button::Notes:
        if (!heldOrder.empty()) {
            const int which = std::min(int(position * double(heldOrder.size())), int(heldOrder.size()) - 1);
            const int pad = heldOrder[size_t(which)];
            static thread_local int last = -1;
            if (pad != last)
                playNotes(pad, {noteOf(pad), -1, -1, -1}, 100);
            last = pad;
        }
        break;
    default: rack.editMotion(current, [&](TrackMotion& motion) { motion.blend = position; }); break;
    }
}
void Facade::encoder(int steps) {
    renew();
    if (!steps)
        return;
    read();
    const int way = steps > 0 ? 1 : -1;
    // VOLUME, SWING or TEMPO: held or latched.
    if (encoderRole != Button::Count) {
        usedHold = true;
        if (encoderRole == Button::Volume && roleTrack >= 0) {
            rack.setLevel(roleTrack, std::clamp(tracks[size_t(roleTrack)].level + steps * .01, 0., MostLevel));
            read();
            say("Piste " + letterOf(roleTrack) + " : " + levelText(tracks[size_t(roleTrack)].level), 1.5);
        } else if (encoderRole == Button::Volume) {
            rack.conductor().setVolume(std::clamp(shown->volume + steps * .01, 0., 1.));
            stale = true;
            read();
            say("Volume général : " + percent(shown->volume), 1.5);
        } else if (encoderRole == Button::Tempo) {
            changeTempo(shown->playbackTempo() + steps * (shift ? .1 : 1.));
        } else if (encoderRole == Button::Swing) {
            const int swing = std::clamp(sequence().swing + steps, 50, 75);
            for (int track = 0; track < Tracks; ++track)
                if (used(track) && (roleTrack < 0 || roleTrack == track))
                    rack.engine(track).setSequenceSwing(swing);
            say((roleTrack < 0 ? "Swing : " : "Swing de la piste " + letterOf(roleTrack) + " : ") + std::to_string(swing) + " %", 1.5);
        }
        stale = true;
        host.changed();
        return;
    }
    if (down[size_t(Button::NoteRepeat)]) {
        static constexpr std::array<int, 4> divisions = {4, 8, 16, 32};
        const int next = divisions[size_t(std::clamp(nearest(divisions, shown->repeatDivision) + way, 0, 3))];
        engine().setRepeatDivision(next);
        stale = true;
        say("Répétition : 1/" + std::to_string(next), 1.5);
        return;
    }
    switch (mode) {
    case View::Machine: tryMachine(steps); break;
    case View::Browser: tryEntry(steps); break;
    case View::Mixer: {
        if (mixerPads) {
            auto edit = engine().padEdit(chosenPad);
            if (mixerPan)
                edit.pan = std::clamp(edit.pan + steps * .02, -1., 1.);
            else
                edit.gain = std::clamp(edit.gain + steps * .01, 0., 2.);
            engine().setEdit(chosenPad, edit);
        } else if (mixerPan)
            rack.setPan(current, std::clamp(tracks[size_t(current)].pan + steps * .02, -1., 1.));
        else
            rack.setLevel(current, std::clamp(tracks[size_t(current)].level + steps * .01, 0., MostLevel));
        host.changed();
        break;
    }
    case View::Step: // another note, or another pad, without leaving the page
        arrow(way > 0 ? Button::Up : Button::Down);
        break;
    case View::Curves:
        if (curveTab == 0)
            point = turned(point / 16, way, 16) * 16;
        else
            lane = turned(lane, way, CurveLanes);
        break;
    case View::Pattern: patternPad(std::clamp(shown->sequence + way, 0, Sequences - 1)); break;
    case View::Scene: queueAll(std::clamp(shown->sequence + way, 0, Sequences - 1)); break;
    case View::Events: {
        const int count = int(eventPlaces().size());
        eventAt = std::clamp(eventAt + way, -1, count - 1);
        break;
    }
    case View::Arranger:
        if (arrangerTab)
            songAt = std::clamp(songAt + way, 0, std::max(0, shown->songLength - 1));
        else
            songAt = std::clamp(songAt + way, 0, Sequences - 1);
        break;
    case View::File: projectAt = std::max(0, projectAt + way); break;
    case View::Settings: settingAt = std::max(0, settingAt + way); break;
    default: moveStop(way);
    }
    stale = true;
}
void Facade::push() {
    switch (mode) {
    case View::Machine: loadMachine(); break;
    case View::Browser: loadEntry(); break;
    case View::Mixer:
        mixerPan = !mixerPan;
        say(mixerPan ? "Les potards règlent la place." : "Les potards règlent le niveau.", 1.5);
        break;
    case View::Arranger:
        if (!arrangerTab)
            queueAll(songAt);
        break;
    case View::File: soft(5); break;
    case View::Plug: {
        // What can be chosen here: the sounds of an instrument, another effect, or something for a free place.
        const auto item = stopHere();
        if (depth == MasterLevel || frozen())
            break;
        const bool sounds = item.kind == Stop::Kit || item.kind == Stop::PadPage || item.kind == Stop::Sample ||
                            (item.kind == Stop::Section && item.slot < 0 && item.device->sounds());
        open(sounds ? View::Browser : View::Machine);
        break;
    }
    case View::Pages:
    case View::Channel:
    case View::Macro:
    case View::Events:
    case View::Variation: open(View::Plug); break;
    default: break;
    }
}
void Facade::arrow(Button way) {
    const int vertical = way == Button::Up ? 1 : way == Button::Down ? -1 : 0;
    switch (mode) {
    case View::Step:
        if (vertical) {
            if (!melodic() || (isKit(current) && !isKick(current))) {
                selectPad(turned(chosenPad, vertical, Pads));
                return;
            }
            // The next note of the scale.
            auto& me = here();
            const auto& steps = scales()[size_t(me.scale)].steps;
            for (auto& note : me.notes) {
                int next = note;
                for (int guard = 0; guard < 12; ++guard) {
                    next += vertical;
                    const int degree = ((next - me.root) % 12 + 12) % 12;
                    if (std::find(steps.begin(), steps.end(), degree) != steps.end())
                        break;
                }
                if (next >= 0 && next <= 127)
                    note = next;
            }
            if (!shown->playing) { // heard while the sequencer is stopped
                MelodyNotes notes = NoMelodyNotes;
                for (size_t voice = 0; voice < std::min(me.notes.size(), notes.size()); ++voice)
                    notes[voice] = me.notes[voice];
                auto played = engine().pressMelodyNotes(sequence().melodySourceTrack(), notes, sequence().rootNote, 90, 16, false);
                for (auto& note : played)
                    if (note)
                        engine().releaseMelody(note);
            }
            return;
        }
        engine().setViewBar(std::clamp(shown->viewBar + (way == Button::Right ? 1 : -1), 0, sequence().bars - 1));
        stale = true;
        return;
    case View::Mixer:
        if (vertical > 0)
            mixerPads = false;
        else if (vertical < 0) {
            if (!isKick(current))
                for (int track = 0; track < Tracks; ++track)
                    if (used(track) && isKick(track)) {
                        choose(track);
                        mode = View::Mixer;
                        break;
                    }
            mixerPads = isKick(current);
            if (!mixerPads)
                say("Aucune piste KICK : pas de pads à mélanger.");
        } else if (mixerPads)
            selectPad(turned(chosenPad, way == Button::Right ? 1 : -1, Pads));
        else {
            const int step = way == Button::Right ? 1 : -1;
            for (int track = turned(current, step, Tracks); track != current; track = turned(track, step, Tracks))
                if (used(track)) {
                    choose(track);
                    mode = View::Mixer;
                    break;
                }
        }
        return;
    case View::Curves:
        if (vertical)
            lane = turned(lane, -vertical, CurveLanes);
        else
            point = turned(point / 16, way == Button::Right ? 1 : -1, 16) * 16;
        return;
    case View::Machine:
        if (vertical)
            tryMachine(-vertical);
        else if (depth != PadLevel && stopHere().slot >= 0)
            turnPage(way == Button::Right ? 1 : -1);
        else
            tryMachine(way == Button::Right ? 1 : -1);
        return;
    case View::Browser:
        if (vertical)
            tryEntry(-vertical);
        else
            turnPage(way == Button::Right ? 1 : -1);
        return;
    case View::Plug:
    case View::Pages:
        if (vertical) {
            turnPage(-vertical);
            return;
        }
        moveStop(way == Button::Right ? 1 : -1);
        return;
    case View::Arranger:
    case View::File:
    case View::Settings:
    case View::Pattern:
    case View::Scene:
    case View::Events: encoder(vertical ? -vertical : way == Button::Right ? 1 : -1); return;
    default: moveStop(way == Button::Right || way == Button::Down ? 1 : -1);
    }
}
void Facade::turnPage(int way) {
    switch (mode) {
    case View::Machine: shelfAt += way; listAt = 0; tryMachine(0); return;
    case View::Browser:
        if (soundList.sounds.empty()) {
            placesShown = host.places();
            if (!placesShown.empty()) {
                placeAt = turned(placeAt, way, int(placesShown.size()));
                folder = placesShown[size_t(placeAt)].path;
                listAt = 0;
                readFiles();
            }
        } else {
            familyAt = turned(familyAt, way, int(soundList.families.size()) + 1);
            readSounds();
        }
        return;
    case View::Step: stepTab = std::clamp(stepTab + way, 0, 3); return;
    case View::Curves: curveTab = std::clamp(curveTab + way, 0, 3); return;
    case View::Mixer: mixerPage = std::clamp(mixerPage + way, 0, 1); return;
    case View::Settings: settingsTab = std::clamp(settingsTab + way, 0, 2); settingAt = 0; return;
    case View::Arranger: arrangerTab = std::clamp(arrangerTab + way, 0, 1); songAt = 0; return;
    case View::Plug:
    case View::Pages: break;
    default: mode = View::Plug; return;
    }
    const auto item = stopHere();
    page = std::clamp(page + way, 0, std::max(0, item.pageCount - 1));
}

// Buttons -------------------------------------------------------------------------------------------
void Facade::leave(View next) {
    if (mode == View::Machine && next != View::Machine)
        cancelTrial();
}
void Facade::open(View next) {
    leave(next);
    if (next != mode && mode != View::Machine && mode != View::Browser)
        before = mode;
    mode = next;
    travel.fill(0.);
    switch (next) {
    case View::Machine: {
        listAt = 0;
        const auto item = stopHere();
        trial = {};
        if (depth == TrackLevel && item.kind == Stop::Section && item.slot >= 0) {
            const auto& shelves = Catalogue::get().shelves();
            const auto found = std::find(shelves.begin(), shelves.end(), item.device->info().shelf);
            if (!byFamily && found != shelves.end())
                shelfAt = int(found - shelves.begin());
        }
        const auto list = machineList();
        const std::string id = item.device ? item.device->info().id : isKick(current) && used(current) ? "kick" : "";
        for (size_t index = 0; index < list.size(); ++index)
            if (list[index] && list[index]->id == id)
                listAt = int(index);
        break;
    }
    case View::Browser: {
        listAt = 0;
        soundList = {};
        soundBefore.clear();
        const auto item = stopHere();
        if (depth != MasterLevel && item.device && item.device->sounds()) {
            soundBefore = item.device->save();
            soundBeforeNumber = item.device->currentSound;
            familyAt = 0;
            readSounds();
            for (size_t index = 0; index < soundList.visible.size(); ++index)
                if (soundList.visible[index] == item.device->currentSound)
                    listAt = int(index);
        } else {
            placesShown = host.places();
            if (folder.empty() && !placesShown.empty())
                folder = placesShown[size_t(std::clamp(placeAt, 0, int(placesShown.size()) - 1))].path;
            readFiles();
        }
        break;
    }
    case View::File:
        projectsShown = host.projects();
        projectAt = std::clamp(projectAt, 0, std::max(0, int(projectsShown.size()) - 1));
        break;
    case View::Events: eventAt = -1; break;
    default: break;
    }
}
void Facade::choose(int track) {
    if (track < 0 || track >= Tracks)
        return;
    for (int pad = 0; pad < Pads; ++pad)
        releasePad(pad);
    leave(View::Plug);
    const bool another = track != current;
    memory[size_t(current)].pads = pads;
    memory[size_t(current)].stop = stop;
    memory[size_t(current)].page = page;
    memory[size_t(current)].depth = depth;
    memory[size_t(current)].pad = chosenPad;
    if (another) {
        engine().setNoteRepeat(false);
        engine().setRecordArmed(false);
    }
    current = track;
    stale = true;
    read(true);
    const auto& me = memory[size_t(track)];
    pads = me.pads;
    stop = me.stop;
    page = me.page;
    depth = me.depth == MasterLevel ? int(TrackLevel) : me.depth;
    chosenPad = me.pad;
    padNotes = false;
    heldStep = -1;
    if (!isKit(track) && pads == PadMode::Pads)
        pads = PadMode::Keys;
    if (used(track)) {
        useLane();
        engine().setRecordArmed(recordArmed);
        adoptNote();
    }
    if (mode == View::Machine || mode == View::Browser)
        mode = View::Plug;
    host.trackChosen(track);
    read(true);
}
void Facade::letter(int track) {
    if (lockLatch) {
        lockLatch = false;
        freezeTrack(track);
        return;
    }
    if (down[size_t(Button::Mute)]) {
        usedHold = true;
        if (used(track)) {
            rack.setMute(track, !tracks[size_t(track)].mute);
            host.changed();
        }
        return;
    }
    if (down[size_t(Button::Solo)]) {
        usedHold = true;
        if (used(track))
            rack.setSolo(track, !tracks[size_t(track)].solo);
        return;
    }
    if (down[size_t(Button::Volume)] || down[size_t(Button::Swing)]) {
        usedHold = true;
        roleTrack = used(track) ? track : -1;
        if (roleTrack >= 0)
            say("Tourne l'encodeur : piste " + letterOf(track) + ".", 2.);
        return;
    }
    if (down[size_t(Button::Erase)]) {
        usedHold = true;
        if (!track)
            say("La piste A mène le tempo : elle reste toujours là. SHIFT + BROWSER change sa machine.");
        else if (used(track) && host.confirm("Retirer la piste " + letterOf(track) + " (" + tracks[size_t(track)].name +
                                             "), ses notes et ses effets ?")) {
            if (current == track)
                choose(0);
            rack.removeTrack(track);
            memory[size_t(track)] = {};
            host.changed();
            read(true);
            say("Piste " + letterOf(track) + " retirée.");
        }
        return;
    }
    if (down[size_t(Button::Duplicate)]) {
        usedHold = true;
        if (used(track)) {
            const auto path = (fs::temp_directory_path() / "labs-one-copie.labsrecette").u8string();
            std::string error;
            int copy = -1;
            if (rack.saveRecipe(track, path, error))
                copy = rack.openRecipe(path, -1, error);
            std::error_code ignored;
            fs::remove(fs::u8path(path), ignored);
            read(true);
            say(copy < 0 ? error : "Machine, effets et courbes de la piste " + letterOf(track) + " copiés sur la piste " + letterOf(copy) + ".");
            host.changed();
        }
        return;
    }
    const View kept = mode;
    choose(track);
    if (!used(track)) {
        depth = TrackLevel;
        stop = page = 0;
        open(View::Machine);
        return;
    }
    if (kept == View::Machine || kept == View::Browser)
        mode = View::Plug;
}
void Facade::freezeTrack(int track) {
    if (!used(track)) {
        say("Cette piste est vide.");
        return;
    }
    std::string error;
    if (tracks[size_t(track)].frozen) {
        if (rack.thaw(track, error))
            say("Piste " + letterOf(track) + " dégelée : ta chaîne est revenue comme tu l'avais laissée.", 4.);
        else
            say(error, 5.);
    } else if (rack.freeze(track, error))
        say("La piste " + letterOf(track) + " gèle. Tu peux continuer à jouer.", 4.);
    else
        say(error.empty() ? "Cette piste gèle déjà." : error, 4.);
    host.changed();
    stale = true;
    read(true);
    if (track == current) {
        stop = page = 0;
        if (mode != View::Mixer)
            mode = View::Plug;
    }
}
void Facade::setPadMode(PadMode next) {
    for (int pad = 0; pad < Pads; ++pad)
        releasePad(pad);
    pads = next;
    memory[size_t(current)].pads = next;
    heldStep = -1;
    if (used(current) && next != PadMode::Step)
        useLane();
    read(true);
}
void Facade::button(Button target, bool pressed) {
    renew();
    const int index = int(target);
    if (index < 0 || index >= int(Button::Count))
        return;
    const bool was = down[size_t(index)];
    down[size_t(index)] = pressed;
    read();
    if (target == Button::Shift) {
        shift = pressed;
        return;
    }
    if (pressed)
        words.clear();
    if (!pressed) {
        switch (target) {
        case Button::Auto:
            if (was && !usedHold)
                open(!used(current) ? View::Machine : mode == View::Curves ? View::Plug : View::Curves);
            else if (was)
                say("Ton geste est devenu une courbe. AUTO pour la retoucher.");
            recordingLane = -1;
            break;
        case Button::Macro:
            if (was && !usedHold)
                open(mode == View::Macro ? View::Plug : View::Macro);
            macroKnob = -1;
            break;
        case Button::Volume:
        case Button::Swing:
        case Button::Tempo:
            if (usedHold && encoderRole == target) { // it was held for one gesture
                encoderRole = Button::Count;
                roleTrack = -1;
            }
            break;
        case Button::NoteRepeat:
            if (!lockLatch) {
                engine().setNoteRepeat(false);
                for (int pad = 0; pad < Pads; ++pad)
                    if (held[size_t(pad)].repeatPad >= 0 || held[size_t(pad)].generation)
                        releasePad(pad);
                stale = true;
            }
            break;
        case Button::Scene:
        case Button::Pattern:
            if (usedHold && (mode == View::Scene || mode == View::Pattern))
                open(before == View::Scene || before == View::Pattern ? View::Plug : before);
            break;
        case Button::Duplicate: duplicateFrom = -1; break;
        case Button::Erase:
        default: break;
        }
        return;
    }
    if (target != Button::Erase && target != Button::Mute)
        usedHold = false;
    if (lockLatch && !(target >= Button::GroupA && target <= Button::GroupH) && target != Button::Lock)
        lockLatch = false;
    if (target >= Button::Soft1 && target <= Button::Soft8) {
        soft(index - int(Button::Soft1));
        return;
    }
    if (target >= Button::GroupA && target <= Button::GroupH) {
        letter(index - int(Button::GroupA));
        return;
    }
    if (encoderRole != Button::Count &&
        (target == Button::Up || target == Button::Down || target == Button::Left || target == Button::Right || target == Button::Enter)) {
        encoderRole = Button::Count;
        roleTrack = -1;
        if (target == Button::Enter)
            return;
    }
    // An empty track has nothing to play or to write: first its machine.
    if (!used(current) && (target == Button::Step || target == Button::Keyboard || target == Button::Chords || target == Button::Auto ||
                           target == Button::Events || target == Button::Variation || target == Button::Macro)) {
        open(View::Machine);
        say("La piste " + letterOf(current) + " est vide. Choisis d'abord sa machine.");
        return;
    }
    switch (target) {
    case Button::Plugin:
        if (mode == View::Plug && !shift)
            depth = depth == TrackLevel && isKick(current) ? int(PadLevel) : int(TrackLevel), stop = page = 0;
        open(View::Plug);
        break;
    case Button::Channel: open(View::Channel); break;
    case Button::Ideas: open(View::Arranger); break;
    case Button::Mixer: open(View::Mixer); break;
    case Button::Browser:
        if (shift) {
            if (depth == MasterLevel)
                depth = TrackLevel, stop = 0;
            open(View::Machine);
        } else
            open(View::Browser);
        break;
    case Button::Sampling: host.sampling(current, isKick(current) ? chosenPad : 0); break;
    case Button::ScreenA: turnPage(-1); break;
    case Button::ScreenB: turnPage(1); break;
    case Button::FileSave:
        if (shift)
            host.fileJob(FacadeHost::SaveProject);
        else
            open(View::File);
        break;
    case Button::Settings: open(View::Settings); break;
    case Button::Up:
    case Button::Down:
    case Button::Left:
    case Button::Right: arrow(target); break;
    case Button::Enter: push(); break;
    case Button::Back: open(View::Plug); break;
    case Button::Volume:
    case Button::Swing:
    case Button::Tempo:
        roleTrack = -1;
        encoderRole = encoderRole == target ? Button::Count : target;
        if (encoderRole == target)
            say(target == Button::Volume  ? "Volume général : " + percent(shown->volume) + ". Tourne l'encodeur, ou tiens A à H."
                : target == Button::Swing ? "Swing : " + std::to_string(sequence().swing) + " %. Tourne l'encodeur."
                                          : "Tempo : " + decimal(shown->playbackTempo(), 1) + ". Tourne l'encodeur.");
        break;
    case Button::NoteRepeat:
        engine().setNoteRepeat(true, melodic());
        stale = true;
        say(std::string(melodic() ? "Arpège" : "Répétition") + " 1/" + std::to_string(shown->repeatDivision) +
            ". Tiens des pads ; l'encodeur change la vitesse.");
        break;
    case Button::Pitch:
    case Button::Mod:
    case Button::Perform:
    case Button::Notes:
        stripRole = stripRole == target ? Button::Count : target;
        if (stripRole == target)
            say(target == Button::Pitch ? "Bande tactile : hauteur de la note."
                : target == Button::Mod ? "Bande tactile : modulation du synthé."
                : target == Button::Notes ? "Bande tactile : elle gratte les pads que tu tiens."
                                          : "Bande tactile : glisse entre les deux scènes de la piste.");
        break;
    case Button::Lock:
        if (shift) {
            open(View::Step);
            stepTab = 3;
            stripRole = Button::Perform;
            break;
        }
        lockLatch = !lockLatch;
        if (lockLatch)
            say("LOCK : touche une lettre, A à H. La piste gèle, ou dégèle.", 5.);
        break;
    case Button::Restart:
        if (shift) {
            const bool looping = sequence().loopEnd > 0;
            engine().setSequenceLoop(looping ? 0 : shown->viewBar, looping ? 0 : shown->viewBar + 1);
            stale = true;
            say(looping ? "Tout le pattern tourne." : "La mesure " + std::to_string(shown->viewBar + 1) + " tourne en boucle.");
        } else {
            rack.conductor().stop();
            rack.conductor().setPlaying(true);
        }
        break;
    case Button::Tap:
        if (shift) {
            auto click = shown->metronome;
            click.mode = click.mode == MetronomeMode::Off ? MetronomeMode::Both : MetronomeMode::Off;
            rack.conductor().setMetronome(click);
            stale = true;
            say(click.mode == MetronomeMode::Off ? "Métronome coupé." : "Métronome.");
        } else
            tapTempo();
        break;
    case Button::Follow:
        follow = !follow;
        say(follow ? "L'écran suit la lecture." : "L'écran ne suit plus la lecture.");
        break;
    case Button::PlayPause: rack.conductor().setPlaying(!shown->playing); break;
    case Button::Stop:
        rack.conductor().stop();
        for (auto& note : held)
            note = {};
        break;
    case Button::Record:
        if (shift) {
            auto click = shown->metronome;
            click.countInBars = 1;
            click.mode = click.mode == MetronomeMode::Off ? MetronomeMode::Record : click.mode;
            rack.conductor().setMetronome(click);
        }
        recordArmed = !recordArmed || shift;
        engine().setRecordArmed(recordArmed);
        if (!recordArmed)
            engine().finishMelodyRecording();
        else
            remember();
        if (shift)
            rack.conductor().setPlaying(true);
        say(recordArmed ? "Enregistrement : joue, ça s'écrit dans le pattern." : "Enregistrement arrêté.");
        break;
    case Button::PadMode:
        if (!isKit(current))
            for (int track = 0; track < Tracks; ++track)
                if (used(track) && isKit(track)) {
                    choose(track);
                    say("PAD MODE joue les 16 sons d'un kit : te voilà sur la piste " + letterOf(track) + ".");
                    break;
                }
        padNotes = false;
        setPadMode(isKit(current) ? PadMode::Pads : PadMode::Keys);
        if (isKick(current)) {
            depth = PadLevel;
            stop = page = 0;
        }
        open(View::Plug);
        break;
    case Button::Keyboard:
        setPadMode(PadMode::Keys);
        open(View::Keys);
        break;
    case Button::Chords:
        setPadMode(PadMode::Chords);
        open(View::Chords);
        break;
    case Button::Step:
        padNotes = isKick(current) && (pads == PadMode::Keys || pads == PadMode::Chords);
        setPadMode(PadMode::Step);
        adoptNote();
        stepTab = 0;
        open(View::Step);
        break;
    case Button::FixedVelocity:
        if (shift) {
            sixteenVelocities = !sixteenVelocities;
            say(sixteenVelocities ? "Les 16 pads jouent le même son à 16 forces." : "Les pads sont redevenus normaux.");
        } else {
            fixed = fixed ? 0 : 110;
            say(fixed ? "Tous les coups ont la même force." : "La force de tes doigts compte.");
        }
        break;
    case Button::Scene: open(View::Scene); break;
    case Button::Pattern: open(View::Pattern); break;
    case Button::Events: open(View::Events); break;
    case Button::Variation: open(shift ? View::Pages : View::Variation); break;
    case Button::Duplicate:
        duplicateFrom = -1;
        say("DUPLICATE : le pad à copier, puis sa place. Avec une lettre : la machine et ses effets sur une piste libre.", 4.);
        break;
    default: break;
    }
}

// The eight buttons above the screens -----------------------------------------------------------------
void Facade::soft(int index) {
    const auto screens = compose();
    if (screens.soft[size_t(index)].empty() || screens.off >> index & 1)
        return;
    const auto level = [&](int which) {
        depth = which;
        stop = page = 0;
        if (which == PadLevel)
            padNotes = false;
    };
    switch (mode) {
    case View::Plug:
        if (shift && depth != MasterLevel) {
            if (index == 2)
                insertHere();
            else if (index == 4 || index == 5)
                moveModule(index == 4 ? -1 : 1);
            else if (index == 6)
                bypassModule();
            else if (index == 7)
                removeModule();
            break;
        }
        if (index < 3)
            level(index);
        else if (frozen() && index == 6) {
            std::string error;
            if (!rack.freeze(current, error))
                say(error);
            else
                say("La piste gèle au nouveau tempo.");
        } else if (frozen() && index == 7)
            freezeTrack(current);
        else if (index == 4 || index == 5)
            moveStop(index == 4 ? -1 : 1);
        else if (index == 6)
            open(stopHere().kind == Stop::Empty ? View::Machine : View::Browser);
        else if (index == 7)
            saveRecipe();
        break;
    case View::Channel:
        if (index < 3)
            level(index);
        break;
    case View::Machine:
        if (index < 2)
            turnPage(index ? 1 : -1);
        else if (index == 2) {
            byFamily = !byFamily;
            shelfAt = listAt = 0;
            tryMachine(0);
        } else if (index == 4 || index == 5)
            tryMachine(index == 4 ? -1 : 1);
        else if (index == 6)
            open(View::Plug);
        else if (index == 7)
            loadMachine();
        break;
    case View::Browser:
        if (index < 2)
            turnPage(index ? 1 : -1);
        else if (index == 2 && soundList.sounds.empty()) {
            const auto parent = fs::u8path(folder).parent_path();
            if (!parent.empty() && parent != fs::u8path(folder)) {
                folder = parent.u8string();
                listAt = 0;
                readFiles();
            }
        } else if (index == 2 && !soundBefore.empty()) {
            const auto item = stopHere();
            if (item.device && item.device->restore(soundBefore))
                item.device->currentSound = soundBeforeNumber;
            open(View::Plug);
            say("Le son d'avant est revenu.");
        } else if (index == 3)
            listenAlways = !listenAlways;
        else if (index == 4 || index == 5)
            tryEntry(index == 4 ? -1 : 1);
        else if (index == 6)
            open(View::Machine);
        else if (index == 7)
            loadEntry();
        break;
    case View::Mixer:
        if (mixerPads) {
            const int pad = mixerPage * 8 + index;
            if (down[size_t(Button::Mute)])
                engine().togglePadMute(pad), usedHold = true;
            else
                selectPad(pad);
        } else if (down[size_t(Button::Mute)] || down[size_t(Button::Solo)])
            letter(index);
        else if (used(index)) {
            choose(index);
            mode = View::Mixer;
        }
        break;
    case View::Step:
        if (index < 4)
            stepTab = index;
        else if (stepTab == 3)
            captureScene(index - 4);
        else if (index < 6)
            arrow(index == 4 ? Button::Left : Button::Right);
        else if (index == 6) { // twice as long, with the same notes
            remember();
            const int bars = sequence().bars, which = shown->sequence;
            if (bars * 2 > MaxBars)
                break;
            engine().setSequenceBars(bars * 2);
            for (int bar = 0; bar < bars; ++bar)
                engine().copyBar(which, bar, which, bars + bar);
            host.changed();
            say("Pattern doublé : " + std::to_string(bars * 2) + " mesures.");
        } else {
            variationKind = isKick(current) && !melodic() ? 2 : 1;
            applyVariation();
        }
        break;
    case View::Curves:
        if (index < 4)
            curveTab = index;
        else if (index < 6)
            lane = turned(lane, index == 4 ? -1 : 1, CurveLanes);
        else if (index == 6) {
            if (laneCurve().locked)
                say("Ligne verrouillée : elle ne bouge pas.");
            else if (laneCurve().data)
                editLane([&](Curve& curve) { curve.data = std::make_shared<const CurveData>(varyCurve(*curve.data, .25, ++seed)); });
        } else
            editLane([](Curve& curve) { curve.locked = !curve.locked; });
        break;
    case View::Keys:
    case View::Chords: {
        auto& me = here();
        if (mode == View::Chords && index < 3)
            me.chordMode = index;
        else if (index == 4 || index == 5)
            me.octave = std::clamp(me.octave + (index == 4 ? -1 : 1), -1, 7);
        else if (index == 6 || index == 7) {
            me.root += index == 6 ? -1 : 1;
            if (me.root < 0 || me.root > 11) {
                me.octave = std::clamp(me.octave + (me.root < 0 ? -1 : 1), -1, 7);
                me.root = (me.root + 12) % 12;
            }
        }
        break;
    }
    case View::Arranger:
        if (index < 2) {
            arrangerTab = index;
            songAt = 0;
        } else if (!arrangerTab) {
            if (index == 7)
                queueAll(songAt);
        } else if (index == 2)
            rack.conductor().addSongStep(shown->songLength ? shown->song[size_t(shown->songLength - 1)].sequence : shown->sequence, 1);
        else if (index == 3)
            rack.conductor().deleteSongStep(songAt);
        else if (index == 4 || index == 5)
            songAt = std::clamp(songAt + (index == 4 ? -1 : 1), 0, std::max(0, shown->songLength - 1));
        else if (index == 6) {
            if (host.confirm("Vider le morceau ? Les scènes restent."))
                rack.conductor().clearSong();
        } else
            rack.conductor().playSong();
        host.changed();
        break;
    case View::Scene:
        if (index == 2) {
            rack.conductor().addSongStep(shown->sequence, 1);
            say("Scène " + std::to_string(shown->sequence + 1) + " ajoutée au bout du morceau.");
        } else if (index == 3 || index == 5) {
            int free = -1;
            for (int candidate = 0; candidate < Sequences && index == 3 && free < 0; ++candidate) {
                bool empty = candidate != shown->sequence;
                for (int track = 0; track < Tracks && empty; ++track)
                    if (used(track)) {
                        empty = !filled(rack.engine(track).snapshot().sequences[size_t(candidate)]);
                    }
                if (empty)
                    free = candidate;
            }
            if (index == 3 && free < 0) {
                say("Les seize scènes sont prises.");
                break;
            }
            if (index == 5 && !host.confirm("Vider la scène " + std::to_string(shown->sequence + 1) + " sur toutes les pistes ?"))
                break;
            const int from = shown->sequence;
            for (int track = 0; track < Tracks; ++track)
                if (used(track)) {
                    if (index == 3)
                        rack.engine(track).copySequence(from, free);
                    else
                        rack.engine(track).clearPattern();
                }
            if (index == 3) {
                queueAll(free);
                say("Scène " + std::to_string(from + 1) + " copiée en " + std::to_string(free + 1) + ".");
            }
        }
        host.changed();
        break;
    case View::Pattern: {
        const int here = shown->sequence;
        if (index == 1 || index == 5) {
            remember();
            engine().clearPattern();
            say("Pattern " + std::to_string(here + 1) + " vidé. SHIFT + pad 1 pour revenir.");
        } else if (index == 2) {
            const int bars = sequence().bars;
            remember();
            engine().setSequenceBars(std::min(MaxBars, bars * 2));
            for (int bar = 0; bar < bars && bars * 2 <= MaxBars; ++bar)
                engine().copyBar(here, bar, here, bars + bar);
        } else if (index == 3) {
            int free = -1;
            for (int candidate = 0; candidate < Sequences && free < 0; ++candidate)
                if (candidate != here && !padsOfPattern(candidate))
                    free = candidate;
            if (free < 0)
                say("Les seize patterns de cette piste sont pris.");
            else {
                engine().copySequence(here, free);
                engine().queueSequence(free);
                say("Pattern " + std::to_string(here + 1) + " copié en " + std::to_string(free + 1) + ".");
            }
        }
        host.changed();
        break;
    }
    case View::Events:
        if (index == 1)
            eventAt = -1;
        else if (index == 4 || index == 5)
            eventAt = std::clamp(eventAt + (index == 4 ? -1 : 1), -1, int(eventPlaces().size()) - 1);
        else if (index == 7) {
            remember();
            for (const auto& place : eventPlaces())
                if (eventAt < 0 || &place - eventPlaces().data() == eventAt)
                    engine().deleteStepEvent(chosenPad, place.step, melodic(), place.note);
            eventAt = -1;
            host.changed();
        }
        break;
    case View::Variation:
        if (index < 3)
            variationKind = index;
        else if (index == 6)
            undo(undone, redone);
        else if (index == 7)
            applyVariation();
        break;
    case View::Macro: {
        const int which = index;
        if (shift) {
            rack.editMotion(current, [&](TrackMotion& motion) { motion.macros[size_t(which)] = {}; });
            say("Macro " + std::to_string(which + 1) + " vidée.");
            host.changed();
        } else {
            macroAt = which;
            say("Macro " + std::to_string(which + 1) + " : tiens MACRO, va sur PLUG-IN et tourne un potard pour lui donner un réglage.", 4.);
        }
        break;
    }
    case View::File:
        if (index == 0 || index == 1)
            fileSide = index;
        else if (index == 4)
            host.fileJob(FacadeHost::NewProject);
        else if (index == 5) {
            if (fileSide) {
                static constexpr FacadeHost::FileJob jobs[] = {FacadeHost::ExportSong, FacadeHost::ExportTracks,
                                                              FacadeHost::LeaveProgram, FacadeHost::PowerOff};
                host.fileJob(jobs[std::clamp(projectAt, 0, 3)]);
            } else if (projectAt < int(projectsShown.size()))
                host.fileJob(FacadeHost::OpenProject, projectsShown[size_t(projectAt)].path);
            else
                host.fileJob(FacadeHost::OpenProject);
        } else if (index == 6)
            host.fileJob(FacadeHost::SaveProjectAs);
        else if (index == 7)
            host.fileJob(FacadeHost::SaveProject);
        if (mode == View::File)
            projectsShown = host.projects();
        break;
    case View::Settings:
        if (index < 3) {
            settingsTab = index;
            settingAt = 0;
        }
        break;
    case View::Pages:
        if (index == 0)
            open(View::Plug);
        else if (index == 4 || index == 5)
            moveStop(index == 4 ? -1 : 1), mode = View::Pages;
        break;
    default: break;
    }
    stale = true;
    read(true);
}

// Machines and effects ------------------------------------------------------------------------------------
std::vector<const DeviceInfo*> Facade::machineList() {
    static const DeviceInfo kick{"kick", "KICK", "Batterie", "16 pads, 200 effets", "", true, 0},
        sampler{"sampler", "SAMPLER", "Échantillon", "un son, des notes", "", true, 0};
    auto& catalogue = Catalogue::get();
    const auto item = stopHere();
    std::vector<const DeviceInfo*> all;
    if (depth == PadLevel) {
        const auto shelf = catalogue.effects("KICK");
        std::set<std::string> families;
        for (const auto* info : shelf)
            families.insert(info->family);
        shelfAt = turned(shelfAt, 0, int(families.size()));
        const auto family = *std::next(families.begin(), shelfAt);
        for (const auto* info : shelf)
            if (info->family == family)
                all.push_back(info);
        return all;
    }
    if (item.slot < 0) { // the instrument of the track
        all = {&kick, &sampler};
        const auto rest = catalogue.instruments();
        all.insert(all.end(), rest.begin(), rest.end());
        return all;
    }
    const auto shelves = byFamily ? catalogue.families() : catalogue.shelves();
    if (shelves.empty())
        return all;
    shelfAt = turned(shelfAt, 0, int(shelves.size()));
    return catalogue.effects(shelves[size_t(shelfAt)]);
}
// Beside the instruments: the recipes of the user.
std::vector<Facade::Row> Facade::machineRows() {
    std::vector<Row> rows;
    for (const auto* info : machineList())
        rows.push_back({info->name, info->sounds ? info->text + " · " + std::to_string(info->sounds) + " sons" : info->text.empty() ? info->family : info->text});
    if (depth == TrackLevel && stopHere().slot < 0) {
        files.clear();
        std::error_code problem;
        const auto root = fs::u8path(host.recipeFolder());
        if (!root.empty())
            for (fs::directory_iterator it(root, problem), end; !problem && it != end; it.increment(problem))
                if (it->path().extension() == ".labsrecette")
                    files.push_back({it->path().stem().u8string(), it->path().u8string(), false});
        std::sort(files.begin(), files.end(), [](const auto& a, const auto& b) { return a.name < b.name; });
        for (const auto& file : files)
            rows.push_back({file.name, "ta recette"});
    }
    return rows;
}
void Facade::tryMachine(int way) {
    const auto list = machineList();
    const int count = int(machineRows().size());
    if (!count)
        return;
    listAt = std::clamp(listAt + way, 0, count - 1);
    const auto item = stopHere();
    if (depth == PadLevel) {
        if (item.kind != Stop::Insert && item.kind != Stop::Empty)
            return;
        // Heard at once, on the chosen pad.
        const auto* info = list[size_t(listAt)];
        int slot = item.kind == Stop::Insert ? item.insert : -1;
        const auto& edit = shown->edits[size_t(chosenPad)];
        for (int free = 0; free < InsertSlots && slot < 0; ++free)
            if (freeInsert(edit.inserts[size_t(free)]))
                slot = free;
        if (slot < 0)
            return;
        for (const auto& effect : insertEffectCatalog())
            if (info->name == effect.name) {
                engine().setInsertEffect(chosenPad, slot, effect.effect);
                engine().setInsertBypass(chosenPad, slot, false);
            }
        stale = true;
        read(true);
        // The place that was free is now this effect.
        const auto all = stops();
        for (size_t index = 0; index < all.size(); ++index)
            if (all[index].kind == Stop::Insert && all[index].insert == slot)
                stop = int(index);
        host.changed();
        return;
    }
    if (item.slot < 0 || frozen())
        return; // an instrument waits for CHARGER
    if (trial.track < 0) {
        trial.track = current;
        trial.slot = item.slot;
        trial.wasEmpty = !item.device;
        if (item.device) {
            trial.id = item.device->info().id;
            trial.state = item.device->save();
            trial.sound = item.device->currentSound;
        }
    }
    std::string error;
    const int slot = item.slot;
    if (!rack.setDevice(current, slot, list[size_t(std::min<size_t>(size_t(listAt), list.size() - 1))]->id, error))
        say(error, 4.);
    const auto all = stops();
    for (size_t index = 0; index < all.size(); ++index)
        if (all[index].slot == slot) {
            stop = int(index);
            break;
        }
    page = 0;
}
void Facade::cancelTrial() {
    if (trial.track < 0)
        return;
    const auto old = std::exchange(trial, {});
    std::string error;
    if (old.wasEmpty)
        rack.removeDevice(old.track, old.slot);
    else if (rack.setDevice(old.track, old.slot, old.id, error))
        if (const auto device = rack.device(old.track, old.slot)) {
            device->restore(old.state);
            device->currentSound = old.sound;
        }
    stale = true;
}
void Facade::loadMachine() {
    const auto item = stopHere();
    if (depth == PadLevel) {
        if (item.kind == Stop::PadPage) {
            say("Avance jusqu'à une place libre pour ajouter un effet à ce pad.");
            return;
        }
        if (item.kind == Stop::Empty)
            tryMachine(0);
        open(View::Plug);
        return;
    }
    if (frozen()) {
        say("Dégèle la piste avant de changer de machine : LOCK + " + letterOf(current) + ".");
        return;
    }
    if (item.slot >= 0) {
        if (trial.track < 0)
            tryMachine(0);
        trial = {}; // it stays
        mode = View::Plug;
        host.changed();
        if (const auto device = rack.device(current, stopHere().slot))
            say(device->info().name + " est dans la chaîne. Ses réglages sont sous les 8 potards.");
        return;
    }
    const auto list = machineList();
    std::string error;
    const bool added = !used(current);
    if (listAt >= int(list.size())) {
        const auto& recipe = files[size_t(std::min<size_t>(size_t(listAt) - list.size(), files.size() - 1))];
        int made = -1;
        if (added) {
            const int empty = rack.addTrack(Instrument::Sampler, error, current);
            made = empty < 0 ? -1 : rack.openRecipe(recipe.path, empty, error);
        } else
            made = rack.openRecipe(recipe.path, current, error);
        if (made < 0) {
            say(error, 5.);
            return;
        }
        say("Recette « " + recipe.name + " » chargée.");
    } else {
        const auto& info = *list[size_t(listAt)];
        if (info.sounds || info.id == "bbd") { // a cartridge: seconds on Maschine+ the first time
            say(info.name + " se charge...", 60.);
            host.showNow();
        }
        if (added) {
            if (rack.addDeviceTrack(info.id, error, current) < 0) {
                say(error, 5.);
                return;
            }
        } else if (!rack.setInstrumentDevice(current, info.id, error)) {
            say(error, 5.);
            return;
        }
        if (const auto device = rack.device(current, -1); device && device->sounds())
            rack.loadSound(current, -1, 0);
        else if (info.id == "bbd") // no sounds, so no measured level
            rack.setTrim(current, 6.);
        say(info.name + (info.sounds ? " est chargé. BROWSER ouvre ses " + std::to_string(info.sounds) + " sons." : " est chargé."), 4.);
    }
    host.changed();
    read(true);
    memory[size_t(current)] = {};
    pads = isKit(current) ? PadMode::Pads : PadMode::Keys;
    memory[size_t(current)].pads = pads;
    if (isKick(current))
        engine().setPerformanceMode(PerformanceMode::Drum);
    padNotes = false;
    chosenPad = 0;
    stop = page = 0;
    depth = TrackLevel;
    useLane();
    engine().setRecordArmed(recordArmed);
    mode = View::Plug;
    read(true);
    host.trackChosen(current);
}
void Facade::insertHere() {
    const auto item = stopHere();
    if (item.kind == Stop::Section && item.slot < 0 && item.device->bricks()) {
        // A brick of MODULAR goes after this one.
        say("Choisis une place libre au bout de la chaîne : les briques de MODULAR y sont aussi, sur leur étagère.", 4.);
    }
    const auto all = stops();
    for (size_t index = 0; index < all.size(); ++index)
        if (all[index].kind == Stop::Empty) {
            stop = int(index);
            open(View::Machine);
            return;
        }
    say("La chaîne est pleine.");
}
void Facade::moveModule(int way) {
    const auto item = stopHere();
    const auto follow = [&](int slot, int section) {
        const auto all = stops();
        for (size_t index = 0; index < all.size(); ++index)
            if (all[index].slot == slot && all[index].section == section)
                stop = int(index);
    };
    if (item.kind == Stop::Section && item.slot < 0 && item.section > 0 && item.device->bricks()) {
        if (item.device->move(item.section, way))
            follow(item.slot, item.section + way);
    } else if (item.kind == Stop::Section && item.slot >= 0) {
        if (rack.moveDevice(current, item.slot, way))
            follow(item.slot + way, item.section);
    } else
        say("L'instrument reste au début de la chaîne.");
    host.changed();
}
void Facade::removeModule() {
    const auto item = stopHere();
    if (item.kind == Stop::Insert)
        engine().setInsertEffect(chosenPad, item.insert, InsertEffect::None);
    else if (item.kind == Stop::Section && item.slot >= 0)
        rack.removeDevice(current, item.slot);
    else if (item.kind == Stop::Section && item.section > 0 && item.device->bricks())
        item.device->place(item.section, -1);
    else {
        say("L'instrument se remplace avec SHIFT + BROWSER.");
        return;
    }
    stop = std::max(0, stop - 1);
    page = 0;
    stale = true;
    host.changed();
    say("Module retiré.");
}
void Facade::bypassModule() {
    const auto item = stopHere();
    if (item.kind == Stop::Insert)
        engine().setInsertBypass(chosenPad, item.insert, item.on);
    else if (item.kind == Stop::Section && item.slot >= 0)
        rack.switchDevice(current, item.slot);
    else {
        say("L'instrument se coupe avec MUTE.");
        return;
    }
    stale = true;
    host.changed();
    say(item.on ? "Module coupé : le son passe à côté." : "Module remis.");
}
void Facade::saveRecipe() {
    if (depth == MasterLevel || !used(current))
        return;
    std::string name = tracks[size_t(current)].name;
    if (!host.askName("Nom de la recette", name) || name.empty())
        return;
    const auto root = fs::u8path(host.recipeFolder());
    if (root.empty())
        return;
    std::error_code problem;
    fs::create_directories(root, problem);
    for (auto& letter : name)
        if (std::string("/\\:*?\"<>|").find(letter) != std::string::npos)
            letter = '-';
    std::string error;
    say(rack.saveRecipe(current, (root / fs::u8path(name + ".labsrecette")).u8string(), error)
            ? "Recette « " + name + " » gardée. SHIFT + BROWSER la remet sur n'importe quelle piste."
            : error,
        4.);
}

// Sounds and samples ----------------------------------------------------------------------------------------
void Facade::readSounds() {
    const auto item = stopHere();
    if (!item.device)
        return;
    auto& list = soundList;
    if (list.uid != item.device->uid() || list.track != current || list.id != item.device->info().id) {
        list = {};
        list.uid = item.device->uid();
        list.track = current;
        list.id = item.device->info().id;
        for (int index = 0; index < item.device->sounds(); ++index) {
            list.sounds.push_back(item.device->sound(index));
            const auto& family = list.sounds.back().family;
            if (!family.empty() && std::find(list.families.begin(), list.families.end(), family) == list.families.end())
                list.families.push_back(family);
        }
    }
    list.visible.clear();
    for (int index = 0; index < int(list.sounds.size()); ++index)
        if (familyAt <= 0 || familyAt > int(list.families.size()) ||
            list.sounds[size_t(index)].family == list.families[size_t(familyAt - 1)])
            list.visible.push_back(index);
    listAt = std::clamp(listAt, 0, std::max(0, int(list.visible.size()) - 1));
}
void Facade::readFiles() {
    files.clear();
    std::error_code problem;
    for (fs::directory_iterator it(fs::u8path(folder), fs::directory_options::skip_permission_denied, problem), end;
         !problem && it != end; it.increment(problem)) {
        const auto name = it->path().filename().u8string();
        std::error_code one;
        if (name.empty() || name[0] == '.')
            continue;
        if (it->is_directory(one)) {
            files.push_back({name, it->path().u8string(), true});
            continue;
        }
        const auto extension = lower(it->path().extension().u8string());
        if (extension == ".wav" || extension == ".aif" || extension == ".aiff" || (extension == ".kickkit" && isKick(current)))
            files.push_back({name, it->path().u8string(), false});
        if (files.size() > 5000)
            break;
    }
    std::sort(files.begin(), files.end(), [](const auto& a, const auto& b) {
        return a.folder != b.folder ? a.folder : lower(a.name) < lower(b.name);
    });
    listAt = std::clamp(listAt, 0, std::max(0, int(files.size()) - 1));
}
void Facade::tryEntry(int way) {
    std::string error;
    if (!soundList.sounds.empty()) {
        if (soundList.visible.empty())
            return;
        listAt = std::clamp(listAt + way, 0, int(soundList.visible.size()) - 1);
        if (listenAlways) {
            rack.loadSound(current, stopHere().slot, soundList.visible[size_t(listAt)]);
            host.changed();
        }
        return;
    }
    if (files.empty())
        return;
    listAt = std::clamp(listAt + way, 0, int(files.size()) - 1);
    const auto& entry = files[size_t(listAt)];
    if (listenAlways && !entry.folder && lower(entry.name).find(".kickkit") == std::string::npos)
        if (!engine().preview(entry.path, error) && !error.empty())
            say(error);
}
void Facade::loadEntry() {
    std::string error;
    if (!soundList.sounds.empty()) {
        if (soundList.visible.empty())
            return;
        const int sound = soundList.visible[size_t(listAt)];
        const auto item = stopHere();
        if (item.device && (!listenAlways || item.device->currentSound != sound))
            rack.loadSound(current, item.slot, sound);
        say(soundList.sounds[size_t(sound)].name + " est sur la piste " + letterOf(current) + ".");
        host.changed();
        open(View::Plug);
        return;
    }
    if (files.empty())
        return;
    const auto entry = files[size_t(listAt)];
    if (entry.folder) {
        folder = entry.path;
        listAt = 0;
        readFiles();
        return;
    }
    engine().stopPreview();
    if (!isKick(current) && tracks[size_t(current)].instrument != Instrument::Sampler) {
        say("Cette machine fabrique ses sons. Un sample va sur KICK ou SAMPLER.");
        return;
    }
    const bool kit = lower(entry.name).find(".kickkit") != std::string::npos;
    const int pad = isKick(current) ? chosenPad : 0;
    const bool done = kit ? engine().openKit(entry.path, host.sampleFolder(), error) : engine().load(pad, entry.path, error);
    say(done ? (kit ? "Kit chargé." : entry.name + (isKick(current) ? " est sur le pad " + std::to_string(pad + 1) + "." : " est chargé."))
             : error);
    if (done && !kit && isKick(current) && !shift)
        selectPad(std::min(Pads - 1, pad)); // stays on this pad: another sound can be tried at once
    stale = true;
    host.changed();
}

// Pads ----------------------------------------------------------------------------------------------------------
void Facade::selectPad(int pad) {
    chosenPad = std::clamp(pad, 0, Pads - 1);
    if (isKick(current)) {
        engine().selectTrack(chosenPad);
        if (melodic())
            useLane();
    }
    memory[size_t(current)].pad = chosenPad;
    stale = true;
}
bool Facade::playsDirectly() const {
    for (const auto button : {Button::Select, Button::Mute, Button::Solo, Button::Erase, Button::Duplicate, Button::NoteRepeat})
        if (down[size_t(button)])
            return false;
    return used(current) && isKick(current) && !frozen() && pads == PadMode::Pads && !shift && !sixteenVelocities && mode != View::Curves &&
           mode != View::Pages && mode != View::Pattern && mode != View::Scene;
}
void Facade::pad(int index, int velocity) {
    renew();
    if (index < 0 || index >= Pads)
        return;
    if (velocity <= 0) {
        releasePad(index);
        return;
    }
    read();
    pressPad(index, fixed ? fixed : std::clamp(velocity, 1, 127));
    stale = true;
}
void Facade::pressPad(int index, int velocity) {
    flashes[size_t(index)] = Clock::now() + std::chrono::milliseconds(140);
    if (shift) {
        shiftPad(index);
        return;
    }
    switch (mode) {
    case View::Curves: curvePad(index); return;
    case View::Pages: {
        const auto item = stopHere();
        if (index < item.pageCount) {
            page = index;
            mode = View::Plug;
        }
        return;
    }
    case View::Pattern:
        if (down[size_t(Button::Duplicate)] || duplicateFrom >= 0) {
            if (duplicateFrom < 0)
                duplicateFrom = index;
            else {
                engine().copySequence(duplicateFrom, index);
                say("Pattern " + std::to_string(duplicateFrom + 1) + " copié en " + std::to_string(index + 1) + ".");
                duplicateFrom = -1;
                host.changed();
            }
            return;
        }
        patternPad(index);
        usedHold = true;
        return;
    case View::Scene:
        queueAll(index);
        usedHold = true;
        return;
    default: break;
    }
    if (!used(current))
        return;
    if (down[size_t(Button::Select)]) {
        selectPad(index);
        if (!isKit(current))
            here().notes = {noteOf(index)}, here().played = true;
        return;
    }
    if (down[size_t(Button::Mute)] && isKick(current)) {
        engine().togglePadMute(index);
        host.changed();
        return;
    }
    if (down[size_t(Button::Solo)] && isKick(current)) {
        engine().setTrackSolo(index, !engine().trackData(index).solo);
        return;
    }
    if (down[size_t(Button::Erase)]) {
        usedHold = true;
        eraseWhilePlaying(index);
        return;
    }
    if (down[size_t(Button::Duplicate)] && isKick(current) && pads == PadMode::Pads) {
        std::string error;
        if (duplicateFrom < 0) {
            duplicateFrom = index;
            say("Pad " + std::to_string(index + 1) + " : maintenant sa nouvelle place.");
        } else {
            if (engine().copyProgramPad(duplicateFrom, index, error))
                say("Pad " + std::to_string(duplicateFrom + 1) + " copié en " + std::to_string(index + 1) + ".");
            else
                say(error);
            duplicateFrom = -1;
            host.changed();
        }
        return;
    }
    if (pads == PadMode::Step) {
        if (frozen()) {
            say("Piste gelée : ses notes sont protégées. LOCK + " + letterOf(current) + " pour la rouvrir.");
            return;
        }
        stepPad(index);
        return;
    }
    if (frozen()) {
        say("Piste gelée. LOCK + " + letterOf(current) + " pour la rouvrir.");
        return;
    }
    const int sound = sixteenVelocities ? chosenPad : index;
    if (sixteenVelocities)
        velocity = 1 + index * 126 / 15;
    if (pads == PadMode::Pads && isKick(current)) {
        padNotes = false;
        selectPad(sound);
        if (mode == View::Plug && depth == TrackLevel && stop == 0) {
            depth = PadLevel; // its settings come under the fingers
            page = 0;
        }
        if (mode == View::Mixer)
            mixerPage = sound / 8;
        auto& note = held[size_t(index)];
        note.active = true;
        note.padPlayed = sound;
        if (down[size_t(Button::NoteRepeat)] || shown->noteRepeat) {
            note.repeatPad = sound;
            engine().setNoteRepeat(true, false);
            engine().setRepeatVoice(sound, 0, true, velocity);
        } else if (!alreadySounds)
            engine().triggerVelocity(sound, 0, velocity);
        if (recordArmed && engine().recordHit(sound, -1, 16, velocity))
            host.changed();
        return;
    }
    if (pads == PadMode::Pads) { // a kit of a cartridge
        selectPad(sound);
        if (mode == View::Plug && depth == TrackLevel) { // the page of this pad
            const auto all = stops();
            const auto name = "PAD " + std::to_string(sound + 1);
            for (size_t at = 0; at < all.size(); ++at)
                if (all[at].slot < 0 && all[at].name == name) {
                    if (stop != int(at))
                        page = std::min(page, all[at].pageCount - 1);
                    stop = int(at);
                }
        }
        playNotes(index, {36 + sound, -1, -1, -1}, velocity);
        return;
    }
    const auto notes = pads == PadMode::Chords ? chordOf(index)
                       : sixteenVelocities     ? MelodyNotes{here().notes.empty() ? 48 : here().notes.front(), -1, -1, -1}
                                               : MelodyNotes{noteOf(index), -1, -1, -1};
    // The note that is played is the note that STEP writes.
    here().played = true;
    here().notes.clear();
    for (const int note : notes)
        if (note >= 0)
            here().notes.push_back(note);
    if (std::find(heldOrder.begin(), heldOrder.end(), index) == heldOrder.end())
        heldOrder.push_back(index);
    playNotes(index, notes, velocity);
}
void Facade::playNotes(int index, const MelodyNotes& notes, int velocity) {
    auto& note = held[size_t(index)];
    releasePad(index);
    if (std::find(heldOrder.begin(), heldOrder.end(), index) == heldOrder.end())
        heldOrder.push_back(index);
    note.active = true;
    const int source = sequence().melodySourceTrack();
    if (down[size_t(Button::NoteRepeat)]) {
        engine().setNoteRepeat(true, true);
        note.arpeggio = notes;
        note.generation = engine().holdArpeggioNotes(source, notes, velocity);
        return;
    }
    note.notes = engine().pressMelodyNotes(source, notes, sequence().rootNote, velocity, 16, recordArmed);
    if (std::any_of(note.notes.begin(), note.notes.end(), [](const auto& key) { return key.sequence >= 0; }))
        host.changed();
}
void Facade::releasePad(int index) {
    auto& note = held[size_t(index)];
    heldOrder.erase(std::remove(heldOrder.begin(), heldOrder.end(), index), heldOrder.end());
    if (pads == PadMode::Step && heldStep >= 0 && heldStep % Steps == index)
        stepReleased();
    if (!note.active)
        return;
    if (note.repeatPad >= 0)
        engine().setRepeatVoice(note.repeatPad, 0, false);
    if (note.generation)
        engine().releaseArpeggioNotes(note.arpeggio, note.generation);
    for (auto& key : note.notes)
        if (key && engine().releaseMelody(key))
            host.changed();
    if (note.padPlayed >= 0)
        engine().release(note.padPlayed);
    note = {};
}
void Facade::eraseWhilePlaying(int index) {
    remember();
    const int last = sequence().bars * Steps - 1;
    int count = 0;
    if (isKick(current) && pads != PadMode::Keys && pads != PadMode::Chords) {
        for (int step = 0; step <= last; ++step)
            count += engine().deleteStepEvent(index, step);
    } else {
        const int note = isKit(current) ? 36 + index : noteOf(index);
        for (int step = 0; step <= last; ++step)
            count += engine().deleteStepEvent(chosenPad, step, true, note);
    }
    say(count ? std::to_string(count) + " notes effacées." : "Rien à effacer pour ce pad.");
    if (count)
        host.changed();
}

// Steps -----------------------------------------------------------------------------------------------------------
void Facade::stepPad(int index) {
    const int step = shown->viewBar * Steps + index;
    if (index >= sequence().meter().stepsPerBar())
        return;
    if (heldStep >= 0)
        stepReleased();
    StepEvent event;
    heldStepWasThere = eventAtStep(step, event);
    heldStepUsed = false;
    heldStep = step;
    if (heldStepWasThere)
        return; // removed when the finger leaves, unless a knob turned
    remember();
    if (melodic()) {
        useLane();
        for (const int note : writtenNotes()) {
            engine().insertStepEvent(note, step, true);
            engine().setStepEvent(chosenPad, step, draft, true, note);
        }
    } else {
        engine().insertStepEvent(chosenPad, step);
        engine().setStepEvent(chosenPad, step, draft);
    }
    host.changed();
    stale = true;
}
void Facade::stepReleased() {
    const int step = std::exchange(heldStep, -1);
    if (step < 0 || heldStepUsed || !heldStepWasThere)
        return;
    remember();
    if (melodic())
        for (const int note : writtenNotes())
            engine().deleteStepEvent(chosenPad, step, true, note);
    else {
        engine().deleteStepEvent(chosenPad, step);
        engine().clearPadLocks(shown->sequence, step, chosenPad);
    }
    // The values of a step go away with its last note.
    engine().snapshotInto(*shown);
    bool left = false;
    sequence().editMelody().forMelodyNotes(step, [&](int, const StepEvent&) { left = true; });
    if (melodic() && !left)
        rack.editMotion(current, [&](TrackMotion& motion) {
            auto& locks = motion.locks[size_t(shown->sequence)];
            locks.erase(std::remove_if(locks.begin(), locks.end(), [&](const auto& lock) { return lock.step == step; }), locks.end());
        });
    host.changed();
    stale = true;
}
void Facade::editStep(int step, const std::function<void(StepEvent&)>& job) {
    if (step < 0) { // the next steps
        job(draft);
        return;
    }
    heldStepUsed = true;
    if (melodic()) {
        for (const int note : writtenNotes())
            if (const auto* found = sequence().editMelody().melodyEvent(step, note)) {
                auto event = *found;
                job(event);
                engine().setStepEvent(chosenPad, step, event, true, note);
            }
    } else {
        StepEvent event;
        if (eventAtStep(step, event)) {
            job(event);
            engine().setStepEvent(chosenPad, step, event);
        }
    }
    stale = true;
    host.changed();
}
void Facade::shiftPad(int index) {
    const auto shiftNotes = [&](int semitones) {
        remember();
        editEvents([&](int, int& note, StepEvent&) { note += semitones; }, true);
    };
    switch (index) {
    case 0: undo(undone, redone); return;
    case 1: undo(redone, undone); return;
    case 2: undo(undone, redone); return;
    case 3: undo(redone, undone); return;
    case 4:
    case 5:
        remember();
        editEvents([&](int, int&, StepEvent& event) { event.timingOffset = index == 4 ? 0 : event.timingOffset / 2; });
        say(index == 4 ? "Notes calées sur la grille." : "Notes calées à moitié.");
        return;
    case 6:
    case 7: {
        remember();
        const int way = index == 6 ? -1 : 1, total = sequence().playedSteps();
        struct Moved {
            int step, note;
            StepEvent event;
        };
        std::vector<Moved> all;
        const auto places = eventPlaces();
        for (const auto& place : places) {
            StepEvent event;
            if (melodic()) {
                if (const auto* found = sequence().editMelody().melodyEvent(place.step, place.note))
                    event = *found;
            } else
                event = sequence().drumEvents[size_t(chosenPad)][place.step];
            all.push_back({(place.step + way + total) % std::max(1, total), place.note, event});
        }
        for (const auto& place : places)
            engine().deleteStepEvent(chosenPad, place.step, melodic(), place.note);
        for (const auto& moved : all) {
            engine().insertStepEvent(melodic() ? moved.note : chosenPad, moved.step, melodic());
            engine().setStepEvent(chosenPad, moved.step, moved.event, melodic(), moved.note);
        }
        host.changed();
        return;
    }
    case 8:
        remember();
        for (const auto& place : eventPlaces())
            engine().deleteStepEvent(chosenPad, place.step, melodic(), place.note);
        host.changed();
        say("Notes effacées. SHIFT + pad 1 pour revenir.");
        return;
    case 9:
        rack.editMotion(current, [&](TrackMotion& motion) {
            motion.locks[size_t(shown->sequence)].clear();
            for (auto& curve : motion.curves)
                if (!curve.locked)
                    curve.on = false;
        });
        for (int step = 0; step < sequence().bars * Steps; ++step)
            for (int pad = 0; pad < Pads; ++pad)
                engine().clearPadLocks(shown->sequence, step, pad);
        host.changed();
        say("Mouvements effacés : réglages par pas vidés, courbes éteintes.");
        return;
    case 10:
        duplicateFrom = shown->sequence;
        say("Pattern copié. SHIFT + pad 12 pour le coller.");
        return;
    case 11:
        if (duplicateFrom < 0 || duplicateFrom == shown->sequence)
            say("Copie d'abord un pattern : SHIFT + pad 11.");
        else {
            remember();
            engine().copySequence(duplicateFrom, shown->sequence);
            host.changed();
            say("Pattern collé.");
        }
        return;
    default: break;
    }
    if (!melodic()) { // the sound of the pad is tuned instead
        editPad([&](PadEdit& edit) {
            edit.semitones = std::clamp(edit.semitones + (index == 12 ? -1. : index == 13 ? 1. : index == 14 ? -12. : 12.), -24., 24.);
        });
        return;
    }
    shiftNotes(index == 12 ? -1 : index == 13 ? 1 : index == 14 ? -12 : 12);
}
std::vector<Facade::EventPlace> Facade::eventPlaces() const {
    std::vector<EventPlace> places;
    const int steps = sequence().bars * Steps;
    if (!melodic()) {
        for (int step = 0; step < steps; ++step)
            if (sequence().drum[size_t(chosenPad)][step])
                places.push_back({step, -1});
        return places;
    }
    const bool one = isKit(current) && !isKick(current);
    for (int step = 0; step < steps; ++step)
        sequence().editMelody().forMelodyNotes(step, [&](int note, const StepEvent&) {
            if (!one || note == 36 + chosenPad)
                places.push_back({step, note});
        });
    return places;
}
void Facade::editEvents(const std::function<void(int, int&, StepEvent&)>& job, bool rewriteNotes) {
    const auto places = eventPlaces();
    struct Changed {
        int step, note;
        StepEvent event;
    };
    std::vector<Changed> next;
    for (size_t index = 0; index < places.size(); ++index) {
        if (mode == View::Events && eventAt >= 0 && int(index) != eventAt)
            continue;
        const auto& place = places[index];
        StepEvent event;
        if (melodic()) {
            if (const auto* found = sequence().editMelody().melodyEvent(place.step, place.note))
                event = *found;
        } else
            event = sequence().drumEvents[size_t(chosenPad)][place.step];
        int note = place.note;
        job(place.step, note, event);
        if (rewriteNotes && note != place.note) {
            engine().deleteStepEvent(chosenPad, place.step, true, place.note);
            next.push_back({place.step, std::clamp(note, 0, 127), event});
        } else
            engine().setStepEvent(chosenPad, place.step, event, melodic(), place.note);
    }
    for (const auto& item : next) {
        engine().insertStepEvent(item.note, item.step, true);
        engine().setStepEvent(chosenPad, item.step, item.event, true, item.note);
    }
    stale = true;
    host.changed();
}
void Facade::patternPad(int index) {
    engine().queueSequence(index);
    stale = true;
    say("Piste " + letterOf(current) + " : pattern " + std::to_string(index + 1) + (shown->playing ? " à la fin de la mesure." : "."), 1.5);
}
void Facade::queueAll(int index) {
    index = std::clamp(index, 0, Sequences - 1);
    for (int track = 0; track < Tracks; ++track)
        if (used(track))
            rack.engine(track).queueSequence(index);
    stale = true;
    say("Scène " + std::to_string(index + 1) + (shown->playing ? " à la fin de la mesure." : "."), 1.5);
}
void Facade::remember(bool always) {
    const auto now = Clock::now();
    if (!always && now - rememberedAt < std::chrono::seconds(1)) {
        rememberedAt = now;
        return; // the same gesture
    }
    rememberedAt = now;
    EditTarget target;
    target.scope = EditScope::Sequence;
    target.sequence = shown->sequence;
    undone.push_back({current, shown->sequence, engine().captureEdit(target)});
    if (undone.size() > 40)
        undone.pop_front();
    redone.clear();
}
void Facade::undo(std::deque<Undo>& from, std::deque<Undo>& to) {
    if (from.empty()) {
        say(&from == &undone ? "Rien à annuler." : "Rien à refaire.");
        return;
    }
    const auto item = from.back();
    from.pop_back();
    if (!used(item.track))
        return;
    EditTarget target;
    target.scope = EditScope::Sequence;
    target.sequence = item.sequence;
    auto& where = rack.engine(item.track);
    to.push_back({item.track, item.sequence, where.captureEdit(target)});
    std::string error;
    where.applyEdit(target, item.contents.get(), error);
    say(error.empty() ? (&from == &undone ? "Annulé." : "Refait.") : error);
    stale = true;
    host.changed();
}
void Facade::applyVariation() {
    remember();
    std::mt19937 random(++seed * 7919u);
    std::uniform_real_distribution<double> chance(0., 1.);
    if (variationKind == 2 && isKick(current) && !melodic()) {
        const int from = shown->sequence;
        // Written over a copy: createDrumVariation wants another pattern.
        const int spare = from == Sequences - 1 ? Sequences - 2 : Sequences - 1;
        EditTarget target;
        target.scope = EditScope::Sequence;
        target.sequence = spare;
        const auto kept = engine().captureEdit(target);
        std::string error;
        if (engine().createDrumVariation(from, spare, chosenPad, 1 + int(variation[4] * 3.99), seed))
            engine().copySequence(spare, from);
        engine().applyEdit(target, kept.get(), error);
        say("Variation de " + padName(chosenPad) + ". ANNULER pour revenir.");
    } else if (variationKind == 1) { // other notes, with the density of the knob
        for (const auto& place : eventPlaces())
            engine().deleteStepEvent(chosenPad, place.step, melodic(), place.note);
        const auto& scale = scales()[size_t(here().scale)].steps;
        const int base = (here().octave + 1) * 12 + here().root;
        const bool tuned = melodic() && !(isKit(current) && !isKick(current));
        for (int step = 0; step < sequence().bars * Steps; ++step) {
            const double accent = step % 4 == 0 ? 1.8 : step % 2 == 0 ? 1.1 : .6;
            if (chance(random) > variation[4] * accent)
                continue;
            StepEvent event;
            event.velocity = std::clamp(int(127. * (variation[0] + (variation[1] - variation[0]) * chance(random))), 1, 127);
            event.probability = chance(random) < variation[5] ? 60 : 100;
            event.ratchet = chance(random) < variation[6] ? 2 + int(chance(random) * 2.) : 1;
            const int note = !tuned ? (melodic() ? 36 + chosenPad : chosenPad)
                                    : base + scale[size_t(chance(random) * double(scale.size())) % scale.size()] +
                                          (chance(random) < .2 ? 12 : 0);
            engine().insertStepEvent(std::clamp(note, 0, 127), step, melodic());
            engine().setStepEvent(chosenPad, step, event, melodic(), note);
        }
        say("Nouveau tirage. ANNULER pour revenir, ou recommence.");
    } else {
        editEvents([&](int, int&, StepEvent& event) {
            event.velocity = std::clamp(int(127. * (variation[0] + (variation[1] - variation[0]) * chance(random))), 1, 127);
            event.timingOffset = int(std::lround((chance(random) * 2. - 1.) * variation[2] * 50.));
        });
        say("Jeu humanisé. ANNULER pour revenir.");
    }
    stale = true;
    host.changed();
}

// Curves --------------------------------------------------------------------------------------------------------------
Curve Facade::laneCurve() const {
    return rack.motion(current).curves[size_t(lane)];
}
void Facade::editLane(const std::function<void(Curve&)>& job) {
    const bool aimed = bool(laneCurve().target);
    rack.editMotion(current, [&](TrackMotion& motion) { job(motion.curves[size_t(lane)]); });
    if (const auto target = laneCurve().target; target && !aimed && laneCurve().data)
        say("Cette ligne bouge : " + targetLabel(target) + ". CIBLE en choisit un autre.");
    host.changed();
}
void Facade::touchCurve(double value) {
    if (laneCurve().locked) {
        say("Ligne verrouillée. VERROU pour la rouvrir.");
        return;
    }
    const double bars = laneCurve().bars;
    const auto target = usualTarget();
    editLane([&](Curve& curve) {
        CurveData data;
        if (curve.data)
            data = *curve.data;
        else
            data.fill(.5f);
        if (shown->playing) {
            const int at = int(patternPhase(bars) * CurvePoints) % CurvePoints;
            const int from = recordingLane == lane ? point : at;
            for (int index = from, guard = 0; guard < CurvePoints / 2; index = (index + 1) % CurvePoints, ++guard) {
                data[size_t(index)] = float(value);
                if (index == at)
                    break;
            }
            point = at;
            recordingLane = lane;
        } else
            setCurvePoint(data, point / 16, value);
        if (!curve.target)
            curve.target = target;
        curve.words.clear();
        curve.data = std::make_shared<const CurveData>(data);
    });
}
void Facade::curvePad(int index) {
    if (curveTab == 3) {
        if (index < CurveLanes)
            lane = index;
        else if (index < 2 * CurveLanes) {
            lane = index - CurveLanes;
            editLane([](Curve& curve) { curve.on = !curve.on; });
        }
        return;
    }
    if (curveTab == 0) {
        point = index * 16;
        return;
    }
    if (laneCurve().locked) {
        say("Ligne verrouillée. VERROU pour la rouvrir.");
        return;
    }
    const auto target = usualTarget();
    if (curveTab == 1) {
        editLane([&](Curve& curve) {
            curve.data = std::make_shared<const CurveData>(curveShape(index));
            curve.words.clear();
            curve.on = true;
            if (!curve.target)
                curve.target = target;
        });
        return;
    }
    editLane([&](Curve& curve) {
        const auto removeLast = [&] {
            const auto space = curve.words.find_last_of(' ');
            curve.words = space == std::string::npos ? "" : curve.words.substr(0, space);
        };
        if (index < CurveWords) {
            if (curve.words.size() < 200)
                curve.words += (curve.words.empty() ? "" : " ") + std::string(curveWord(index));
        } else if (index == 12) {
            if (curve.data)
                curve.data = std::make_shared<const CurveData>(varyCurve(*curve.data, .25, ++seed));
            return;
        } else if (index == 13)
            removeLast();
        else if (index == 14)
            curve.words.clear();
        CurveData data;
        if (curveFromWords(curve.words, data)) {
            curve.data = std::make_shared<const CurveData>(data);
            curve.on = true;
            if (!curve.target)
                curve.target = target;
        }
    });
}
// Two states of the machine; only what differs goes in the scenes.
void Facade::captureScene(int side) {
    if (side < 0 || side > 3)
        return;
    if (side >= 2) {
        rack.editMotion(current, [&](TrackMotion& motion) {
            if (side == 2)
                motion.scenes[size_t(motion.sceneA)] = {};
            motion.scenes[size_t(motion.sceneB)] = {};
        });
        captured = {};
        say("Scènes vidées.");
        return;
    }
    auto& values = captured[size_t(side)];
    values.clear();
    for (int slot = -1; slot < ChainSlots; ++slot)
        if (const auto device = rack.device(current, slot))
            for (const auto& one : device->pages())
                for (const int parameter : one.parameters)
                    if (parameter >= 0)
                        values.push_back({{device->uid(), parameter}, device->get(parameter)});
    values.push_back({{StripTarget, 0}, rack.targetBase(current, {StripTarget, 0})});
    values.push_back({{StripTarget, 1}, rack.targetBase(current, {StripTarget, 1})});
    if (captured[0].empty() || captured[1].empty()) {
        say(side ? "Scène B retenue. Change le son, puis RETENIR A." : "Scène A retenue. Change le son, puis RETENIR B.", 4.);
        return;
    }
    int count = 0;
    rack.editMotion(current, [&](TrackMotion& motion) {
        MotionScene a, b;
        for (const auto& first : captured[0])
            for (const auto& second : captured[1])
                if (first.target == second.target && std::abs(first.value - second.value) > 1e-4 && a.values.size() < 48) {
                    a.values.push_back(first);
                    b.values.push_back(second);
                }
        count = int(a.values.size());
        motion.scenes[size_t(motion.sceneA)] = a;
        motion.scenes[size_t(motion.sceneB)] = b;
    });
    say(std::to_string(count) + " réglages glissent de A à B. Pose le doigt sur la bande tactile.", 4.);
    stripRole = Button::Perform;
    host.changed();
}

// Tempo -----------------------------------------------------------------------------------------------------------------
void Facade::changeTempo(double tempo) {
    tempo = std::clamp(tempo, 40., 240.);
    rack.conductor().setTempo(tempo);
    stale = true;
    int old = 0;
    for (int track = 0; track < Tracks; ++track)
        old += tracks[size_t(track)].frozen;
    say("Tempo : " + decimal(tempo, 1) + (old ? ". Les pistes gelées sont à regeler." : ""), 2.);
    host.changed();
}
void Facade::tapTempo() {
    const auto now = Clock::now();
    if (!taps.empty() && now - taps.back() > std::chrono::seconds(2))
        taps.clear();
    taps.push_back(now);
    if (taps.size() > 8)
        taps.erase(taps.begin());
    if (taps.size() < 3) {
        say("Encore...", 1.);
        return;
    }
    const double beat = std::chrono::duration<double>(taps.back() - taps.front()).count() / double(taps.size() - 1);
    changeTempo(std::round(600. / beat) / 10.);
}
void Facade::tick() {
    renew();
    if (const auto message = rack.service(); !message.empty()) {
        say(message, 5.);
        stale = true;
        if (tracks[size_t(current)].frozen != rack.track(current).frozen)
            stop = page = 0;
    }
    // Another oscillator or another brick changes the pages.
    if (const auto now = Clock::now(); now - pagesReadAt > std::chrono::milliseconds(150)) {
        pagesReadAt = now;
        if (depth == TrackLevel && used(current) && mode != View::Machine)
            if (const auto item = stopHere(); item.device && item.device->refreshPages())
                stopHere();
    }
    read();
    if (follow && shown->playing && shown->playBar != shown->viewBar && shown->playBar < sequence().bars) {
        engine().setViewBar(shown->playBar);
        stale = true;
    }
    if (!words.empty() && Clock::now() > wordsUntil)
        words.clear();
}

} // namespace lab
