// SPDX-License-Identifier: AGPL-3.0-or-later
#include "rack.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace lab {
namespace {
using Clock = std::chrono::steady_clock;
constexpr double PanCentre = 1.4142135623730951;
constexpr double MaxLevel = 1.25;
constexpr double MaxFrozenSeconds = 150.;
double cost(Clock::time_point since) {
    return std::chrono::duration<double>(Clock::now() - since).count() * Rate / Block;
}
bool needsSynth(const TrackSettings& settings) {
    return settings.instrument == Instrument::Modular || settings.instrument == Instrument::Cartridge;
}
double decibels(double value) {
    return std::pow(10., value / 20.);
}
} // namespace

const char* instrumentName(Instrument instrument) {
    static const std::array<const char*, size_t(Instrument::Count)> names = {"Drum Kit", "Sampler", "MODULAR",
                                                                             "Cartouche"};
    return names[size_t(std::clamp(int(instrument), 0, int(Instrument::Count) - 1))];
}

// One loop of every pattern, as it leaves the chain.
struct Rack::FrozenSound {
    double tempo = 120.;
    struct Pattern {
        std::vector<float> audio; // stereo
        int rounds = 1;
        double roundFrames = 0.;
    };
    std::array<Pattern, Sequences> patterns;
};

// The audio of a bounce, a whole number of bars from its first frame.
struct Rack::LoopSound {
    std::vector<float> audio; // stereo
    int bars = 1;
    double tempo = 120.;
    int64_t frames() const { return int64_t(audio.size() / 2); }
};

struct Rack::Strip {
    TrackSettings settings;
    std::shared_ptr<const LoopSound> loop;
    std::string built; // the construction that made the loop
    int64_t loopAt = -1;
    double grain = 0., grainBefore = 0.; // at another tempo: two pieces that overlap
    int grainAge = -1;
    bool hushed = false; // its bounce plays: silent until it sleeps
    std::shared_ptr<Device> source;
    std::array<std::shared_ptr<Device>, ChainSlots> chain;
    TrackMotion motion;
    std::array<std::string, ChainSlots + 1> stored; // states of the devices of a frozen track, the source first
    std::shared_ptr<const FrozenSound> frozen;
    int64_t frozenAt = -1;
    int frozenPattern = -1;
    std::array<SynthNote, MaxSynthNotes> notes;
    std::array<float, Block * 2> audio{};
    double left = -1., right = -1.; // gains at the end of the last block
    double engineCost = 0., load = 0.;
    float peak = 0.f;
    std::array<double, CurveLanes> smoothed{};
    double drivenLevel = -1., drivenPan = -2., noteQuarters = 0.;
    std::array<std::atomic<int>, 2> wheels{8192, 0}; // pitch bend 0..16383, modulation 0..127
    std::array<int, 2> sentWheels{8192, 0};
    std::array<SynthNote, MaxSynthNotes + 2> played;
    PlayPosition last;

    std::shared_ptr<Device>& at(int slot) { return slot < 0 ? source : chain[size_t(slot)]; }
    Device* byUid(int uid) const {
        if (source && source->uid() == uid)
            return source.get();
        for (const auto& device : chain)
            if (device && device->uid() == uid)
                return device.get();
        return nullptr;
    }
    // The old names of a project of 0.11, for the classic pages.
    void describe() {
        settings.source = {};
        if (source)
            settings.source = {source->info().id, source->info().name, source->uid(), true};
        if (source)
            readSynth(*source, settings.synth);
        for (int slot = 0; slot < ChainSlots; ++slot) {
            const auto& device = chain[size_t(slot)];
            settings.chain[size_t(slot)] = {};
            if (device)
                settings.chain[size_t(slot)] = {device->info().id, device->info().name, device->uid(), device->on};
            if (slot < ModuleSlots) {
                settings.modules[size_t(slot)] = {};
                if (device)
                    readModule(*device, settings.modules[size_t(slot)]);
            }
        }
    }
    // Devices of a project of 0.10 or 0.11.
    void rebuild() {
        int uid = 1;
        source = settings.instrument == Instrument::Modular ? makeSynthDevice(settings.synth) : nullptr;
        if (source)
            source->setUid(uid);
        for (int slot = 0; slot < ModuleSlots; ++slot) {
            chain[size_t(slot)] = makeModuleDevice(settings.modules[size_t(slot)]);
            if (chain[size_t(slot)])
                chain[size_t(slot)]->setUid(uid + 1 + slot);
        }
        describe();
    }
};
// One recording. The audio thread owns the sound until the state says Ready.
struct Rack::Take {
    RecordOrder order;
    bool bounce = false;
    BounceKind kind = BounceKind::Bounce;
    int track = 0, pad = 0; // where the result goes
    std::string built;      // the construction, as it was when the bounce was asked
    std::vector<float> audio;
    std::atomic<int64_t> written{0}, wanted{0};
    std::atomic<int> state{int(RecordState::Waiting)};
    std::atomic<bool> stop{false};
    double tempo = 0., first = 0.; // the quarter note where it started
};
constexpr int LoopTail = 64; // frames that blend the end of a loop with its start
// Renders a copy of the track on a thread of its own.
struct Rack::FreezeJob {
    std::thread thread;
    std::atomic<int> percent{0};
    std::atomic<bool> done{false}, cancelled{false};
    std::string error;
    std::shared_ptr<FrozenSound> sound;
    ~FreezeJob() {
        cancelled = true;
        if (thread.joinable())
            thread.join();
    }
};

Rack::Rack() : workers(std::make_unique<Workers>(Workers::available())), ring(size_t(Rate) * 2) {
    queuedPatterns.fill(SamePattern);
    turn.patterns.fill(SamePattern);
    timeline.sections.reserve(MaxSections);
    timeline.scenes[0].used = true;
    timeline.scenes[0].patterns[0] = 0;
    for (auto& strip : strips)
        strip = std::make_unique<Strip>();
    engines[0] = std::make_unique<Engine>();
    engines[0]->setMixHook(this);
    strips[0]->settings.used = true;
    strips[0]->settings.name = instrumentName(Instrument::DrumKit);
}
Rack::~Rack() {
    for (auto& job : jobs)
        job.reset();
    engines[0]->setMixHook(nullptr);
}
Engine& Rack::engine(int track) {
    return track > 0 && track < Tracks && engines[size_t(track)] ? *engines[size_t(track)] : *engines[0];
}
void Rack::linkNeighbours() {
    const Engine* left = nullptr;
    for (auto& engine : engines)
        if (engine) {
            engine->setNeighbour(left);
            left = engine.get();
        }
}
int Rack::freeUid(const Strip& strip) const {
    int uid = 1;
    while (strip.byUid(uid) || std::any_of(strip.settings.chain.begin(), strip.settings.chain.end(),
                                           [&](const auto& place) { return place.uid == uid; }))
        ++uid;
    return uid;
}

int Rack::addTrack(Instrument instrument, std::string& error, int at) {
    int track = at > 0 && at < Tracks && !engines[size_t(at)] ? at : 1;
    while (track < Tracks && engines[size_t(track)])
        ++track;
    if (track == Tracks) {
        error = "Les huit pistes sont déjà utilisées.";
        return -1;
    }
    auto created = std::make_unique<Engine>();
    created->follow(engines[0].get());
    if (playsNotes(instrument))
        created->setSamplerDefaults();
    auto strip = std::make_unique<Strip>();
    strip->settings.used = true;
    strip->settings.instrument = instrument;
    strip->settings.name = instrumentName(instrument);
    created->setSynth(needsSynth(strip->settings));
    if (instrument == Instrument::Modular)
        strip->settings.synth = makeSynth(0);
    strip->rebuild();
    std::lock_guard<std::mutex> lock(mutex);
    engines[size_t(track)].swap(created);
    strips[size_t(track)].swap(strip);
    linkNeighbours();
    trackArrives(track);
    return track;
}
bool Rack::removeTrack(int track) {
    if (track <= 0 || track >= Tracks || !engines[size_t(track)])
        return false;
    jobs[size_t(track)].reset();
    std::unique_ptr<Engine> engine;
    auto strip = std::make_unique<Strip>();
    std::lock_guard<std::mutex> lock(mutex);
    engine.swap(engines[size_t(track)]);
    strip.swap(strips[size_t(track)]);
    linkNeighbours();
    trackLeaves(track);
    return true;
}
void Rack::setInstrument(int track, Instrument instrument) {
    if (track < 0 || track >= Tracks || !engines[size_t(track)] || strips[size_t(track)]->settings.frozen ||
        instrument == Instrument::Cartridge)
        return;
    if (playsNotes(instrument))
        engines[size_t(track)]->setSamplerDefaults();
    engines[size_t(track)]->setSynth(instrument == Instrument::Modular);
    const auto first = makeSynth(0);
    std::shared_ptr<Device> source = instrument == Instrument::Modular ? makeSynthDevice(first) : nullptr;
    std::lock_guard<std::mutex> lock(mutex);
    auto& strip = *strips[size_t(track)];
    auto& settings = strip.settings;
    if (settings.instrument != instrument || !source || !strip.source) {
        if (source)
            source->setUid(strip.source ? strip.source->uid() : freeUid(strip));
        strip.source.swap(source);
        settings.trim = 0.;
    }
    if (settings.name == instrumentName(settings.instrument) || settings.name == settings.source.name)
        settings.name = instrumentName(instrument);
    settings.instrument = instrument;
    strip.describe();
}
void Rack::setSynth(int track, const SynthSettings& next) {
    if (track < 0 || track >= Tracks || next.sound < 0 || next.sound >= synthSoundCount())
        return;
    const auto target = device(track, -1);
    if (target)
        writeSynth(*target, next);
}
void Rack::setHelpers(int count) {
    auto next = std::make_unique<Workers>(std::clamp(count, 0, Tracks - 1));
    std::lock_guard<std::mutex> lock(mutex);
    workers.swap(next);
}
int Rack::helpers() {
    std::lock_guard<std::mutex> lock(mutex);
    return workers->threads();
}
void Rack::setName(int track, const std::string& name) {
    if (track < 0 || track >= Tracks || name.empty() || name.size() > 128)
        return;
    std::lock_guard<std::mutex> lock(mutex);
    strips[size_t(track)]->settings.name = name;
}
void Rack::setLevel(int track, double level) {
    if (track < 0 || track >= Tracks || !std::isfinite(level))
        return;
    std::lock_guard<std::mutex> lock(mutex);
    strips[size_t(track)]->settings.level = std::clamp(level, 0., MaxLevel);
}
void Rack::setPan(int track, double pan) {
    if (track < 0 || track >= Tracks || !std::isfinite(pan))
        return;
    std::lock_guard<std::mutex> lock(mutex);
    strips[size_t(track)]->settings.pan = std::clamp(pan, -1., 1.);
}
void Rack::setMute(int track, bool mute) {
    if (track < 0 || track >= Tracks)
        return;
    std::lock_guard<std::mutex> lock(mutex);
    strips[size_t(track)]->settings.mute = mute;
}
void Rack::setSolo(int track, bool solo) {
    if (track < 0 || track >= Tracks)
        return;
    std::lock_guard<std::mutex> lock(mutex);
    strips[size_t(track)]->settings.solo = solo;
}
void Rack::setTrim(int track, double value) {
    if (track < 0 || track >= Tracks || !std::isfinite(value))
        return;
    std::lock_guard<std::mutex> lock(mutex);
    strips[size_t(track)]->settings.trim = std::clamp(value, -24., 24.);
}
void Rack::setSpeed(int track, double speed) {
    if (track <= 0 || track >= Tracks || !std::isfinite(speed))
        return;
    std::lock_guard<std::mutex> lock(mutex);
    strips[size_t(track)]->settings.speed = std::clamp(speed, .125, 4.);
}
void Rack::setFreezeRounds(int track, int rounds) {
    if (track < 0 || track >= Tracks)
        return;
    std::lock_guard<std::mutex> lock(mutex);
    strips[size_t(track)]->settings.freezeRounds = std::clamp(rounds, 0, 16);
}
bool Rack::setModule(int track, int slot, ModuleType type, int model, std::string& error) {
    if (track < 0 || track >= Tracks || slot < 0 || slot >= ModuleSlots || strips[size_t(track)]->settings.frozen)
        return false;
    const auto next = makeModule(type, model);
    std::shared_ptr<Device> made;
    try {
        made = makeModuleDevice(next);
    } catch (const std::exception& problem) {
        error = std::string("Module non chargé : ") + problem.what();
        return false;
    }
    std::lock_guard<std::mutex> lock(mutex);
    auto& strip = *strips[size_t(track)];
    auto& place = strip.chain[size_t(slot)];
    ModuleSettings before;
    if (place && readModule(*place, before) && made && before.type == type) {
        // Another model keeps the movement and the level.
        auto kept = next;
        kept.on = before.on;
        kept.level = before.level;
        kept.wave = before.wave;
        kept.rate = before.rate;
        kept.depth = before.depth;
        kept.target = moduleKnobName(type, model, before.target)[0] ? before.target : 0;
        writeModule(*made, kept);
    }
    if (made)
        made->setUid(place ? place->uid() : freeUid(strip));
    place.swap(made);
    strip.describe();
    return true;
}
void Rack::updateModule(int track, int slot, const ModuleSettings& next) {
    if (track < 0 || track >= Tracks || slot < 0 || slot >= ModuleSlots)
        return;
    const auto target = device(track, slot);
    ModuleSettings current;
    if (!target || !readModule(*target, current) || current.type != next.type || current.model != next.model)
        return;
    current = next;
    for (auto& knob : current.knobs)
        knob = std::isfinite(knob) ? std::clamp(knob, 0., 1.) : 0.;
    current.level = std::clamp(current.level, 0., 1.);
    current.rate = std::clamp(current.rate, 0., 1.);
    current.depth = std::clamp(current.depth, -1., 1.);
    current.target = std::clamp(current.target, 0, ModuleKnobs - 1);
    writeModule(*target, current);
}
void Rack::moveModule(int track, int from, int to) {
    if (track < 0 || track >= Tracks || from < 0 || from >= ModuleSlots || to < 0 || to >= ModuleSlots)
        return;
    std::lock_guard<std::mutex> lock(mutex);
    auto& strip = *strips[size_t(track)];
    if (strip.settings.frozen)
        return;
    strip.chain[size_t(from)].swap(strip.chain[size_t(to)]);
    strip.describe();
}
void Rack::setGroupAll(int group) {
    for (auto& engine : engines)
        if (engine)
            engine->setGroup(group);
}
void Rack::reset() {
    for (auto& job : jobs)
        job.reset();
    std::array<std::unique_ptr<Engine>, Tracks> oldEngines;
    std::array<std::unique_ptr<Strip>, Tracks> oldStrips;
    for (auto& strip : oldStrips)
        strip = std::make_unique<Strip>();
    oldStrips[0]->settings.used = true;
    oldStrips[0]->settings.name = instrumentName(Instrument::DrumKit);
    {
        std::lock_guard<std::mutex> lock(mutex);
        for (int track = 1; track < Tracks; ++track)
            engines[size_t(track)].swap(oldEngines[size_t(track)]);
        strips.swap(oldStrips);
        linkNeighbours();
        take.reset();
        timeline = {};
        timeline.sections.reserve(MaxSections);
        timeline.scenes[0].used = true;
        timeline.scenes[0].patterns[0] = 0;
        queuedScene = queuedSection = -1;
        queuedPatterns.fill(SamePattern);
        turn.on = false;
    }
    engines[0]->setSilent(false);
    engines[0]->setSynth(false);
    engines[0]->setResting(false);
    engines[0]->resetProject();
}

std::array<TrackSettings, Tracks> Rack::settings() {
    std::array<TrackSettings, Tracks> result;
    for (int track = 0; track < Tracks; ++track)
        result[size_t(track)] = this->track(track);
    return result;
}
TrackSettings Rack::track(int index) {
    std::lock_guard<std::mutex> lock(mutex);
    auto& strip = *strips[size_t(std::clamp(index, 0, Tracks - 1))];
    if (!strip.settings.frozen)
        strip.describe();
    return strip.settings;
}
std::array<TrackStatus, Tracks> Rack::status() {
    std::array<TrackStatus, Tracks> result;
    // Never hold the track lock while asking an engine: the audio thread takes
    // these locks in the other order.
    double tempo = 0.;
    for (int track = 0; track < Tracks; ++track)
        if (engines[size_t(track)])
            engines[size_t(track)]->readPosition(result[size_t(track)].sequence, result[size_t(track)].step,
                                                 result[size_t(track)].playBar, result[size_t(track)].bars,
                                                 result[size_t(track)].queued);
    tempo = steadyTempo[0];
    std::lock_guard<std::mutex> lock(mutex);
    for (int track = 0; track < Tracks; ++track) {
        const auto& strip = *strips[size_t(track)];
        auto& status = result[size_t(track)];
        status.peak = strip.peak;
        status.permille = int(std::lround(strip.load * 1000.));
        status.voices = strip.source ? strip.source->voices() : 0;
        status.freeze = strip.settings.frozen ? FreezeState::Frozen
                        : jobs[size_t(track)] ? FreezeState::Working
                                              : FreezeState::Live;
        status.freezePercent = jobs[size_t(track)] ? jobs[size_t(track)]->percent.load() : 0;
        status.freezeStale = strip.frozen && tempo > 0. && std::abs(strip.frozen->tempo - tempo) > .005;
        status.phase = strip.last.length ? (strip.last.step + strip.last.fraction) / strip.last.length : 0.;
        status.loop = strip.last.loop;
    }
    return result;
}

// Devices ------------------------------------------------------------------------
std::shared_ptr<Device> Rack::device(int track, int slot) {
    if (track < 0 || track >= Tracks || slot < -1 || slot >= ChainSlots)
        return nullptr;
    std::lock_guard<std::mutex> lock(mutex);
    return strips[size_t(track)]->at(slot);
}
int Rack::chainLength(int track) {
    if (track < 0 || track >= Tracks)
        return 0;
    std::lock_guard<std::mutex> lock(mutex);
    const auto& places = strips[size_t(track)]->settings.chain;
    int count = 0;
    for (int slot = 0; slot < ChainSlots; ++slot)
        if (!places[size_t(slot)].id.empty())
            count = slot + 1;
    return count;
}
int Rack::addDeviceTrack(const std::string& id, std::string& error, int at) {
    if (id == "kick" || id == "sampler")
        return addTrack(id == "kick" ? Instrument::DrumKit : Instrument::Sampler, error, at);
    auto made = Catalogue::get().make(id, error);
    if (!made)
        return -1;
    const int track = addTrack(Instrument::Sampler, error, at);
    if (track < 0)
        return -1;
    engines[size_t(track)]->setSynth(true);
    std::lock_guard<std::mutex> lock(mutex);
    auto& strip = *strips[size_t(track)];
    made->setUid(freeUid(strip));
    strip.settings.instrument = Instrument::Cartridge;
    strip.settings.name = made->info().name;
    strip.source.swap(made);
    strip.describe();
    return track;
}
bool Rack::setInstrumentDevice(int track, const std::string& id, std::string& error) {
    if (track < 0 || track >= Tracks || !engines[size_t(track)] || strips[size_t(track)]->settings.frozen) {
        error = "Dégèle la piste avant de changer de machine.";
        return false;
    }
    if (id == "kick" || id == "sampler") {
        setInstrument(track, id == "kick" ? Instrument::DrumKit : Instrument::Sampler);
        return true;
    }
    auto made = Catalogue::get().make(id, error);
    if (!made)
        return false;
    if (strips[size_t(track)]->settings.instrument == Instrument::DrumKit)
        engines[size_t(track)]->setSamplerDefaults();
    engines[size_t(track)]->setSynth(true);
    std::lock_guard<std::mutex> lock(mutex);
    auto& strip = *strips[size_t(track)];
    made->setUid(strip.source ? strip.source->uid() : freeUid(strip));
    // The curves of the machine before mean nothing for this one.
    const int uid = made->uid();
    for (auto& curve : strip.motion.curves)
        if (curve.target.device == uid)
            curve.target = {};
    for (auto& list : strip.motion.locks)
        list.erase(std::remove_if(list.begin(), list.end(), [&](const auto& lock) { return lock.target.device == uid; }),
                   list.end());
    for (auto& scene : strip.motion.scenes)
        scene.values.erase(std::remove_if(scene.values.begin(), scene.values.end(),
                                          [&](const auto& value) { return value.target.device == uid; }),
                           scene.values.end());
    if (strip.motion.lfo.target.device == uid)
        strip.motion.lfo.target = {};
    for (auto& macro : strip.motion.macros)
        macro.ways.erase(std::remove_if(macro.ways.begin(), macro.ways.end(),
                                        [&](const auto& way) { return way.target.device == uid; }),
                         macro.ways.end());
    if (strip.settings.name == instrumentName(strip.settings.instrument) || strip.settings.name == strip.settings.source.name)
        strip.settings.name = made->info().name;
    strip.settings.instrument = Instrument::Cartridge;
    strip.settings.trim = 0.;
    strip.source.swap(made);
    strip.describe();
    return true;
}
bool Rack::setDevice(int track, int slot, const std::string& id, std::string& error) {
    if (track < 0 || track >= Tracks || slot < 0 || slot >= ChainSlots)
        return false;
    if (strips[size_t(track)]->settings.frozen) {
        error = "Dégèle la piste avant de changer sa chaîne.";
        return false;
    }
    auto made = Catalogue::get().make(id, error);
    if (!made)
        return false;
    slot = std::min(slot, chainLength(track));
    if (slot >= ChainSlots) {
        error = "La chaîne est pleine : huit effets au plus.";
        return false;
    }
    std::lock_guard<std::mutex> lock(mutex);
    auto& strip = *strips[size_t(track)];
    made->setUid(freeUid(strip));
    strip.chain[size_t(slot)].swap(made);
    strip.describe();
    return true;
}
bool Rack::removeDevice(int track, int slot) {
    if (track < 0 || track >= Tracks || slot < 0 || slot >= ChainSlots)
        return false;
    std::shared_ptr<Device> gone;
    std::lock_guard<std::mutex> lock(mutex);
    auto& strip = *strips[size_t(track)];
    if (strip.settings.frozen || !strip.chain[size_t(slot)])
        return false;
    gone.swap(strip.chain[size_t(slot)]);
    for (int next = slot + 1; next < ChainSlots; ++next)
        strip.chain[size_t(next) - 1].swap(strip.chain[size_t(next)]);
    strip.describe();
    return true;
}
bool Rack::moveDevice(int track, int slot, int way) {
    const int to = slot + way;
    if (track < 0 || track >= Tracks || slot < 0 || slot >= ChainSlots || to < 0 || to >= ChainSlots)
        return false;
    std::lock_guard<std::mutex> lock(mutex);
    auto& strip = *strips[size_t(track)];
    if (strip.settings.frozen || !strip.chain[size_t(slot)] || !strip.chain[size_t(to)])
        return false;
    strip.chain[size_t(slot)].swap(strip.chain[size_t(to)]);
    strip.describe();
    return true;
}
void Rack::switchDevice(int track, int slot) {
    if (const auto target = device(track, slot); target && slot >= 0)
        target->on = !target->on;
}
bool Rack::loadSound(int track, int slot, int sound) {
    const auto target = device(track, slot);
    if (!target || sound < 0 || sound >= target->sounds())
        return false;
    const double trim = target->load(sound);
    if (slot < 0)
        setTrim(track, trim);
    return true;
}

// Motion -------------------------------------------------------------------------
void Rack::editMotion(int track, const std::function<void(TrackMotion&)>& job) {
    if (track < 0 || track >= Tracks)
        return;
    std::lock_guard<std::mutex> lock(mutex);
    job(strips[size_t(track)]->motion);
}
TrackMotion Rack::motion(int track) {
    std::lock_guard<std::mutex> lock(mutex);
    return strips[size_t(std::clamp(track, 0, Tracks - 1))]->motion;
}
double Rack::targetBase(int track, MotionTarget target) {
    if (track < 0 || track >= Tracks || !target)
        return 0.;
    if (target.device >= PadTarget)
        return padLockRatio(PadLockParameter(target.parameter),
                            padLockValue(engine(track).padEdit(target.device - PadTarget), PadLockParameter(target.parameter)));
    std::lock_guard<std::mutex> lock(mutex);
    auto& strip = *strips[size_t(track)];
    if (target.device == StripTarget)
        return target.parameter == 0 ? strip.settings.level / MaxLevel : (strip.settings.pan + 1.) * .5;
    auto* device = strip.byUid(target.device);
    return device ? device->get(target.parameter) : 0.;
}
void Rack::setWheel(int track, int wheel, double position) {
    if (track >= 0 && track < Tracks && wheel >= 0 && wheel < 2)
        strips[size_t(track)]->wheels[size_t(wheel)] =
            int(std::lround(std::clamp(position, 0., 1.) * (wheel ? 127. : 16383.)));
}
void Rack::setMacro(int track, int index, double value) {
    if (track < 0 || track >= Tracks || index < 0 || index >= TrackMacros)
        return;
    std::vector<TrackMacro::Way> ways;
    value = std::clamp(value, 0., 1.);
    editMotion(track, [&](TrackMotion& motion) {
        motion.macros[size_t(index)].value = value;
        ways = motion.macros[size_t(index)].ways;
    });
    for (const auto& way : ways)
        setTargetBase(track, way.target, way.low + (way.high - way.low) * value);
}
void Rack::setTargetBase(int track, MotionTarget target, double value) {
    if (track < 0 || track >= Tracks || !target)
        return;
    if (target.device >= PadTarget)
        return; // the page of the pad edits it as a whole
    if (target.device == StripTarget) {
        if (target.parameter == 0)
            setLevel(track, value * MaxLevel);
        else
            setPan(track, value * 2. - 1.);
        return;
    }
    std::shared_ptr<Device> found;
    {
        std::lock_guard<std::mutex> lock(mutex);
        auto& strip = *strips[size_t(track)];
        for (int slot = -1; slot < ChainSlots; ++slot)
            if (strip.at(slot) && strip.at(slot)->uid() == target.device)
                found = strip.at(slot);
    }
    if (found)
        found->set(target.parameter, value);
}
TargetText Rack::targetText(int track, MotionTarget target) {
    if (track < 0 || track >= Tracks || !target)
        return {"", "—"};
    if (target.device == StripTarget)
        return {"Piste", target.parameter == 0 ? "NIVEAU" : "PLACE"};
    if (target.device >= PadTarget)
        return {"Pad " + std::to_string(target.device - PadTarget + 1), padLockName(PadLockParameter(target.parameter))};
    std::lock_guard<std::mutex> lock(mutex);
    const auto& strip = *strips[size_t(track)];
    const auto* device = strip.byUid(target.device);
    if (!device || target.parameter >= device->parameters())
        return {"", "—"};
    for (const auto& page : device->pages())
        for (int knob = 0; knob < PageKnobs; ++knob)
            if (page.parameters[size_t(knob)] == target.parameter)
                return {page.section, page.labels[size_t(knob)]};
    return {device->info().name, device->parameterName(target.parameter)};
}
std::string Rack::targetValue(int track, MotionTarget target, double value) {
    if (track < 0 || track >= Tracks || !target)
        return "—";
    if (target.device >= PadTarget)
        return padLockText(PadLockParameter(target.parameter), padLockUnits(PadLockParameter(target.parameter), value));
    if (target.device == StripTarget)
        return std::to_string(int(std::lround(value * 100.))) + " %";
    std::lock_guard<std::mutex> lock(mutex);
    const auto* device = strips[size_t(track)]->byUid(target.device);
    return device && target.parameter < device->parameters() ? device->text(target.parameter, value) : "—";
}
// Audio thread. Later entries win over earlier ones: scenes, curves, LFO, then
// the lock of the step.
void Rack::applyMotion(Strip& strip, Engine& engine, const ModuleClock& clock, const PlayPosition& at, bool noteStarts) {
    struct Move {
        MotionTarget target;
        double value;
    };
    std::array<Move, 96> moves;
    int count = 0;
    const auto put = [&](MotionTarget target, double value) {
        for (int index = 0; index < count; ++index)
            if (moves[size_t(index)].target == target) {
                moves[size_t(index)].value = value;
                return;
            }
        if (count < int(moves.size()))
            moves[size_t(count++)] = {target, value};
    };
    const auto base = [&](MotionTarget target) {
        for (int index = 0; index < count; ++index)
            if (moves[size_t(index)].target == target)
                return moves[size_t(index)].value;
        if (target.device == StripTarget)
            return target.parameter == 0 ? strip.settings.level / MaxLevel : (strip.settings.pan + 1.) * .5;
        auto* device = strip.byUid(target.device);
        return device ? device->get(target.parameter) : .5;
    };
    const auto& motion = strip.motion;
    if (motion.sceneA != motion.sceneB) {
        const auto& a = motion.scenes[size_t(motion.sceneA)].values;
        const auto& b = motion.scenes[size_t(motion.sceneB)].values;
        const auto find = [](const std::vector<SceneValue>& values, MotionTarget target) {
            for (const auto& value : values)
                if (value.target == target)
                    return value.value;
            return -1.;
        };
        for (const auto* side : {&a, &b})
            for (const auto& value : *side) {
                if (side == &b && find(a, value.target) >= 0.)
                    continue;
                const double own = base(value.target), from = find(a, value.target), to = find(b, value.target);
                const double start = from < 0. ? own : from, end = to < 0. ? own : to;
                put(value.target, start + (end - start) * motion.blend);
            }
    }
    if (clock.playing)
        for (int lane = 0; lane < CurveLanes; ++lane) {
            const auto& curve = motion.curves[size_t(lane)];
            auto& smooth = strip.smoothed[size_t(lane)];
            if (!curve.on || !curve.data || !curve.target) {
                smooth = -1.;
                continue;
            }
            const double drawn = curveAt(*curve.data, clock.quarters / (4. * curve.bars) + curve.offset);
            const double wanted = curve.low + (curve.high - curve.low) * (.5 + curve.depth * (drawn - .5));
            smooth = smooth < 0. || curve.smooth <= 0.
                         ? wanted
                         : smooth + (1. - std::exp(-1000. * Block / Rate / curve.smooth)) * (wanted - smooth);
            put(curve.target, std::clamp(smooth, 0., 1.));
        }
    if (noteStarts)
        strip.noteQuarters = clock.quarters;
    if (motion.lfo.target && motion.lfo.depth != 0. && clock.playing) {
        const auto& lfo = motion.lfo;
        const double elapsed = lfo.mode == LfoMode::Free ? clock.quarters : std::max(0., clock.quarters - strip.noteQuarters);
        double phase = elapsed * 4. / lfoSteps(lfo.speed);
        if (lfo.mode == LfoMode::Once)
            phase = std::min(phase, .999999);
        put(lfo.target, std::clamp(base(lfo.target) + .5 * lfo.depth * lfoValue(lfo.wave, phase, uint32_t(phase)), 0., 1.));
    }
    const auto& locks = motion.locks[size_t(std::clamp(at.sequence, 0, Sequences - 1))];
    if (clock.playing && !locks.empty()) {
        const double here = at.absolute + at.fraction;
        for (const auto& lock : locks) {
            if (lock.step == at.absolute) {
                double value = lock.value;
                if (lock.slide) {
                    const StepLock* next = nullptr;
                    for (const auto& other : locks)
                        if (other.target == lock.target && other.step > lock.step && (!next || other.step < next->step))
                            next = &other;
                    if (next)
                        value += (next->value - value) * (here - lock.step) / (next->step - lock.step);
                }
                put(lock.target, value);
            } else if (lock.slide && lock.step < at.absolute) {
                const StepLock* next = nullptr;
                bool hidden = false;
                for (const auto& other : locks)
                    if (other.target == lock.target && other.step > lock.step) {
                        hidden = hidden || other.step <= at.absolute;
                        if (!next || other.step < next->step)
                            next = &other;
                    }
                if (!hidden && next)
                    put(lock.target, lock.value + (next->value - lock.value) * (here - lock.step) / (next->step - lock.step));
            }
        }
    }
    strip.drivenLevel = -1.;
    strip.drivenPan = -2.;
    engine.clearDrivenPads();
    const auto each = [&](auto job) {
        if (strip.source)
            job(*strip.source);
        for (auto& device : strip.chain)
            if (device)
                job(*device);
    };
    each([](Device& device) { device.beginDrive(); });
    for (int index = 0; index < count; ++index) {
        const auto& move = moves[size_t(index)];
        if (move.target.device == StripTarget) {
            if (move.target.parameter == 0)
                strip.drivenLevel = move.value * MaxLevel;
            else
                strip.drivenPan = move.value * 2. - 1.;
        } else if (move.target.device >= PadTarget)
            engine.drivePad(move.target.device - PadTarget, PadLockParameter(move.target.parameter),
                            padLockUnits(PadLockParameter(move.target.parameter), move.value));
        else if (auto* device = strip.byUid(move.target.device))
            device->drive(move.target.parameter, move.value);
    }
    each([](Device& device) { device.endDrive(); });
}

// Audio thread or one of its helpers, with the conductor and the tracks locked.
void Rack::processStrip(int track, float* audio, const ModuleClock& clock, bool audible, const PlayPosition& at,
                        const SynthNote* notes, int noteCount, double quarters, bool moved) {
    auto& strip = *strips[size_t(track)];
    const auto& settings = strip.settings;
    strip.last = at;
    bool starts = false;
    for (int index = 0; index < noteCount && !starts; ++index)
        starts = notes[index].velocity > 0;
    // The curves start with the pattern, as an automation of Maschine.
    const ModuleClock own{clock.tempo, quarters, clock.playing};
    applyMotion(strip, *engines[size_t(track)], own, at, starts);
    if (strip.frozen)
        playFrozen(strip, audio, at);
    else {
        if (strip.source)
            strip.source->render(audio, notes, noteCount, clock);
        if (strip.loop)
            playLoop(strip, audio, quarters, clock.tempo, clock.playing && !settings.loop.live && !engines[size_t(track)]->resting());
        if (settings.trim != 0.) {
            const auto gain = float(decibels(settings.trim));
            for (int i = 0; i < Block * 2; ++i)
                audio[i] *= gain;
        }
        for (auto& device : strip.chain)
            if (device)
                device->render(audio, notes, noteCount, clock);
    }
    if (take && take->order.source == track && take->bounce)
        capture(*take, audio, quarters, clock.tempo, clock.playing, moved, audible);
    const double volume = strip.drivenLevel >= 0. ? strip.drivenLevel : settings.level;
    const double place = strip.drivenPan >= -1. ? strip.drivenPan : settings.pan;
    const double level = audible && !strip.hushed ? volume * volume : 0.;
    const double angle = (place + 1.) * .78539816339744831;
    const double left = level * std::cos(angle) * PanCentre, right = level * std::sin(angle) * PanCentre;
    if (strip.left < 0.) {
        strip.left = left;
        strip.right = right;
    }
    const double leftStep = (left - strip.left) / Block, rightStep = (right - strip.right) / Block;
    float peak = 0.f;
    for (int n = 0; n < Block; ++n) {
        strip.left += leftStep;
        strip.right += rightStep;
        audio[n * 2] = float(audio[n * 2] * strip.left);
        audio[n * 2 + 1] = float(audio[n * 2 + 1] * strip.right);
        peak = std::max({peak, std::abs(audio[n * 2]), std::abs(audio[n * 2 + 1])});
    }
    strip.left = left;
    strip.right = right;
    strip.peak = std::max(peak, strip.peak * .9f);
    if (take && take->order.source == track && !take->bounce)
        capture(*take, audio, quarters, clock.tempo, clock.playing, moved, audible);
}
// What the tracks share during one block.
struct Rack::Round {
    Rack& rack;
    const MixContext& context;
    ModuleClock clock;
    float* bus;
    std::array<double, Tracks> quarters{};
    std::array<bool, Tracks> moved{};
    int count = 0;
    std::array<int, Tracks> tracks{};
    std::array<bool, Tracks> audible{};
};
void Rack::mix(float* bus, const MixContext& context) {
    std::lock_guard<std::mutex> lock(mutex);
    const double framesPerQuarter = Rate * 60. / context.tempo;
    bool discontinuity = false;
    if (context.playing) {
        // A new start, or the conductor went back to its first step at once.
        discontinuity = context.restarted || context.quarters + 1e-6 < lastQuarters ||
                        (!wasPlaying && context.quarters == 0.);
        if (discontinuity) {
            origins.fill(context.quarters);
            sceneStart = context.quarters;
        }
        lastQuarters = context.quarters;
        place = context.quarters;
    }
    // In Song mode every track follows the block of the conductor.
    const bool songStarts = context.playing && context.songPlaying && !wasSong;
    const bool songMoves = songStarts || (context.songPlaying && context.transitionFrame >= 0) ||
                           (context.songPlaying && context.sequence != songSequence);
    if (songMoves) {
        origins.fill(context.quarters + std::max(0, context.transitionFrame) / framesPerQuarter);
        for (int track = 1; track < Tracks; ++track)
            if (engines[size_t(track)])
                engines[size_t(track)]->jumpToSequence(context.sequence);
        songSequence = context.sequence;
    }
    wasSong = context.playing ? context.songPlaying : false;
    wasPlaying = context.playing;

    // The scene that prepare() chose for this block. The conductor has turned already.
    const bool turns = turn.on && context.playing;
    if (turns)
        for (int track = 0; track < Tracks; ++track) {
            const int pattern = turn.patterns[size_t(track)];
            if (pattern == SamePattern || !engines[size_t(track)])
                continue;
            origins[size_t(track)] = turn.at;
            if (track) {
                if (pattern >= 0)
                    engines[size_t(track)]->jumpToSequence(pattern);
                engines[size_t(track)]->setResting(pattern < 0);
            }
        }

    bool anySolo = false;
    for (const auto& strip : strips)
        anySolo = anySolo || (strip->settings.used && strip->settings.solo);
    Round round{*this, context, {context.tempo, context.quarters, context.playing}, bus};
    for (int track = 0; track < Tracks; ++track) {
        round.quarters[size_t(track)] = context.quarters - origins[size_t(track)];
        round.moved[size_t(track)] =
            discontinuity || songMoves || (turns && turn.patterns[size_t(track)] != SamePattern);
    }
    turn.on = false;
    blockTempo = context.tempo;
    blockPlaying = context.playing;
    blockQuarters = context.quarters - sceneStart;
    blockMoved = discontinuity;
    for (int track = 0; track < Tracks; ++track) {
        if (!strips[size_t(track)]->settings.used || !engines[size_t(track)])
            continue;
        round.audible[size_t(track)] =
            !strips[size_t(track)]->settings.mute && (!anySolo || strips[size_t(track)]->settings.solo);
        round.tracks[size_t(round.count++)] = track;
    }
    // The heaviest track first: the cores end together.
    std::sort(round.tracks.begin(), round.tracks.begin() + round.count, [&](int a, int b) {
        return strips[size_t(a)]->load > strips[size_t(b)]->load;
    });
    workers->run(
        round.count,
        [](void* data, int index) {
            const auto& all = *static_cast<const Round*>(data);
            all.rack.renderTrack(all.tracks[size_t(index)], all);
        },
        &round);
    // Always added in the same order: the sum does not depend on the cores.
    for (int track = 1; track < Tracks; ++track)
        if (strips[size_t(track)]->settings.used && engines[size_t(track)])
            for (int i = 0; i < Block * 2; ++i)
                bus[i] += strips[size_t(track)]->audio[size_t(i)];
}
void Rack::renderTrack(int track, const Round& round) {
    const auto start = Clock::now();
    auto& strip = *strips[size_t(track)];
    float* audio = track ? strip.audio.data() : round.bus;
    const SynthNote* notes = round.context.notes;
    int noteCount = round.context.noteCount;
    auto& engine = *engines[size_t(track)];
    if (track) {
        const double speed = strip.settings.speed;
        engine.followHost(round.context.tempo * speed, round.context.playing, round.quarters[size_t(track)] * speed,
                          round.moved[size_t(track)]);
        engine.renderFollower(audio);
        notes = strip.notes.data();
        noteCount = needsSynth(strip.settings) ? engine.readSynthNotes(strip.notes.data()) : 0;
    }
    for (int wheel = 0; wheel < 2; ++wheel)
        if (const int value = strip.wheels[size_t(wheel)]; value != strip.sentWheels[size_t(wheel)] && strip.source) {
            if (notes != strip.played.data())
                std::copy_n(notes, noteCount, strip.played.data());
            notes = strip.played.data();
            strip.played[size_t(noteCount++)] = {0, wheel ? ModulationNote : BendNote, value};
            strip.sentWheels[size_t(wheel)] = value;
        }
    processStrip(track, audio, round.clock, round.audible[size_t(track)], engine.position(), notes, noteCount,
                 round.quarters[size_t(track)], round.moved[size_t(track)]);
    strip.load += .02 * (cost(start) - strip.load);
}
void Rack::stopped() {
    std::vector<Engine*> followers;
    {
        std::lock_guard<std::mutex> lock(mutex);
        wasPlaying = wasSong = false;
        origins.fill(0.);
        lastQuarters = sceneStart = 0.;
        turn.on = false;
        songSequence = -1;
        for (int track = 1; track < Tracks; ++track)
            if (engines[size_t(track)])
                followers.push_back(engines[size_t(track)].get());
    }
    for (auto* follower : followers)
        follower->stopFollower();
}
void Rack::exportStarts() {
    // An export never begins with the tail of what was playing.
    std::array<std::unique_ptr<Strip>, Tracks> fresh;
    for (int track = 0; track < Tracks; ++track) {
        auto next = std::make_unique<Strip>();
        std::vector<std::shared_ptr<Device>> devices;
        {
            std::lock_guard<std::mutex> lock(mutex);
            const auto& strip = *strips[size_t(track)];
            next->settings = strip.settings;
            next->motion = strip.motion;
            next->stored = strip.stored;
            next->frozen = strip.frozen;
            next->loop = strip.loop;
            next->built = strip.built;
            next->source = strip.source;
            next->chain = strip.chain;
        }
        for (int slot = -1; slot < ChainSlots; ++slot) {
            auto& place = next->at(slot);
            if (!place)
                continue;
            std::string problem;
            auto copy = Catalogue::get().make(place->info().id, problem);
            if (!copy || !copy->restore(place->save()))
                continue; // the same one goes on
            copy->setUid(place->uid());
            copy->on = place->on.load();
            copy->currentSound = place->currentSound.load();
            place = std::move(copy);
        }
        fresh[size_t(track)] = std::move(next);
    }
    std::lock_guard<std::mutex> lock(mutex);
    strips.swap(fresh);
}
double Rack::longestPattern() {
    double longest = 0.;
    for (int track = 1; track < Tracks; ++track)
        if (engines[size_t(track)])
            longest = std::max(longest, engines[size_t(track)]->patternQuarters() / strips[size_t(track)]->settings.speed);
    return longest;
}

// Freeze --------------------------------------------------------------------------
// Fills the block from the frozen loop. False: this pattern has no sound.
bool Rack::playFrozen(Strip& strip, float* audio, const PlayPosition& at) {
    std::fill_n(audio, Block * 2, 0.f);
    const auto& pattern = strip.frozen->patterns[size_t(std::clamp(at.sequence, 0, Sequences - 1))];
    const auto total = int64_t(pattern.audio.size() / 2);
    if (!at.playing || !total) {
        strip.frozenAt = -1;
        return false;
    }
    // Another tempo moves faster or slower through the sound until it is frozen again.
    const double round = pattern.roundFrames;
    const double expected = (at.loop % pattern.rounds) * round + at.frames;
    int64_t cursor = strip.frozenAt;
    const auto wanted = int64_t(std::llround(expected));
    const auto drift = cursor < 0 ? total : std::abs(cursor - wanted);
    const bool jump = strip.frozenPattern != at.sequence || std::min(drift, std::abs(drift - total)) > Block;
    if (jump)
        cursor = wanted;
    for (int frame = 0; frame < Block; ++frame, ++cursor) {
        if (cursor < 0)
            continue; // the pattern starts inside this block
        const auto place = size_t(cursor % total) * 2;
        const float gain = jump ? std::min(1.f, float(frame + 1) / 48.f) : 1.f;
        audio[frame * 2] = pattern.audio[place] * gain;
        audio[frame * 2 + 1] = pattern.audio[place + 1] * gain;
    }
    strip.frozenAt = cursor;
    strip.frozenPattern = at.sequence;
    return true;
}
bool Rack::freeze(int track, std::string& error) {
    if (track < 0 || track >= Tracks || !engines[size_t(track)] || jobs[size_t(track)])
        return false;
    std::string text;
    TrackSettings settings;
    {
        std::ostringstream stream;
        stream << std::setprecision(17);
        std::unique_lock<std::mutex> lock(mutex);
        auto& strip = *strips[size_t(track)];
        if (!strip.settings.frozen)
            strip.describe();
        settings = strip.settings;
        lock.unlock();
        writeStrip(stream, strip, engines[size_t(track)].get());
        if (!engines[size_t(track)]->save(stream, error))
            return false;
        text = stream.str();
    }
    const auto shown = engines[size_t(track)]->snapshot();
    std::array<bool, Sequences> wanted{};
    bool any = false;
    for (int index = 0; index < Sequences; ++index) {
        const auto& sequence = shown.sequences[size_t(index)];
        bool filled = false;
        for (int step = 0; step < sequence.bars * Steps && !filled; ++step) {
            for (int pad = 0; pad < Pads && !filled; ++pad)
                filled = sequence.drum[size_t(pad)][step];
            sequence.forMelodyNotes(step, [&](int, const StepEvent&) { filled = true; });
            for (const auto& lane : sequence.trackMelodies)
                lane.notes.forMelodyNotes(step, [&](int, const StepEvent&) { filled = true; });
        }
        wanted[size_t(index)] = filled || !sequence.audioRegions.empty();
        any = any || wanted[size_t(index)];
    }
    if (!any) {
        error = "Cette piste n'a encore aucune note : rien à geler.";
        return false;
    }
    auto job = std::make_unique<FreezeJob>();
    auto* work = job.get();
    const double tempo = engines[0]->snapshot().playbackTempo();
    const bool synth = needsSynth(settings);
    work->thread = std::thread([work, text, wanted, tempo, synth, settings] {
        try {
            auto engine = std::make_unique<Engine>();
            Strip strip;
            strip.settings = settings;
            strip.settings.frozen = false;
            std::istringstream stream(text);
            std::string line;
            if (!readStrip(stream, line, strip, nullptr, work->error))
                throw std::runtime_error(work->error.empty() ? "copie de la piste impossible" : work->error);
            // readStrip stops after the first line of the engine.
            std::istringstream content(text.substr(size_t(stream.tellg()) - line.size() - 1));
            if (!engine->open(content, work->error))
                throw std::runtime_error(work->error);
            std::istringstream again(text);
            readStrip(again, line, strip, engine.get(), work->error); // what the engine file does not hold
            engine->setSynth(synth);
            const auto shown = engine->snapshot();
            auto sound = std::make_shared<FrozenSound>();
            sound->tempo = tempo;
            const double speed = strip.settings.speed, framesPerQuarter = Rate * 60. / tempo;
            int patterns = 0, ready = 0;
            for (bool one : wanted)
                patterns += one;
            for (int index = 0; index < Sequences; ++index) {
                if (!wanted[size_t(index)])
                    continue;
                const auto& sequence = shown.sequences[size_t(index)];
                engine->stopFollower();
                engine->jumpToSequence(index);
                const double quarters = engine->patternQuarters() / speed;
                // As many rounds as the conditions, the chances and the curves need to come back.
                int rounds = strip.settings.freezeRounds;
                if (!rounds) {
                    rounds = 1;
                    const auto ask = [&](const StepEvent& event) {
                        int a = 0, b = 0;
                        if (conditionCycle(event.condition, a, b))
                            for (int least = rounds; least <= 16; least += rounds)
                                if (least % b == 0) {
                                    rounds = least;
                                    break;
                                }
                        if (event.probability < 100)
                            rounds = std::max(rounds, 4);
                    };
                    for (int step = 0; step < sequence.bars * Steps; ++step) {
                        for (int pad = 0; pad < Pads; ++pad)
                            if (sequence.drum[size_t(pad)][step])
                                ask(sequence.drumEvents[size_t(pad)][step]);
                        sequence.forMelodyNotes(step, [&](int, const StepEvent& event) { ask(event); });
                    }
                    for (const auto& curve : strip.motion.curves)
                        if (curve.on && curve.data && curve.target && curve.bars * 4. > rounds * quarters)
                            rounds = std::max(rounds, std::min(16, int(std::ceil(curve.bars * 4. / quarters - 1e-6))));
                }
                while (rounds > 1 && rounds * quarters * framesPerQuarter > MaxFrozenSeconds * Rate)
                    --rounds;
                const double roundFrames = quarters * framesPerQuarter;
                const auto total = int64_t(std::llround(roundFrames * rounds));
                // The tail of the end sounds over the beginning, as in the live loop.
                const auto warm = total * std::max<int64_t>(1, (int64_t(6) * Rate + total - 1) / total);
                auto& pattern = sound->patterns[size_t(index)];
                pattern.audio.assign(size_t(total) * 2, 0.f);
                pattern.rounds = rounds;
                pattern.roundFrames = roundFrames;
                std::array<float, Block * 2> audio;
                std::array<SynthNote, MaxSynthNotes> notes;
                const auto end = warm + total;
                for (int64_t frame = 0; frame < end; frame += Block) {
                    if (work->cancelled)
                        return;
                    const double at = double(frame) / framesPerQuarter;
                    engine->followHost(tempo * speed, true, at * speed, frame == 0);
                    engine->renderFollower(audio.data());
                    const int count = synth ? engine->readSynthNotes(notes.data()) : 0;
                    const ModuleClock clock{tempo, at, true};
                    bool starts = false;
                    for (int n = 0; n < count && !starts; ++n)
                        starts = notes[size_t(n)].velocity > 0;
                    applyMotion(strip, *engine, clock, engine->position(), starts);
                    if (strip.source)
                        strip.source->render(audio.data(), notes.data(), count, clock);
                    const auto gain = float(decibels(strip.settings.trim));
                    for (auto& sample : audio)
                        sample *= gain;
                    for (auto& device : strip.chain)
                        if (device)
                            device->render(audio.data(), notes.data(), count, clock);
                    for (int n = 0; n < Block; ++n) {
                        const auto place = frame + n - warm;
                        if (place >= 0 && place < total) {
                            pattern.audio[size_t(place) * 2] = audio[size_t(n) * 2];
                            pattern.audio[size_t(place) * 2 + 1] = audio[size_t(n) * 2 + 1];
                        }
                    }
                    work->percent = int((ready + double(frame) / double(end)) * 100. / patterns);
                }
                ++ready;
            }
            work->sound = std::move(sound);
        } catch (const std::exception& problem) {
            work->error = problem.what();
        }
        work->done = true;
    });
    jobs[size_t(track)] = std::move(job);
    return true;
}
void Rack::waitForFreeze() {
    for (auto& job : jobs)
        while (job && !job->done)
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
    service();
}
std::string Rack::service() {
    std::string message = finishTake();
    steadyTempo[0] = engines[0]->snapshot().playbackTempo();
    for (int track = 0; track < Tracks; ++track) {
        auto& job = jobs[size_t(track)];
        if (!job || !job->done)
            continue;
        const auto finished = std::move(job);
        const std::string letter(1, char('A' + track));
        if (!finished->sound) {
            message = "Piste " + letter + " non gelée : " + (finished->error.empty() ? "arrêt" : finished->error);
            continue;
        }
        // The states first: they are what a thaw needs.
        std::array<std::string, ChainSlots + 1> states;
        for (int slot = -1; slot < ChainSlots; ++slot)
            if (const auto place = device(track, slot))
                states[size_t(slot + 1)] = std::to_string(place->currentSound.load()) + " " + place->save();
        std::array<std::shared_ptr<Device>, ChainSlots + 1> gone;
        double before = 0.;
        {
            std::lock_guard<std::mutex> lock(mutex);
            auto& strip = *strips[size_t(track)];
            if (!strip.settings.frozen) {
                strip.describe();
                strip.stored = std::move(states);
                gone[0].swap(strip.source);
                for (int slot = 0; slot < ChainSlots; ++slot)
                    gone[size_t(slot) + 1].swap(strip.chain[size_t(slot)]);
                before = strip.load;
            }
            strip.settings.frozen = true;
            strip.frozen = finished->sound;
            strip.frozenAt = -1;
        }
        engines[size_t(track)]->setSilent(true);
        message = "Piste " + letter + " gelée : " + std::to_string(int(std::lround(before * 100.))) +
                  " % de processeur rendus. LOCK + " + letter + " pour la rouvrir.";
    }
    return message;
}
bool Rack::thaw(int track, std::string& error) {
    if (track < 0 || track >= Tracks || !strips[size_t(track)]->settings.frozen)
        return false;
    std::array<std::shared_ptr<Device>, ChainSlots + 1> back;
    TrackSettings settings;
    std::array<std::string, ChainSlots + 1> states;
    {
        std::lock_guard<std::mutex> lock(mutex);
        settings = strips[size_t(track)]->settings;
        states = strips[size_t(track)]->stored;
    }
    for (int slot = -1; slot < ChainSlots; ++slot) {
        const auto& place = slot < 0 ? settings.source : settings.chain[size_t(slot)];
        if (place.id.empty())
            continue;
        auto made = Catalogue::get().make(place.id, error);
        std::istringstream state(states[size_t(slot + 1)]);
        int sound = -1;
        std::string data;
        if (!made || !(state >> sound >> data) || !made->restore(data)) {
            if (error.empty())
                error = "« " + place.name + " » n'a pas retrouvé ses réglages.";
            return false; // still frozen: nothing is lost
        }
        made->setUid(place.uid);
        made->on = place.on;
        made->currentSound = sound;
        back[size_t(slot + 1)] = std::move(made);
    }
    engines[size_t(track)]->setSilent(false);
    std::lock_guard<std::mutex> lock(mutex);
    auto& strip = *strips[size_t(track)];
    strip.source.swap(back[0]);
    for (int slot = 0; slot < ChainSlots; ++slot)
        strip.chain[size_t(slot)].swap(back[size_t(slot) + 1]);
    strip.hushed = false;
    strip.settings.frozen = false;
    strip.frozen.reset();
    strip.stored = {};
    strip.describe();
    return true;
}

// Projects ---------------------------------------------------------------------
namespace {
std::string targetId(const Device* device, MotionTarget target) {
    return device && target.device != StripTarget && target.device < PadTarget && target.parameter < device->parameters()
               ? device->parameterId(target.parameter)
               : "#" + std::to_string(target.parameter);
}
bool writeSound(const std::filesystem::path& path, const std::vector<float>& audio) {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    const auto word = [&](uint32_t value) { file.write(reinterpret_cast<const char*>(&value), 4); };
    const auto half = [&](uint16_t value) { file.write(reinterpret_cast<const char*>(&value), 2); };
    const auto bytes = uint32_t(audio.size() * sizeof(float));
    file.write("RIFF", 4);
    word(36 + bytes);
    file.write("WAVEfmt ", 8);
    word(16);
    half(3); // 32-bit float
    half(2);
    word(Rate);
    word(Rate * 8);
    half(8);
    half(32);
    file.write("data", 4);
    word(bytes);
    file.write(reinterpret_cast<const char*>(audio.data()), std::streamsize(bytes));
    file.close();
    return bool(file);
}
bool readSound(const std::filesystem::path& path, std::vector<float>& audio) {
    std::ifstream file(path, std::ios::binary);
    std::array<char, 44> header{};
    if (!file.read(header.data(), header.size()) || std::string(header.data(), 4) != "RIFF")
        return false;
    uint32_t bytes = 0;
    std::copy_n(header.data() + 40, 4, reinterpret_cast<char*>(&bytes));
    if (bytes > uint32_t(MaxFrozenSeconds + 1) * Rate * 8 || bytes % 8)
        return false;
    audio.resize(bytes / sizeof(float));
    return bool(file.read(reinterpret_cast<char*>(audio.data()), std::streamsize(bytes)));
}
} // namespace

// One record a line, before the engine of the track.
void Rack::writeStrip(std::ostream& file, Strip& strip, Engine* engine) {
    const auto& settings = strip.settings;
    file << "TRIM " << settings.trim << "\nSPEED " << settings.speed << "\nROUNDS " << settings.freezeRounds << '\n';
    if (settings.loop.on)
        file << "LOOP " << settings.loop.source << ' ' << settings.loop.bars << ' ' << settings.loop.tempo << ' ' << settings.loop.live
             << ' ' << std::quoted(settings.loop.file) << '\n';
    if (!strip.built.empty())
        file << "BUILT " << encodeState(strip.built.data(), strip.built.size()) << '\n';
    for (int slot = -1; slot < ChainSlots; ++slot) {
        const auto& place = slot < 0 ? settings.source : settings.chain[size_t(slot)];
        if (place.id.empty())
            continue;
        file << "DEVICE " << slot << ' ' << std::quoted(place.id) << ' ' << std::quoted(place.name) << ' ' << place.uid << ' ';
        const auto device = strip.at(slot);
        if (device)
            file << device->on << ' ' << device->currentSound << ' ' << device->save() << '\n';
        else
            file << place.on << ' ' << strip.stored[size_t(slot + 1)] << '\n';
    }
    const auto& motion = strip.motion;
    const auto target = [&](MotionTarget where) {
        std::ostringstream text;
        text << where.device << ' ' << std::quoted(targetId(strip.byUid(where.device), where));
        return text.str();
    };
    for (int lane = 0; lane < CurveLanes; ++lane) {
        const auto& curve = motion.curves[size_t(lane)];
        if (!curve.data && !curve.target)
            continue;
        file << "CURVE " << lane << ' ' << target(curve.target) << ' ' << curve.on << ' ' << curve.locked << ' ' << curve.bars
             << ' ' << curve.low << ' ' << curve.high << ' ' << curve.depth << ' ' << curve.offset << ' ' << curve.smooth
             << ' ' << std::quoted(curve.words) << ' '
             << (curve.data ? encodeState(curve.data->data(), sizeof(CurveData)) : "-") << '\n';
    }
    if (motion.lfo.target || motion.lfo.depth != 0.)
        file << "LFO " << target(motion.lfo.target) << ' ' << int(motion.lfo.wave) << ' ' << int(motion.lfo.mode) << ' '
             << motion.lfo.speed << ' ' << motion.lfo.depth << '\n';
    for (int index = 0; index < Sequences; ++index)
        for (const auto& lock : motion.locks[size_t(index)])
            file << "LOCK " << index << ' ' << lock.step << ' ' << target(lock.target) << ' ' << lock.value << ' ' << lock.slide
                 << '\n';
    file << "SCENES " << motion.sceneA << ' ' << motion.sceneB << ' ' << motion.blend << '\n';
    for (int index = 0; index < MotionScenes; ++index)
        for (const auto& value : motion.scenes[size_t(index)].values)
            file << "SCENE " << index << ' ' << target(value.target) << ' ' << value.value << '\n';
    for (int index = 0; index < TrackMacros; ++index) {
        const auto& macro = motion.macros[size_t(index)];
        if (macro.ways.empty())
            continue;
        file << "MACRO " << index << ' ' << std::quoted(macro.name) << ' ' << macro.value << '\n';
        for (const auto& way : macro.ways)
            file << "WAY " << index << ' ' << target(way.target) << ' ' << way.low << ' ' << way.high << '\n';
    }
    if (!engine)
        return;
    const auto shown = engine->snapshot();
    for (int index = 0; index < Sequences; ++index) {
        const auto& sequence = shown.sequences[size_t(index)];
        if (sequence.lengthSteps)
            file << "LENGTH " << index << ' ' << sequence.lengthSteps << '\n';
        for (const auto& lock : sequence.padLocks)
            file << "PADLOCK " << index << ' ' << lock.step << ' ' << lock.pad << ' ' << lock.parameter << ' ' << lock.value
                 << '\n';
        for (int step = 0; step < sequence.bars * Steps; ++step) {
            for (int pad = 0; pad < Pads; ++pad)
                if (sequence.drum[size_t(pad)][step] && sequence.drumEvents[size_t(pad)][step].condition)
                    file << "CONDITION " << index << ' ' << step << " -1 " << pad << " -1 "
                         << sequence.drumEvents[size_t(pad)][step].condition << '\n';
            const auto notes = [&](int lane, const MelodyLane& melody) {
                melody.forMelodyNotes(step, [&](int note, const StepEvent& event) {
                    if (event.condition)
                        file << "CONDITION " << index << ' ' << step << ' ' << lane << " -1 " << note << ' ' << event.condition
                             << '\n';
                });
            };
            notes(-1, sequence);
            for (const auto& lane : sequence.trackMelodies)
                notes(lane.track, lane.notes);
        }
    }
}
// Without an engine: the devices and the motion. With one: what belongs to the
// patterns. Stops after the first line that is not a record and gives it back.
bool Rack::readStrip(std::istream& file, std::string& line, Strip& strip, Engine* engine, std::string& error) {
    static const std::array<const char*, 17> known = {"TRIM",   "SPEED",   "ROUNDS",    "DEVICE", "CURVE", "LFO",   "LOCK",
                                                      "SCENES", "SCENE",   "LENGTH",    "PADLOCK", "CONDITION", "FROZEN",
                                                      "MACRO",  "WAY", "LOOP", "BUILT"};
    while (std::getline(file, line)) {
        std::istringstream row(line);
        std::string tag;
        row >> tag;
        if (std::find(known.begin(), known.end(), tag) == known.end())
            return true;
        const auto target = [&](MotionTarget& where) {
            std::string id;
            row >> where.device >> std::quoted(id);
            if (id.empty() || !row)
                return false;
            if (id[0] == '#')
                where.parameter = std::atoi(id.c_str() + 1);
            else {
                const auto* device = strip.byUid(where.device);
                where.parameter = device ? device->find(id) : -1; // the machine may have changed
            }
            return true;
        };
        const auto broken = [&] {
            error = "Projet LABS ONE incomplet : " + tag;
            return false;
        };
        if (engine) {
            int index = 0, step = 0, pad = 0, parameter = 0, note = 0;
            double value = 0.;
            if (tag == "LENGTH") {
                if (!(row >> index >> step))
                    return broken();
                engine->setSequenceLength(step, index);
            } else if (tag == "PADLOCK") {
                if (!(row >> index >> step >> pad >> parameter >> value))
                    return broken();
                engine->setPadLock(index, step, pad, PadLockParameter(parameter), value);
            } else if (tag == "CONDITION") {
                int lane = 0;
                if (!(row >> index >> step >> lane >> pad >> note >> value))
                    return broken();
                engine->setStepCondition(index, step, pad, note, int(value), lane);
            }
            continue;
        }
        if (tag == "LOOP") {
            auto& loop = strip.settings.loop;
            if (!(row >> loop.source >> loop.bars >> loop.tempo >> loop.live >> std::quoted(loop.file)) || loop.bars < 1 ||
                loop.bars > 64 || !(loop.tempo > 0.))
                return broken();
            loop.on = true;
            auto sound = std::make_shared<LoopSound>();
            sound->bars = loop.bars;
            sound->tempo = loop.tempo;
            if (readSound(std::filesystem::u8path(loop.file), sound->audio) && !sound->audio.empty())
                strip.loop = std::move(sound);
        } else if (tag == "BUILT") {
            std::string data;
            std::vector<char> bytes;
            if (!(row >> data) || !decodeState(data, bytes))
                return broken();
            strip.built.assign(bytes.begin(), bytes.end());
        } else if (tag == "TRIM") {
            if (!(row >> strip.settings.trim))
                return broken();
            strip.settings.trim = std::clamp(strip.settings.trim, -24., 24.);
        } else if (tag == "SPEED") {
            if (!(row >> strip.settings.speed))
                return broken();
            strip.settings.speed = std::clamp(strip.settings.speed, .125, 4.);
        } else if (tag == "ROUNDS") {
            if (!(row >> strip.settings.freezeRounds))
                return broken();
            strip.settings.freezeRounds = std::clamp(strip.settings.freezeRounds, 0, 16);
        } else if (tag == "FROZEN") {
            strip.settings.frozen = true;
        } else if (tag == "DEVICE") {
            int slot = 0, sound = -1;
            TrackSettings::Place place;
            std::string state;
            if (!(row >> slot >> std::quoted(place.id) >> std::quoted(place.name) >> place.uid >> place.on >> sound >> state) ||
                slot < -1 || slot >= ChainSlots || place.uid <= 0 || place.uid >= PadTarget)
                return broken();
            (slot < 0 ? strip.settings.source : strip.settings.chain[size_t(slot)]) = place;
            strip.stored[size_t(slot + 1)] = std::to_string(sound) + " " + state;
            if (strip.settings.frozen)
                continue; // the sound is enough; a thaw will wake the machine
            std::string problem;
            auto made = Catalogue::get().make(place.id, problem);
            if (!made || !made->restore(state)) {
                error = problem.empty() ? "« " + place.name + " » n'a pas retrouvé ses réglages." : problem;
                return false;
            }
            made->setUid(place.uid);
            made->on = place.on;
            made->currentSound = sound;
            strip.at(slot) = std::move(made);
        } else if (tag == "CURVE") {
            int lane = 0;
            Curve curve;
            std::string data;
            if (!(row >> lane) || lane < 0 || lane >= CurveLanes || !target(curve.target) ||
                !(row >> curve.on >> curve.locked >> curve.bars >> curve.low >> curve.high >> curve.depth >> curve.offset >>
                  curve.smooth >> std::quoted(curve.words) >> data))
                return broken();
            curve.bars = std::clamp(curve.bars, .25, 64.);
            std::vector<char> bytes;
            if (data != "-" && decodeState(data, bytes) && bytes.size() == sizeof(CurveData)) {
                auto values = std::make_shared<CurveData>();
                std::copy(bytes.begin(), bytes.end(), reinterpret_cast<char*>(values->data()));
                for (auto& sample : *values)
                    sample = std::isfinite(sample) ? std::clamp(sample, 0.f, 1.f) : 0.f;
                curve.data = values;
            }
            strip.motion.curves[size_t(lane)] = curve;
        } else if (tag == "LFO") {
            auto& lfo = strip.motion.lfo;
            int wave = 0, mode = 0;
            if (!target(lfo.target) || !(row >> wave >> mode >> lfo.speed >> lfo.depth))
                return broken();
            lfo.wave = LfoWave(std::clamp(wave, 0, int(LfoWave::Count) - 1));
            lfo.mode = LfoMode(std::clamp(mode, 0, int(LfoMode::Count) - 1));
            lfo.speed = std::clamp(lfo.speed, 0, LfoSpeeds - 1);
            lfo.depth = std::clamp(lfo.depth, -1., 1.);
        } else if (tag == "LOCK") {
            int index = 0;
            StepLock lock;
            if (!(row >> index >> lock.step) || index < 0 || index >= Sequences || !target(lock.target) ||
                !(row >> lock.value >> lock.slide))
                return broken();
            if (lock.target && strip.motion.locks[size_t(index)].size() < size_t(MaxStepLocks))
                strip.motion.locks[size_t(index)].push_back(lock);
        } else if (tag == "SCENES") {
            auto& motion = strip.motion;
            if (!(row >> motion.sceneA >> motion.sceneB >> motion.blend))
                return broken();
            motion.sceneA = std::clamp(motion.sceneA, 0, MotionScenes - 1);
            motion.sceneB = std::clamp(motion.sceneB, 0, MotionScenes - 1);
            motion.blend = std::clamp(motion.blend, 0., 1.);
        } else if (tag == "MACRO") {
            int index = 0;
            TrackMacro macro;
            if (!(row >> index >> std::quoted(macro.name) >> macro.value) || index < 0 || index >= TrackMacros)
                return broken();
            strip.motion.macros[size_t(index)] = macro;
        } else if (tag == "WAY") {
            int index = 0;
            TrackMacro::Way way;
            if (!(row >> index) || index < 0 || index >= TrackMacros || !target(way.target) || !(row >> way.low >> way.high))
                return broken();
            if (auto& ways = strip.motion.macros[size_t(index)].ways; way.target && ways.size() < size_t(MacroWays))
                ways.push_back(way);
        } else if (tag == "SCENE") {
            int index = 0;
            SceneValue value;
            if (!(row >> index) || index < 0 || index >= MotionScenes || !target(value.target) || !(row >> value.value))
                return broken();
            if (value.target && strip.motion.scenes[size_t(index)].values.size() < 64)
                strip.motion.scenes[size_t(index)].values.push_back(value);
        }
    }
    line.clear();
    return true;
}

bool Rack::save(const std::string& path, std::string& error) {
    std::error_code ignored;
    const auto destination = std::filesystem::absolute(std::filesystem::u8path(path), ignored);
    const auto folder = destination.parent_path().lexically_normal().u8string();
    auto sounds = destination;
    sounds += ".gel";
    // Written beside, then put in place: a power cut never eats the project.
    auto temporary = destination;
    temporary += ".tmp";
    std::ofstream file(temporary, std::ios::binary | std::ios::trunc);
    if (!file) {
        error = "Impossible d’enregistrer.";
        return false;
    }
    const auto tracks = settings();
    int count = 0;
    for (const auto& track : tracks)
        count += track.used;
    file << std::setprecision(17) << "LABSONE 4\nTRACKS " << count << '\n';
    for (int index = 0; index < Tracks; ++index) {
        const auto& track = tracks[size_t(index)];
        if (!track.used)
            continue;
        auto& strip = *strips[size_t(index)];
        file << "TRACK " << index << ' ' << int(track.instrument) << ' ' << std::quoted(track.name) << ' ' << track.level << ' '
             << track.pan << ' ' << track.mute << ' ' << track.solo << '\n';
        if (track.frozen && strip.frozen) {
            std::filesystem::create_directories(sounds, ignored);
            file << "FROZEN " << strip.frozen->tempo;
            for (int pattern = 0; pattern < Sequences; ++pattern) {
                const auto& sound = strip.frozen->patterns[size_t(pattern)];
                if (sound.audio.empty())
                    continue;
                const auto name = std::string(1, char('A' + index)) + std::to_string(pattern + 1) + ".wav";
                if (!writeSound(sounds / name, sound.audio)) {
                    error = "Il n'y a plus de place pour le son des pistes gelées.";
                    return false;
                }
                file << ' ' << pattern << ' ' << sound.rounds << ' ' << sound.roundFrames;
            }
            file << '\n';
        }
        writeStrip(file, strip, engines[size_t(index)].get());
        std::ostringstream content;
        if (!engines[size_t(index)]->save(content, error, folder))
            return false;
        const auto text = content.str();
        file << "ENGINE " << text.size() << '\n' << text << '\n';
    }
    const auto arrangement = song();
    file << "SONG " << arrangement.songMode << ' ' << arrangement.loop << ' ' << arrangement.loopFirst << ' '
         << arrangement.loopLast << ' ' << arrangement.scene << ' ' << arrangement.section << ' ' << arrangement.grid << '\n';
    for (int index = 0; index < Scenes; ++index) {
        const auto& scene = arrangement.scenes[size_t(index)];
        if (!scene.used)
            continue;
        file << "SCENE " << index << ' ' << std::quoted(scene.name) << ' ' << scene.colour;
        for (const int pattern : scene.patterns)
            file << ' ' << pattern;
        file << '\n';
    }
    for (const auto& section : arrangement.sections)
        file << "SECTION " << section.scene << ' ' << section.bars << '\n';
    file << "END\n";
    file.close();
    if (!file) {
        error = "L'écriture du projet n'a pas pu être terminée.";
        return false;
    }
    std::filesystem::rename(temporary, destination, ignored);
    if (ignored) { // some systems do not replace a file
        std::filesystem::remove(destination, ignored);
        std::filesystem::rename(temporary, destination, ignored);
    }
    if (ignored) {
        error = "Le projet n'a pas pu être mis en place.";
        return false;
    }
    return true;
}
bool Rack::open(const std::string& path, std::string& error, std::vector<std::string>& warnings,
                bool& imported, const std::string& sampleRoot) {
    warnings.clear();
    imported = false;
    for (auto& job : jobs)
        job.reset();
    const auto source = std::filesystem::u8path(path);
    std::error_code problem;
    const auto size = std::filesystem::file_size(source, problem);
    if (problem || size > uintmax_t(512) * 1024 * 1024) {
        error = "Projet introuvable ou trop volumineux.";
        return false;
    }
    std::string text;
    {
        std::ifstream file(source, std::ios::binary);
        text.resize(size_t(size));
        if (!file.read(text.data(), std::streamsize(size))) {
            error = "Projet illisible.";
            return false;
        }
    }
    // A tool rewrote the line endings: a project never holds this character itself.
    if (const auto line = text.find('\n'); line != std::string::npos && line > 0 && text[line - 1] == '\r')
        text.erase(std::remove(text.begin(), text.end(), '\r'), text.end());
    if (text.rfind("KICKLAB", 0) == 0) {
        imported = true;
        return openLegacy(path, text, error, warnings, sampleRoot);
    }
    const auto folder = std::filesystem::absolute(source, problem).parent_path().u8string();
    std::istringstream file(text);
    std::string tag;
    int version = 0, count = 0;
    if (!(file >> tag >> version) || tag != "LABSONE") {
        error = "Ce fichier n'est pas un projet LABS ONE.";
        return false;
    }
    if (version > 4) {
        error = "Ce projet vient d'une version plus récente de LABS ONE.";
        return false;
    }
    error = "Projet LABS ONE incomplet.";
    if (version < 1 || !(file >> tag >> count) || tag != "TRACKS" || count < 1 || count > Tracks)
        return false;
    std::array<std::unique_ptr<Engine>, Tracks> newEngines;
    std::array<std::unique_ptr<Strip>, Tracks> newStrips;
    std::string conductorText, conductorRecords;
    for (auto& strip : newStrips)
        strip = std::make_unique<Strip>();
    for (int entry = 0; entry < count; ++entry) {
        int index = -1, instrument = 0, slots = 0;
        TrackSettings track;
        if (!(file >> tag >> index >> instrument >> std::quoted(track.name) >> track.level >> track.pan >>
              track.mute >> track.solo) ||
            tag != "TRACK" || index < 0 || index >= Tracks || newStrips[size_t(index)]->settings.used ||
            instrument < 0 || instrument >= int(Instrument::Count) || track.name.size() > 128 ||
            !std::isfinite(track.level) || track.level < 0. || track.level > MaxLevel ||
            !std::isfinite(track.pan) || track.pan < -1. || track.pan > 1.)
            return false;
        track.used = true;
        track.instrument = Instrument(instrument);
        auto& strip = *newStrips[size_t(index)];
        if (version >= 3) {
            file.get();
            strip.settings = track;
            // Frozen sounds, when their files are still there.
            const auto here = file.tellg();
            std::string line;
            std::getline(file, line);
            std::istringstream row(line);
            auto frozen = std::make_shared<FrozenSound>();
            bool whole = false;
            if (row >> tag && tag == "FROZEN" && row >> frozen->tempo) {
                whole = true;
                auto sounds = source;
                sounds += ".gel";
                for (int pattern = 0, rounds = 0; whole && row >> pattern >> rounds;) {
                    double frames = 0.;
                    if (!(row >> frames) || pattern < 0 || pattern >= Sequences || rounds < 1 || !(frames > 0.))
                        return false;
                    auto& sound = frozen->patterns[size_t(pattern)];
                    sound.rounds = rounds;
                    sound.roundFrames = frames;
                    whole = readSound(sounds / (std::string(1, char('A' + index)) + std::to_string(pattern + 1) + ".wav"),
                                      sound.audio);
                }
                if (!whole)
                    warnings.push_back("Le son gelé de la piste " + std::string(1, char('A' + index)) +
                                       " manque : elle revient dégelée.");
            } else
                file.seekg(here);
            strip.settings.frozen = whole;
            if (whole)
                strip.frozen = frozen;
            std::string problem;
            const auto before = file.tellg();
            if (!readStrip(file, line, strip, nullptr, problem)) {
                error = problem;
                return false;
            }
            size_t length = 0;
            std::istringstream(line) >> tag >> length;
            const auto start = size_t(file.tellg());
            if (tag != "ENGINE" || length > text.size() - start)
                return false;
            auto content = text.substr(start, length);
            auto records = text.substr(size_t(before), start - size_t(before));
            file.seekg(std::streamoff(start + length));
            if (index == 0) {
                conductorText = std::move(content);
                conductorRecords = std::move(records);
            } else {
                auto created = std::make_unique<Engine>();
                std::istringstream stream(content), again(records);
                if (!created->open(stream, error, sampleRoot, folder) ||
                    !readStrip(again, line, strip, created.get(), error))
                    return false;
                created->follow(engines[0].get());
                created->setSynth(needsSynth(strip.settings));
                created->setSilent(strip.settings.frozen);
                newEngines[size_t(index)] = std::move(created);
            }
            if (!strip.settings.frozen)
                strip.describe();
            continue;
        }
        if (!(file >> tag >> slots) || tag != "MODULES" || slots != ModuleSlots)
            return false;
        for (auto& module : track.modules) {
            int type = 0, knobs = 0, wave = 0;
            if (!(file >> type >> module.model >> module.on >> knobs) || type < 0 ||
                type >= int(ModuleType::Count) || knobs != ModuleKnobs)
                return false;
            module.type = ModuleType(type);
            if (type && (module.model < 0 || module.model >= moduleModelCount(module.type)))
                return false;
            for (auto& knob : module.knobs)
                if (!(file >> knob) || !(knob >= 0. && knob <= 1.))
                    return false;
            if (!(file >> module.level >> wave >> module.rate >> module.depth >> module.target) ||
                !(module.level >= 0. && module.level <= 1.) || wave < 0 || wave >= int(MotionWave::Count) ||
                !(module.rate >= 0. && module.rate <= 1.) || !(module.depth >= -1. && module.depth <= 1.) ||
                module.target < 0 || module.target >= ModuleKnobs)
                return false;
            module.wave = MotionWave(wave);
        }
        if (track.instrument == Instrument::Modular) {
            int sound = 0, knobs = 0;
            if (!(file >> tag >> sound >> knobs) || tag != "SYNTH" || sound < 0 || sound >= synthSoundCount() ||
                knobs < 0 || knobs > SynthKnobs)
                return false;
            track.synth = makeSynth(sound);
            for (int i = 0; i < knobs; ++i)
                if (!(file >> track.synth.knobs[size_t(i)]) ||
                    !(track.synth.knobs[size_t(i)] >= 0. && track.synth.knobs[size_t(i)] <= 1.))
                    return false;
        }
        size_t length = 0;
        if (!(file >> tag >> length) || tag != "ENGINE" || file.get() != '\n')
            return false;
        const auto start = size_t(file.tellg());
        if (length > text.size() - start)
            return false;
        auto content = text.substr(start, length);
        file.seekg(std::streamoff(start + length));
        if (index == 0)
            conductorText = std::move(content);
        else {
            auto created = std::make_unique<Engine>();
            std::istringstream stream(content);
            if (!created->open(stream, error, sampleRoot, folder))
                return false;
            created->follow(engines[0].get());
            created->setSynth(needsSynth(track));
            newEngines[size_t(index)] = std::move(created);
        }
        strip.settings = track;
        strip.rebuild();
    }
    SongData arrangement;
    arrangement.sections.reserve(MaxSections);
    while (file >> tag && version >= 4 && tag != "END") {
        if (tag == "SONG") {
            auto& a = arrangement;
            if (!(file >> a.songMode >> a.loop >> a.loopFirst >> a.loopLast >> a.scene >> a.section >> a.grid) ||
                a.scene < 0 || a.scene >= Scenes || a.section < 0 || a.section >= MaxSections || !(a.grid >= -1. && a.grid <= 64.))
                return false;
        } else if (tag == "SCENE") {
            int index = -1;
            SceneData scene;
            if (!(file >> index >> std::quoted(scene.name) >> scene.colour) || index < 0 || index >= Scenes)
                return false;
            for (int& pattern : scene.patterns)
                if (!(file >> pattern) || pattern < NoPattern || pattern >= Sequences)
                    return false;
            scene.used = true;
            arrangement.scenes[size_t(index)] = scene;
        } else if (tag == "SECTION") {
            SectionData section;
            if (!(file >> section.scene >> section.bars) || section.scene < 0 || section.scene >= Scenes ||
                section.bars < 0 || section.bars > 256 || arrangement.sections.size() >= size_t(MaxSections))
                return false;
            arrangement.sections.push_back(section);
        } else
            return false;
    }
    if (tag != "END" || conductorText.empty())
        return false;
    engines[0]->stop();
    std::istringstream stream(conductorText);
    if (!engines[0]->open(stream, error, sampleRoot, folder))
        return false;
    {
        std::istringstream records(conductorRecords);
        std::string line;
        if (!readStrip(records, line, *newStrips[0], engines[0].get(), error))
            return false;
    }
    engines[0]->setSynth(needsSynth(newStrips[0]->settings));
    engines[0]->setSilent(newStrips[0]->settings.frozen);
    error.clear();
    {
        std::lock_guard<std::mutex> lock(mutex);
        for (int track = 1; track < Tracks; ++track)
            engines[size_t(track)].swap(newEngines[size_t(track)]);
        strips.swap(newStrips);
        linkNeighbours();
        take.reset();
        queuedScene = queuedSection = -1;
        queuedPatterns.fill(SamePattern);
        turn.on = false;
        if (version >= 4) {
            std::swap(timeline, arrangement);
            timeline.scenes[size_t(timeline.scene)].used = true;
        }
    }
    if (version >= 4)
        applyScene();
    else
        songFromOldProject();
    for (int track = 0; track < Tracks; ++track)
        if (const auto shown = this->track(track); shown.loop.on && !strips[size_t(track)]->loop)
            warnings.push_back("Le son du bounce de la piste " + std::string(1, char('A' + track)) + " manque : " + shown.loop.file);
    return true;
}


// Recipes ------------------------------------------------------------------------
bool Rack::saveRecipe(int track, const std::string& path, std::string& error) {
    if (track < 0 || track >= Tracks || !engines[size_t(track)])
        return false;
    auto& strip = *strips[size_t(track)];
    const auto settings = this->track(track);
    if (settings.source.id.empty()) {
        error = "Une recette garde un synthé et ses effets : cette piste n'a pas de synthé.";
        return false;
    }
    std::ofstream file(std::filesystem::u8path(path), std::ios::binary | std::ios::trunc);
    file << std::setprecision(17) << "LABSRECIPE 1\nNAME " << std::quoted(settings.name) << '\n';
    writeStrip(file, strip, nullptr);
    file << "END\n";
    file.close();
    if (!file)
        error = "La recette n'a pas pu être écrite.";
    return bool(file);
}
int Rack::openRecipe(const std::string& path, int track, std::string& error) {
    std::ifstream file(std::filesystem::u8path(path), std::ios::binary);
    std::string line, name;
    if (!std::getline(file, line) || line != "LABSRECIPE 1" || !std::getline(file, line)) {
        error = "Ce fichier n'est pas une recette LABS ONE.";
        return -1;
    }
    std::istringstream(line.substr(std::min<size_t>(5, line.size()))) >> std::quoted(name);
    auto fresh = std::make_unique<Strip>();
    if (!readStrip(file, line, *fresh, nullptr, error))
        return -1;
    if (!fresh->source) {
        error = "Cette recette est vide.";
        return -1;
    }
    if (track < 0)
        track = addTrack(Instrument::Sampler, error);
    if (track < 0 || track >= Tracks || !engines[size_t(track)])
        return -1;
    if (strips[size_t(track)]->settings.frozen) {
        error = "Dégèle la piste avant de poser une recette.";
        return -1;
    }
    if (strips[size_t(track)]->settings.instrument == Instrument::DrumKit)
        engines[size_t(track)]->setSamplerDefaults();
    engines[size_t(track)]->setSynth(true);
    // The locks belong to steps of another song.
    for (auto& list : fresh->motion.locks)
        list.clear();
    std::lock_guard<std::mutex> lock(mutex);
    auto& strip = *strips[size_t(track)];
    strip.settings.instrument = fresh->settings.source.id == LightModularId ? Instrument::Modular : Instrument::Cartridge;
    strip.settings.name = name.empty() ? fresh->settings.source.name : name;
    strip.settings.trim = fresh->settings.trim;
    strip.source.swap(fresh->source);
    strip.chain.swap(fresh->chain);
    std::swap(strip.motion, fresh->motion);
    strip.describe();
    return track;
}

// LABS ONE 0.9 and older wrote "KICKLAB 21" to "KICKLAB 28" with sections that
// KICK does not know. Their common part is the format 20 of KICK.
namespace {
struct OldNote {
    int step = 0, note = 0;
    StepEvent event;
};
struct OldLane {
    std::string name;
    double level = 1.;
    int group = 0;
    std::array<int, Groups> bars{}, swing{};
    std::array<std::vector<OldNote>, Groups> notes;
};
size_t section(const std::string& text, const char* name) {
    return text.find(std::string("\n") + name + ' ');
}
// Versions 25 and later add a fade and a flag to each event, and long notes.
std::string shortEvents(const std::string& line, int leading) {
    std::istringstream in(line);
    std::ostringstream out;
    std::string word;
    for (int i = 0; i < leading && in >> word; ++i)
        out << (i ? " " : "") << word;
    int velocity, probability, ratchet, length, fade, timed;
    while (in >> velocity >> probability >> ratchet >> length >> fade >> timed)
        out << ' ' << velocity << ' ' << probability << ' ' << ratchet << ' ' << std::clamp(length, 1, 16);
    return out.str();
}
std::string commonPart(const std::string& text, int version, size_t extras, size_t song) {
    const auto line = text.find('\n');
    std::string common = "KICKLAB 20" + text.substr(line, extras + 1 - line);
    const auto end = section(text, "SYNTH_TRACKS");
    common += text.substr(song + 1, end == std::string::npos ? std::string::npos : end - song);
    if (version < 25)
        return common;
    std::istringstream in(common);
    std::ostringstream out;
    bool harmony = false;
    for (std::string row; std::getline(in, row);) {
        if (row.rfind("DEVT ", 0) == 0)
            row = shortEvents(row, 2);
        else if (row.rfind("MEVT", 0) == 0)
            row = shortEvents(row, 1);
        else if (row == "HARMONY")
            harmony = true;
        else if (harmony && !row.empty() && (row[0] < '0' || row[0] > '9'))
            harmony = false;
        else if (harmony && row.find(' ') != std::string::npos)
            row = shortEvents(row, 2);
        out << row << '\n';
    }
    return out.str();
}
} // namespace

bool Rack::openLegacy(const std::string& path, const std::string& text, std::string& error,
                      std::vector<std::string>& warnings, const std::string& sampleRoot) {
    std::error_code ignored;
    const auto folder =
        std::filesystem::absolute(std::filesystem::u8path(path), ignored).parent_path().u8string();
    int version = 0;
    {
        std::string tag;
        std::istringstream(text) >> tag >> version;
    }
    const auto tones = section(text, "TONES");
    const auto song = text.rfind("\nSONG ");
    const bool labs = version >= 21 && version <= 28 && tones != std::string::npos &&
                      song != std::string::npos && song > tones;
    double firstLevel = 1.;
    std::vector<OldLane> lanes;
    std::string content = labs ? commonPart(text, version, tones, song) : text;
    if (labs) {
        // Pads that held a synth: their notes become a track of their own.
        std::vector<int> tonePads;
        for (size_t at = section(text, "TONE"); at != std::string::npos && at < song;
             at = text.find("\nTONE ", at + 1)) {
            std::string tag;
            int program = 0, pad = 0;
            std::istringstream row(text.substr(at + 1, 64));
            if (row >> tag >> program >> pad && pad >= 0 && pad < Pads &&
                std::find(tonePads.begin(), tonePads.end(), pad) == tonePads.end())
                tonePads.push_back(pad);
        }
        const auto lanesAt = section(text, "SYNTH_TRACKS");
        if (lanesAt != std::string::npos) {
            std::istringstream in(text.substr(lanesAt + 1));
            std::string tag;
            std::array<double, 4> levels{1., 1., 1., 1.};
            in >> tag >> levels[0] >> levels[1] >> levels[2] >> levels[3];
            firstLevel = std::sqrt(std::clamp(levels[0], 0., 1.));
            for (int index = 0; index < 3 && in >> tag && tag == "LANE"; ++index) {
                bool present = false, hasTone = false;
                if (!(in >> present) || !present)
                    continue;
                OldLane lane;
                lane.name = "Tone " + std::to_string(index + 2);
                lane.level = std::sqrt(std::clamp(levels[size_t(index) + 1], 0., 1.));
                in >> lane.group >> hasTone;
                for (int group = 0; group < Groups; ++group) {
                    while (in >> tag && tag != "RIFF") {
                    }
                    int count = 0;
                    if (!(in >> lane.bars[size_t(group)] >> lane.swing[size_t(group)] >> count))
                        break;
                    for (int i = 0; i < count; ++i) {
                        OldNote note;
                        int fade = 0;
                        if (!(in >> note.step >> note.note >> note.event.velocity >> note.event.length >> fade >>
                              note.event.probability >> note.event.ratchet))
                            break;
                        lane.notes[size_t(group)].push_back(note);
                    }
                }
                lanes.push_back(std::move(lane));
            }
        }
        const auto pitches = section(text, "PADPITCHES");
        if (pitches != std::string::npos) {
            std::istringstream in(text.substr(pitches + 1, song - pitches));
            std::string tag;
            int count = 0;
            in >> tag >> count;
            std::array<OldLane, Pads> pads;
            for (int i = 0; i < count; ++i) {
                int sequence = 0, pad = 0;
                OldNote note;
                if (!(in >> sequence >> pad >> note.step >> note.note))
                    break;
                if (sequence >= 0 && sequence < Groups && pad >= 0 && pad < Pads)
                    pads[size_t(pad)].notes[size_t(sequence)].push_back(note);
            }
            for (int pad : tonePads) {
                auto& lane = pads[size_t(pad)];
                if (std::all_of(lane.notes.begin(), lane.notes.end(),
                                [](const auto& notes) { return notes.empty(); }))
                    continue;
                lane.name = "Tone pad " + std::to_string(pad + 1);
                lanes.push_back(std::move(lane));
            }
        }
        if (!tonePads.empty() || !lanes.empty())
            warnings.push_back(
                "Les synthés de ce projet ont changé de moteur : leurs notes sont jouées par des pistes MODULAR, "
                "avec un son de départ. BROWSER en choisit un autre.");
        warnings.push_back("Ton ancien fichier n'est pas modifié. Enregistre pour créer un nouveau projet.");
    }
    engines[0]->stop();
    std::istringstream stream(content);
    if (!engines[0]->open(stream, error, sampleRoot, folder))
        return false;
    engines[0]->setSynth(false);
    // The conductor is loaded: the other tracks are replaced.
    std::array<std::unique_ptr<Engine>, Tracks> oldEngines;
    std::array<std::unique_ptr<Strip>, Tracks> newStrips;
    for (auto& strip : newStrips)
        strip = std::make_unique<Strip>();
    auto& first = newStrips[0]->settings;
    first.used = true;
    first.name = instrumentName(Instrument::DrumKit);
    first.level = firstLevel;
    {
        std::lock_guard<std::mutex> lock(mutex);
        for (int track = 1; track < Tracks; ++track)
            engines[size_t(track)].swap(oldEngines[size_t(track)]);
        strips.swap(newStrips);
        linkNeighbours();
    }
    engines[0]->setSilent(false);
    const auto before = engines[0]->snapshot();
    for (const auto& lane : lanes) {
        std::string problem;
        const int track = addTrack(Instrument::Modular, problem);
        if (track < 0) {
            warnings.push_back("Plus de huit pistes : « " + lane.name + " » n'a pas été reprise.");
            continue;
        }
        setName(track, lane.name);
        setLevel(track, lane.level);
        for (int group = 0; group < Groups; ++group) {
            const bool own = lane.bars[size_t(group)] > 0;
            const auto& pattern = before.sequences[size_t(group)];
            engines[size_t(track)]->setPatternSettings(group, own ? lane.bars[size_t(group)] : pattern.bars,
                                                       own ? lane.swing[size_t(group)] : pattern.swing);
            for (const auto& note : lane.notes[size_t(group)]) {
                auto event = note.event;
                event.length = std::clamp(event.length, 1, 16);
                event.velocity = std::clamp(event.velocity, 1, 127);
                event.probability = std::clamp(event.probability, 0, 100);
                event.ratchet = std::clamp(event.ratchet, 1, 8);
                engines[size_t(track)]->addMelodyNote(group, note.step, note.note, event);
            }
        }
        engines[size_t(track)]->setGroup(lane.group ? lane.group : before.group);
    }
    songFromOldProject();
    return true;
}
#include "rack_song.inc"
} // namespace lab
