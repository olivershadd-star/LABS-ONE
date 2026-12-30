// SPDX-License-Identifier: AGPL-3.0-or-later
// What moves the knobs of a track by itself: a value held by one step (KINETAKT),
// eight curves (Curve Editor), one LFO, and two scenes with a crossfader.
#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace lab {

constexpr int CurveLanes = 8, MotionScenes = 8, TrackMacros = 8, MacroWays = 8, CurvePoints = 256, MaxStepLocks = 2048;
// Devices have positive numbers. These are the other places that can move.
constexpr int StripTarget = 0, PadTarget = 1000; // PadTarget + pad; parameter: PadLockParameter
constexpr int NoTarget = -1;

struct MotionTarget {
    int device = NoTarget, parameter = -1;
    bool operator==(const MotionTarget& other) const {
        return device == other.device && parameter == other.parameter;
    }
    explicit operator bool() const { return device != NoTarget && parameter >= 0; }
};
struct StepLock {
    int step = 0;
    MotionTarget target;
    double value = 0.;
    bool slide = false; // goes on to the next lock of the same knob
};
using CurveData = std::array<float, CurvePoints>;
struct Curve {
    MotionTarget target;
    bool on = true, locked = false;
    double bars = 4., low = 0., high = 1., depth = 1., offset = 0., smooth = 10.; // smooth in ms
    std::shared_ptr<const CurveData> data;
    std::string words; // the description, when it was made of words
};
enum class LfoWave {
    Sine,
    Triangle,
    Up,
    Down,
    Square,
    Random,
    Count
};
enum class LfoMode {
    Free,
    Note,
    Once,
    Count
};
constexpr int LfoSpeeds = 10;
struct TrackLfo {
    MotionTarget target;
    LfoWave wave = LfoWave::Sine;
    LfoMode mode = LfoMode::Free;
    int speed = 5;
    double depth = 0.; // -1..1
};
struct SceneValue {
    MotionTarget target;
    double value = 0.;
};
struct MotionScene {
    std::vector<SceneValue> values;
};
// One knob that moves several settings of the track, each in its own range.
struct TrackMacro {
    std::string name;
    double value = 0.;
    struct Way {
        MotionTarget target;
        double low = 0., high = 1.;
    };
    std::vector<Way> ways;
};
struct TrackMotion {
    std::array<std::vector<StepLock>, 16> locks; // one list for each pattern
    std::array<Curve, CurveLanes> curves;
    TrackLfo lfo;
    std::array<MotionScene, MotionScenes> scenes;
    int sceneA = 0, sceneB = 1;
    double blend = 0.;
    std::array<TrackMacro, TrackMacros> macros;
    bool empty() const;
};

// Curves -----------------------------------------------------------------------
constexpr int CurveShapes = 16;
const char* curveShapeName(int shape);
CurveData curveShape(int shape);
// A movement that stays close to the curve.
CurveData varyCurve(const CurveData& curve, double amount, uint32_t seed);
CurveData smoothCurve(const CurveData& curve, double amount);
// One of the sixteen points of the page; its neighbours follow with straight lines.
void setCurvePoint(CurveData& curve, int point, double value);
double curveAt(const CurveData& curve, double phase);
// The words of Curve Editor, one for each pad.
constexpr int CurveWords = 12;
const char* curveWord(int word);
// Reads a list of words: "Ouvre Lent Oscille Rapide". False: nothing to draw.
bool curveFromWords(const std::string& words, CurveData& curve);

double lfoSteps(int speed); // length of one cycle, in sixteenth notes
const char* lfoSpeedName(int speed);
const char* lfoWaveName(LfoWave wave);
const char* lfoModeName(LfoMode mode);
double lfoValue(LfoWave wave, double phase, uint32_t cycle); // -1..1

} // namespace lab
