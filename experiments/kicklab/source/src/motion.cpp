// SPDX-License-Identifier: AGPL-3.0-or-later
#include "motion.hpp"
#include <algorithm>
#include <cmath>
#include <sstream>

namespace lab {
namespace {
constexpr double Turn = 6.283185307179586;
double unit(double value) {
    return std::clamp(value, 0., 1.);
}
double fold(double value) {
    return value - std::floor(value);
}
uint32_t scramble(uint32_t value) {
    value ^= value << 13;
    value ^= value >> 17;
    value ^= value << 5;
    return value;
}
double dice(uint32_t seed) {
    return scramble(scramble(seed * 2654435761u + 1u) + 77u) / 4294967295.;
}
const char* const Words[CurveWords] = {"Ouvre",  "Ferme", "Maintiens", "Oscille", "Scie",  "Rapide",
                                       "Lent",   "Sec",   "Léger",     "Ample",   "Doux", "Moitié"};
constexpr int Verbs = 5;
} // namespace

bool TrackMotion::empty() const {
    for (const auto& list : locks)
        if (!list.empty())
            return false;
    for (const auto& curve : curves)
        if (curve.data || curve.target)
            return false;
    for (const auto& scene : scenes)
        if (!scene.values.empty())
            return false;
    for (const auto& macro : macros)
        if (!macro.ways.empty())
            return false;
    return !lfo.target && lfo.depth == 0.;
}

const char* curveShapeName(int shape) {
    static const char* const names[CurveShapes] = {
        "Vague",    "Monte",     "Descend",    "Triangle", "Courbe S",       "Escalier", "Scie x4", "Scie x8",
        "Vagues x4", "Carré x4", "Impulsions", "Pompe",    "Trois-trois-deux", "Tremblé",  "Hasard",  "Plat"};
    return names[std::clamp(shape, 0, CurveShapes - 1)];
}
CurveData curveShape(int shape) {
    CurveData curve{};
    for (int index = 0; index < CurvePoints; ++index) {
        const double x = double(index) / CurvePoints;
        double y = .5;
        switch (shape) {
        case 0:
            y = .5 - .5 * std::cos(Turn * x);
            break;
        case 1:
            y = x;
            break;
        case 2:
            y = 1. - x;
            break;
        case 3:
            y = 1. - std::abs(2. * x - 1.);
            break;
        case 4:
            y = x * x * (3. - 2. * x);
            break;
        case 5:
            y = std::floor(x * 8.) / 7.;
            break;
        case 6:
            y = fold(x * 4.);
            break;
        case 7:
            y = fold(x * 8.);
            break;
        case 8:
            y = .5 - .5 * std::cos(Turn * x * 4.);
            break;
        case 9:
            y = fold(x * 4.) < .5 ? .9 : .1;
            break;
        case 10:
            y = std::exp(-fold(x * 8.) * 5.);
            break;
        case 11:
            y = std::min(1., fold(x * 4.) * 1.6);
            break;
        case 12: {
            const double eighth = x * 8.;
            y = std::exp(-(eighth < 6. ? std::fmod(eighth, 3.) : eighth - 6.) * 1.1);
            break;
        }
        case 13:
            y = .5 + .3 * std::sin(Turn * x * 11.) * std::sin(Turn * x * 1.5);
            break;
        case 14:
            y = dice(uint32_t(index / 16));
            break;
        default:
            break;
        }
        curve[size_t(index)] = float(unit(y));
    }
    return curve;
}
CurveData varyCurve(const CurveData& curve, double amount, uint32_t seed) {
    // Eight anchors that end where they began: the loop keeps its joint.
    std::array<double, 9> anchors{};
    for (int index = 0; index < 8; ++index)
        anchors[size_t(index)] = (dice(seed + uint32_t(index) * 101u) * 2. - 1.) * amount;
    anchors[8] = anchors[0];
    CurveData result{};
    for (int index = 0; index < CurvePoints; ++index) {
        const double at = index * 8. / CurvePoints;
        const int from = int(at);
        const double t = at - from, ease = t * t * (3. - 2. * t);
        result[size_t(index)] = float(
            unit(curve[size_t(index)] + anchors[size_t(from)] + ease * (anchors[size_t(from) + 1] - anchors[size_t(from)])));
    }
    return result;
}
CurveData smoothCurve(const CurveData& curve, double amount) {
    const int radius = 1 + int(std::lround(unit(amount) * 12.));
    CurveData result{};
    for (int index = 0; index < CurvePoints; ++index) {
        double sum = 0., weight = 0.;
        for (int near = -radius; near <= radius; ++near) {
            const double w = radius + 1 - std::abs(near);
            sum += w * curve[size_t((index + near + CurvePoints) % CurvePoints)];
            weight += w;
        }
        result[size_t(index)] = float(sum / weight);
    }
    return result;
}
void setCurvePoint(CurveData& curve, int point, double value) {
    constexpr int Gap = CurvePoints / 16;
    const int at = std::clamp(point, 0, 15) * Gap;
    value = unit(value);
    const double before = curve[size_t((at - Gap + CurvePoints) % CurvePoints)], after = curve[size_t((at + Gap) % CurvePoints)];
    for (int index = 0; index < Gap; ++index) {
        const double t = double(index) / Gap;
        if (at > 0) // the first point has nothing on its left
            curve[size_t(at - Gap + index)] = float(before + (value - before) * t);
        curve[size_t(at + index)] = float(value + ((at + Gap < CurvePoints ? after : value) - value) * t);
    }
}
double curveAt(const CurveData& curve, double phase) {
    const double at = fold(phase) * CurvePoints;
    const int index = std::min(CurvePoints - 1, int(at));
    const double here = curve[size_t(index)];
    // A saw must fall at once at the end of the loop.
    const double next = index + 1 < CurvePoints ? curve[size_t(index) + 1] : here;
    return here + (next - here) * (at - index);
}

const char* curveWord(int word) {
    return Words[std::clamp(word, 0, CurveWords - 1)];
}
bool curveFromWords(const std::string& text, CurveData& curve) {
    struct Move {
        int verb = 0;
        std::array<bool, CurveWords> with{};
        double from = 0., to = 0., begin = 0., end = 0.;
        double weight() const {
            if (verb >= 3) // Oscille, Scie
                return 1.;
            return with[7] ? .03 : with[5] ? .5 : with[6] ? 3. : 1.;
        }
    };
    std::vector<Move> moves;
    std::istringstream stream(text);
    for (std::string word; stream >> word;)
        for (int index = 0; index < CurveWords; ++index)
            if (word == Words[index]) {
                if (index < Verbs) {
                    if (moves.size() == 32)
                        break;
                    moves.emplace_back();
                    moves.back().verb = index;
                } else if (!moves.empty())
                    moves.back().with[size_t(index)] = true;
            }
    if (moves.empty())
        return false;
    double total = 0., begin = 0., at = .2;
    for (const auto& move : moves)
        total += move.weight();
    for (auto& move : moves) {
        move.from = at;
        move.to = move.verb == 0 ? (move.with[11] ? .5 : 1.) : move.verb == 1 ? (move.with[11] ? at * .5 : 0.) : at;
        move.begin = begin;
        begin += move.weight() / total;
        move.end = begin;
        at = move.to;
    }
    for (int index = 0; index < CurvePoints; ++index) {
        const double x = double(index) / CurvePoints;
        const Move* move = &moves.back();
        for (const auto& item : moves)
            if (x < item.end) {
                move = &item;
                break;
            }
        const double t = unit((x - move->begin) / (move->end - move->begin));
        const double cycles = move->with[5] ? 8. : move->with[6] ? 2. : 4.;
        const double depth = move->with[9] ? .25 : move->with[8] ? .05 : .12;
        double y = 0.;
        if (move->verb == 3)
            y = std::clamp(move->from, depth, 1. - depth) + depth * std::sin(Turn * cycles * t);
        else if (move->verb == 4)
            y = move->from + (.9 - move->from) * fold(cycles * t);
        else
            y = move->from + (move->to - move->from) * (move->with[10] ? t * t * (3. - 2. * t) : t);
        curve[size_t(index)] = float(unit(y));
    }
    return true;
}

double lfoSteps(int speed) {
    static const double steps[LfoSpeeds] = {128., 64., 32., 16., 8., 4., 3., 2., 1., .5};
    return steps[std::clamp(speed, 0, LfoSpeeds - 1)];
}
const char* lfoSpeedName(int speed) {
    static const char* const names[LfoSpeeds] = {"8 mes.", "4 mes.", "2 mes.", "1 mes.", "1/2",
                                                 "1/4",    "1/8 pt", "1/8",    "1/16",   "1/32"};
    return names[std::clamp(speed, 0, LfoSpeeds - 1)];
}
const char* lfoWaveName(LfoWave wave) {
    static const char* const names[] = {"Sinus", "Triangle", "Monte", "Descend", "Carré", "Hasard"};
    return names[std::clamp(int(wave), 0, int(LfoWave::Count) - 1)];
}
const char* lfoModeName(LfoMode mode) {
    static const char* const names[] = {"Libre", "Par note", "Une fois"};
    return names[std::clamp(int(mode), 0, int(LfoMode::Count) - 1)];
}
double lfoValue(LfoWave wave, double phase, uint32_t cycle) {
    phase = fold(phase);
    switch (wave) {
    case LfoWave::Sine:
        return std::sin(Turn * phase);
    case LfoWave::Triangle:
        return phase < .25 ? phase * 4. : phase < .75 ? 2. - phase * 4. : phase * 4. - 4.;
    case LfoWave::Up:
        return phase * 2. - 1.;
    case LfoWave::Down:
        return 1. - phase * 2.;
    case LfoWave::Square:
        return phase < .5 ? 1. : -1.;
    default:
        return dice(cycle) * 2. - 1.;
    }
}

} // namespace lab
