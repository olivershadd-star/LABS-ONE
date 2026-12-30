// SPDX-License-Identifier: AGPL-3.0-or-later
// LABS ONE: up to eight tracks. Each track is an instrument, a chain of
// modules and a strip of the mixer. Track 1 conducts the transport, the Song
// and the master.
#pragma once

#include "device.hpp"
#include "engine.hpp"
#include "modules.hpp"
#include "motion.hpp"
#include "synth.hpp"
#include "workers.hpp"
#include <atomic>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

namespace lab {

constexpr int Tracks = 8;
constexpr int ChainSlots = 8; // effects after the instrument

// Append only: these numbers are written in projects.
enum class Instrument {
    DrumKit,
    Sampler,
    Modular,
    Cartridge,
    Count
};
const char* instrumentName(Instrument instrument);
// The pads play the notes of a scale, not sixteen different sounds.
inline bool playsNotes(Instrument instrument) {
    return instrument != Instrument::DrumKit;
}

struct TrackSettings {
    bool used = false;
    Instrument instrument = Instrument::DrumKit;
    std::string name;
    double level = 1., pan = 0.; // level 0..1.25 so that +2 dB stays possible
    bool mute = false, solo = false;
    std::array<ModuleSettings, ModuleSlots> modules{};
    SynthSettings synth; // of a light MODULAR track
    // What the chain holds, also while the track is frozen.
    struct Place {
        std::string id, name;
        int uid = 0;
        bool on = true;
    };
    Place source; // the device of the instrument, empty for the drums and the sampler
    std::array<Place, ChainSlots> chain;
    double trim = 0.;  // decibels, to bring the sound to the common level
    double speed = 1.; // of the patterns; the first track conducts and stays at 1
    bool frozen = false;
    int freezeRounds = 0; // 0: as many as the conditions need
};
enum class FreezeState {
    Live,
    Working,
    Frozen
};

struct TrackStatus {
    float peak = 0.f;
    int permille = 0; // share of one processor core
    int sequence = 0, step = -1, playBar = 0, bars = 1, queued = -1;
    int voices = 0; // of a synth
    FreezeState freeze = FreezeState::Live;
    int freezePercent = 0;
    bool freezeStale = false; // the tempo has changed since
    double phase = 0.;        // in the pattern, 0..1
    int loop = 0;
};
// One place that a knob, a curve or a lock can move.
struct TargetText {
    std::string device, parameter;
};

class Rack final : private MixHook {
public:
    Rack();
    ~Rack() override;
    Rack(const Rack&) = delete;
    Rack& operator=(const Rack&) = delete;

    // The engine of an unused track is the conductor.
    Engine& engine(int track);
    Engine& conductor() { return *engines[0]; }

    void render(float* interleaved) { engines[0]->render(interleaved); }

    // Returns the new track, or -1 when the eight tracks are used.
    int addTrack(Instrument instrument, std::string& error, int at = -1); // at: a free letter
    bool removeTrack(int track); // track 0 always stays
    void setInstrument(int track, Instrument instrument);
    void setSynth(int track, const SynthSettings& settings);
    // Threads that help the audio thread; as many as the computer has cores by default.
    void setHelpers(int count);
    int helpers();
    void setName(int track, const std::string& name);
    void setLevel(int track, double level);
    void setPan(int track, double pan);
    void setMute(int track, bool mute);
    void setSolo(int track, bool solo);
    bool setModule(int track, int slot, ModuleType type, int model, std::string& error);
    // Copies the knobs when the type and the model are those of the slot.
    void updateModule(int track, int slot, const ModuleSettings& settings);
    void moveModule(int track, int from, int to);
    void setGroupAll(int group);
    void reset();

    // Devices. `slot` is -1 for the instrument, then 0 to ChainSlots - 1.
    int addDeviceTrack(const std::string& id, std::string& error, int at = -1);
    bool setInstrumentDevice(int track, const std::string& id, std::string& error);
    std::shared_ptr<Device> device(int track, int slot);
    int chainLength(int track); // effects are kept side by side
    bool setDevice(int track, int slot, const std::string& id, std::string& error);
    bool removeDevice(int track, int slot);
    bool moveDevice(int track, int slot, int way);
    void switchDevice(int track, int slot);
    bool loadSound(int track, int slot, int sound);
    void setTrim(int track, double decibels);
    void setSpeed(int track, double speed);
    void setFreezeRounds(int track, int rounds);

    // Motion. The job runs with the audio thread waiting: keep it short.
    void editMotion(int track, const std::function<void(TrackMotion&)>& job);
    TrackMotion motion(int track);
    double targetBase(int track, MotionTarget target);
    void setTargetBase(int track, MotionTarget target, double value);
    // The touch strip: 0 bends the pitch (0..1, .5 at rest), 1 is the modulation.
    void setWheel(int track, int wheel, double position);
    void setMacro(int track, int index, double value);
    TargetText targetText(int track, MotionTarget target);
    std::string targetValue(int track, MotionTarget target, double value);

    // Freeze: the instrument and its chain become sound. Level, pan and mute stay
    // alive, and thaw() brings everything back.
    bool freeze(int track, std::string& error);
    bool thaw(int track, std::string& error);
    // From time to time, on the thread of the interface. Returns a message or nothing.
    std::string service();
    void waitForFreeze();

    // A recipe: the instrument, the chain, its curves and its locks, without the notes.
    bool saveRecipe(int track, const std::string& path, std::string& error);
    int openRecipe(const std::string& path, int track, std::string& error); // track -1: a new one

    std::array<TrackSettings, Tracks> settings();
    TrackSettings track(int index);
    std::array<TrackStatus, Tracks> status();
    double quarters() const { return place; } // of the conductor, since it started

    bool save(const std::string& path, std::string& error);
    // Reads LABS ONE projects of every version, and KICK projects.
    // `imported` tells that the file is not in the current format.
    bool open(const std::string& path, std::string& error, std::vector<std::string>& warnings,
              bool& imported, const std::string& sampleRoot = {});

private:
    struct Strip;
    void mix(float* interleaved, const MixContext& context) override;
    void stopped() override;
    void exportStarts() override;
    double longestPattern() override;
    struct Round;
    void renderTrack(int track, const Round& round);
    void processStrip(int track, float* audio, const ModuleClock& clock, bool audible, const PlayPosition& at,
                      const SynthNote* notes, int noteCount);
    static void applyMotion(Strip& strip, Engine& engine, const ModuleClock& clock, const PlayPosition& at, bool noteStarts);
    void linkNeighbours();
    int freeUid(const Strip& strip) const;
    bool playFrozen(Strip& strip, float* audio, const PlayPosition& at);
    struct FrozenSound;
    struct FreezeJob;
    static bool readStrip(std::istream& file, std::string& line, Strip& strip, Engine* engine, std::string& error);
    static void writeStrip(std::ostream& file, Strip& strip, Engine* engine);
    bool openLegacy(const std::string& path, const std::string& text, std::string& error,
                    std::vector<std::string>& warnings, const std::string& sampleRoot);

    std::array<std::unique_ptr<Engine>, Tracks> engines;
    std::array<std::unique_ptr<Strip>, Tracks> strips;
    std::unique_ptr<Workers> workers;
    std::array<std::unique_ptr<FreezeJob>, Tracks> jobs;
    std::array<double, Tracks> steadyTempo{};
    std::mutex mutex; // settings, processors and follower engines
    std::atomic<double> place{0.};
    bool wasPlaying = false, wasSong = false;
    double origin = 0., lastQuarters = 0.;
    int songSequence = -1;
};
} // namespace lab
