// SPDX-License-Identifier: AGPL-3.0-or-later
// The modules reuse the DSP of the ANKS Labs machines. Every model names the
// machine it comes from in the tables below.
#include "modules.hpp"
#include "engine.hpp"
#include "morphor_filter.hpp"
#include "Engine.h" // MODULAR: RackDsp.h needs it
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

namespace lab {
namespace {
constexpr double Pi = 3.14159265358979323846;
enum class Unit {
    None,
    Percent,
    Bipolar,
    Hertz,
    Decibels,
    Seconds,
    Number,
    Semitones,
    Choice
};
using Choices = std::vector<const char*>;
struct Knob {
    const char* name = "";
    double low = 0., high = 1., initial = 0.; // `initial` is the knob position
    Unit unit = Unit::None;
    bool exponential = false;
    const Choices* choices = nullptr;
};
struct Model {
    const char* name;
    const char* origin;
    std::array<Knob, ModuleKnobs> knobs;
};

const Choices noteNames = {"1/32", "1/16 T", "1/16", "1/8 T",  "1/16 .", "1/8",
                           "1/4 T", "1/8 .",  "1/4",  "1/2 T", "1/4 .",  "1/2", "1/1"};
constexpr std::array<double, 13> noteQuarters = {.125, 1. / 6., .25,     1. / 3., .375, .5, 2. / 3.,
                                                 .75,  1.,      4. / 3., 1.5,     2.,   4.};
const Choices filterModes = {"PASSE-BAS", "PASSE-HAUT", "PASSE-BANDE", "COUPE-BANDE"};
const Choices ringShapes = {"SINUS", "TRIANGLE", "CARRÉ"};
const Choices noYes = {"NON", "OUI"};
const Choices driveShapes = {"DOUX", "DUR", "REPLI"};
const Choices surgeShapes = {"DOUX", "DUR", "ASYMÉTR.", "SINUS", "REPLI", "REDRESSÉ", "FUZZ", "TCHEBY."};

double atReal(double low, double high, double value, bool exponential) {
    return exponential ? std::log(value / low) / std::log(high / low) : (value - low) / (high - low);
}
Knob hertz(const char* name, double low, double high, double value) {
    return {name, low, high, atReal(low, high, value, true), Unit::Hertz, true};
}
Knob seconds(const char* name, double low, double high, double value) {
    return {name, low, high, atReal(low, high, value, true), Unit::Seconds, true};
}
Knob decibels(const char* name, double low, double high, double value) {
    return {name, low, high, atReal(low, high, value, false), Unit::Decibels};
}
Knob percent(const char* name, double value) {
    return {name, 0., 1., value, Unit::Percent};
}
Knob bipolar(const char* name, double range) {
    return {name, -range, range, .5, Unit::Bipolar};
}
Knob choice(const char* name, const Choices& choices, int value) {
    return {name, 0., double(choices.size() - 1), value / double(choices.size() - 1), Unit::Choice, false,
            &choices};
}
Knob mix(double value) {
    return percent("MÉLANGE", value);
}

std::array<Knob, ModuleKnobs> grainKnobs(double size, double density, double back, double scatter) {
    return {seconds("TAILLE", .01, .25, size),
            Knob{"DENSITÉ", 1, 64, atReal(1, 64, density, true), Unit::Number, true},
            percent("RECUL", back),
            percent("DISPERSION", scatter),
            Knob{"HAUTEUR", -24, 24, .5, Unit::Semitones},
            choice("À L'ENVERS", noYes, 0),
            choice("GELER", noYes, 0),
            mix(.5)};
}
const std::vector<Model>& models(ModuleType type) {
    static const Knob none;
    static const auto morphor = [](const char* name, Knob extra) {
        return Model{name, "MORPHOR",
                     {hertz("FRÉQUENCE", 30, 18000, 2400), percent("RÉSONANCE", .25), percent("DRIVE", .2),
                      extra, bipolar("SUIVI", 4), none, none, mix(1)}};
    };
    static const std::array<std::vector<Model>, size_t(ModuleType::Count)> table = {{
        {},
        {
            {"Multimode", "MODULAR",
             {hertz("FRÉQUENCE", 30, 18000, 6000), Knob{"RÉSONANCE", .5, 12, .1, Unit::Number, true},
              choice("TYPE", filterModes, 0), bipolar("MORPH", 1), bipolar("SUIVI", 4), none, none, mix(1)}},
            morphor("Échelle", none),
            morphor("Diode", none),
            morphor("MS-20", hertz("PASSE-HAUT", 20, 2000, 40)),
            morphor("SEM", percent("BAS > HAUT", 0)),
        },
        {
            {"Saturation", "MODULAR",
             {decibels("DRIVE", 0, 36, 12), hertz("COULEUR", 300, 18000, 9000), choice("FORME", driveShapes, 0),
              bipolar("BIAIS", .5), bipolar("ASYMÉTRIE", .8), hertz("COUPE-BAS", 20, 1000, 20), none, mix(1)}},
            {"Saturation à mémoire", "MODULAR",
             {decibels("DRIVE", 0, 18, 9), percent("AFFAISS.", .5), seconds("DÉCHARGE", .001, .3, .015),
              seconds("REPRISE", .01, 4, .4), hertz("COULEUR", 1000, 18000, 14000), bipolar("BIAIS", .5),
              hertz("COUPE-BAS", 20, 1000, 20), mix(1)}},
            {"Waveshaper", "Surge XT, dans MODULAR",
             {decibels("DRIVE", 0, 24, 12), choice("FORME", surgeShapes, 0), bipolar("BIAIS", .5),
              bipolar("ASYMÉTRIE", .8), hertz("COUPE-BAS", 20, 2000, 30), hertz("COUPE-HAUT", 200, 18000, 12000),
              none, mix(1)}},
            {"Octave Fuzz", "ANKS FX SUITE",
             {decibels("FUZZ", 0, 48, 24), percent("DIRECT", .8), percent("OCTAVE +", .6),
              percent("OCTAVE -", 0), decibels("SEUIL", -80, -10, -60), bipolar("BIAIS", .5),
              hertz("COULEUR", 300, 18000, 5000), mix(1)}},
        },
        {
            {"EQ 4 bandes", "MODULAR",
             {decibels("GRAVE", -18, 18, 0), decibels("BAS-MÉD.", -18, 18, 0), decibels("HAUT-MÉD.", -18, 18, 0),
              decibels("AIGU", -18, 18, 0), hertz("F GRAVE", 30, 600, 100), hertz("F BAS-M.", 100, 3000, 500),
              hertz("F HAUT-M.", 500, 9000, 2500), hertz("F AIGU", 2000, 18000, 8000)}},
            {"Baxandall", "KICK, Airwindows Baxandall2",
             {decibels("GRAVE", -24, 24, 0), decibels("AIGU", -24, 24, 0), none, none, none, none, none, none}},
        },
        {
            {"Delay", "MODULAR",
             {choice("TEMPS", noteNames, 7), percent("RETOUR", .4), hertz("COULEUR", 300, 18000, 5000),
              hertz("COUPE-BAS", 20, 1000, 120), percent("ÉCART L/R", 0), percent("CHALEUR", 1), none, mix(.3)}},
            {"Tape Delay", "KICK, Airwindows TapeDelay",
             {choice("TEMPS", noteNames, 7), percent("RETOUR", .4), bipolar("MAIGRE/GRAS", 1),
              percent("LARGEUR", .3), none, none, none, mix(.35)}},
            {"Reverse Delay", "RMC7",
             {choice("TEMPS", noteNames, 8), percent("RETOUR", .3), none, none, none, none, none, mix(.5)}},
        },
        {
            {"Chamber", "KICK, Airwindows Chamber2",
             {percent("TAILLE", .34), percent("RETOUR", .31), percent("ÉPAISSEUR", .28), none, none, none, none,
              mix(.25)}},
            {"Galactic", "KICK, Airwindows Galactic",
             {percent("RENOUVEL.", .5), percent("BRILLANCE", .5), percent("FLOTTEM.", .3), percent("TAILLE", 1),
              none, none, none, mix(.3)}},
            {"Ressort", "MORPHOR",
             {percent("LONGUEUR", .5), percent("RETOUR", .6), percent("TRAÎNE", .5),
              hertz("COULEUR", 900, 7000, 3500), none, none, none, mix(.3)}},
        },
        {
            {"Chorus", "MODULAR",
             {Knob{"VITESSE", .05, 5, .5, Unit::Hertz, true}, percent("PROFOND.", .35),
              seconds("RETARD", .003, .03, .012), percent("LARGEUR", 1), bipolar("BALANCE", 1),
              bipolar("RÉACTION", .9), none, mix(.5)}},
            {"Stéréo", "KICK, Airwindows StereoChorus",
             {percent("VITESSE", .35), percent("PROFOND.", .35), none, none, none, none, none, mix(1)}},
        },
        {
            {"Double corps", "MODULAR",
             {hertz("NOTE", 27.5, 880, 110), seconds("DÉCLIN", .05, 8, .8), percent("BRILLANCE", .6),
              percent("POSITION", .4), Knob{"ÉCART", -12, 12, .5 + 7. / 24., Unit::Semitones},
              percent("CORPS 1 > 2", .5), choice("IMPAIR", noYes, 0), mix(.5)}},
        },
        {
            {"Nuage", "MODULAR", grainKnobs(.09, 20, .2, .35)},
            {"Direct", "MODULAR", grainKnobs(.06, 24, 0, .1)},
            {"Synchro", "MODULAR", grainKnobs(.08, 16, .25, 0)},
        },
        {
            {"Ring mod", "MODULAR",
             {hertz("FRÉQUENCE", .5, 4000, 180), choice("FORME", ringShapes, 0), percent("RING > AM", 0),
              hertz("COULEUR", 300, 18000, 18000), hertz("VITESSE", .02, 20, .3), percent("PROFOND.", 0), none,
              mix(.7)}},
        },
        {
            {"Bitcrusher", "MODULAR",
             {Knob{"BITS", 2, 16, .3, Unit::Number}, Knob{"RÉDUCTION", 1, 64, .4, Unit::Number, true},
              decibels("ENTRÉE", -12, 24, 0), percent("INSTABLE", 0), percent("DITHER", 0), none, none, mix(1)}},
        },
        {
            {"FM", "MODULAR",
             {hertz("PORTEUSE", 27.5, 1760, 110), Knob{"RAPPORT", .25, 16, .5, Unit::Number, true},
              Knob{"INTENSITÉ", 0, 12, .2, Unit::Number}, percent("RETOUR", 0), decibels("ENTRÉE", -24, 24, 0),
              hertz("FILTRE ENTR.", 60, 18000, 18000), none, mix(.6)}},
        },
    }};
    return table[size_t(std::clamp(int(type), 0, int(ModuleType::Count) - 1))];
}
const Model* findModel(ModuleType type, int model) {
    const auto& list = models(type);
    return model >= 0 && model < int(list.size()) ? &list[size_t(model)] : nullptr;
}
const Knob* findKnob(ModuleType type, int model, int knob) {
    const auto* found = findModel(type, model);
    return found && knob >= 0 && knob < ModuleKnobs && found->knobs[size_t(knob)].name[0]
               ? &found->knobs[size_t(knob)]
               : nullptr;
}
double real(const Knob& knob, double value) {
    value = std::clamp(value, 0., 1.);
    if (knob.unit == Unit::Choice)
        return std::round(value * knob.high);
    if (knob.unit == Unit::Semitones)
        return std::round(knob.low + (knob.high - knob.low) * value);
    return knob.exponential ? knob.low * std::pow(knob.high / knob.low, value)
                            : knob.low + (knob.high - knob.low) * value;
}
double gainOf(double decibelsValue) {
    return std::pow(10., decibelsValue / 20.);
}

// Motion: one LFO, or the envelope of the sound, on one knob of the module.
constexpr std::array<double, 10> MotionQuarters = {32., 16., 8., 4., 2., 1., .5, 1. / 3., .25, .125};
const std::array<const char*, 10> motionNames = {"8 MESURES", "4 MESURES", "2 MESURES", "1 MESURE", "1/2",
                                                 "1/4",       "1/8",       "1/8 T",     "1/16",     "1/32"};
int motionDivision(double rate) {
    return int(std::lround(std::clamp(rate, 0., 1.) * (MotionQuarters.size() - 1)));
}
double envelopeRelease(double rate) {
    return .02 * std::pow(100., std::clamp(rate, 0., 1.)); // 20 ms to 2 s
}
class Motion {
public:
    // Position of the target knob during the block.
    double value(const ModuleSettings& settings, const ModuleClock& clock, float peak) {
        if (settings.wave == MotionWave::Envelope) {
            const double release = std::exp(-Block / (envelopeRelease(settings.rate) * Rate));
            envelope = std::max<double>(std::min(1.f, peak), envelope * release);
            return envelope * settings.depth;
        }
        const double length = MotionQuarters[size_t(motionDivision(settings.rate))];
        const double step = Block * clock.tempo / (Rate * 60.);
        position = clock.playing ? clock.quarters : position + step;
        const double turns = position / length;
        const double phase = turns - std::floor(turns);
        double wave = 0.;
        switch (settings.wave) {
            case MotionWave::Sine:
                wave = std::sin(2. * Pi * phase);
                break;
            case MotionWave::Triangle:
                wave = phase < .5 ? 4. * phase - 1. : 3. - 4. * phase;
                break;
            case MotionWave::Saw:
                wave = 1. - 2. * phase;
                break;
            case MotionWave::Square:
                wave = phase < .5 ? 1. : -1.;
                break;
            case MotionWave::Random: {
                const auto turn = long(std::floor(turns));
                if (turn != lastTurn) {
                    lastTurn = turn;
                    random ^= random << 13;
                    random ^= random >> 17;
                    random ^= random << 5;
                    held = random / 2147483647.5 - 1.;
                }
                wave = held;
                break;
            }
            default:
                break;
        }
        return wave * settings.depth;
    }

private:
    double envelope = 0., position = 0., held = 0.;
    long lastTurn = -1;
    uint32_t random = 0x6b43a9b5u;
};

class ModuleBase : public ModuleDsp {
public:
    void process(float* audio, const ModuleSettings& settings, const ModuleClock& clock) final {
        const auto* model = findModel(settings.type, settings.model);
        if (!model)
            return;
        float peak = 0.f;
        for (int i = 0; i < Block * 2; ++i) {
            if (!std::isfinite(audio[i]))
                audio[i] = 0.f;
            peak = std::max(peak, std::abs(audio[i]));
        }
        // Nothing comes in and nothing rings any more: the module costs nothing.
        silence = peak < 1e-6f ? silence + 1 : 0;
        if (silence > SleepBlocks && lastPeak < 1e-5f) {
            std::fill_n(audio, Block * 2, 0.f);
            return;
        }
        auto knobs = settings.knobs;
        const int target = std::clamp(settings.target, 0, ModuleKnobs - 1);
        if (settings.wave != MotionWave::Off)
            knobs[size_t(target)] += motion.value(settings, clock, peak);
        std::array<double, ModuleKnobs> values{};
        for (int i = 0; i < ModuleKnobs; ++i)
            values[size_t(i)] = real(model->knobs[size_t(i)], knobs[size_t(i)]);
        std::array<float, Block * 2> dry;
        std::copy_n(audio, Block * 2, dry.begin());
        run(audio, values, clock);
        const bool blend = model->knobs[7].unit == Unit::Percent;
        const double wetTarget = settings.on ? (blend && !ownMix() ? values[7] : 1.) : 0.;
        const double gainTarget = gainOf((std::clamp(settings.level, 0., 1.) - .5) * 48.);
        if (first) {
            wet = settings.on ? wetTarget : 0.;
            gain = gainTarget;
            first = false;
        }
        const double wetStep = (wetTarget - wet) / Block, gainStep = (gainTarget - gain) / Block;
        lastPeak = 0.f;
        for (int n = 0; n < Block; ++n) {
            wet += wetStep;
            gain += gainStep;
            for (int channel = 0; channel < 2; ++channel) {
                const int i = n * 2 + channel;
                const double processed = std::isfinite(audio[i]) ? audio[i] * gain : 0.;
                audio[i] = float(std::clamp(dry[size_t(i)] + wet * (processed - dry[size_t(i)]), -16., 16.));
                lastPeak = std::max(lastPeak, std::abs(audio[i]));
            }
        }
        wet = wetTarget;
        gain = gainTarget;
    }

protected:
    using Values = std::array<double, ModuleKnobs>;
    virtual void run(float* audio, const Values& values, const ModuleClock& clock) = 0;
    // The effect has its own dry/wet knob.
    virtual bool ownMix() const { return false; }

private:
    static constexpr int SleepBlocks = 6 * Rate / Block; // longer than the longest delay
    Motion motion;
    int silence = 0;
    float lastPeak = 0.f;
    bool first = true;
    double wet = 1., gain = 1.;
};

// MODULAR ------------------------------------------------------------------
class RackModuleDsp final : public ModuleBase {
public:
    RackModuleDsp(ModuleType kind, int modelIndex) : type(kind), model(modelIndex) {
        rack = std::make_unique<anks::StereoRackModule>();
        rack->prepare(Rate);
    }

private:
    void run(float* audio, const Values& v, const ModuleClock& clock) override {
        anks::RackParameters p;
        p.mix = 1.;
        p.modernDsp = true;
        double hz = 110.;
        switch (type) {
            case ModuleType::Filter:
                p.type = anks::Module::Filter;
                p.cutoff = v[0];
                p.q = v[1];
                p.filterMode = int(v[2]);
                p.filterMorph = v[3];
                p.filterFollow = v[4];
                break;
            case ModuleType::Drive:
                if (model == 0) {
                    p.type = anks::Module::Saturation;
                    p.drive = v[0];
                    p.tone = v[1];
                    p.distoMode = int(v[2]);
                    p.distoBias = v[3];
                    p.distoAsym = v[4];
                    p.inputHighpass = v[5];
                } else if (model == 1) {
                    p.type = anks::Module::PowerMemory;
                    p.light[anks::ps_drive] = v[0];
                    p.light[anks::ps_sag] = v[1];
                    p.light[anks::ps_attack] = v[2];
                    p.light[anks::ps_recover] = v[3];
                    p.light[anks::ps_color] = v[4];
                    p.light[anks::ps_bias] = v[5];
                    p.light[anks::ps_hpf] = v[6];
                } else {
                    p.type = anks::Module::SurgeWaveshaper;
                    p.sgDrive = v[0];
                    p.sgShape = int(v[1]);
                    p.sgBias = v[2];
                    p.sgAsym = v[3];
                    p.sgLow = v[4];
                    p.sgHigh = v[5];
                }
                break;
            case ModuleType::Eq:
                p.type = anks::Module::Filter;
                p.filterMode = 4;
                for (size_t band = 0; band < 4; ++band) {
                    p.eqGain[band] = v[band];
                    p.eqFrequency[band] = v[band + 4];
                }
                break;
            case ModuleType::Delay:
                p.type = anks::Module::Delay;
                p.time = std::clamp(noteQuarters[size_t(v[0])] * 60. / clock.tempo, .01, 2.);
                p.feedback = v[1] * .95;
                p.tone = v[2];
                p.inputHighpass = v[3];
                p.delaySpread = v[4] * .5;
                p.delaySaturation = v[5];
                break;
            case ModuleType::Body:
                p.type = anks::Module::Resonator;
                hz = v[0];
                p.balance = v[5];
                for (size_t b = 0; b < 2; ++b) {
                    p.body[b].decay = v[1] * (b ? 1.18 : 1.);
                    p.body[b].brightness = .05 + .95 * v[2];
                    p.body[b].position = .02 + .46 * v[3];
                    p.body[b].detune = b ? 100. * v[4] : 0.;
                    p.body[b].odd = v[6] > .5;
                }
                break;
            case ModuleType::Granular:
                p.type = anks::Module::Granular;
                p.grainMode = std::array<int, 3>{2, 1, 3}[size_t(model)];
                p.grainSize = v[0];
                p.density = v[1];
                p.position = v[2];
                p.scatter = v[3];
                p.pitch = v[4];
                p.grainReverse = v[5] > .5;
                p.grainFreeze = v[6] > .5;
                break;
            case ModuleType::RingMod:
                p.type = anks::Module::RingMod;
                p.fxFrequency = v[0];
                p.ringShape = int(v[1]);
                p.ringOffset = v[2];
                p.color = v[3];
                p.motionRate = v[4];
                p.motionDepth = v[5];
                break;
            case ModuleType::Crusher:
                p.type = anks::Module::BitCrusher;
                p.fxBits = v[0];
                p.fxHold = v[1];
                p.crushDrive = v[2];
                p.crushJitter = v[3];
                p.crushDither = v[4];
                break;
            case ModuleType::Fm:
                p.type = anks::Module::Fm;
                p.inputConnected = true;
                hz = v[0];
                p.genRatio = v[1];
                p.genIndex = v[2];
                p.genFeedback = v[3] * .95;
                p.genSustain = 1.;
                p.fmInputGain = v[4];
                p.fmInputTone = v[5];
                break;
            default:
                p.type = anks::Module::Chorus;
                p.rate = v[0];
                p.depth = v[1];
                p.chorusDelay = v[2];
                p.chorusWidth = v[3];
                p.chorusBalance = v[4];
                p.chorusFeedback = v[5];
                break;
        }
        rack->setGate(true);
        rack->configure(p, hz, clock.tempo, clock.quarters, first);
        first = false;
        for (int n = 0; n < Block; ++n) {
            const auto y = rack->next({double(audio[n * 2]), double(audio[n * 2 + 1])});
            audio[n * 2] = float(y.left);
            audio[n * 2 + 1] = float(y.right);
        }
    }
    std::unique_ptr<anks::StereoRackModule> rack;
    ModuleType type;
    int model;
    bool first = true;
};

// MORPHOR ------------------------------------------------------------------
class MorphorFilterDsp final : public ModuleBase {
public:
    explicit MorphorFilterDsp(int model)
        : type(std::array<int, 5>{0, morphor::NlFilter::Ladder, morphor::NlFilter::Diode,
                                  morphor::NlFilter::Ms20, morphor::NlFilter::Sem}[size_t(model)]) {}

private:
    void run(float* audio, const Values& v, const ModuleClock&) override {
        const double extra = type == morphor::NlFilter::Ms20 ? std::log(v[3] / 20.) / std::log(100.) : v[3];
        for (int start = 0; start < Block; start += Segment) {
            double level = 0.;
            for (int n = start * 2; n < (start + Segment) * 2; ++n)
                level = std::max<double>(level, std::abs(audio[n]));
            follower += (level > follower ? .5 : .05) * (std::min(1., level) - follower);
            const double target = std::log2(v[0]) + v[4] * follower;
            cutoff = cutoff == 0. ? target : cutoff + .3 * (target - cutoff);
            filter.set(type, Rate, float(std::clamp(std::exp2(cutoff), 20., 18000.)),
                       float(.5 + 9.5 * v[1]), float(v[2]), float(extra));
            for (int n = start; n < start + Segment; ++n) {
                audio[n * 2] = filter.process(0, audio[n * 2]);
                audio[n * 2 + 1] = filter.process(1, audio[n * 2 + 1]);
            }
        }
    }
    static constexpr int Segment = 32;
    morphor::NlFilter filter;
    int type;
    double cutoff = 0., follower = 0.;
};

class SpringDsp final : public ModuleBase {
    void run(float* audio, const Values& v, const ModuleClock&) override {
        const float length = float((.025 + .045 * v[0]) * Rate);
        const float feedback = float(.25 + .62 * v[1]), allpass = float(.25 + .5 * v[2]);
        const float low = pole(v[3]), high = pole(140.);
        for (int n = 0; n < Block; ++n) {
            for (int c = 0; c < 2; ++c) {
                auto& line = lines[size_t(c)];
                const float read = float(write + Size) - length * (c ? 1.083f : 1.f);
                const int at = int(std::floor(read));
                const float fraction = read - float(at);
                float y = line[size_t(at & Mask)] * (1.f - fraction) + line[size_t((at + 1) & Mask)] * fraction;
                for (int stage = 0; stage < Stages; ++stage) {
                    auto& x1 = input[size_t(c)][size_t(stage)];
                    auto& y1 = output[size_t(c)][size_t(stage)];
                    const float out = -allpass * y + x1 + allpass * y1;
                    x1 = y;
                    y1 = out;
                    y = out;
                }
                lowState[c] += low * (y - lowState[c]);
                highState[c] += high * (lowState[c] - highState[c]);
                const float wet = lowState[c] - highState[c];
                auto& sample = audio[n * 2 + c];
                line[size_t(write)] = std::clamp(sample + feedback * std::tanh(wet), -4.f, 4.f);
                if (std::abs(line[size_t(write)]) < 1e-15f)
                    line[size_t(write)] = 0.f;
                sample = wet * 1.4f;
            }
            write = (write + 1) & Mask;
        }
    }
    static float pole(double hz) { return float(1. - std::exp(-2. * Pi * hz / Rate)); }
    static constexpr int Size = 8192, Mask = Size - 1, Stages = 36;
    std::array<std::array<float, Size>, 2> lines{};
    std::array<std::array<float, Stages>, 2> input{}, output{};
    std::array<float, 2> lowState{}, highState{};
    int write = 0;
};

// ANKS FX SUITE --------------------------------------------------------------
class OctaveFuzzDsp final : public ModuleBase {
    void run(float* audio, const Values& v, const ModuleClock&) override {
        const float drive = float(gainOf(v[0])), bias = float(v[5]), gate = float(gainOf(v[4]));
        const float tone = pole(v[6]), track = pole(250.), subTone = pole(400.), release = pole(2.6);
        for (int n = 0; n < Block; ++n)
            for (int c = 0; c < 2; ++c) {
                auto& s = state[size_t(c)];
                auto& sample = audio[n * 2 + c];
                float sum = 0.f;
                // Two passes per sample, as in the plugin, soften the aliasing.
                for (const float x : {.5f * (sample + s.last), sample}) {
                    const float level = std::abs(x);
                    s.envelope = level > s.envelope ? level : s.envelope + release * (level - s.envelope);
                    const float open = std::clamp((s.envelope - gate) / (gate * 2.f + 1e-6f), 0.f, 1.f);
                    const float fuzz = block(s.fuzz, std::clamp(x * drive + bias, -1.f, 1.f));
                    const float octave = block(s.octave, std::tanh(level * drive * .5f)) * 1.6f;
                    s.track += track * (x - s.track);
                    const bool up = s.track > 0.f;
                    if (up && !s.up)
                        s.flip = -s.flip;
                    s.up = up;
                    s.sub += subTone * (s.flip - s.sub);
                    const float y = (fuzz * float(v[1]) + octave * float(v[2]) +
                                     s.sub * std::min(1.f, s.envelope * 4.f) * float(v[3])) *
                                    open;
                    s.tone += tone * (y - s.tone);
                    sum += s.tone;
                }
                s.last = sample;
                sample = sum * .35f;
            }
    }
    struct Channel {
        float last = 0, envelope = 0, track = 0, flip = 1, sub = 0, tone = 0;
        std::array<float, 2> fuzz{}, octave{};
        bool up = false;
    };
    static float pole(double hz) { return float(1. - std::exp(-2. * Pi * hz / (Rate * 2.))); }
    static float block(std::array<float, 2>& dc, float x) {
        const float y = x - dc[0] + .9995f * dc[1];
        dc = {x, y};
        return y;
    }
    std::array<Channel, 2> state;
};

// RMC7 -----------------------------------------------------------------------
class ReverseDelayDsp final : public ModuleBase {
public:
    ReverseDelayDsp() {
        for (auto& line : lines)
            line.assign(Size, 0.f);
    }

private:
    void run(float* audio, const Values& v, const ModuleClock& clock) override {
        const int wanted =
            std::clamp(int(noteQuarters[size_t(v[0])] * 60. / clock.tempo * Rate), 64, Size / 2 - 8);
        const float feedback = float(v[1] * .98);
        for (int n = 0; n < Block; ++n) {
            // A new length waits for the end of the segment being read.
            if (count == 0)
                segment = wanted;
            const float position = float(count) / float(segment);
            const float window = std::min(1.f, std::min(position, 1.f - position) * 8.f);
            const int read = write - 2 * count - 1;
            for (int c = 0; c < 2; ++c) {
                auto& line = lines[size_t(c)];
                auto& sample = audio[n * 2 + c];
                const float y = line[size_t((read + 2 * Size) % Size)] * window;
                line[size_t(write)] = sample + y * feedback;
                sample = y;
            }
            write = (write + 1) % Size;
            count = (count + 1) % segment;
        }
    }
    static constexpr int Size = Rate * 6;
    std::array<std::vector<float>, 2> lines;
    int write = 0, count = 0, segment = Rate / 2;
};

// KICK (Airwindows) ------------------------------------------------------------
class InsertDsp final : public ModuleBase {
public:
    explicit InsertDsp(InsertEffect kind) : effect(kind), host(makeInsertHost(kind)) { last.fill(-1.f); }

private:
    bool ownMix() const override { return effect == InsertEffect::Chamber2 || effect == InsertEffect::TapeDelay; }
    void set(int parameter, double value) {
        const float next = float(std::clamp(value, 0., 1.));
        if (last[size_t(parameter)] == next)
            return;
        last[size_t(parameter)] = next;
        host->setParameter(parameter, next);
    }
    void run(float* audio, const Values& v, const ModuleClock& clock) override {
        switch (effect) {
            case InsertEffect::Baxandall2:
                set(0, (v[1] + 24.) / 48.);
                set(1, (v[0] + 24.) / 48.);
                break;
            case InsertEffect::TapeDelay:
                // Airwindows squares both gains.
                set(0, std::sqrt(1. - std::clamp(v[7], 0., 1.)));
                set(1, std::sqrt(std::clamp(v[7], 0., 1.)));
                set(2, noteQuarters[size_t(v[0])] * 60. / clock.tempo * Rate / 44000.);
                set(3, v[1] * .75);
                set(4, .5 + .5 * v[2]);
                set(5, v[3]);
                break;
            case InsertEffect::Chamber2:
                set(0, v[0]);
                set(1, v[1]);
                set(2, v[2]);
                set(3, v[7]);
                break;
            case InsertEffect::Galactic:
                for (int i = 0; i < 4; ++i)
                    set(i, v[size_t(i)]);
                set(4, 1.);
                break;
            default:
                set(0, v[0]);
                set(1, v[1]);
                break;
        }
        host->process(audio);
    }
    InsertEffect effect;
    std::unique_ptr<InsertHost> host;
    std::array<float, InsertParameters> last{};
};
} // namespace

const char* moduleTypeName(ModuleType type) {
    static const std::array<const char*, size_t(ModuleType::Count)> names = {"Vide", "Filtre", "Disto", "EQ",
                                                                             "Delay", "Reverb", "Chorus",
                                                                             "Double corps", "Granulaire",
                                                                             "Ring mod", "Bitcrusher", "FM"};
    return names[size_t(std::clamp(int(type), 0, int(ModuleType::Count) - 1))];
}
ModuleFamily moduleFamily(ModuleType type) {
    return type >= ModuleType::Eq && type <= ModuleType::Chorus ? ModuleFamily::Treatment
                                                                : ModuleFamily::Character;
}
int moduleModelCount(ModuleType type) {
    return int(models(type).size());
}
const char* moduleModelName(ModuleType type, int model) {
    const auto* found = findModel(type, model);
    return found ? found->name : "";
}
const char* moduleModelOrigin(ModuleType type, int model) {
    const auto* found = findModel(type, model);
    return found ? found->origin : "";
}
const char* moduleKnobName(ModuleType type, int model, int knob) {
    const auto* found = findKnob(type, model, knob);
    return found ? found->name : "";
}
std::string moduleKnobText(ModuleType type, int model, int knob, double value) {
    const auto* found = findKnob(type, model, knob);
    if (!found)
        return {};
    const double shown = real(*found, value);
    char text[48];
    switch (found->unit) {
        case Unit::Choice:
            return (*found->choices)[size_t(shown)];
        case Unit::Percent:
            std::snprintf(text, sizeof text, "%.0f %%", shown * 100.);
            break;
        case Unit::Bipolar:
            std::snprintf(text, sizeof text, "%+.0f %%", shown / found->high * 100.);
            break;
        case Unit::Semitones:
            std::snprintf(text, sizeof text, "%+.0f", shown);
            break;
        case Unit::Hertz:
            if (shown >= 1000.)
                std::snprintf(text, sizeof text, "%.1f kHz", shown / 1000.);
            else
                std::snprintf(text, sizeof text, shown < 10. ? "%.2f Hz" : "%.0f Hz", shown);
            break;
        case Unit::Decibels:
            std::snprintf(text, sizeof text, "%+.1f dB", shown);
            break;
        case Unit::Seconds:
            if (shown < 1.)
                std::snprintf(text, sizeof text, "%.0f ms", shown * 1000.);
            else
                std::snprintf(text, sizeof text, "%.1f s", shown);
            break;
        default:
            std::snprintf(text, sizeof text, "%.1f", shown);
            break;
    }
    return text;
}
double moduleKnobDefault(ModuleType type, int model, int knob) {
    const auto* found = findKnob(type, model, knob);
    return found ? found->initial : 0.;
}
double moduleKnobStep(ModuleType type, int model, int knob) {
    const auto* found = findKnob(type, model, knob);
    return found && (found->unit == Unit::Choice || found->unit == Unit::Semitones)
               ? 1. / (found->high - found->low)
               : .01;
}
const char* motionWaveName(MotionWave wave) {
    static const std::array<const char*, size_t(MotionWave::Count)> names = {
        "ARRÊT", "SINUS", "TRIANGLE", "DENT", "CARRÉ", "HASARD", "ENVELOPPE"};
    return names[size_t(std::clamp(int(wave), 0, int(MotionWave::Count) - 1))];
}
std::string motionRateText(MotionWave wave, double rate) {
    if (wave != MotionWave::Envelope)
        return motionNames[size_t(motionDivision(rate))];
    char text[32];
    std::snprintf(text, sizeof text, "%.0f ms", envelopeRelease(rate) * 1000.);
    return text;
}
double motionRateStep(MotionWave wave) {
    return wave == MotionWave::Envelope ? .01 : 1. / (MotionQuarters.size() - 1);
}
ModuleSettings makeModule(ModuleType type, int model) {
    ModuleSettings settings;
    if (!findModel(type, model))
        return settings;
    settings.type = type;
    settings.model = model;
    for (int knob = 0; knob < ModuleKnobs; ++knob)
        settings.knobs[size_t(knob)] = moduleKnobDefault(type, model, knob);
    return settings;
}
std::unique_ptr<ModuleDsp> makeModuleDsp(const ModuleSettings& settings) {
    const int model = settings.model;
    if (!findModel(settings.type, model))
        return nullptr;
    switch (settings.type) {
        case ModuleType::Filter:
            if (model > 0)
                return std::make_unique<MorphorFilterDsp>(model);
            break;
        case ModuleType::Drive:
            if (model == 3)
                return std::make_unique<OctaveFuzzDsp>();
            break;
        case ModuleType::Eq:
            if (model == 1)
                return std::make_unique<InsertDsp>(InsertEffect::Baxandall2);
            break;
        case ModuleType::Delay:
            if (model == 1)
                return std::make_unique<InsertDsp>(InsertEffect::TapeDelay);
            if (model == 2)
                return std::make_unique<ReverseDelayDsp>();
            break;
        case ModuleType::Reverb:
            if (model == 0)
                return std::make_unique<InsertDsp>(InsertEffect::Chamber2);
            if (model == 1)
                return std::make_unique<InsertDsp>(InsertEffect::Galactic);
            return std::make_unique<SpringDsp>();
        case ModuleType::Chorus:
            if (model == 1)
                return std::make_unique<InsertDsp>(InsertEffect::StereoChorus);
            break;
        default:
            break;
    }
    return std::make_unique<RackModuleDsp>(settings.type, model);
}
} // namespace lab
