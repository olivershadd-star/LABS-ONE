#include "modular_tone.hpp"
#include <algorithm>
#include <cmath>
#include <string_view>
#include <initializer_list>
#include <utility>
#include <vector>

namespace lab {
namespace {
struct FactoryPreset {
    const char* name;
    const char* category;
    std::vector<std::pair<const char*, float>> values;
};
#include "../vendor/MS1/FactoryBank.inc"

const std::vector<std::string> modularNames={
    "Init · sinus","Double corps","FM · source","Wavetable · source",
    "Granulaire · chorus","Freeze spectral · délai","Surge · waveshaper et rotary",
    "Semi-modulaire · peigne"
};

double timeRatio(double seconds,double minimum,double range){
    return std::sqrt(std::clamp((seconds-minimum)/range,0.,1.));
}
TonePatch ms1Preset(int index){
    TonePatch patch;
    patch.instrument=ToneInstrument::Ms1;
    const auto& preset=factoryPresets()[size_t(index)];
    const auto get=[&](std::string_view id,double fallback){
        for(const auto& item:preset.values)if(id==item.first)return double(item.second);
        return fallback;
    };
    auto& x=patch.ms1;
    x[Ms1Osc][0]=get("position",.3);
    x[Ms1Osc][8]=get("oscBPos",.5);
    x[Ms1Osc][11]=(100.+get("oscBTune",0.))/200.;
    const double level=get("oscBLevel",0.);
    x[Ms1Sources][0]=level/(1.+level);
    x[Ms1Sources][1]=get("subLevel",0.);
    x[Ms1Sources][3]=get("noiseLevel",0.);
    x[Ms1Sources][13]=get("ringAmount",0.);
    x[Ms1Sources][15]=.5+get("pitchEnvAmt",0.)/48.;
    const int filter=int(get("filterType",0.));
    const std::array<double,12> filterTypes={0.,0.,.8,.6,.6,.4,0.,.2,.4,.6,.8,1.};
    x[Ms1Filters][0]=filterTypes[std::clamp(filter,0,11)];
    x[Ms1Filters][1]=std::log(std::max(35.,get("cutoff",2000.))/35.)/std::log(500.);
    x[Ms1Filters][2]=(get("resonance",.7)-.5)/9.5;
    x[Ms1Filters][3]=get("drive",0.);
    x[Ms1Filters][4]=.5+get("fltEnvAmount",0.)*.5;
    x[Ms1Envelopes][0]=timeRatio(get("attack",.01),.003,.5);
    x[Ms1Envelopes][1]=timeRatio(get("decay",.2),.01,2.);
    x[Ms1Envelopes][2]=get("sustain",.7);
    x[Ms1Envelopes][3]=timeRatio(get("release",.3),.015,.65);
    x[Ms1Envelopes][5]=timeRatio(get("fltDecay",.4),.01,2.);
    x[Ms1Envelopes][6]=get("fltSustain",.3);
    x[Ms1Envelopes][13]=timeRatio(get("pitchEnvDecay",.08),.01,2.);
    x[Ms1Lfo][0]=std::min(3.,get("lfoShape",0.))/3.;
    x[Ms1Lfo][1]=std::log(get("lfoRate",1.)/.05)/std::log(400.);
    x[Ms1Lfo][4]=std::min(3.,get("lfo2Shape",0.))/3.;
    x[Ms1Lfo][5]=std::log(get("lfo2Rate",.5)/.05)/std::log(400.);
    x[Ms1Effects][4]=get("chorusMix",0.);
    x[Ms1Effects][5]=get("delayTime",350.)/1000.;
    x[Ms1Effects][6]=get("delayFeedback",.35)/.9;
    x[Ms1Effects][7]=get("delayMix",0.);
    x[Ms1Effects][13]=get("reverbSize",.45);
    x[Ms1Effects][15]=get("reverbMix",0.);
    x[Ms1Output][4]=.5+get("voiceGain",0.)/24.;
    x[Ms1Output][5]=get("distAmt",0.);
    x[Ms1Output][6]=x[Ms1Output][5]>0.?1.:0.;
    x[Ms1Output][7]=get("distType",0.)/3.;
    x[Ms1Output][8]=get("detune",15.)/100.;
    x[Ms1Output][9]=std::clamp(get("unison",1.)-1.,0.,6.)/6.;
    x[Ms1Output][10]=get("spread",.6);
    const auto modSource=[](int value){
        switch(value){case 1:return 1;case 8:return 2;case 14:return 3;case 15:return 4;
        case 2:return 7;case 3:return 6;case 13:return 8;case 4:return 9;case 5:return 10;default:return 0;}
    };
    const auto modDestination=[](int value){
        switch(value){case 1:return 0;case 2:return 1;case 3:return 2;case 21:return 3;
        case 9:return 4;case 5:return 6;case 16:return 7;default:return -1;}
    };
    int route=0;
    for(int i=1;i<=6&&route<4;++i){
        const std::string prefix="mx"+std::to_string(i);
        const int from=modSource(int(get(prefix+"Src",0.))),to=modDestination(int(get(prefix+"Dst",0.)));
        if(!from||to<0)continue;
        const int offset=route++*4;
        x[Ms1Routes][offset]=from/10.;
        x[Ms1Routes][offset+1]=to/7.;
        x[Ms1Routes][offset+2]=.5+get(prefix+"Amt",0.)*.5;
        x[Ms1Routes][offset+3]=std::min(2.,get(prefix+"Crv",0.))/2.;
    }
    for(auto& page:x)for(auto& control:page)control=std::clamp(control,0.,1.);
    return patch;
}
}

const std::vector<std::string>& tonePresetNames(ToneInstrument instrument){
    if(instrument==ToneInstrument::Modular)return modularNames;
    static const auto names=[]{
        std::vector<std::string> result;
        for(const auto& p:factoryPresets())result.push_back(std::string(p.category)+" · "+p.name);
        return result;
    }();
    return names;
}
TonePatch factoryTonePreset(ToneInstrument instrument,int index){
    if(index<0||index>=int(tonePresetNames(instrument).size()))index=0;
    if(instrument==ToneInstrument::Ms1)return ms1Preset(index);
    TonePatch patch;
    const auto chain=[&](std::initializer_list<int> types){
        size_t slot=0;
        for(const int type:types)patch.slots[slot++]=defaultModularSlot(type);
    };
    switch(index){
    case 1:patch.waveform=0;chain({1,2});break;
    case 2:patch.waveform=5;chain({14,5});break;
    case 3:patch.waveform=5;chain({15,6});break;
    case 4:patch.waveform=2;chain({4,6});break;
    case 5:patch.waveform=2;chain({8,5});break;
    case 6:patch.waveform=3;chain({16,18});break;
    case 7:patch.waveform=3;chain({9,13});break;
    }
    return patch;
}
}
