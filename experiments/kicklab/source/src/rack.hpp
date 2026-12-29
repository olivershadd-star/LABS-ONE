// SPDX-License-Identifier: AGPL-3.0-or-later
// LABS ONE: up to eight tracks. Each track is an instrument, a chain of
// modules and a strip of the mixer. Track 1 conducts the transport, the Song
// and the master.
#pragma once

#include "engine.hpp"
#include "modules.hpp"
#include "synth.hpp"
#include "workers.hpp"
#include <memory>
#include <mutex>
#include <vector>

namespace lab {

constexpr int Tracks = 8;

// Append only: these numbers are written in projects.
enum class Instrument {
    DrumKit,
    Sampler,
    Modular,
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
    SynthSettings synth; // of a MODULAR track
};

struct TrackStatus {
    float peak = 0.f;
    int permille = 0; // share of one processor core
    int sequence = 0, step = -1, playBar = 0, bars = 1, queued = -1;
    int voices = 0; // of a MODULAR track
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
    int addTrack(Instrument instrument, std::string& error);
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

    std::array<TrackSettings, Tracks> settings();
    TrackSettings track(int index);
    std::array<TrackStatus, Tracks> status();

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
    void processStrip(int track, float* audio, const ModuleClock& clock, bool audible);
    bool openLegacy(const std::string& path, const std::string& text, std::string& error,
                    std::vector<std::string>& warnings, const std::string& sampleRoot);

    std::array<std::unique_ptr<Engine>, Tracks> engines;
    std::array<std::unique_ptr<Strip>, Tracks> strips;
    std::unique_ptr<Workers> workers;
    std::mutex mutex; // settings, processors and follower engines
    bool wasPlaying = false, wasSong = false;
    double origin = 0., lastQuarters = 0.;
    int songSequence = -1;
};
} // namespace lab
