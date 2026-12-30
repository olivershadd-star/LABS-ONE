// SPDX-License-Identifier: AGPL-3.0-or-later
#include "synth.hpp"
#include "engine.hpp"
#include "FactoryBank.h" // MODULAR: the thirty sounds, and its voices
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

namespace lab {
namespace {
constexpr double Off = anks::offDb;
enum class Unit {
    Percent,
    Hertz,
    Decibels, // silent at the bottom
    Gain,
    Seconds,
    Milliseconds,
    Semitones,
    Octaves,
    Octave, // continuous
    Number,
    Bipolar,
    Cents,
    Choice
};
struct Range {
    double low = 0., high = 1.;
    Unit unit = Unit::Percent;
    double curve = 1.; // position = share ^ curve; 0 is exponential
};
double fromPosition(const Range& range, double position) {
    position = std::clamp(position, 0., 1.);
    if (range.curve == 0.)
        return range.low * std::pow(range.high / range.low, position);
    const double value = range.low + (range.high - range.low) * std::pow(position, 1. / range.curve);
    return range.unit == Unit::Choice || range.unit == Unit::Octaves || range.unit == Unit::Semitones
               ? std::round(value)
               : value;
}
double toPosition(const Range& range, double value) {
    value = std::clamp(value, range.low, range.high);
    if (range.curve == 0.)
        return std::log(value / range.low) / std::log(range.high / range.low);
    return std::pow((value - range.low) / (range.high - range.low), range.curve);
}
std::string shown(const Range& range, double value, const char* const* names = nullptr) {
    char text[48];
    switch (range.unit) {
        case Unit::Percent:
            std::snprintf(text, sizeof text, "%.0f %%", value * 100.);
            break;
        case Unit::Bipolar:
            std::snprintf(text, sizeof text, "%+.0f %%", value * 100.);
            break;
        case Unit::Hertz:
            if (value >= 1000.)
                std::snprintf(text, sizeof text, "%.1f kHz", value / 1000.);
            else
                std::snprintf(text, sizeof text, std::abs(value) < 10. ? "%.2f Hz" : "%.0f Hz", value);
            break;
        case Unit::Decibels:
            if (value <= range.low + 1e-9)
                return "ARRÊT";
            [[fallthrough]];
        case Unit::Gain:
            std::snprintf(text, sizeof text, "%+.1f dB", value);
            break;
        case Unit::Milliseconds:
            value /= 1000.;
            [[fallthrough]];
        case Unit::Seconds:
            if (value < 1.)
                std::snprintf(text, sizeof text, "%.0f ms", value * 1000.);
            else
                std::snprintf(text, sizeof text, "%.1f s", value);
            break;
        case Unit::Semitones:
        case Unit::Octaves:
            std::snprintf(text, sizeof text, "%+.0f", value);
            break;
        case Unit::Octave:
            std::snprintf(text, sizeof text, "%+.1f oct", value);
            break;
        case Unit::Cents:
            std::snprintf(text, sizeof text, "%.0f cts", value);
            break;
        case Unit::Choice:
            if (names)
                return names[size_t(value)];
            [[fallthrough]];
        default:
            std::snprintf(text, sizeof text, "%.2f", value);
            break;
    }
    return text;
}
// The labels of the plugin, short enough for a cell of the display.
std::string capitals(const char* source) {
    static const std::array<std::array<const char*, 2>, 8> shorter = {{{"Mouvement quantité", "Mouvement"},
                                                                       {"Brillance de l'excitation", "Brillance"},
                                                                       {"Position du pincement", "Pincement"},
                                                                       {"Largeur d'impulsion", "Largeur"},
                                                                       {"Largeur du carré", "Carré"},
                                                                       {"Ensemble quantité", "Ensemble"},
                                                                       {"Position de frappe", "Frappe"},
                                                                       {"Paires / impaires", "Pair / impair"}}};
    std::string text = source;
    for (const auto& [full, brief] : shorter)
        if (text == full)
            text = brief;
    for (size_t i = 0; i < text.size(); ++i) {
        const auto c = static_cast<unsigned char>(text[i]);
        if (c >= 'a' && c <= 'z')
            text[i] = char(c - 32);
        else if (c == 0xc3 && i + 1 < text.size()) { // é to É
            const auto next = static_cast<unsigned char>(text[i + 1]);
            if (next >= 0xa0 && next != 0xb7)
                text[i + 1] = char(next - 32);
            ++i;
        }
    }
    return text;
}

// The gestures of the sounds name fields of the rack.
struct Field {
    const char* id;
    const char* name;
    Range range;
    double& (*of)(anks::RackParameters&);
};
#define FIELD(member) [](anks::RackParameters& p) -> double& { return p.member; }
const std::vector<Field>& fields() {
    static const std::vector<Field> list = {
        {"cutoff", "COUPURE", {40, 16000, Unit::Hertz, 0.}, FIELD(cutoff)},
        {"q", "RÉSONANCE", {.5, 9, Unit::Number, 0.}, FIELD(q)},
        {"mix", "MÉLANGE", {0, 1, Unit::Percent}, FIELD(mix)},
        {"b1_decay", "DÉCLIN", {.05, 8, Unit::Seconds, 0.}, FIELD(body[0].decay)},
        {"b1_brightness", "BRILLANCE", {.05, 1, Unit::Percent}, FIELD(body[0].brightness)},
        {"density", "DENSITÉ", {1, 48, Unit::Number, 0.}, FIELD(density)},
        {"grain_size", "TAILLE", {.01, .25, Unit::Seconds, 0.}, FIELD(grainSize)},
        {"drive", "DRIVE", {0, 24, Unit::Gain}, FIELD(drive)},
        {"tone", "COULEUR", {300, 18000, Unit::Hertz, 0.}, FIELD(tone)},
        {"sm_cutoff", "COUPURE", {40, 16000, Unit::Hertz, 0.}, FIELD(smCutoff)},
        {"sm_resonance", "RÉSONANCE", {0, .95, Unit::Percent}, FIELD(smResonance)},
        {"shift_hz", "DÉCALAGE", {-400, 400, Unit::Hertz}, FIELD(shiftHz)},
        {"color", "COULEUR", {300, 18000, Unit::Hertz, 0.}, FIELD(color)},
        {"fx_frequency", "ACCORD", {40, 2000, Unit::Hertz, 0.}, FIELD(fxFrequency)},
        {"fx_feedback", "RETOUR", {0, .9, Unit::Percent}, FIELD(fxFeedback)},
        {"rate", "VITESSE", {.05, 5, Unit::Hertz, 0.}, FIELD(rate)},
        {"depth", "PROFOND.", {0, 1, Unit::Percent}, FIELD(depth)},
        {"lg_decay", "DÉCLIN", {.01, 4, Unit::Seconds, 0.}, FIELD(light[anks::lg_decay])},
        {"lg_tone", "OUVERTURE", {200, 18000, Unit::Hertz, 0.}, FIELD(light[anks::lg_tone])},
        {"ps_drive", "DRIVE", {0, 18, Unit::Gain}, FIELD(light[anks::ps_drive])},
        {"ps_sag", "AFFAISS.", {0, 1, Unit::Percent}, FIELD(light[anks::ps_sag])},
        {"sl_rise", "MONTÉE", {0, 1, Unit::Percent}, FIELD(light[anks::sl_rise])},
        {"sl_fall", "DESCENTE", {0, 1, Unit::Percent}, FIELD(light[anks::sl_fall])},
        {"kk_decay", "LONGUEUR", {50, 2000, Unit::Milliseconds, 0.}, FIELD(life[anks::kk_decay])},
        {"kk_click", "CLIC", {0, 1, Unit::Percent}, FIELD(life[anks::kk_click])},
        // Not in the gestures of the bank.
        {"filter_follow", "SUIVI", {-6, 6, Unit::Octave}, FIELD(filterFollow)},
        {"sm_patch1_amount", "ENV > FILTRE", {-1, 1, Unit::Bipolar}, FIELD(smAmount[0])},
        {"b1_position", "FRAPPE", {.02, .48, Unit::Percent}, FIELD(body[0].position)},
        {"pitch", "HAUTEUR", {-24, 24, Unit::Semitones}, FIELD(pitch)},
        {"disto_bias", "BIAIS", {-.5, .5, Unit::Bipolar}, FIELD(distoBias)},
        {"lg_drive", "DRIVE", {0, 12, Unit::Gain}, FIELD(light[anks::lg_drive])},
        {"ps_color", "COULEUR", {1000, 18000, Unit::Hertz, 0.}, FIELD(light[anks::ps_color])},
        {"sl_drive", "DRIVE", {0, 12, Unit::Gain}, FIELD(light[anks::sl_drive])},
        {"shift_feedback", "RETOUR", {-.8, .8, Unit::Bipolar}, FIELD(shiftFeedback)},
        {"feedback", "RETOUR", {0, .95, Unit::Percent}, FIELD(feedback)},
        {"kk_sweep", "CHUTE", {0, 48, Unit::Semitones}, FIELD(life[anks::kk_sweep])},
    };
    return list;
}
#undef FIELD
const char* moduleShortName(int type) {
    using namespace anks;
    switch (type) {
        case Module::Resonator:
            return "CORPS";
        case Module::Filter:
            return "FILTRE";
        case Module::Saturation:
            return "SATUR.";
        case Module::Granular:
            return "GRAINS";
        case Module::SemiModular:
            return "FILTRE";
        case Module::LowPassGate:
            return "PORTE";
        case Module::PowerMemory:
            return "MÉMOIRE";
        case Module::SlewTexture:
            return "SLEW";
        case Module::FrequencyShifter:
            return "DÉCAL.";
        case Module::Comb:
            return "PEIGNE";
        case Module::Phaser:
            return "PHASER";
        case Module::Kick:
            return "KICK";
        default:
            return "";
    }
}
// The bank also offers the level of each module. One more knob of its sound is
// more useful there.
const char* insteadOfLevel(int type) {
    using namespace anks;
    switch (type) {
        case Module::Resonator:
            return "b1_position";
        case Module::Filter:
            return "filter_follow";
        case Module::Saturation:
            return "disto_bias";
        case Module::Granular:
            return "pitch";
        case Module::SemiModular:
            return "sm_patch1_amount";
        case Module::LowPassGate:
            return "lg_drive";
        case Module::PowerMemory:
            return "ps_color";
        case Module::SlewTexture:
            return "sl_drive";
        case Module::FrequencyShifter:
            return "shift_feedback";
        case Module::Comb:
            return "color";
        case Module::Kick:
            return "kk_sweep";
        default:
            return "feedback";
    }
}
struct Macro {
    int module = 0;
    const Field* field = nullptr;
    std::string name;
};
struct Sound {
    const anks::factory::Patch* patch;
    std::vector<Macro> macros;
};
const std::vector<Sound>& sounds() {
    static const auto list = [] {
        std::vector<Sound> all;
        for (const auto& patch : anks::factory::bank()) {
            Sound sound{&patch, {}};
            for (const auto& gesture : patch.gestures) {
                const int type = patch.sound.rack.modules[size_t(gesture.module)].type;
                const std::string id = gesture.field == "level" ? insteadOfLevel(type) : gesture.field;
                const auto found = std::find_if(fields().begin(), fields().end(),
                                                [&](const auto& field) { return id == field.id; });
                if (found == fields().end())
                    continue;
                std::string name = found->name;
                if (id == "mix") // every module has one
                    name = std::string("MÉL. ") + moduleShortName(type);
                sound.macros.push_back({gesture.module, &*found, name});
            }
            all.push_back(std::move(sound));
        }
        return all;
    }();
    return list;
}
const Sound& soundOf(int index) {
    return sounds()[size_t(std::clamp(index, 0, int(sounds().size()) - 1))];
}

// Oscillators --------------------------------------------------------------------
constexpr int FirstType = int(anks::OscType::Analogique), TypeCount = anks::oscTypeCount - FirstType;
constexpr int KnobsA = 3;
// The knobs shown for each type, most useful first.
std::array<int, KnobsA> oscillatorKnobs(anks::OscType type) {
    using T = anks::OscType;
    switch (type) {
        case T::Analogique:
            return {0, 1, 5};
        case T::TableOnde:
            return {0, 1, 3};
        case T::Fm:
            return {0, 2, 6};
        case T::Formant:
            return {0, 1, 3};
        case T::NumeriqueSale:
            return {0, 1, 7};
        case T::Excitation:
            return {0, 2, 1};
        case T::Super:
            return {0, 2, 8};
        case T::Replieur:
            return {2, 3, 0};
        case T::DistorsionPhase:
            return {0, 1, 3};
        case T::Additif:
            return {1, 2, 0};
        case T::Corde:
            return {0, 2, 5};
        case T::Metal:
            return {0, 3, 12};
        case T::MachineCordes:
            return {0, 5, 7};
        default:
            return {0, 1, 2};
    }
}
const anks::OscKnob& oscillatorKnob(anks::OscType type, int index) {
    return (*anks::oscKnobs(type))[size_t(oscillatorKnobs(type)[size_t(index)])];
}
Range rangeOf(const anks::OscKnob& knob) {
    Range range{knob.min, knob.max, Unit::Number, knob.skew};
    switch (knob.unit) {
        case anks::OscUnit::Percent:
            range.unit = Unit::Percent;
            break;
        case anks::OscUnit::Bipolar:
            range.unit = Unit::Bipolar;
            break;
        case anks::OscUnit::Hz:
            range.unit = Unit::Hertz;
            break;
        case anks::OscUnit::Cents:
            range.unit = Unit::Cents;
            break;
        case anks::OscUnit::Ms:
            range.unit = Unit::Milliseconds;
            break;
        case anks::OscUnit::Seconds:
            range.unit = Unit::Seconds;
            break;
        case anks::OscUnit::Semis:
            range.unit = Unit::Semitones;
            break;
        case anks::OscUnit::Db:
            range.unit = Unit::Gain;
            break;
        case anks::OscUnit::Count:
        case anks::OscUnit::Choice:
            range.unit = Unit::Choice;
            break;
        default:
            break;
    }
    return range;
}
// Knobs of the pages 2 and 3, in the order of the project.
enum Place {
    TypeA = SynthPageKnobs,
    FirstA,
    TypeB = FirstA + KnobsA,
    FirstB,
    LevelB,
    TuneB,
    Attack,
    Decay,
    Sustain,
    Release,
    SubLevel,
    NoiseLevel,
    Octave,
    Glide
};
static_assert(Glide == SynthKnobs - 1);
const Range typeRange{0, TypeCount - 1, Unit::Choice};
Range fixedRange(int knob) {
    switch (knob) {
        case TypeA:
        case TypeB:
            return typeRange;
        case TuneB:
            return {-12, 12, Unit::Semitones};
        case Attack:
            return {.0005, 4, Unit::Seconds, 0.};
        case Decay:
        case Release:
            return {.005, 10, Unit::Seconds, 0.};
        case Sustain:
            return {0, 1, Unit::Percent};
        case Octave:
            return {-2, 2, Unit::Octaves};
        case Glide:
            return {0, 2, Unit::Seconds, .4};
        default:
            return {Off, 0, Unit::Decibels, 2.};
    }
}
anks::OscType typeAt(const SynthSettings& settings, int knob) {
    return anks::OscType(FirstType + int(fromPosition(typeRange, settings.knobs[size_t(knob)])));
}
// The range of a knob; `names` for a list of the oscillator. False when it does nothing.
bool describe(const SynthSettings& settings, int knob, Range& range, const char* const*& names) {
    names = nullptr;
    if (knob < 0 || knob >= SynthKnobs)
        return false;
    if (knob < SynthPageKnobs) {
        const auto& macros = soundOf(settings.sound).macros;
        if (knob >= int(macros.size()))
            return false;
        range = macros[size_t(knob)].field->range;
        return true;
    }
    if ((knob >= FirstA && knob < TypeB) || knob == FirstB) {
        const auto& source =
            oscillatorKnob(typeAt(settings, knob == FirstB ? TypeB : TypeA), knob == FirstB ? 0 : knob - FirstA);
        range = rangeOf(source);
        names = source.names;
        return true;
    }
    range = fixedRange(knob);
    return true;
}
double valueOf(const SynthSettings& settings, int knob) {
    Range range;
    const char* const* names;
    return describe(settings, knob, range, names) ? fromPosition(range, settings.knobs[size_t(knob)]) : 0.;
}

// The sound of the bank with the knobs of the track.
void apply(const SynthSettings& settings, anks::Parameters& p) {
    const auto& sound = soundOf(settings.sound);
    p = sound.patch->sound;
    for (size_t i = 0; i < sound.macros.size() && i < size_t(SynthPageKnobs); ++i) {
        const auto& macro = sound.macros[i];
        auto& module = p.rack.modules[size_t(macro.module)];
        auto& target = macro.field->of(module);
        const double before = target;
        target = fromPosition(macro.field->range, settings.knobs[i]);
        // The second body follows the first one, as in the bank.
        if (target != before && std::strcmp(macro.field->id, "b1_decay") == 0 && before > 0.)
            module.body[1].decay = std::clamp(module.body[1].decay * target / before, .05, 8.);
        if (target != before && std::strcmp(macro.field->id, "b1_brightness") == 0)
            module.body[1].brightness = target;
    }
    for (int slot = 0; slot < 2; ++slot) {
        const int place = slot ? TypeB : TypeA;
        const auto type = typeAt(settings, place);
        if (type != anks::oscTypeOf(p.chassis[slot ? anks::ob_type : anks::oa_type]))
            p.setOscType(slot, type);
        const auto shownKnobs = oscillatorKnobs(type);
        for (int i = 0; i < (slot ? 1 : KnobsA); ++i)
            p.oscKnobs[size_t(slot)][size_t(shownKnobs[size_t(i)])] = valueOf(settings, place + 1 + i);
    }
    p.chassis[anks::ob_level] = valueOf(settings, LevelB);
    p.chassis[anks::ob_tune] = valueOf(settings, TuneB);
    p.chassis[anks::sub_level] = valueOf(settings, SubLevel);
    p.chassis[anks::noise_level] = valueOf(settings, NoiseLevel);
    p.chassis[anks::env_decay] = valueOf(settings, Decay);
    p.chassis[anks::env_sustain] = valueOf(settings, Sustain);
    p.chassis[anks::transpose] = 12. * valueOf(settings, Octave);
    p.chassis[anks::glide] = valueOf(settings, Glide);
    p.attack = valueOf(settings, Attack);
    p.release = valueOf(settings, Release);
    p.preparedTail = anks::rackTailSeconds(p.rack);
}

// The voices of MODULAR without the rest of the plugin: six of them, one channel.
class ModularSynth final : public SynthDsp {
public:
    ModularSynth() {
        for (int i = 0; i < SynthVoices; ++i) {
            auto& slot = slots[size_t(i)];
            slot.voice = std::make_unique<anks::Voice>();
            slot.voice->prepare(Rate, (i & 1) * 128 + (i & 2) * 32 + (i & 4) * 8);
        }
    }
    void render(float* audio, const SynthSettings& wanted, const ModuleClock& clock, const SynthNote* notes,
                int count) override {
        if (!ready || !(settings == wanted)) {
            if (ready && settings.sound != wanted.sound)
                for (auto& slot : slots)
                    fade(slot, true);
            settings = wanted;
            apply(settings, parameters);
            ready = true;
        }
        if (!count && !busy()) {
            gain = target();
            return;
        }
        parameters.rack.bpm = clock.tempo;
        parameters.rack.ppq = clock.quarters;
        parameters.rack.clockRunning = clock.playing;
        parameters.spectralClock = frames;
        for (auto& slot : slots)
            if (slot.voice->active)
                slot.voice->apply(parameters);
        std::array<double, Block * 2> sum{};
        int at = 0;
        for (int i = 0; i <= count; ++i) {
            // Notes are read in the order they were played, even inside one block.
            const int until = i < count ? std::max(at, notes[i].frame) : Block;
            if (until > at) {
                for (auto& slot : slots)
                    run(slot, sum.data(), at, until);
                at = until;
            }
            if (i < count)
                play(notes[i]);
        }
        const double step = (target() - gain) / Block;
        for (int n = 0; n < Block; ++n) {
            gain += step;
            for (int c = 0; c < 2; ++c) {
                const double x = sum[size_t(n * 2 + c)] * gain;
                audio[n * 2 + c] += float(std::isfinite(x) ? std::clamp(x, -4., 4.) : 0.);
            }
        }
        gain = target();
        frames += Block;
    }
    int voices() const override {
        return int(std::count_if(slots.begin(), slots.end(), [](const auto& slot) { return slot.voice->active; }));
    }

private:
    struct Slot {
        std::unique_ptr<anks::Voice> voice;
        anks::Stereo last{}, from{}; // a stolen voice fades out under the new note
        int fading = 0;
    };
    static constexpr int FadeFrames = Rate * 3 / 1000;
    // The bank is set for the plugin; a track expects the loudness of a sample.
    double target() const { return anks::dbGain(parameters.outputDb + 9. + trim(settings.sound)); }
    // Sounds of the bank that are much quieter than the others.
    static double trim(int sound) { return sound == 5 ? 5. : sound == 19 ? 24. : sound == 21 ? 4. : 0.; }
    bool busy() const {
        return std::any_of(slots.begin(), slots.end(),
                           [](const auto& slot) { return slot.voice->active || slot.fading; });
    }
    static void fade(Slot& slot, bool stop) {
        if (slot.voice->active || slot.fading) {
            slot.from = slot.last;
            slot.fading = FadeFrames;
        }
        if (stop)
            slot.voice->active = false;
    }
    void play(const SynthNote& note) {
        if (note.note < -1)
            return; // the wheels
        if (note.note < 0) {
            for (auto& slot : slots)
                slot.voice->release();
            return;
        }
        if (note.velocity <= 0) {
            for (auto& slot : slots)
                if (slot.voice->active && slot.voice->held && slot.voice->note == note.note)
                    slot.voice->release();
            return;
        }
        Slot* best = nullptr;
        for (auto& slot : slots) {
            if (!slot.voice->active) {
                best = &slot;
                break;
            }
            if (!best || (!slot.voice->held && best->voice->held) ||
                (slot.voice->held == best->voice->held && slot.voice->serial < best->voice->serial))
                best = &slot;
        }
        if (best->voice->active)
            fade(*best, false);
        best->voice->glideFrom = lastNote;
        lastNote = note.note;
        best->voice->start(note.note, 1, note.velocity / 127., ++serial, parameters, nullptr, 0.);
    }
    static void run(Slot& slot, double* out, int from, int to) {
        if (!slot.voice->active && !slot.fading) {
            slot.last = {};
            return;
        }
        for (int n = from; n < to; ++n) {
            auto s = slot.voice->nextStereo();
            if (slot.fading > 0) {
                const double old = double(slot.fading--) / FadeFrames;
                s.left = old * slot.from.left + (1. - old) * s.left;
                s.right = old * slot.from.right + (1. - old) * s.right;
            }
            slot.last = s;
            out[n * 2] += s.left;
            out[n * 2 + 1] += s.right;
        }
    }
    std::array<Slot, SynthVoices> slots;
    SynthSettings settings;
    anks::Parameters parameters;
    bool ready = false;
    double gain = 0.;
    int lastNote = -1;
    uint64_t serial = 0, frames = 0;
};
} // namespace

int synthSoundCount() {
    return int(sounds().size());
}
const char* synthSoundName(int sound) {
    return soundOf(sound).patch->name.c_str();
}
const char* synthSoundFamily(int sound) {
    return soundOf(sound).patch->family.c_str();
}
const char* synthSoundText(int sound) {
    return soundOf(sound).patch->description.c_str();
}
const char* synthPageName(int page) {
    static const std::array<const char*, SynthPages> names = {"SON", "OSCILLATEURS", "ENVELOPPE"};
    return names[size_t(std::clamp(page, 0, SynthPages - 1))];
}
SynthSettings makeSynth(int sound) {
    SynthSettings settings;
    settings.sound = std::clamp(sound, 0, synthSoundCount() - 1);
    const auto& chosen = soundOf(settings.sound);
    auto p = chosen.patch->sound;
    const auto set = [&](int knob, double value) {
        Range range;
        const char* const* names;
        if (describe(settings, knob, range, names))
            settings.knobs[size_t(knob)] = toPosition(range, value);
    };
    for (size_t i = 0; i < chosen.macros.size() && i < size_t(SynthPageKnobs); ++i)
        set(int(i), chosen.macros[i].field->of(p.rack.modules[size_t(chosen.macros[i].module)]));
    for (int slot = 0; slot < 2; ++slot) {
        const auto type = anks::oscTypeOf(p.chassis[slot ? anks::ob_type : anks::oa_type]);
        const int place = slot ? TypeB : TypeA;
        set(place, int(type) - FirstType);
        const auto shownKnobs = oscillatorKnobs(type);
        for (int i = 0; i < (slot ? 1 : KnobsA); ++i)
            set(place + 1 + i, p.oscKnobs[size_t(slot)][size_t(shownKnobs[size_t(i)])]);
    }
    set(LevelB, p.chassis[anks::ob_level]);
    set(TuneB, p.chassis[anks::ob_tune]);
    set(SubLevel, p.chassis[anks::sub_level]);
    set(NoiseLevel, p.chassis[anks::noise_level]);
    set(Decay, p.chassis[anks::env_decay]);
    set(Sustain, p.chassis[anks::env_sustain]);
    set(Octave, p.chassis[anks::transpose] / 12.);
    set(Glide, p.chassis[anks::glide]);
    set(Attack, p.attack);
    set(Release, p.release);
    return settings;
}
std::string synthKnobName(const SynthSettings& settings, int knob) {
    Range range;
    const char* const* names;
    if (!describe(settings, knob, range, names))
        return {};
    if (knob < SynthPageKnobs)
        return soundOf(settings.sound).macros[size_t(knob)].name;
    if (knob >= FirstA && knob < TypeB)
        return capitals(oscillatorKnob(typeAt(settings, TypeA), knob - FirstA).label);
    static const std::array<const char*, SynthKnobs - SynthPageKnobs> fixed = {
        "OSC A",  "",        "",         "",        "OSC B",    "",      "NIVEAU B", "ACCORD B",
        "ATTAQUE", "DÉCLIN", "MAINTIEN", "RELÂCHE", "SOUS-OSC", "BRUIT", "OCTAVE",   "GLISSE"};
    if (knob == FirstB)
        return "B " + capitals(oscillatorKnob(typeAt(settings, TypeB), 0).label);
    return fixed[size_t(knob - SynthPageKnobs)];
}
std::string synthKnobText(const SynthSettings& settings, int knob) {
    Range range;
    const char* const* names;
    if (!describe(settings, knob, range, names))
        return {};
    if (knob == TypeA || knob == TypeB)
        return anks::oscInfo(typeAt(settings, knob)).name;
    const double value = fromPosition(range, settings.knobs[size_t(knob)]);
    if (range.unit == Unit::Choice && !names)
        return std::to_string(int(value));
    return shown(range, value, names);
}
double synthKnobStep(const SynthSettings& settings, int knob) {
    Range range;
    const char* const* names;
    if (!describe(settings, knob, range, names))
        return .01;
    const bool list =
        range.unit == Unit::Choice || range.unit == Unit::Semitones || range.unit == Unit::Octaves;
    return list && range.high > range.low ? 1. / (range.high - range.low) : .01;
}
void setSynthKnob(SynthSettings& settings, int knob, double value) {
    if (knob < 0 || knob >= SynthKnobs || !std::isfinite(value))
        return;
    const auto before = knob == TypeA || knob == TypeB ? typeAt(settings, knob) : anks::OscType::Historique;
    if (synthKnobName(settings, knob).empty())
        return;
    settings.knobs[size_t(knob)] = std::clamp(value, 0., 1.);
    if (knob != TypeA && knob != TypeB)
        return;
    const auto type = typeAt(settings, knob);
    if (type == before)
        return;
    // Another oscillator starts from its own settings.
    for (int i = 0; i < (knob == TypeA ? KnobsA : 1); ++i) {
        const auto& source = oscillatorKnob(type, i);
        settings.knobs[size_t(knob + 1 + i)] = toPosition(rangeOf(source), source.initial);
    }
}
std::unique_ptr<SynthDsp> makeSynthDsp() {
    return std::make_unique<ModularSynth>();
}
} // namespace lab
