// SPDX-License-Identifier: AGPL-3.0-or-later
#include "device.hpp"
#include "../cartouches/cartridge_abi.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace lab {
namespace {
constexpr float Quiet = 1e-5f;      // -100 dB
constexpr int SleepBlocks = 4 * Rate / Block; // four seconds: a delay or a reverb may still answer
std::string shortNumber(double value, const char* unit = "") {
    std::ostringstream text;
    text << std::fixed << std::setprecision(std::abs(value) >= 100. ? 0 : std::abs(value) >= 10. ? 1 : 2) << value << unit;
    return text.str();
}
std::string upper(std::string text) {
    for (auto& letter : text)
        if (letter >= 'a' && letter <= 'z')
            letter = char(letter - 32);
    return text;
}
} // namespace

std::string encodeState(const void* data, size_t size) {
    static const char* const letters = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    const auto* bytes = static_cast<const unsigned char*>(data);
    std::string text;
    text.reserve(size * 4 / 3 + 4);
    for (size_t i = 0; i < size; i += 3) {
        const unsigned value = bytes[i] << 16 | (i + 1 < size ? bytes[i + 1] << 8 : 0) | (i + 2 < size ? bytes[i + 2] : 0);
        text += letters[value >> 18];
        text += letters[value >> 12 & 63];
        text += i + 1 < size ? letters[value >> 6 & 63] : '=';
        text += i + 2 < size ? letters[value & 63] : '=';
    }
    return text.empty() ? "=" : text;
}
bool decodeState(const std::string& text, std::vector<char>& data) {
    data.clear();
    if (text == "=")
        return true;
    if (text.size() % 4)
        return false;
    unsigned value = 0;
    int count = 0, padding = 0;
    for (const char letter : text) {
        int digit = 0;
        if (letter >= 'A' && letter <= 'Z')
            digit = letter - 'A';
        else if (letter >= 'a' && letter <= 'z')
            digit = letter - 'a' + 26;
        else if (letter >= '0' && letter <= '9')
            digit = letter - '0' + 52;
        else if (letter == '+')
            digit = 62;
        else if (letter == '/')
            digit = 63;
        else if (letter == '=')
            ++padding;
        else
            return false;
        value = value << 6 | unsigned(digit);
        if (++count == 4) {
            data.push_back(char(value >> 16));
            if (padding < 2)
                data.push_back(char(value >> 8 & 255));
            if (padding < 1)
                data.push_back(char(value & 255));
            value = 0;
            count = 0;
        }
    }
    return true;
}

// Device -----------------------------------------------------------------------
int Device::find(const std::string& id) const {
    for (int index = 0; index < parameters(); ++index)
        if (parameterId(index) == id)
            return index;
    return -1;
}
double Device::get(int index) {
    if (index < 0 || index >= parameters())
        return 0.;
    std::lock_guard<std::mutex> lock(gate);
    for (const auto& item : held)
        if (item.parameter == index)
            return item.base;
    return readValue(index);
}
void Device::set(int index, double value) {
    if (index < 0 || index >= parameters() || !std::isfinite(value))
        return;
    value = std::clamp(value, 0., 1.);
    std::lock_guard<std::mutex> lock(gate);
    for (auto& item : held)
        if (item.parameter == index) {
            item.base = value;
            return;
        }
    writeValue(index, value);
}
void Device::turn(int index, int detents, bool fine) {
    if (index < 0 || index >= parameters())
        return;
    const int count = steps(index);
    const double before = get(index);
    if (count > 1) {
        const double last = count - 1;
        set(index, std::clamp(std::round(before * last) + detents, 0., last) / last);
    } else
        set(index, before + detents * (fine ? .001 : .01));
}
void Device::beginDrive() {
    for (auto& item : held)
        item.used = false;
}
void Device::drive(int index, double value) {
    if (index < 0 || index >= parameters() || !std::isfinite(value))
        return;
    value = std::clamp(value, 0., 1.);
    std::lock_guard<std::mutex> lock(gate);
    if (resting)
        return;
    for (auto& item : held)
        if (item.parameter == index) {
            item.used = true;
            if (std::abs(item.value - value) > 1e-5) {
                item.value = value;
                writeValue(index, value);
            }
            return;
        }
    if (held.size() == held.capacity())
        return;
    held.push_back({index, readValue(index), value, true});
    writeValue(index, value);
}
void Device::endDrive() {
    if (held.empty())
        return;
    std::lock_guard<std::mutex> lock(gate);
    if (resting)
        return;
    for (size_t i = 0; i < held.size();)
        if (!held[i].used) {
            writeValue(held[i].parameter, held[i].base);
            held[i] = held.back();
            held.pop_back();
        } else
            ++i;
}
void Device::atRest(const std::function<void()>& job) {
    {
        std::lock_guard<std::mutex> lock(gate);
        resting = true;
        for (const auto& item : held)
            writeValue(item.parameter, item.base);
        held.clear();
    }
    job();
    std::lock_guard<std::mutex> lock(gate);
    resting = false;
}
void Device::render(float* audio, const SynthNote* notes, int count, const ModuleClock& clock) {
    if (!on && !description.instrument)
        return;
    bool busy = false;
    if (description.instrument) {
        for (int index = 0; index < count; ++index)
            if (notes[index].note == -1)
                heldNotes = 0;
            else if (notes[index].note >= 0)
                heldNotes = std::max(0, heldNotes + (notes[index].velocity > 0 ? 1 : -1));
        busy = count > 0 || heldNotes > 0;
    } else
        for (int i = 0; i < Block * 2 && !busy; ++i)
            busy = std::abs(audio[i]) > Quiet;
    if (busy)
        quietBlocks = 0;
    else if (quietBlocks > SleepBlocks) {
        std::fill_n(audio, Block * 2, 0.f);
        return;
    }
    process(audio, notes, count, clock);
    float peak = 0.f;
    for (int i = 0; i < Block * 2; ++i)
        peak = std::max(peak, std::abs(audio[i]));
    if (peak > Quiet)
        quietBlocks = 0;
    else if (!busy)
        ++quietBlocks;
}

// The effects of KICK ------------------------------------------------------------
namespace {
// Airwindows effects have their own knobs; the last two belong to LABS ONE.
class EffectDevice final : public Device {
public:
    EffectDevice(DeviceInfo info, InsertEffect wanted)
        : Device(std::move(info)), effect(wanted), count(insertParameterCount(wanted)), host(makeInsertHost(wanted)) {
        const auto defaults = defaultInsertState(effect);
        for (int index = 0; index < count; ++index)
            values[size_t(index)] = start[size_t(index)] = defaults.parameters[size_t(index)];
        values[size_t(count)] = start[size_t(count)] = 1.;
        values[size_t(count) + 1] = start[size_t(count) + 1] = .5;
        // In a chain an effect must be heard as soon as it is chosen, and not twice as loud.
        struct Start {
            const char* id;
            int parameter; // -1: decibels of NIVEAU
            double value;
        };
        static constexpr Start starts[] = {
            {"kick.BiquadOneHalf", 1, .7}, {"kick.BiquadOneHalf", 2, .4}, {"kick.Swell", 0, .1},
            {"kick.ZRegion2", 1, .25},     {"kick.XRegion", 1, .25},      {"kick.ElectroHat", 3, 1.},
            {"kick.Cabs", 5, 1.},          {"kick.uLawDecode", -1, 12.},  {"kick.uLawEncode", -1, -11.},
            {"kick.ZLowpass2", -1, -8.},   {"kick.MackEQ", -1, -6.},      {"kick.ToneSlant", -1, -4.},
            {"kick.FathomFive", -1, -6.},  {"kick.BigAmp", -1, -10.},     {"kick.GrindAmp", -1, -7.},
            {"kick.LeadAmp", -1, -7.},     {"kick.Fracture", -1, -5.},    {"kick.StereoEnsemble", -1, -4.},
            {"kick.ZNotch2", -1, -4.}};
        for (const auto& one : starts)
            if (description().id == one.id) {
                const int index = one.parameter < 0 ? count + 1 : one.parameter;
                values[size_t(index)] = start[size_t(index)] = one.parameter < 0 ? .5 + one.value / 48. : one.value;
            }
        for (int index = 0; index < count; ++index)
            host->setParameter(index, float(values[size_t(index)]));
        for (int first = 0; first < parameters(); first += PageKnobs) {
            DevicePage page;
            page.section = description().name;
            page.name = first ? description().name + " 2" : description().name;
            const auto& family = description().family;
            page.picture = family == "Filtre" ? Picture::Filter
                           : family == "Égaliseur" ? Picture::Eq
                           : family == "Réverbe" ? Picture::Space
                           : family == "Délai" ? Picture::Delay
                           : family == "Rythme" ? Picture::Lfo
                           : family == "Glitch" ? Picture::Grain
                                                : Picture::Drive;
            for (int knob = 0; knob < PageKnobs && first + knob < parameters(); ++knob) {
                page.parameters[size_t(knob)] = first + knob;
                page.labels[size_t(knob)] = upper(parameterName(first + knob));
            }
            book.push_back(page);
        }
    }
    int parameters() const override { return count + 2; }
    std::string parameterId(int index) const override {
        return index == count ? "dose" : index == count + 1 ? "niveau" : "p" + std::to_string(index);
    }
    std::string parameterName(int index) const override {
        return index == count ? "DOSAGE" : index == count + 1 ? "NIVEAU" : insertParameterName(effect, index);
    }
    double initial(int index) const override { return start[size_t(index)]; }
    std::string text(int index, double value) const override {
        if (index == count + 1)
            return shortNumber(value * 48. - 24., " dB");
        return std::to_string(int(std::lround(value * 100.))) + " %";
    }
    std::string save() override {
        std::ostringstream state;
        state << std::setprecision(9);
        for (int index = 0; index < parameters(); ++index)
            state << (index ? ";" : "") << get(index);
        return state.str();
    }
    bool restore(const std::string& state) override {
        std::istringstream stream(state);
        std::string item;
        for (int index = 0; index < parameters() && std::getline(stream, item, ';'); ++index) {
            char* end = nullptr;
            const double value = std::strtod(item.c_str(), &end);
            if (end == item.c_str())
                return false;
            set(index, value);
        }
        return true;
    }

private:
    const DeviceInfo& description() const { return info(); }
    double readValue(int index) const override { return values[size_t(index)]; }
    void writeValue(int index, double value) override {
        values[size_t(index)] = value;
        dirty = true;
    }
    void process(float* audio, const SynthNote*, int, const ModuleClock&) override {
        if (dirty.exchange(false))
            for (int index = 0; index < count; ++index)
                host->setParameter(index, float(values[size_t(index)]));
        const double wet = values[size_t(count)], level = std::pow(10., (values[size_t(count) + 1] * 48. - 24.) / 20.);
        std::copy_n(audio, Block * 2, dry.data());
        host->process(audio);
        for (int i = 0; i < Block * 2; ++i)
            audio[i] = float((dry[size_t(i)] * (1. - wet) + audio[i] * wet) * level);
    }
    const InsertEffect effect;
    const int count;
    std::unique_ptr<InsertHost> host;
    std::array<double, InsertParameters + 2> values{}, start{};
    std::array<float, Block * 2> dry{};
    std::atomic<bool> dirty{false};
};
} // namespace

// The modules of 0.10 -------------------------------------------------------------
class ModuleDevice final : public Device {
public:
    explicit ModuleDevice(const ModuleSettings& wanted)
        : Device(describe(wanted)), settings(wanted), dsp(makeModuleDsp(wanted)) {
        on = settings.on;
        write();
    }
    static DeviceInfo describe(const ModuleSettings& s) {
        DeviceInfo info;
        info.id = "module." + std::to_string(int(s.type)) + "." + std::to_string(s.model);
        info.name = moduleModelName(s.type, s.model);
        info.family = moduleTypeName(s.type);
        info.text = moduleModelOrigin(s.type, s.model);
        info.shelf = "LABS ONE";
        return info;
    }
    int parameters() const override { return ModuleKnobs + 5; }
    std::string parameterId(int index) const override {
        static const char* const names[] = {"niveau", "onde", "vitesse", "profondeur", "cible"};
        return index < ModuleKnobs ? "k" + std::to_string(index) : names[index - ModuleKnobs];
    }
    std::string parameterName(int index) const override {
        static const char* const names[] = {"NIVEAU", "ONDE", "VITESSE", "PROFONDEUR", "CIBLE"};
        return index < ModuleKnobs ? moduleKnobName(settings.type, settings.model, index) : names[index - ModuleKnobs];
    }
    int steps(int index) const override {
        if (index < ModuleKnobs) {
            const double step = moduleKnobStep(settings.type, settings.model, index);
            return step >= .02 ? int(std::lround(1. / step)) + 1 : 0;
        }
        if (index == ModuleKnobs + 1)
            return int(MotionWave::Count);
        return index == ModuleKnobs + 4 ? ModuleKnobs : 0;
    }
    double initial(int index) const override {
        return index < ModuleKnobs ? moduleKnobDefault(settings.type, settings.model, index) : index == ModuleKnobs + 1 ? 0. : .5;
    }
    std::string text(int index, double value) const override {
        if (index < ModuleKnobs)
            return moduleKnobText(settings.type, settings.model, index, value);
        const auto copy = [&] {
            auto s = settings;
            put(s, index, value);
            return s;
        }();
        switch (index - ModuleKnobs) {
        case 0:
            return shortNumber(value * 48. - 24., " dB");
        case 1:
            return motionWaveName(copy.wave);
        case 2:
            return motionRateText(copy.wave, value);
        case 3:
            return shortNumber(copy.depth * 100., " %");
        default:
            return moduleKnobName(settings.type, settings.model, copy.target);
        }
    }
    std::string save() override {
        std::ostringstream state;
        const auto s = read();
        state << std::setprecision(17) << int(s.type) << ';' << s.model;
        for (double knob : s.knobs)
            state << ';' << knob;
        state << ';' << s.level << ';' << int(s.wave) << ';' << s.rate << ';' << s.depth << ';' << s.target;
        return state.str();
    }
    bool restore(const std::string& state) override {
        std::string words = state;
        std::replace(words.begin(), words.end(), ';', ' ');
        std::istringstream stream(words);
        int type = 0, wave = 0;
        ModuleSettings s;
        stream >> type >> s.model;
        for (double& knob : s.knobs)
            stream >> knob;
        stream >> s.level >> wave >> s.rate >> s.depth >> s.target;
        if (!stream || type != int(settings.type) || s.model != settings.model)
            return false;
        s.type = settings.type;
        s.wave = MotionWave(std::clamp(wave, 0, int(MotionWave::Count) - 1));
        assign(s);
        return true;
    }
    ModuleSettings read() {
        ModuleSettings s = settings;
        s.on = on;
        for (int index = 0; index < parameters(); ++index)
            put(s, index, get(index));
        return s;
    }
    void assign(const ModuleSettings& s) {
        on = s.on;
        for (int index = 0; index < parameters(); ++index)
            set(index, take(s, index));
        exact(s);
    }

private:
    // The rounding of a value written as 0..1 and read back must not change a project.
    void exact(const ModuleSettings& s) {
        settings.level = s.level;
        settings.depth = s.depth;
        settings.rate = s.rate;
    }
    static double take(const ModuleSettings& s, int index) {
        switch (index - ModuleKnobs) {
        case 0:
            return s.level;
        case 1:
            return double(s.wave) / (int(MotionWave::Count) - 1);
        case 2:
            return s.rate;
        case 3:
            return (s.depth + 1.) * .5;
        case 4:
            return s.target / double(ModuleKnobs - 1);
        default:
            return s.knobs[size_t(index)];
        }
    }
    static void put(ModuleSettings& s, int index, double value) {
        switch (index - ModuleKnobs) {
        case 0:
            s.level = value;
            break;
        case 1:
            s.wave = MotionWave(int(std::lround(value * (int(MotionWave::Count) - 1))));
            break;
        case 2:
            s.rate = value;
            break;
        case 3:
            if (std::abs((s.depth + 1.) * .5 - value) > 1e-12)
                s.depth = value * 2. - 1.;
            break;
        case 4:
            s.target = int(std::lround(value * (ModuleKnobs - 1)));
            break;
        default:
            s.knobs[size_t(index)] = value;
        }
    }
    void write() {
        DevicePage page, motion;
        page.section = page.name = motion.section = info().name;
        motion.name = "MOUVEMENT";
        motion.picture = Picture::Lfo;
        page.picture = settings.type == ModuleType::Filter                                         ? Picture::Filter
                       : settings.type == ModuleType::Eq                                           ? Picture::Eq
                       : settings.type == ModuleType::Delay                                        ? Picture::Delay
                       : settings.type == ModuleType::Reverb || settings.type == ModuleType::Body ? Picture::Space
                       : settings.type == ModuleType::Granular                                     ? Picture::Grain
                       : settings.type == ModuleType::Chorus                                       ? Picture::Lfo
                                                                                                   : Picture::Drive;
        for (int knob = 0; knob < ModuleKnobs; ++knob)
            if (moduleKnobName(settings.type, settings.model, knob)[0]) {
                page.parameters[size_t(knob)] = knob;
                page.labels[size_t(knob)] = moduleKnobName(settings.type, settings.model, knob);
            }
        const std::array<int, 5> order = {ModuleKnobs + 1, ModuleKnobs + 2, ModuleKnobs + 3, ModuleKnobs + 4, ModuleKnobs};
        for (size_t knob = 0; knob < order.size(); ++knob) {
            motion.parameters[knob] = order[knob];
            motion.labels[knob] = parameterName(order[knob]);
        }
        book = {page, motion};
    }
    double readValue(int index) const override { return take(settings, index); }
    void writeValue(int index, double value) override { put(settings, index, value); }
    void process(float* audio, const SynthNote*, int, const ModuleClock& clock) override {
        if (dsp)
            dsp->process(audio, settings, clock);
    }
    ModuleSettings settings;
    std::unique_ptr<ModuleDsp> dsp;
};

// The light MODULAR of 0.11 ---------------------------------------------------------
class SynthDevice final : public Device {
public:
    explicit SynthDevice(const SynthSettings& wanted)
        : Device({LightModularId, "MODULAR léger", "Synthé", "les 30 sons de la 0.11", "", true, synthSoundCount()}),
          settings(wanted), dsp(makeSynthDsp()) {
        currentSound = settings.sound;
        refreshPages();
    }
    int parameters() const override { return SynthKnobs; }
    std::string parameterId(int index) const override { return "k" + std::to_string(index); }
    std::string parameterName(int index) const override { return synthKnobName(settings, index); }
    int steps(int index) const override {
        const double step = synthKnobStep(settings, index);
        return step >= .02 ? int(std::lround(1. / step)) + 1 : 0;
    }
    double initial(int index) const override { return makeSynth(settings.sound).knobs[size_t(index)]; }
    std::string text(int index, double value) const override {
        auto copy = settings;
        copy.knobs[size_t(index)] = value;
        return synthKnobText(copy, index);
    }
    bool refreshPages() override {
        book.clear();
        for (int number = 0; number < SynthPages; ++number) {
            DevicePage page;
            page.section = "MODULAR";
            page.name = synthPageName(number);
            for (int knob = 0; knob < PageKnobs; ++knob) {
                const int index = number * PageKnobs + knob;
                const auto name = synthKnobName(settings, index);
                if (name.empty())
                    continue;
                page.parameters[size_t(knob)] = index;
                page.labels[size_t(knob)] = name;
            }
            book.push_back(page);
        }
        return true;
    }
    int sounds() const override { return synthSoundCount(); }
    DeviceSound sound(int index) const override { return {synthSoundName(index), synthSoundFamily(index)}; }
    double load(int index) override {
        assign(makeSynth(index));
        return Catalogue::get().trim(LightModularId, index);
    }
    std::string save() override {
        std::ostringstream state;
        const auto s = read();
        state << std::setprecision(17) << s.sound;
        for (double knob : s.knobs)
            state << ';' << knob;
        return state.str();
    }
    bool restore(const std::string& state) override {
        std::string words = state;
        std::replace(words.begin(), words.end(), ';', ' ');
        std::istringstream stream(words);
        SynthSettings s;
        stream >> s.sound;
        for (double& knob : s.knobs)
            stream >> knob;
        if (!stream || s.sound < 0 || s.sound >= synthSoundCount())
            return false;
        assign(s);
        return true;
    }
    SynthSettings read() {
        auto s = settings;
        for (int index = 0; index < SynthKnobs; ++index)
            s.knobs[size_t(index)] = get(index);
        return s;
    }
    void assign(const SynthSettings& next) {
        atRest([&] {
            const auto before = settings.sound;
            for (int index = 0; index < SynthKnobs; ++index)
                writeValue(index, std::isfinite(next.knobs[size_t(index)]) ? std::clamp(next.knobs[size_t(index)], 0., 1.) : 0.);
            settings.sound = next.sound;
            currentSound = next.sound;
            if (before != next.sound)
                refreshPages();
        });
    }
    int voices() const override { return dsp->voices(); }

private:
    double readValue(int index) const override { return settings.knobs[size_t(index)]; }
    void writeValue(int index, double value) override { settings.knobs[size_t(index)] = value; }
    void process(float* audio, const SynthNote* notes, int count, const ModuleClock& clock) override {
        std::fill_n(audio, Block * 2, 0.f);
        dsp->render(audio, settings, clock, notes, count);
    }
    SynthSettings settings;
    std::unique_ptr<SynthDsp> dsp;
};

std::shared_ptr<Device> makeModuleDevice(const ModuleSettings& settings) {
    return settings.type == ModuleType::None ? nullptr : std::make_shared<ModuleDevice>(settings);
}
std::shared_ptr<Device> makeSynthDevice(const SynthSettings& settings) {
    return std::make_shared<SynthDevice>(settings);
}
bool readModule(Device& device, ModuleSettings& settings) {
    auto* module = dynamic_cast<ModuleDevice*>(&device);
    if (module)
        settings = module->read();
    return module;
}
bool writeModule(Device& device, const ModuleSettings& settings) {
    auto* module = dynamic_cast<ModuleDevice*>(&device);
    if (module)
        module->assign(settings);
    return module;
}
bool readSynth(Device& device, SynthSettings& settings) {
    auto* synth = dynamic_cast<SynthDevice*>(&device);
    if (synth)
        settings = synth->read();
    return synth;
}
bool writeSynth(Device& device, const SynthSettings& settings) {
    auto* synth = dynamic_cast<SynthDevice*>(&device);
    if (synth)
        synth->assign(settings);
    return synth;
}

// Cartridges ----------------------------------------------------------------------------
struct Catalogue::Library {
    const LabsCartridge* api = nullptr;
};
class CartridgeDevice final : public Device {
public:
    CartridgeDevice(DeviceInfo info, std::shared_ptr<Catalogue::Library> owner, int product)
        : Device(std::move(info)), library(std::move(owner)), api(*library->api), self(api.create(product, Rate, Block)) {
        if (!self)
            throw std::runtime_error("la machine n'a pas démarré");
        const int count = api.parameters(self);
        knobs.resize(size_t(count));
        for (int index = 0; index < count; ++index)
            api.parameter(self, index, &knobs[size_t(index)]);
        for (int index = 0; index < count; ++index)
            byId.emplace(knobs[size_t(index)].id, index);
        soundCount = api.sounds(self);
        brickCount = api.bricks(self);
        readPages();
    }
    ~CartridgeDevice() override { api.destroy(self); }
    int parameters() const override { return int(knobs.size()); }
    std::string parameterId(int index) const override { return knobs[size_t(index)].id; }
    std::string parameterName(int index) const override { return knobs[size_t(index)].name; }
    int steps(int index) const override { return knobs[size_t(index)].steps; }
    double initial(int index) const override { return knobs[size_t(index)].initial; }
    std::string text(int index, double value) const override {
        char words[64] = "";
        api.text(self, index, float(value), words, sizeof words);
        return words;
    }
    bool refreshPages() override {
        if (api.layout(self) == version)
            return false;
        readPages();
        return true;
    }
    int sounds() const override { return soundCount; }
    DeviceSound sound(int index) const override {
        LabsSound entry{};
        api.sound(self, index, &entry);
        return {entry.name, entry.family};
    }
    double load(int index) override {
        atRest([&] { api.load(self, index); });
        currentSound = index;
        refreshPages();
        wake();
        return Catalogue::get().trim(info().id, index);
    }
    int bricks() const override { return brickCount; }
    DeviceSound brick(int index) const override {
        LabsSound entry{};
        api.brick(self, index, &entry);
        return {entry.name, entry.family};
    }
    bool place(int section, int brick) override {
        bool done = false;
        atRest([&] { done = api.place(self, section, brick); });
        refreshPages();
        return done;
    }
    bool move(int section, int way) override {
        bool done = false;
        atRest([&] { done = api.move(self, section, way); });
        refreshPages();
        return done;
    }
    std::string save() override {
        std::vector<char> state;
        atRest([&] {
            for (int size = api.save(self, nullptr, 0); size > int(state.size());) {
                state.resize(size_t(size));
                size = api.save(self, state.data(), size);
                if (size <= int(state.size()))
                    state.resize(size_t(size));
            }
        });
        return encodeState(state.data(), state.size());
    }
    bool restore(const std::string& state) override {
        std::vector<char> data;
        if (!decodeState(state, data))
            return false;
        bool done = false;
        atRest([&] { done = data.empty() || api.restore(self, data.data(), int(data.size())); });
        refreshPages();
        wake();
        return done;
    }

private:
    void readPages() {
        version = api.layout(self);
        book.clear();
        for (int index = 0; index < api.pages(self); ++index) {
            LabsPage raw{};
            if (!api.page(self, index, &raw))
                continue;
            DevicePage page;
            page.section = raw.section;
            page.name = raw.name;
            page.sectionIndex = raw.sectionIndex;
            page.picture = Picture(std::clamp(raw.picture, 0, int(Picture::Eq)));
            for (int knob = 0; knob < PageKnobs; ++knob) {
                page.parameters[size_t(knob)] = raw.parameters[knob];
                page.labels[size_t(knob)] = raw.labels[knob];
            }
            book.push_back(page);
        }
    }
    double readValue(int index) const override { return api.get(self, index); }
    void writeValue(int index, double value) override { api.set(self, index, float(value)); }
    void process(float* audio, const SynthNote* notes, int count, const ModuleClock& clock) override {
        static_assert(sizeof(LabsNote) == sizeof(SynthNote), "the notes cross as they are");
        const LabsClock time{clock.tempo, clock.quarters, clock.playing};
        api.process(self, audio, Block, reinterpret_cast<const LabsNote*>(notes), count, &time);
    }
    std::shared_ptr<Catalogue::Library> library;
    const LabsCartridge& api;
    void* self;
    std::vector<LabsParameter> knobs;
    std::map<std::string, int> byId;
    int soundCount = 0, brickCount = 0, version = 0;
};

// One name for one kind of effect, wherever it comes from.
static std::string commonFamily(const std::string& family) {
    static const std::map<std::string, const char*> same = {
        {"Ambience", "Réverbe"}, {"Reverb", "Réverbe"},     {"Espace", "Réverbe"},         {"Creative", "Disto"},
        {"Bitcrusher", "Lo-Fi"}, {"Chorus", "Modulation"},  {"Delay", "Délai"},            {"EQ", "Égaliseur"},
        {"Granulaire", "Grain"}, {"Ring mod", "Glitch"},    {"Double corps", "Résonance"}, {"FM", "Glitch"}};
    const auto found = same.find(family);
    return found == same.end() ? family : found->second;
}
Catalogue& Catalogue::get() {
    static Catalogue catalogue;
    return catalogue;
}
Catalogue::Catalogue() {
    // The families of KICK, in French.
    static const std::map<std::string, const char*> french = {{"Filter", "Filtre"},
                                                              {"EQ", "Égaliseur"},
                                                              {"Dynamics", "Dynamique"},
                                                              {"Saturation", "Saturation"},
                                                              {"Distortion", "Disto"},
                                                              {"Reverb", "Réverbe"},
                                                              {"Delay", "Délai"},
                                                              {"Pitch / Glitch", "Glitch"},
                                                              {"Rhythmic", "Rythme"},
                                                              {"Modulation", "Rythme"},
                                                              {"Lo-Fi", "Lo-Fi"},
                                                              {"Amp / Cabinet", "Ampli"},
                                                              {"Stereo / Utility", "Outil"},
                                                              {"Utility / Gain", "Outil"}};
    for (const auto& effect : insertEffectCatalog()) {
        const auto family = french.find(effect.category);
        entries.push_back({"kick." + std::string(effect.name), effect.name,
                           family == french.end() ? effect.category : family->second, "", "KICK", false, 0});
    }
    for (int type = 1; type < int(ModuleType::Count); ++type)
        for (int model = 0; model < moduleModelCount(ModuleType(type)); ++model)
            entries.push_back(ModuleDevice::describe(makeModule(ModuleType(type), model)));
    for (auto& entry : entries)
        entry.family = commonFamily(entry.family);
}
void Catalogue::open(const std::string& wanted) {
    folder = wanted;
    files.clear();
    entries.erase(std::remove_if(entries.begin(), entries.end(),
                                 [](const DeviceInfo& entry) {
                                     return entry.shelf != "KICK" && entry.shelf != "LABS ONE";
                                 }),
                  entries.end());
    const auto root = std::filesystem::u8path(folder);
    // file|id|kind|name|family|text|shelf|sounds
    std::ifstream list(root / "liste.txt");
    std::string line;
    std::vector<DeviceInfo> read;
    while (std::getline(list, line)) {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        std::vector<std::string> words;
        std::istringstream stream(line);
        for (std::string word; std::getline(stream, word, '|');)
            words.push_back(word);
        if (words.size() < 8 || words[0].empty() || words[0][0] == '#')
            continue;
#ifdef _WIN32
        const auto file = root / std::filesystem::u8path(words[0] + ".dll");
#else
        const auto file = root / std::filesystem::u8path(words[0] + ".so");
#endif
        std::error_code problem;
        if (!std::filesystem::exists(file, problem))
            continue;
        read.push_back({words[1], words[3], words[2] == "0" ? words[4] : commonFamily(words[4]), words[5], words[6], words[2] == "0", std::atoi(words[7].c_str())});
        files[words[1]] = file.u8string();
    }
    entries.insert(entries.begin(), read.begin(), read.end());
    trims.clear();
    std::ifstream levels(root / "niveaux.txt");
    while (std::getline(levels, line)) { // id dB dB dB...
        std::istringstream stream(line);
        std::string id;
        stream >> id;
        auto& all = trims[id];
        for (double value; stream >> value;)
            all.push_back(value);
    }
}
double Catalogue::trim(const std::string& id, int sound) const {
    const auto found = trims.find(id);
    return found == trims.end() || sound < 0 || sound >= int(found->second.size())
               ? 0.
               : std::clamp(found->second[size_t(sound)], -24., 24.);
}
const DeviceInfo* Catalogue::find(const std::string& id) const {
    const auto found = std::find_if(entries.begin(), entries.end(), [&](const auto& entry) { return entry.id == id; });
    return found == entries.end() ? nullptr : &*found;
}
std::vector<const DeviceInfo*> Catalogue::instruments() const {
    std::vector<const DeviceInfo*> result;
    for (const auto& entry : entries)
        if (entry.instrument)
            result.push_back(&entry);
    return result;
}
std::vector<std::string> Catalogue::shelves() const {
    std::vector<std::string> result;
    for (const auto& entry : entries)
        if (!entry.instrument && std::find(result.begin(), result.end(), entry.shelf) == result.end())
            result.push_back(entry.shelf);
    return result;
}
std::vector<std::string> Catalogue::families() const {
    std::vector<std::string> result;
    for (const auto& entry : entries)
        if (!entry.instrument && std::find(result.begin(), result.end(), entry.family) == result.end())
            result.push_back(entry.family);
    std::sort(result.begin(), result.end());
    return result;
}
std::vector<const DeviceInfo*> Catalogue::effects(const std::string& shelf) const {
    std::vector<const DeviceInfo*> result;
    for (const auto& entry : entries)
        if (!entry.instrument && (entry.shelf == shelf || entry.family == shelf))
            result.push_back(&entry);
    return result;
}
std::shared_ptr<Device> Catalogue::make(const std::string& id, std::string& error) {
    // A freeze makes its own copies, on its own thread.
    static std::mutex making;
    std::lock_guard<std::mutex> lock(making);
    try {
        if (id == LightModularId)
            return makeSynthDevice(makeSynth(0));
        if (id.rfind("module.", 0) == 0) {
            int type = 0, model = 0;
            if (std::sscanf(id.c_str(), "module.%d.%d", &type, &model) != 2 || type <= 0 || type >= int(ModuleType::Count) ||
                model < 0 || model >= moduleModelCount(ModuleType(type))) {
                error = "Module inconnu : " + id;
                return nullptr;
            }
            return makeModuleDevice(makeModule(ModuleType(type), model));
        }
        const auto* entry = find(id);
        if (!entry) {
            error = "Cette cartouche n'est pas installée : " + id;
            return nullptr;
        }
        if (entry->shelf == "KICK") {
            for (const auto& effect : insertEffectCatalog())
                if (id == "kick." + std::string(effect.name))
                    return std::make_shared<EffectDevice>(*entry, effect.effect);
            return nullptr;
        }
        const auto file = files.at(id);
        auto& library = libraries[file];
        if (!library) {
            LabsCartridgeEntry start = nullptr;
#ifdef _WIN32
            const auto handle = LoadLibraryW(std::filesystem::u8path(file).c_str());
            if (handle)
                start = reinterpret_cast<LabsCartridgeEntry>(reinterpret_cast<void*>(GetProcAddress(handle, "labs_cartridge")));
            const std::string reason = "code " + std::to_string(GetLastError());
#else
            auto* handle = dlopen(file.c_str(), RTLD_NOW | RTLD_LOCAL);
            if (handle)
                start = reinterpret_cast<LabsCartridgeEntry>(dlsym(handle, "labs_cartridge"));
            const char* text = handle && start ? nullptr : dlerror();
            const std::string reason = text ? text : "";
#endif
            const auto* api = start ? start() : nullptr;
            if (!api || api->abi != LABS_CARTRIDGE_ABI) {
                error = "Cartouche refusée : " + entry->name + (reason.empty() ? "" : " (" + reason + ")");
                return nullptr;
            }
            library = std::make_shared<Library>();
            library->api = api;
        }
        for (int product = 0; product < library->api->products(); ++product)
            if (id == library->api->product(product)->id) {
                auto device = std::make_shared<CartridgeDevice>(*entry, library, product);
                // A loud effect starts with its own output knob lower: -24 to +12 dB.
                if (const double decibels = entry->instrument ? 0. : trim(id, 0); decibels != 0.)
                    for (const auto& page : device->pages())
                        for (int knob = 0; knob < PageKnobs; ++knob)
                            if (page.labels[size_t(knob)] == "SORTIE" && page.parameters[size_t(knob)] >= 0)
                                device->set(page.parameters[size_t(knob)], std::clamp((decibels + 24.) / 36., 0., 1.));
                return device;
            }
        error = "Machine absente de sa cartouche : " + entry->name;
    } catch (const std::exception& problem) {
        error = "Cartouche non chargée : " + std::string(problem.what());
    }
    return nullptr;
}
void Catalogue::close() {
    for (auto& [file, library] : libraries)
        if (library)
            library->api->finish();
    libraries.clear();
}

} // namespace lab
