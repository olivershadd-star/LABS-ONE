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
#include <string>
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
    // A loop that plays with the transport instead of an instrument: a bounce.
    struct LoopPlace {
        bool on = false, live = false; // live: the construction plays again, the audio waits
        int source = -1, bars = 0;
        double tempo = 120.;
        std::string file;
    } loop;
    bool frozen = false; // asleep: only its sound, if any, is left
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

// Scenes and Song, as in Maschine ----------------------------------------------------
constexpr int Scenes = 64, MaxSections = 128;
constexpr int NoPattern = -1, SamePattern = -2;
struct SceneData {
    bool used = false;
    std::string name;
    int colour = 0;
    std::array<int, Tracks> patterns; // one for each letter
    SceneData() { patterns.fill(NoPattern); }
};
struct SectionData {
    int scene = 0;
    int bars = 0; // 0: as long as the scene
};
struct SongData {
    std::array<SceneData, Scenes> scenes;
    std::vector<SectionData> sections;
    int scene = 0, section = 0;
    bool songMode = false, loop = true;
    int loopFirst = 0, loopLast = 1 << 20;
    double grid = 4.; // quarter notes: where a change lands, 0 at once, below 0 the end of the scene
};
struct SongPlace {
    int queuedScene = -1, queuedSection = -1;
    std::array<int, Tracks> queuedPatterns;
    double position = 0., length = 4.; // quarter notes since the scene started
};
// The recorder: a bounce or a sample -----------------------------------------------------
constexpr int FromMaster = -1, FromInput = Tracks; // else the letter of a track
struct RecordOrder {
    enum Mode {
        Detect,
        Sync,
        Loop
    } mode = Detect;
    int source = FromMaster;
    int bars = 0;           // 0: until it is stopped
    double threshold = 0.;  // 0: at once
};
enum class RecordState {
    Idle,
    Waiting,
    Recording,
    Ready,
    Cancelled,
    Stopped,
    TempoChanged,
    Moved,
    Muted
};
struct RecordStatus {
    RecordState state = RecordState::Idle;
    bool bounce = false;
    double seconds = 0., wanted = 0.; // of audio
};
enum class BounceKind {
    Bounce, // the audio goes on a free letter
    Freeze, // and the construction sleeps
    Again   // the audio of the same letter is replaced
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

    // Scenes and Song. Whatever plays changes at the next line of the grid.
    SongData song();
    SongPlace songPlace();
    void editSong(const std::function<void(SongData&)>& job); // keep it short: the audio waits
    void chooseScene(int scene);     // an unused one becomes an empty scene
    void chooseSection(int section); // in Song
    void choosePattern(int track, int pattern); // NoPattern: the track rests in this scene
    void setSongMode(bool on);
    void play(bool on);  // a Song that ended starts again
    void halt();         // STOP: what waited for the grid is there at the next start
    void restartSong(); // back to the start of the scene, or of the loop of the Song
    // A pattern to write in: the one of the scene, else the first free one.
    int ensurePattern(int track);
    int freePattern(int track); // NoPattern: the sixteen are used
    double sceneQuarters(int scene);
    double sectionQuarters(int section);
    bool uniqueScene(int scene);
    void deleteScene(int scene);
    void copyScene(int from, int to);
    bool exportAudio(const std::string& path, bool song, std::string& error);
    void shareKits();
    // The instrument, its chain, its curves and its mix on another letter; its patterns too when `notes`.
    bool duplicateTrack(int from, int to, bool notes, std::string& error);

    // The recorder. One take at a time.
    void setFolders(const std::string& bounces, const std::string& takes);
    bool startBounce(int track, int bars, BounceKind kind, std::string& error); // Again: `track` holds the audio
    bool startTake(const RecordOrder& order, int track, int pad, std::string& error);
    void stopTake();   // a sync take ends at the next bar
    void cancelTake();
    RecordStatus recording();
    std::string lastTake() const { return lastFile; } // of the sampler
    // The construction of a bounce plays again, or its audio.
    bool resumeConstruction(int track, std::string& error);
    bool returnToAudio(int track, std::string& error);
    bool addLoop(const std::string& file, int bars, double tempo, int at, std::string& error);
    // The external input: stereo frames at 48 kHz, from the thread that captures.
    void feedInput(const float* interleaved, int frames);
    void setInput(int mode, bool monitor) { inputMode = mode, inputMonitor = monitor; } // 0 stereo, 1 left, 2 right
    float inputPeak(int source); // of a source of the recorder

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
    void prepare() override;
    void finished(float* interleaved) override;
    void renderTrack(int track, const Round& round);
    struct Take;
    struct LoopSound;
    void capture(Take& take, const float* audio, double quarters, double tempo, bool playing, bool moved, bool audible);
    static void playLoop(Strip& strip, float* audio, double quarters, double tempo, bool playing);
    void applyScene();
    std::string finishTake();
    std::string construction(int track, std::string& error);
    bool rebuildFrom(int track, const std::string& text, std::string& error);
    void sleepTrack(int track);
    int loopTrack(int at, std::string& error);
    void trackArrives(int track);
    void trackLeaves(int track);
    void songFromOldProject();
    void processStrip(int track, float* audio, const ModuleClock& clock, bool audible, const PlayPosition& at,
                      const SynthNote* notes, int noteCount, double quarters = 0., bool moved = false);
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
    std::array<double, Tracks> origins{}; // where the pattern of each track started
    double lastQuarters = 0.;
    int songSequence = -1;

    SongData timeline;
    double sceneStart = 0.;
    int queuedScene = -1, queuedSection = -1;
    std::array<int, Tracks> queuedPatterns;
    struct Turn { // of this block
        bool on = false, conductor = false;
        double at = 0.;
        std::array<int, Tracks> patterns;
    } turn;
    bool songOver = false;

    std::shared_ptr<Take> take;
    std::atomic<int> takeSource{-2};
    std::string bounceFolder, takeFolder, lastFile;
    std::vector<float> ring;
    std::atomic<uint64_t> ringWritten{0}, ringRead{0};
    std::atomic<int> inputMode{0};
    std::atomic<bool> inputMonitor{false};
    std::array<std::atomic<float>, Tracks + 2> sourcePeaks{};
    double blockTempo = 120.;
    bool blockPlaying = false, blockMoved = false;
    double blockQuarters = 0.;
};
} // namespace lab
