#pragma once

#include "../vendor/MS1/BasicWaves.h"
#include "../vendor/MS1/Character.h"
#include "engine.hpp"

namespace lab {
template<size_t VoiceCount>
class Ms1Tone {
    static constexpr int TableSize = 512;
    static constexpr int Levels = 18;
    using Wave = std::array<float,TableSize>;
    using Bank = std::array<std::array<Wave,8>,Levels>;

    static const Bank& basicBank(){
        static const auto bank=[]{
            Bank waves{};
            for(int level=0;level<Levels;++level){
                const int harmonics=ms::maxHarmonicsForLevel(level,TableSize/2-1);
                for(int wave=0;wave<8;++wave){
                    auto& table=waves[level][wave];
                    for(int h=1;h<=harmonics;++h){
                        const auto amplitude=ms::basicAmp(wave,h);
                        if(amplitude==0)continue;
                        for(int i=0;i<TableSize;++i)
                            table[i]+=amplitude*float(std::sin(ms::twoPi*h*i/TableSize));
                    }
                    float peak=1.f;
                    for(float value:table)peak=std::max(peak,std::abs(value));
                    for(auto& value:table)value/=peak;
                }
            }
            return waves;
        }();
        return bank;
    }

    struct Voice {
        std::array<double,2> phase{},increment{};
        std::array<int,2> level{};
        float envelope=0,velocity=0;
        bool active=false,held=false;
        ms::NlFilter filter;
    };
    std::array<Voice,VoiceCount> voices{};
    const Bank& bank=basicBank();
    float attack=1,release=0,cutoff=3000,q=.7f,drive=0,mix=.5f,detune=0;
    std::array<double,2> position{};

    float read(int level,double wave,double phase)const {
        const int shape=int(wave);
        const auto& a=bank[level][shape];
        const auto& b=bank[level][std::min(shape+1,7)];
        const double index=phase*TableSize;
        const int sample=int(index);
        const auto interp=[&](const Wave& table){
            return ms::cubic4(table[(sample+TableSize-1)%TableSize],table[sample%TableSize],
                              table[(sample+1)%TableSize],table[(sample+2)%TableSize],float(index-sample));
        };
        const float x=interp(a);
        return x+(interp(b)-x)*float(wave-shape);
    }

public:
    void setPatch(const std::array<double,8>& value){
        position={7*value[0],7*value[1]};
        mix=float(value[2]);
        detune=float(value[3]*24-12);
        cutoff=float(35*std::pow(500.,value[4]));
        q=float(.5+9.5*value[5]);
        attack=float(1./(Rate*(.003+.5*value[6]*value[6])));
        release=float(std::exp(-1./(Rate*(.015+.65*value[7]*value[7]))));
        for(auto& voice:voices){
            const auto hz=voice.increment[0]*Rate*std::exp2(detune/12.);
            voice.increment[1]=hz/Rate;
            voice.level[1]=ms::levelForFrequencyHalfOctave(hz,Levels);
            voice.filter.set(ms::NlFilter::Ladder,Rate,cutoff,q,drive);
        }
    }
    void noteOn(size_t index,int note,int velocity){
        auto& voice=voices[index];
        voice={};
        voice.held=voice.active=true;
        voice.velocity=velocity/127.f;
        const auto hz=440.*std::exp2((note-69)/12.);
        const auto second=hz*std::exp2(detune/12.);
        voice.increment={hz/Rate,second/Rate};
        voice.level={ms::levelForFrequencyHalfOctave(hz,Levels),ms::levelForFrequencyHalfOctave(second,Levels)};
        voice.filter.set(ms::NlFilter::Ladder,Rate,cutoff,q,drive);
    }
    void noteOff(size_t index){voices[index].held=false;}
    bool active()const{
        return std::any_of(voices.begin(),voices.end(),[](const auto& voice){return voice.active;});
    }
    void stop(){voices={};}
    float next(){
        float result=0;
        for(auto& voice:voices){
            if(!voice.active)continue;
            voice.envelope=voice.held?std::min(1.f,voice.envelope+attack):voice.envelope*release;
            if(!voice.held&&voice.envelope<.0001f){voice.active=false;continue;}
            const auto a=read(voice.level[0],position[0],voice.phase[0]);
            const auto b=read(voice.level[1],position[1],voice.phase[1]);
            for(size_t i=0;i<2;++i){
                voice.phase[i]+=voice.increment[i];
                voice.phase[i]-=std::floor(voice.phase[i]);
            }
            result+=voice.filter.process(0,a+(b-a)*mix)*voice.envelope*voice.velocity*.20f;
        }
        return result;
    }
};
}
