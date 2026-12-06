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

    struct Envelope {
        float value=0;
        bool decay=false;
        float next(bool held,const std::array<float,4>& controls){
            if(!held)value*=controls[3];
            else if(decay)value+=(controls[2]-value)*controls[1];
            else if((value+=controls[0])>=1.f){value=1.f;decay=true;}
            return value;
        }
    };
    struct Voice {
        std::array<double,2> phase{},unison{},increment{};
        std::array<int,2> level{};
        std::array<Envelope,4> envelope{};
        std::array<double,4> lfoPhase{};
        std::array<ms::NlFilter,2> filter{};
        ms::ModalBank modal;
        double hz=440,subPhase=0;
        float velocity=0,noiseState=0,excitation=1;
        uint32_t random=1;
        int age=0,note=69;
        bool active=false,held=false;
    };
    std::array<Voice,VoiceCount> voices{};
    const Bank& bank=basicBank();
    Ms1Controls parameters=DefaultMs1Controls;
    std::array<std::array<float,4>,4> envelopes{};
    std::array<float,4> lfoRate{};
    std::array<double,2> pitchScale{},wavePosition{};
    std::array<float,2> cutoff{},filterQ{};
    float unisonRatio=1,noiseCoefficient=0,noiseDecay=0,compression=1;
    ms::ModChorus chorus;
    ms::Phaser6 phaser;
    ms::FdnReverb reverb;
    std::array<std::vector<float>,2> delay;
    std::array<float,2> delayFilter{};
    size_t delayHead=0;
    int tail=0;

    static double wrap(double phase){return phase-std::floor(phase);}
    static int choice(double unit,int last){return int(std::lround(unit*last));}
    static float hz(double value){return float(35.*std::pow(500.,value));}
    static float envelopeTime(double value,double minimum,double range){return float(minimum+range*value*value);}
    static float wave(int shape,double phase){
        switch(shape){
        case 1:return float(1.-4.*std::abs(phase-.5));
        case 2:return float(2.*phase-1.);
        case 3:return phase<.5?1.f:-1.f;
        default:return float(std::sin(ms::twoPi*phase));
        }
    }
    static double warp(int shape,double amount,double phase){
        switch(shape){
        case 1:return std::pow(phase,1.+4.*amount);
        case 2:return wrap(phase*(1.+7.*amount));
        case 3:return 1.-std::abs(2.*wrap(phase*(1.+3.*amount))-1.);
        case 4:return wrap(phase+.08*amount*std::sin(2.*ms::twoPi*phase));
        default:return phase;
        }
    }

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


    void tune(Voice& voice){
        for(int osc=0;osc<2;++osc){
            const auto frequency=std::min(Rate*.45,voice.hz*pitchScale[osc]);
            voice.increment[osc]=frequency/Rate;
            voice.level[osc]=ms::levelForFrequencyHalfOctave(frequency,Levels);
        }
        const auto& sources=parameters[Ms1Sources];
        if(sources[6]>0.)
            voice.modal.setup(Rate,voice.hz,choice(sources[7],6),float(sources[10]),
                              .05f+float(sources[8]*sources[8])*8.f,float(sources[9]),.2f);
    }

    void updateFilters(Voice& voice,const std::array<float,4>& env,const std::array<float,8>& modulation){
        const auto& settings=parameters[Ms1Filters];
        for(int filter=0;filter<2;++filter){
            const int i=filter*8;
            const auto octaves=(settings[i+4]-.5)*8.*env[1]+settings[i+5]*(voice.note-60)/12.+
                               settings[i+6]*(voice.velocity-.5)*4.+modulation[filter+2]*4.;
            const auto frequency=float(cutoff[filter]*std::exp2(octaves));
            voice.filter[filter].set(choice(settings[i],5),Rate,frequency,filterQ[filter],float(settings[i+3]));
        }
    }

public:
    Ms1Tone(){
        chorus.prepare(Rate);
        phaser.prepare(Rate);
        reverb.prepare(Rate);
        reverb.setParams(float(parameters[Ms1Effects][13]),float(parameters[Ms1Effects][14]));
        for(auto& channel:delay)channel.resize(Rate+1);
    }

    void setPatch(const Ms1Controls& value){
        const auto oldEffects=parameters[Ms1Effects];
        parameters=value;
        const auto& osc=value[Ms1Osc];
        const auto& filter=value[Ms1Filters];
        const auto& lfo=value[Ms1Lfo];
        for(int i=0;i<2;++i){
            const int o=i*8;
            wavePosition[i]=7.*osc[o];
            const auto semitones=(choice(osc[o+1],4)-2)*12+24.*osc[o+2]-12.+2.*osc[o+3]-1.;
            pitchScale[i]=std::exp2(semitones/12.);
            cutoff[i]=hz(filter[o+1]);
            filterQ[i]=float(.5+9.5*filter[o+2]);
        }
        for(int i=0;i<4;++i){
            const int offset=i*4;
            const auto& env=value[Ms1Envelopes];
            const auto a=envelopeTime(env[offset],.003,.5);
            const auto d=envelopeTime(env[offset+1],.01,2.);
            const auto r=envelopeTime(env[offset+3],.015,.65);
            envelopes[i]={1.f/(Rate*a),1.f-std::exp(-1.f/(Rate*d)),float(env[offset+2]),std::exp(-1.f/(Rate*r))};
            lfoRate[i]=float(.05*std::pow(400.,lfo[offset+1])/Rate);
        }
        noiseCoefficient=1.f-std::exp(-float(ms::twoPi)*hz(value[Ms1Sources][4])/Rate);
        noiseDecay=std::exp(-1.f/(Rate*envelopeTime(value[Ms1Sources][5],.005,2.)));
        unisonRatio=float(std::exp2(value[Ms1Output][8]/12.));
        if(oldEffects[13]!=value[Ms1Effects][13]||oldEffects[14]!=value[Ms1Effects][14])
            reverb.setParams(float(value[Ms1Effects][13]),float(value[Ms1Effects][14]));
        for(auto& voice:voices)if(voice.active){tune(voice);updateFilters(voice,{},{});}
    }

    void noteOn(size_t index,int note,int velocity){
        auto& voice=voices[index];
        voice={};
        voice.held=voice.active=true;
        voice.note=note;
        voice.velocity=velocity/127.f;
        voice.hz=440.*std::exp2((note-69)/12.);
        voice.random=uint32_t(note+1)*747796405u+uint32_t(index);
        const auto& osc=parameters[Ms1Osc];
        voice.phase={wrap(osc[5]),wrap(osc[13])};
        voice.unison={wrap(osc[5]+.25),wrap(osc[13]+.25)};
        tune(voice);
        updateFilters(voice,{},{});
    }

    void silence(size_t index){voices[index].active=false;}

    void noteOff(size_t index){voices[index].held=false;}

    bool active()const{
        return tail>0||std::any_of(voices.begin(),voices.end(),[](const auto& voice){return voice.active;});
    }

    void stop(){
        voices={};
        tail=0;
        compression=1.f;
        reverb.reset();
        phaser.prepare(Rate);
        for(auto& channel:chorus.buf)std::fill(channel.begin(),channel.end(),0.f);
        chorus.wp=0;
        chorus.fbState[0]=chorus.fbState[1]=0.f;
        for(auto& channel:delay)std::fill(channel.begin(),channel.end(),0.f);
        delayFilter={};
        delayHead=0;
    }

    std::array<float,2> next(const std::array<float,VoiceCount>& gains){
        std::array<float,2> result{};
        const auto& osc=parameters[Ms1Osc];
        const auto& mix=parameters[Ms1Sources];
        const auto& filters=parameters[Ms1Filters];
        const auto& lfo=parameters[Ms1Lfo];
        const auto& routes=parameters[Ms1Routes];
        const auto& out=parameters[Ms1Output];
        bool sounding=false;
        for(size_t index=0;index<voices.size();++index){
            auto& voice=voices[index];
            if(!voice.active)continue;
            std::array<float,4> env{};
            for(int i=0;i<4;++i)env[i]=voice.envelope[i].next(voice.held,envelopes[i]);
            if(!voice.held&&env[0]<.0001f){voice.active=false;continue;}
            sounding=true;
            std::array<float,11> sources{};
            for(int i=0;i<4;++i){
                voice.lfoPhase[i]=wrap(voice.lfoPhase[i]+lfoRate[i]);
                sources[i+1]=wave(choice(lfo[i*4],3),wrap(voice.lfoPhase[i]+lfo[i*4+2]))*float(lfo[i*4+3]);
                sources[i+5]=env[i];
            }
            sources[9]=voice.velocity;
            sources[10]=float(voice.note-60)/67.f;
            std::array<float,8> modulation{};
            for(int route=0;route<16;route+=4){
                float value=sources[choice(routes[route],10)];
                const int curve=choice(routes[route+3],2);
                if(curve==1)value*=std::abs(value);
                if(curve==2)value=value*(2.f-std::abs(value));
                modulation[choice(routes[route+1],7)]+=value*float(2.*routes[route+2]-1.);
            }
            if((voice.age++&31)==0)updateFilters(voice,env,modulation);
            const auto pitch=std::exp2(((mix[15]-.5)*48.*env[3]+modulation[6]*12.)/12.);
            const auto bPosition=std::clamp(wavePosition[1]+7.*modulation[1],0.,7.);
            const auto aPosition=std::clamp(wavePosition[0]+7.*modulation[0],0.,7.);
            const auto b=read(voice.level[1],bPosition,warp(choice(osc[14],4),osc[15],voice.phase[1]));
            const auto fm=std::clamp(mix[12]+modulation[7],0.,1.);
            const auto a=read(voice.level[0],aPosition,warp(choice(osc[6],4),osc[7],wrap(voice.phase[0]+fm*b*.35)));
            const auto topA=read(voice.level[0],aPosition,warp(choice(osc[6],4),osc[7],voice.unison[0]));
            const auto topB=read(voice.level[1],bPosition,warp(choice(osc[14],4),osc[15],voice.unison[1]));
            for(int i=0;i<2;++i){
                voice.phase[i]=wrap(voice.phase[i]+std::min(.47,voice.increment[i]*pitch));
                voice.unison[i]=wrap(voice.unison[i]+std::min(.47,voice.increment[i]*pitch*unisonRatio));
            }
            const auto weightA=float((1.-mix[0])*osc[4]),weightB=float(mix[0]*osc[12]);
            const auto cross=float(mix[13])*a*b;
            float sample=(a*weightA+b*weightB)*(1.f-float(mix[14])*(1.f-b)*.5f)+cross;
            const auto unison=(topA*weightA+topB*weightB)*float(out[9]);
            sample=sample*(1.f-float(out[9])*.5f)+unison;
            voice.subPhase=wrap(voice.subPhase+voice.increment[0]*std::exp2(-1.-choice(mix[2],1)));
            sample+=wave(0,voice.subPhase)*float(mix[1]);
            voice.random^=voice.random<<13;voice.random^=voice.random>>17;voice.random^=voice.random<<5;
            const auto noise=float(voice.random)*(2.f/4294967295.f)-1.f;
            voice.noiseState+=(noise-voice.noiseState)*noiseCoefficient;
            sample+=voice.noiseState*float(mix[3])*voice.excitation;
            if(mix[6]>0.)sample+=voice.modal.process(noise*voice.excitation*.15f,sample*float(mix[11]))*float(mix[6]);
            voice.excitation*=noiseDecay;
            if(filters[7]>0.)sample+=(voice.filter[0].process(0,sample)-sample)*float(filters[7]);
            if(filters[15]>0.)sample+=(voice.filter[1].process(0,sample)-sample)*float(filters[15]);
            const auto velocity=1.f-float(out[3])*(1.f-voice.velocity);
            const auto gain=float(std::exp2((out[4]-.5)*4.))*env[0]*velocity*.2f*gains[index]*
                            std::clamp(1.f+modulation[4],0.f,2.f);
            const auto pan=std::clamp(float(2.*out[1]-1.)+modulation[5],-1.f,1.f);
            const auto side=(unison-sample*float(out[9]))*float(out[10]);
            result[0]+=(sample-side)*gain*(pan>0.f?1.f-pan:1.f);
            result[1]+=(sample+side)*gain*(pan<0.f?1.f+pan:1.f);
        }
        const auto& fx=parameters[Ms1Effects];
        if(sounding&&(fx[4]>0.||fx[7]>0.||fx[12]>0.||fx[15]>0.))
            tail=Rate*(fx[15]>0.?10:4);
        else if(tail>0)--tail;
        return result;
    }

    void process(float* left,float* right){
        const auto& fx=parameters[Ms1Effects];
        const auto& out=parameters[Ms1Output];
        if(fx[4]>0.)
            chorus.process(left,right,Block,float(.1+4.9*fx[0]),float(fx[1]),float(1.+29.*fx[2]),float(1.8*fx[3]-.9),float(fx[4]));
        if(fx[7]>0.){
            const auto samples=size_t(1+(Rate-1)*fx[5]);
            const auto damping=float(1.-.98*fx[9]);
            for(int i=0;i<Block;++i){
                const auto read=(delayHead+delay[0].size()-samples)%delay[0].size();
                for(int ch=0;ch<2;++ch)delayFilter[ch]+=(delay[ch][read]-delayFilter[ch])*damping;
                const int channel=fx[8]>=.5?1:0;
                delay[0][delayHead]=left[i]+delayFilter[channel]*float(.9*fx[6]);
                delay[1][delayHead]=right[i]+delayFilter[1-channel]*float(.9*fx[6]);
                left[i]+=delayFilter[0]*float(fx[7]);
                right[i]+=delayFilter[1]*float(fx[7]);
                delayHead=(delayHead+1)%delay[0].size();
            }
        }
        if(fx[12]>0.)
            phaser.process(left,right,Block,float(.1+4.9*fx[10]),float(fx[11]),700.f,.25f,float(fx[12]));
        if(fx[15]>0.){
            std::array<float,Block> wetL{},wetR{};
            std::copy_n(left,Block,wetL.begin());
            std::copy_n(right,Block,wetR.begin());
            reverb.process(wetL.data(),wetR.data(),Block);
            for(int i=0;i<Block;++i){left[i]+=wetL[i]*float(fx[15]);right[i]+=wetR[i]*float(fx[15]);}
        }
        const auto threshold=float(std::pow(10.,(-40.+40.*out[11])/20.));
        const auto ratio=float(1.+19.*out[12]);
        const auto attack=float(1.-std::exp(-1./(Rate*(.001+.099*out[13]))));
        const auto release=float(1.-std::exp(-1./(Rate*(.02+.48*out[14]))));
        const auto drive=float(std::exp2(out[5]*5.));
        const auto shape=[&](float x){
            switch(choice(out[7],3)){
            case 1:return std::clamp(x,-1.f,1.f);
            case 2:return std::sin(x);
            case 3:return std::round(x*16.f)/16.f;
            default:return ms::fastTanh(x);
            }
        };
        for(int i=0;i<Block;++i){
            const float m=(left[i]+right[i])*.5f,s=(left[i]-right[i])*float(out[2]);
            float l=m+s,r=m-s;
            if(out[6]>0.){
                l+=(shape(l*drive)-l)*float(out[6]);
                r+=(shape(r*drive)-r)*float(out[6]);
            }
            const auto peak=std::max(std::abs(l),std::abs(r));
            const auto target=peak>threshold?std::pow(threshold/peak,1.f-1.f/ratio):1.f;
            compression+=(target-compression)*(target<compression?attack:release);
            const auto gain=float(out[0]/.75)*(1.f+float(out[15])*(compression-1.f));
            left[i]=l*gain;right[i]=r*gain;
        }
    }
};
}
