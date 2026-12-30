// SPDX-License-Identifier: AGPL-3.0-or-later
// A device is one thing of a chain: the instrument of a track or one of its
// effects. Whatever it comes from (a cartridge, the catalogue of KICK, a module
// of LABS ONE), it shows pages of eight knobs, sounds, and it can be driven by
// the steps, the curves and the LFO of its track.
#pragma once

#include "engine.hpp"
#include "modules.hpp"
#include "synth.hpp"
#include <atomic>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace lab {

constexpr int PageKnobs = 8;
// The same numbers as in cartridge_abi.h.
enum class Picture {
    Wave,
    Envelope,
    Filter,
    Lfo,
    Grain,
    Delay,
    Space,
    Drive,
    Macro,
    Eq
};
struct DevicePage {
    std::string section, name;
    int sectionIndex = 0;
    Picture picture = Picture::Wave;
    std::array<int, PageKnobs> parameters{-1, -1, -1, -1, -1, -1, -1, -1};
    std::array<std::string, PageKnobs> labels;
};
struct DeviceSound {
    std::string name, family;
};
// An entry of the shelves. `id` is written in projects.
struct DeviceInfo {
    std::string id, name, family, text, shelf;
    bool instrument = false;
    int sounds = 0;
};

class Device {
public:
    virtual ~Device() = default;
    Device(const Device&) = delete;
    Device& operator=(const Device&) = delete;

    const DeviceInfo& info() const { return description; }
    int uid() const { return number; } // of this very instance, for the curves and the locks
    void setUid(int uid) { number = uid; }

    // Knobs. Values are 0..1. These functions belong to the interface.
    virtual int parameters() const = 0;
    virtual std::string parameterId(int index) const = 0;
    virtual std::string parameterName(int index) const = 0;
    virtual int steps(int /*index*/) const { return 0; } // 0: continuous
    virtual double initial(int /*index*/) const { return 0.; }
    virtual std::string text(int index, double value) const = 0;
    int find(const std::string& id) const;
    double get(int index);
    void set(int index, double value);
    // One detent. Lists move by one entry.
    void turn(int index, int detents, bool fine);
    const std::vector<DevicePage>& pages() const { return book; }
    // Bricks or another oscillator can change the pages.
    virtual bool refreshPages() { return false; }

    virtual int sounds() const { return 0; }
    virtual DeviceSound sound(int /*index*/) const { return {}; }
    // Loads a sound and returns its trim in decibels.
    virtual double load(int /*index*/) { return 0.; }
    std::atomic<int> currentSound{-1};

    virtual int bricks() const { return 0; }
    virtual DeviceSound brick(int /*index*/) const { return {}; }
    virtual bool place(int /*section*/, int /*brick*/) { return false; }
    virtual bool move(int /*section*/, int /*way*/) { return false; }

    // Everything that the projects need, as text without spaces.
    virtual std::string save() = 0;
    virtual bool restore(const std::string& state) = 0;

    std::atomic<bool> on{true};

    // Audio thread. Adds nothing: an instrument fills the block, an effect changes it.
    void render(float* audio, const SynthNote* notes, int count, const ModuleClock& clock);
    // The values that the motion of the track gives to this block.
    void beginDrive();
    void drive(int index, double value);
    void endDrive();
    virtual int voices() const { return 0; }
    // Before a silence that lasts, or a new start.
    void wake() { quietBlocks = 0; }

protected:
    explicit Device(DeviceInfo info) : description(std::move(info)) { held.reserve(96); }
    virtual double readValue(int index) const = 0;
    virtual void writeValue(int index, double value) = 0;
    virtual void process(float* audio, const SynthNote* notes, int count, const ModuleClock& clock) = 0;
    // Runs `job` with the values of the knobs, without the motion.
    void atRest(const std::function<void()>& job);
    std::vector<DevicePage> book;

private:
    struct Held {
        int parameter;
        double base, value;
        bool used;
    };
    const DeviceInfo description;
    std::mutex gate; // the values, between the interface and the audio thread
    std::vector<Held> held;
    bool resting = false;
    int number = 0;
    int quietBlocks = 0, heldNotes = 0;
};

// Everything that can be put on a track.
class Catalogue {
public:
    static Catalogue& get();
    // Reads the list of the cartridges of a folder. Nothing is loaded yet.
    void open(const std::string& folder);
    const std::vector<DeviceInfo>& all() const { return entries; }
    const DeviceInfo* find(const std::string& id) const;
    std::vector<const DeviceInfo*> instruments() const;
    std::vector<std::string> shelves() const;
    std::vector<const DeviceInfo*> effects(const std::string& shelf) const;
    std::vector<std::string> families() const;
    std::shared_ptr<Device> make(const std::string& id, std::string& error);
    // Decibels that bring a factory sound to the common level.
    double trim(const std::string& id, int sound) const;
    // Every library waits for its message thread. No device may be left.
    void close();

private:
    Catalogue();
    struct Library;
    std::vector<DeviceInfo> entries;
    std::map<std::string, std::string> files; // id: file of the library
    std::map<std::string, std::shared_ptr<Library>> libraries;
    std::map<std::string, std::vector<double>> trims;
    std::string folder;
    friend class CartridgeDevice;
};

// The modules and the light MODULAR of LABS ONE 0.10 and 0.11, seen as devices.
class ModuleDevice;
class SynthDevice;
std::shared_ptr<Device> makeModuleDevice(const ModuleSettings& settings);
std::shared_ptr<Device> makeSynthDevice(const SynthSettings& settings);
bool readModule(Device& device, ModuleSettings& settings); // false: another kind of device
bool writeModule(Device& device, const ModuleSettings& settings);
bool readSynth(Device& device, SynthSettings& settings);
bool writeSynth(Device& device, const SynthSettings& settings);
constexpr const char* LightModularId = "modular.leger";

std::string encodeState(const void* data, size_t size);
bool decodeState(const std::string& text, std::vector<char>& data);

} // namespace lab
