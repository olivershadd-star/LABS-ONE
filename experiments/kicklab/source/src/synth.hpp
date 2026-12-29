// SPDX-License-Identifier: AGPL-3.0-or-later
// The MODULAR instrument: the voices of the plugin, played by a track.
#pragma once

#include "modules.hpp"
#include <array>
#include <memory>
#include <string>

namespace lab {

struct SynthNote;
constexpr int SynthPages = 3, SynthPageKnobs = 8, SynthKnobs = SynthPages * SynthPageKnobs;
constexpr int SynthVoices = 6;

// `sound` and the order of the knobs are written in projects: append only.
struct SynthSettings {
    int sound = 0;
    std::array<double, SynthKnobs> knobs{}; // 0..1
    bool operator==(const SynthSettings& other) const { return sound == other.sound && knobs == other.knobs; }
};

int synthSoundCount();
const char* synthSoundName(int sound);
const char* synthSoundFamily(int sound);
const char* synthSoundText(int sound);
const char* synthPageName(int page);
SynthSettings makeSynth(int sound);
// Empty name: the knob does nothing for this sound.
std::string synthKnobName(const SynthSettings& settings, int knob);
std::string synthKnobText(const SynthSettings& settings, int knob);
// One detent of an encoder. Lists move by one entry.
double synthKnobStep(const SynthSettings& settings, int knob);
void setSynthKnob(SynthSettings& settings, int knob, double value);

class SynthDsp {
public:
    virtual ~SynthDsp() = default;
    // Adds one block of interleaved stereo to `audio`.
    virtual void render(float* audio, const SynthSettings& settings, const ModuleClock& clock,
                        const SynthNote* notes, int count) = 0;
    virtual int voices() const = 0;
};
std::unique_ptr<SynthDsp> makeSynthDsp();

} // namespace lab
