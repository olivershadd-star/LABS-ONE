// SPDX-License-Identifier: AGPL-3.0-or-later
// Modules of LABS ONE: the effects chained after an instrument.
#pragma once

#include <array>
#include <memory>
#include <string>

namespace lab {

constexpr int ModuleSlots = 6;
constexpr int ModuleKnobs = 8;

// Append only: these numbers are written in projects.
enum class ModuleType {
    None,
    Filter,
    Drive,
    Eq,
    Delay,
    Reverb,
    Chorus,
    Body,
    Granular,
    RingMod,
    Crusher,
    Fm,
    Count
};
enum class ModuleFamily {
    Character,
    Treatment
};
enum class MotionWave {
    Off,
    Sine,
    Triangle,
    Saw,
    Square,
    Random,
    Envelope,
    Count
};

struct ModuleSettings {
    ModuleType type = ModuleType::None;
    int model = 0;
    bool on = true;
    std::array<double, ModuleKnobs> knobs{}; // 0..1
    double level = .5;                       // 0..1, -24..+24 dB
    MotionWave wave = MotionWave::Off;
    double rate = .5;
    double depth = 0.; // -1..1
    int target = 0;
};

struct ModuleClock {
    double tempo = 120., quarters = 0.;
    bool playing = false;
};

const char* moduleTypeName(ModuleType type);
ModuleFamily moduleFamily(ModuleType type);
int moduleModelCount(ModuleType type);
const char* moduleModelName(ModuleType type, int model);
const char* moduleModelOrigin(ModuleType type, int model);
// Empty name: the knob does nothing for this model.
const char* moduleKnobName(ModuleType type, int model, int knob);
std::string moduleKnobText(ModuleType type, int model, int knob, double value);
double moduleKnobDefault(ModuleType type, int model, int knob);
// One detent of an encoder. Lists move by one entry.
double moduleKnobStep(ModuleType type, int model, int knob);
const char* motionWaveName(MotionWave wave);
std::string motionRateText(MotionWave wave, double rate);
double motionRateStep(MotionWave wave);
ModuleSettings makeModule(ModuleType type, int model = 0);

class ModuleDsp {
public:
    virtual ~ModuleDsp() = default;
    // One block of interleaved stereo. `settings` has the same type and model
    // as the settings the module was made with.
    virtual void process(float* audio, const ModuleSettings& settings, const ModuleClock& clock) = 0;
};
std::unique_ptr<ModuleDsp> makeModuleDsp(const ModuleSettings& settings);

} // namespace lab
