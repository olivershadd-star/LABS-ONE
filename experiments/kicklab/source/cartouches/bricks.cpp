// SPDX-License-Identifier: AGPL-3.0-or-later
// One brick of MODULAR or of BBD Lab, alone, as an effect of any track.
#include "brick_names.hpp"
#include "Engine.h"
#include "RackSchema.h"
#include "ModuleFieldCatalog.h"

namespace cart {
#ifdef LABS_BBD
#define LABS_PREFIX "bbd.brique."
static constexpr int offered[] = {30, 33, 31, 34};
static constexpr const char* where = "LABO";
#else
#define LABS_PREFIX "modular.brique."
static constexpr int offered[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 26};
static constexpr const char* where = "MODULAR";
#endif
static std::vector<LabsProduct> all() {
    static std::vector<std::string> ids; // the table keeps pointers
    ids.reserve(64);
    std::vector<LabsProduct> list;
    for (const int type : offered) {
        ids.push_back(std::string(LABS_PREFIX) + brickName(type)->id);
        list.push_back({ids.back().c_str(), brickName(type)->name, brickName(type)->family, where, LABS_EFFECT});
    }
    return list;
}
const std::vector<LabsProduct> products = all();

namespace {
struct Field {
    juce::String id, label;
    float low, high, step, initial, skew;
};
class Brick final : public juce::AudioProcessor {
public:
    explicit Brick(int wanted) : type(wanted) {
        const auto add = [&](const auto& field) {
            juce::NormalisableRange<float> range(field.min, field.max, field.step, field.skew);
            auto* knob = new juce::AudioParameterFloat(juce::ParameterID{field.id, 1}, juce::String::fromUTF8(field.label),
                                                       range, field.initial);
            addParameter(knob);
            return knob;
        };
        for (size_t index = 0; index < anks::rackFields.size(); ++index) {
            const auto& field = anks::rackFields[index];
            const bool common = index <= 2; // on, mix and level
            if (common || modular_control::detailField(field, type, false) ||
                (type == anks::Module::Filter && modular_control::detailField(field, type, true)) || juce::String(field.id) == "dsp_v2")
                rack[index] = add(field);
        }
        for (size_t index = 0; index < anks::lightFields.size(); ++index)
            if (anks::lightFields[index].group == type)
                light[index] = add(anks::lightFields[index]);
        for (size_t index = 0; index < anks::lifeFields.size(); ++index)
            if (anks::lifeFields[index].group == type)
                life[index] = add(anks::lifeFields[index]);
    }
    void prepareToPlay(double rate, int) override {
        dsp = std::make_unique<anks::StereoRackModule>();
        dsp->prepare(rate);
        first = true;
    }
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi) override {
        for (const auto event : midi) {
            const auto message = event.getMessage();
            if (message.isNoteOn()) {
                hz = juce::MidiMessage::getMidiNoteInHertz(message.getNoteNumber());
                ++held;
                heard = true;
                dsp->setGate(true);
            } else if (message.isNoteOff())
                held = std::max(0, held - 1);
            else if (message.isAllNotesOff())
                held = 0;
            if (heard && held == 0)
                dsp->setGate(false);
        }
        anks::RackParameters p;
        p.type = type;
        const auto v = [&](size_t index) {
            return rack[index] ? rack[index]->get() : index == 0 ? 1.f : anks::rackFields[index].initial;
        };
        for (size_t index = 0; index < light.size(); ++index)
            if (light[index])
                p.light.v[index] = light[index]->get();
        for (size_t index = 0; index < life.size(); ++index)
            if (life[index])
                p.life.v[index] = life[index]->get();
#include "brick_map.inc"
        double tempo = 120., quarters = 0.;
        bool playing = true;
        if (auto* head = getPlayHead())
            if (const auto at = head->getPosition()) {
                tempo = at->getBpm().orFallback(120.);
                quarters = at->getPpqPosition().orFallback(0.);
                playing = at->getIsPlaying();
            }
        dsp->configure(p, hz, tempo, quarters, first, playing);
        if (first)
            dsp->setGate(true);
        first = false;
        auto *left = audio.getWritePointer(0), *right = audio.getWritePointer(1);
        for (int frame = 0; frame < audio.getNumSamples(); ++frame) {
            const auto out = dsp->next({left[frame], right[frame]});
            left[frame] = float(out.left);
            right[frame] = float(out.right);
        }
    }
    const juce::String getName() const override { return "Brique"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8.; }
    bool hasEditor() const override { return false; }
    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock& data) override {
        juce::StringArray words;
        for (auto* parameter : getParameters())
            words.add(dynamic_cast<juce::HostedAudioProcessorParameter*>(parameter)->getParameterID() + "=" +
                      juce::String(parameter->getValue(), 7));
        const auto text = words.joinIntoString(";").toStdString();
        data.replaceAll(text.data(), text.size());
    }
    void setStateInformation(const void* data, int size) override {
        for (const auto& word : juce::StringArray::fromTokens(juce::String::fromUTF8(static_cast<const char*>(data), size), ";", ""))
            for (auto* parameter : getParameters())
                if (dynamic_cast<juce::HostedAudioProcessorParameter*>(parameter)->getParameterID() ==
                    word.upToFirstOccurrenceOf("=", false, false))
                    parameter->setValueNotifyingHost(word.fromFirstOccurrenceOf("=", false, false).getFloatValue());
    }
    const int type;

private:
    std::array<juce::AudioParameterFloat*, anks::rackFields.size()> rack{};
    std::array<juce::AudioParameterFloat*, anks::lightFields.size()> light{};
    std::array<juce::AudioParameterFloat*, anks::lifeFields.size()> life{};
    std::unique_ptr<anks::StereoRackModule> dsp;
    double hz = 110.;
    int held = 0;
    bool first = true, heard = false;
};
struct BrickMachine : Machine {
    explicit BrickMachine(int type) : real(type) {}
    juce::AudioProcessor& processor() override { return real; }
    void write(Book& book) override {
        const auto& name = *brickName(real.type);
        book.section(fr(name.name));
        juce::StringArray knobs;
        for (auto* parameter : real.getParameters()) {
            const auto id = dynamic_cast<juce::HostedAudioProcessorParameter*>(parameter)->getParameterID();
            if (id != "mix" && id != "level" && id != "dsp_v2" && id != "on")
                knobs.add(id + "|" + brickLabel(id, parameter->getName(60)));
        }
        // The dose and the output close the first page.
        knobs.insert(std::min(6, knobs.size()), fr("mix|MÉLANGE"));
        knobs.insert(std::min(7, knobs.size()), "level|SORTIE");
        book.pages(fr(name.name), name.picture, knobs);
        book.hide("dsp_v2");
        book.hide("on"); // LABS ONE switches the whole effect
        book.rest();
    }
    juce::String words(const juce::String& id, float value) override {
        for (auto* parameter : real.getParameters())
            if (auto* knob = dynamic_cast<juce::AudioParameterFloat*>(parameter); knob && knob->paramID == id)
                return brickWords(id, juce::roundToInt(knob->range.convertFrom0to1(value)));
        return {};
    }
    Brick real;
};
} // namespace
std::unique_ptr<Machine> makeMachine(int product) {
    return std::make_unique<BrickMachine>(offered[product]);
}
} // namespace cart
