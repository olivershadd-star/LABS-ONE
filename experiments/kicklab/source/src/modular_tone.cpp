#include "modular_tone.hpp"
#include "engine.hpp"
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <charconv>
#include "../vendor/AudIO/3rdparty/AudioFile.h"
#include "Engine.h"
#include "ms1_tone.hpp"
#include "RackSchema.h"
#include <iomanip>
#include <sstream>
#include <string_view>

namespace lab {
#include "modular_controls.inc"
#include "modular_preset_io.inc"
int toneSlotIdentity(const TonePatch& patch, int slot) {
    return anks::rackOrders()[size_t(patch.order)][size_t(slot)];
}

void moveToneSlot(TonePatch& patch, int from, int to) {
    const auto& orders = anks::rackOrders();
    auto order = orders[size_t(patch.order)];
    if (from < to)
        std::rotate(order.begin() + from, order.begin() + from + 1, order.begin() + to + 1);
    else if (from > to)
        std::rotate(order.begin() + to, order.begin() + from, order.begin() + from + 1);
    patch.order = int(std::find(orders.begin(), orders.end(), order) - orders.begin());
}

struct ModularTone::Impl {
    struct Gate {
        uint64_t token = 0;
        int note = -1;
        int velocity = 0;
        int steps = 0;
        int ratchets = 0;
        double interval = 0;
        double remaining = 0;
        uint64_t age = 0;
        bool rendered = false;
        bool releasePending = false;
        int oneShotFrames = 0;
        int holdFrames=0,fadeFrames=0;
    };
    static constexpr int VoiceCount = 4;
    std::unique_ptr<anks::PolyphonicEngine<VoiceCount>> engine;
    std::unique_ptr<Ms1Tone<VoiceCount>> ms1;
    std::shared_ptr<const ModularSource> source;
    explicit Impl(ToneInstrument instrument){
        if(instrument==ToneInstrument::Ms1)ms1=std::make_unique<Ms1Tone<VoiceCount>>();
        else engine=std::make_unique<anks::PolyphonicEngine<VoiceCount>>();
    }
    std::array<Gate, VoiceCount> gates{};
    uint64_t age = 0;

    void release(size_t index) {
        auto& gate = gates[index];
        if (gate.note >= 0) {
            if(gate.fadeFrames){
                if(engine)engine->control(int(index)+1,120,0);
                else ms1->silence(index);
            }else noteOff(index);
        }
        gate = {};
    }

    void noteOff(size_t index){
        if(ms1)ms1->noteOff(index);
        else engine->noteOff(gates[index].note,int(index)+1,int(index)+1);
    }
    void start(size_t index) {
        auto& gate = gates[index];
        if(ms1)ms1->noteOn(index,gate.note,gate.velocity);
        else engine->noteOn(gate.note,int(index)+1,gate.velocity/127.,int(index)+1);
    }
};

ModularTone::ModularTone(const TonePatch& patch) : impl(std::make_unique<Impl>(patch.instrument)) {
    if(impl->ms1){setPatch(patch);return;}
    impl->engine->parameters.bodiesOn = false;
    impl->engine->parameters.release = .12;
    impl->engine->parameters.outputDb = -6;
    setPatch(patch);
    impl->engine->prepare(Rate);
}

ModularTone::~ModularTone() = default;

void ModularTone::setPatch(const TonePatch& patch) {
    if(impl->ms1){impl->ms1->setPatch(patch.ms1);return;}
    auto& p = impl->engine->parameters;
    p.waveform = patch.waveform==5?0:patch.waveform;
    p.noSource=patch.waveform==5;
    if(impl->source!=patch.source){
        stop();
        impl->source=patch.source;
        impl->engine->sample=impl->source?&impl->source->sample:nullptr;
    }
    p.useSample=bool(patch.source);
    p.loop=patch.modular.loop;
    p.root=patch.modular.root;
    p.inputDb=patch.modular.inputDb;
    p.outputDb=patch.modular.outputDb;
    p.attack=patch.modular.attack;
    p.release=patch.modular.release;
    const auto& fm=patch.modular.fm;
    p.fm={patch.modular.legacyFm,fm[0],fm[1],fm[2],fm[3],fm[4],fm[5],fm[6],fm[7],fm[8],fm[9]};
    p.rack.enabled = true;
    p.rack.order = patch.order;
    for (size_t i = 0; i < patch.slots.size(); ++i) {
        const auto& slot = patch.slots[i];
        const auto& v = slot.values;
        anks::RackParameters module;
        module.type = slot.type;
        module.on = !slot.bypass;
        if(!slot.fields.empty()){
            auto& p=module;
            const auto v=[&](size_t index){return slot.fields[index];};
#include "modular_fields.inc"
            p.on=!slot.bypass;
            impl->engine->parameters.rack.modules[i]=p;
            continue;
        }
        module.mix = v[6];
        module.level = v[7] * 36. - 24.;
        switch (anks::ModuleType(slot.type)) {
        case anks::ModuleType::Filter:
            module.cutoff = 30. * std::pow(600., v[0]);
            module.q = .5 + v[1] * 11.5;
            module.filterMode = int(std::round(v[2] * 4.));
            module.lfoRate = .02 * std::pow(1000., v[3]);
            module.lfoDepth = v[4] * 5.;
            module.lfoShape = int(std::round(v[5]));
            break;
        case anks::ModuleType::Saturation:
            module.drive = v[0] * 36.;
            module.tone = 30. * std::pow(600., v[1]);
            module.distoMode = int(std::round(v[2] * 2.));
            break;
        case anks::ModuleType::Delay:
            module.time = .01 + v[0] * 1.99;
            module.feedback = v[1] * .95;
            module.delaySpread = v[2];
            module.delaySaturation = 1. + v[3] * 7.;
            break;
        default:
            break;
        }
        p.rack.modules[i] = module;
    }
}

void ModularTone::play(int note, int velocity, uint64_t token, int steps, int ratchets, double interval,int holdFrames,int fadeFrames) {
    const auto& gates = impl->gates;
    auto gate = std::find_if(gates.begin(), gates.end(), [=](const auto& candidate) {
        return !token && !candidate.token && candidate.note == note;
    });
    if (gate == gates.end())
        gate = std::find_if(gates.begin(), gates.end(), [](const auto& candidate) { return candidate.note < 0; });
    if (gate == gates.end())
        gate = std::min_element(gates.begin(), gates.end(), [](const auto& a, const auto& b) { return a.age < b.age; });
    const auto index = size_t(gate - gates.begin());
    impl->release(index);
    impl->gates[index] = {token, note, velocity, steps, ratchets, interval, interval, ++impl->age};
    impl->gates[index].holdFrames=holdFrames;
    impl->gates[index].fadeFrames=fadeFrames;
    if(impl->engine)impl->engine->setExpression(int(index)+1,1.);
    if (!token && !steps) impl->gates[index].oneShotFrames=Rate/8;
    impl->start(index);
}

void ModularTone::release(uint64_t token) {
    for (size_t i = 0; i < impl->gates.size(); ++i)
        if (auto& gate=impl->gates[i];gate.note>=0&&gate.token==token){
            if (gate.rendered) impl->release(i);
            else gate.releasePending=true;
        }
}

void ModularTone::advanceStep() {
    for (size_t i = 0; i < impl->gates.size(); ++i) {
        auto& gate = impl->gates[i];
        if (!gate.fadeFrames && gate.steps > 0 && --gate.steps == 0)
            impl->release(i);
    }
}

void ModularTone::stop() {
    if(impl->ms1)impl->ms1->stop();
    else impl->engine->panic();
    impl->gates = {};
}

bool ModularTone::active() const { return impl->ms1?impl->ms1->active():impl->engine->activeVoices()>0; }

bool ModularTone::render(float* left, float* right, double tempo, double ppq, bool playing) {
    if (!active()) return false;
    auto& engine = impl->engine;
    if(engine){
        engine->parameters.rack.bpm = tempo;
        engine->parameters.rack.ppq = ppq;
        engine->parameters.rack.clockRunning = playing;
        engine->beginBlock();
    }
    std::array<float,Block> synthLeft{},synthRight{};
    for (int frame = 0; frame < Block; ++frame) {
        std::array<float,Impl::VoiceCount> gains;
        gains.fill(1.f);
        for (size_t i = 0; i < impl->gates.size(); ++i) {
            auto& gate = impl->gates[i];
            if(gate.fadeFrames){
                gains[i]=std::min(1.f,float(gate.holdFrames)/gate.fadeFrames);
                if(engine)engine->setExpression(int(i)+1,gains[i]);
                if(gate.holdFrames==0){
                    impl->release(i);
                    continue;
                }
                --gate.holdFrames;
            }
            if (gate.oneShotFrames > 0 && --gate.oneShotFrames == 0) impl->release(i);
            if (gate.ratchets > 0 && --gate.remaining <= 0.) {
                impl->noteOff(i);
                impl->start(i);
                --gate.ratchets;
                gate.remaining += gate.interval;
            }
        }
        anks::Stereo stereo;
        if(impl->ms1){
            const auto output=impl->ms1->next(gains);
            synthLeft[frame]=output[0];
            synthRight[frame]=output[1];
        }else stereo=engine->nextStereo();
        left[frame] += float(stereo.left);
        right[frame] += float(stereo.right);
    }
    if(impl->ms1){
        impl->ms1->process(synthLeft.data(),synthRight.data());
        for(int i=0;i<Block;++i){left[i]+=synthLeft[i];right[i]+=synthRight[i];}
    }
    for (size_t i = 0; i < impl->gates.size(); ++i) {
        auto& gate=impl->gates[i];
        if (gate.releasePending) impl->release(i);
        else if (gate.note>=0) gate.rendered=true;
    }
    return true;
}
}
