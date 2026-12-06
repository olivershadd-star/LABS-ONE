// SPDX-License-Identifier: AGPL-3.0-or-later
// Original AudIO four-slot insert model with the two Airwindows processors
// already validated by the Windows prototype.
#include <set>
#include <stdexcept>
#include "airwindows/audioeffectx.h"
#define __audioeffect__
namespace awlow {
#include "airwindows/src/Lowpass/Lowpass.h"
#include "airwindows/src/Lowpass/Lowpass.cpp"
#include "airwindows/src/Lowpass/LowpassProc.cpp"
}
namespace awdrive {
#include "airwindows/src/PurestDrive/PurestDrive.h"
#include "airwindows/src/PurestDrive/PurestDrive.cpp"
#include "airwindows/src/PurestDrive/PurestDriveProc.cpp"
}
namespace awhighpass {
#include "airwindows/src/Highpass/Highpass.h"
#include "airwindows/src/Highpass/Highpass.cpp"
#include "airwindows/src/Highpass/HighpassProc.cpp"
}
namespace awisolator {
#include "airwindows/src/Isolator/Isolator.h"
#include "airwindows/src/Isolator/Isolator.cpp"
#include "airwindows/src/Isolator/IsolatorProc.cpp"
}
namespace awtube2 {
#include "airwindows/src/Tube2/Tube2.h"
#include "airwindows/src/Tube2/Tube2.cpp"
#include "airwindows/src/Tube2/Tube2Proc.cpp"
}
namespace awmojo {
#include "airwindows/src/Mojo/Mojo.h"
#include "airwindows/src/Mojo/Mojo.cpp"
#include "airwindows/src/Mojo/MojoProc.cpp"
}
namespace awdrumslam {
#include "airwindows/src/DrumSlam/DrumSlam.h"
#include "airwindows/src/DrumSlam/DrumSlam.cpp"
#include "airwindows/src/DrumSlam/DrumSlamProc.cpp"
}
namespace awbuttercomp2 {
#include "airwindows/src/ButterComp2/ButterComp2.h"
#include "airwindows/src/ButterComp2/ButterComp2.cpp"
#include "airwindows/src/ButterComp2/ButterComp2Proc.cpp"
}
namespace awsoftgate {
#include "airwindows/src/SoftGate/SoftGate.h"
#include "airwindows/src/SoftGate/SoftGate.cpp"
#include "airwindows/src/SoftGate/SoftGateProc.cpp"
}
namespace awchorus {
#include "airwindows/src/Chorus/Chorus.h"
#include "airwindows/src/Chorus/Chorus.cpp"
#include "airwindows/src/Chorus/ChorusProc.cpp"
}
namespace awstarchild {
#include "airwindows/src/StarChild/StarChild.h"
#include "airwindows/src/StarChild/StarChild.cpp"
#include "airwindows/src/StarChild/StarChildProc.cpp"
}
namespace awreverb {
#include "airwindows/src/Reverb/Reverb.h"
#include "airwindows/src/Reverb/Reverb.cpp"
#include "airwindows/src/Reverb/ReverbProc.cpp"
}
namespace awloud {
#include "airwindows/src/Loud/Loud.h"
#include "airwindows/src/Loud/Loud.cpp"
#include "airwindows/src/Loud/LoudProc.cpp"
}
namespace awmackity {
#include "airwindows/src/Mackity/Mackity.h"
#include "airwindows/src/Mackity/Mackity.cpp"
#include "airwindows/src/Mackity/MackityProc.cpp"
}
namespace awbaxandall2 {
#include "airwindows/src/Baxandall2/Baxandall2.h"
#include "airwindows/src/Baxandall2/Baxandall2.cpp"
#include "airwindows/src/Baxandall2/Baxandall2Proc.cpp"
}
namespace awbiquad2 {
#include "airwindows/src/Biquad2/Biquad2.h"
#include "airwindows/src/Biquad2/Biquad2.cpp"
#include "airwindows/src/Biquad2/Biquad2Proc.cpp"
}
namespace awpressure5 {
#include "airwindows/src/Pressure5/Pressure5.h"
#include "airwindows/src/Pressure5/Pressure5.cpp"
#include "airwindows/src/Pressure5/Pressure5Proc.cpp"
}
namespace awpop2 {
#include "airwindows/src/Pop2/Pop2.h"
#include "airwindows/src/Pop2/Pop2.cpp"
#include "airwindows/src/Pop2/Pop2Proc.cpp"
}
namespace awautopan {
#include "airwindows/src/AutoPan/AutoPan.h"
#include "airwindows/src/AutoPan/AutoPan.cpp"
#include "airwindows/src/AutoPan/AutoPanProc.cpp"
}
namespace awchorusensemble {
#include "airwindows/src/ChorusEnsemble/ChorusEnsemble.h"
#include "airwindows/src/ChorusEnsemble/ChorusEnsemble.cpp"
#include "airwindows/src/ChorusEnsemble/ChorusEnsembleProc.cpp"
}
namespace awpurestecho {
#include "airwindows/src/PurestEcho/PurestEcho.h"
#include "airwindows/src/PurestEcho/PurestEcho.cpp"
#include "airwindows/src/PurestEcho/PurestEchoProc.cpp"
}
namespace awtapedelay2 {
#include "airwindows/src/TapeDelay2/TapeDelay2.h"
#include "airwindows/src/TapeDelay2/TapeDelay2.cpp"
#include "airwindows/src/TapeDelay2/TapeDelay2Proc.cpp"
}
namespace awchamber2 {
#include "airwindows/src/Chamber2/Chamber2.h"
#include "airwindows/src/Chamber2/Chamber2.cpp"
#include "airwindows/src/Chamber2/Chamber2Proc.cpp"
}
namespace awgalactic {
#include "airwindows/src/Galactic/Galactic.h"
#include "airwindows/src/Galactic/Galactic.cpp"
#include "airwindows/src/Galactic/GalacticProc.cpp"
}
namespace awderez2 {
#include "airwindows/src/DeRez2/DeRez2.h"
#include "airwindows/src/DeRez2/DeRez2.cpp"
#include "airwindows/src/DeRez2/DeRez2Proc.cpp"
}
namespace awbitglitter {
#include "airwindows/src/BitGlitter/BitGlitter.h"
#include "airwindows/src/BitGlitter/BitGlitter.cpp"
#include "airwindows/src/BitGlitter/BitGlitterProc.cpp"
}
namespace awpurestgain {
#include "../../../../upstream/0700-AAM/AudIO/AudIO/airwindows/src/PurestGain/PurestGain.h"
#include "../../../../upstream/0700-AAM/AudIO/AudIO/airwindows/src/PurestGain/PurestGain.cpp"
#include "../../../../upstream/0700-AAM/AudIO/AudIO/airwindows/src/PurestGain/PurestGainProc.cpp"
}
namespace aweverytrim {
#include "../../../../upstream/0700-AAM/AudIO/AudIO/airwindows/src/EveryTrim/EveryTrim.h"
#include "../../../../upstream/0700-AAM/AudIO/AudIO/airwindows/src/EveryTrim/EveryTrim.cpp"
#include "../../../../upstream/0700-AAM/AudIO/AudIO/airwindows/src/EveryTrim/EveryTrimProc.cpp"
}
namespace awglitchshifter {
#include "../../../../upstream/0700-AAM/AudIO/AudIO/airwindows/src/GlitchShifter/GlitchShifter.h"
#include "../../../../upstream/0700-AAM/AudIO/AudIO/airwindows/src/GlitchShifter/GlitchShifter.cpp"
#include "../../../../upstream/0700-AAM/AudIO/AudIO/airwindows/src/GlitchShifter/GlitchShifterProc.cpp"
}
namespace awtremosquare {
#include "../../../../upstream/0700-AAM/AudIO/AudIO/airwindows/src/TremoSquare/TremoSquare.h"
#include "../../../../upstream/0700-AAM/AudIO/AudIO/airwindows/src/TremoSquare/TremoSquare.cpp"
#include "../../../../upstream/0700-AAM/AudIO/AudIO/airwindows/src/TremoSquare/TremoSquareProc.cpp"
}
namespace awfracture {
#include "../../../../upstream/0700-AAM/AudIO/AudIO/airwindows/src/Fracture/Fracture.h"
#include "../../../../upstream/0700-AAM/AudIO/AudIO/airwindows/src/Fracture/Fracture.cpp"
#include "../../../../upstream/0700-AAM/AudIO/AudIO/airwindows/src/Fracture/FractureProc.cpp"
}
#undef __audioeffect__

static AudIO::ObjectFactoryRegistration<awlow::Lowpass> registerLowpass("Lowpass",1,"AirWindows","Plugin","Filter");
static AudIO::ObjectFactoryRegistration<awdrive::PurestDrive> registerPurestDrive("PurestDrive",1,"AirWindows","Plugin","Saturation");
static AudIO::ObjectFactoryRegistration<awhighpass::Highpass> registerHighpass("Highpass",1,"AirWindows","Plugin","Filter");
static AudIO::ObjectFactoryRegistration<awisolator::Isolator> registerIsolator("Isolator",1,"AirWindows","Plugin","Filter");
static AudIO::ObjectFactoryRegistration<awtube2::Tube2> registerTube2("Tube2",1,"AirWindows","Plugin","Saturation");
static AudIO::ObjectFactoryRegistration<awmojo::Mojo> registerMojo("Mojo",1,"AirWindows","Plugin","Saturation");
static AudIO::ObjectFactoryRegistration<awdrumslam::DrumSlam> registerDrumSlam("DrumSlam",1,"AirWindows","Plugin","Dynamics");
static AudIO::ObjectFactoryRegistration<awbuttercomp2::ButterComp2> registerButterComp2("ButterComp2",1,"AirWindows","Plugin","Dynamics");
static AudIO::ObjectFactoryRegistration<awsoftgate::SoftGate> registerSoftGate("SoftGate",1,"AirWindows","Plugin","Dynamics");
static AudIO::ObjectFactoryRegistration<awchorus::Chorus> registerChorus("Chorus",1,"AirWindows","Plugin","Ambience");
static AudIO::ObjectFactoryRegistration<awstarchild::StarChild> registerStarChild("StarChild",1,"AirWindows","Plugin","Ambience");
static AudIO::ObjectFactoryRegistration<awreverb::Reverb> registerReverb("Reverb",1,"AirWindows","Plugin","Reverb");
static AudIO::ObjectFactoryRegistration<awloud::Loud> registerLoud("Loud",1,"AirWindows","Plugin","Distortion");
static AudIO::ObjectFactoryRegistration<awmackity::Mackity> registerMackity("Mackity",1,"AirWindows","Plugin","Distortion");
static AudIO::ObjectFactoryRegistration<awbaxandall2::Baxandall2> registerBaxandall2("Baxandall2",1,"AirWindows","Plugin","EQ");
static AudIO::ObjectFactoryRegistration<awbiquad2::Biquad2> registerBiquad2("Biquad2",1,"AirWindows","Plugin","Filter");
static AudIO::ObjectFactoryRegistration<awpressure5::Pressure5> registerPressure5("Pressure5",1,"AirWindows","Plugin","Dynamics");
static AudIO::ObjectFactoryRegistration<awpop2::Pop2> registerPop2("Pop2",1,"AirWindows","Plugin","Dynamics");
static AudIO::ObjectFactoryRegistration<awautopan::AutoPan> registerAutoPan("AutoPan",1,"AirWindows","Plugin","Modulation");
static AudIO::ObjectFactoryRegistration<awchorusensemble::ChorusEnsemble> registerChorusEnsemble("ChorusEnsemble",1,"AirWindows","Plugin","Modulation");
static AudIO::ObjectFactoryRegistration<awpurestecho::PurestEcho> registerPurestEcho("PurestEcho",1,"AirWindows","Plugin","Delay");
static AudIO::ObjectFactoryRegistration<awtapedelay2::TapeDelay2> registerTapeDelay2("TapeDelay2",1,"AirWindows","Plugin","Delay");
static AudIO::ObjectFactoryRegistration<awchamber2::Chamber2> registerChamber2("Chamber2",1,"AirWindows","Plugin","Reverb");
static AudIO::ObjectFactoryRegistration<awgalactic::Galactic> registerGalactic("Galactic",1,"AirWindows","Plugin","Reverb");
static AudIO::ObjectFactoryRegistration<awderez2::DeRez2> registerDeRez2("DeRez2",1,"AirWindows","Plugin","Lo-Fi");
static AudIO::ObjectFactoryRegistration<awbitglitter::BitGlitter> registerBitGlitter("BitGlitter",1,"AirWindows","Plugin","Lo-Fi");
static AudIO::ObjectFactoryRegistration<awpurestgain::PurestGain> registerPurestGain("PurestGain",1,"AirWindows","Plugin","Utility / Gain");
static AudIO::ObjectFactoryRegistration<aweverytrim::EveryTrim> registerEveryTrim("EveryTrim",1,"AirWindows","Plugin","Utility / Gain");
static AudIO::ObjectFactoryRegistration<awglitchshifter::GlitchShifter> registerGlitchShifter("GlitchShifter",1,"AirWindows","Plugin","Pitch / Glitch");
static AudIO::ObjectFactoryRegistration<awtremosquare::TremoSquare> registerTremoSquare("TremoSquare",1,"AirWindows","Plugin","Rhythmic");
static AudIO::ObjectFactoryRegistration<awfracture::Fracture> registerFracture("Fracture",1,"AirWindows","Plugin","Creative");

struct PadEffects : public AudIO::DawInserts {
    static_assert(lab::InsertSlots==AudIO::DawInserts::MAX_INSERTS,"KICK insert count changed");
    std::array<lab::InsertEffect,lab::InsertSlots> types{};
    explicit PadEffects(const lab::PadEdit& edit){
        for(int slot=0;slot<lab::InsertSlots;++slot){
            types[slot]=edit.inserts[slot].effect;
            if(types[slot]!=lab::InsertEffect::None&&addEffect(lab::insertEffectName(types[slot]),slot))throw std::runtime_error("Effet AudIO introuvable.");
        }
        sync(edit);prepareToPlay(lab::Rate,lab::Block);
    }
    void sync(const lab::PadEdit& edit){
        setBypassAllEffects(edit.insertsBypass);
        for(int slot=0;slot<lab::InsertSlots;++slot){
            setEffectBypass(slot,edit.inserts[slot].bypass);
            int count=lab::insertParameterCount(edit.inserts[slot].effect);
            for(int parameter=0;parameter<count;++parameter)setEffectParameter(slot,parameter,float(edit.inserts[slot].parameters[parameter]));
        }
    }
    int tailBlocks()const {
        int result=32;
        for(auto type:types)for(const auto& info:lab::insertEffectCatalog())if(type==info.effect)result=std::max(result,info.tailBlocks);
        return result;
    }
    void render(AudIO::Buffer<float>& buffer){process(buffer);}
};

class SampleVoice : public AudIO::AudioPlayback {
public:
    lab::PadEdit edit;
    double projectTempo=120;
    double velocityGain=1.;
    void trigger(double transpose=0,double velocity=1.,bool reverse=false,bool extendedPitch=false){
        const double tempoRatio=edit.loopSync?projectTempo/std::clamp(edit.sourceBpm,40.,240.):1.;
        setSlice(edit.start,edit.end,std::pow(2.,(edit.semitones+transpose)/12.)*tempoRatio,edit.fadeMs,extendedPitch);
        setReverse(reverse);velocityGain=std::clamp(velocity,0.,1.);
        // Pads are one-shots. Looping must only ever be enabled by a future,
        // explicit KICK loop mode, never by importing or auditioning a WAV.
        setLooping(false);
        play(true);
        envelope=edit.attack<=0?1.:0.;
        envelopeStage=edit.attack<=0?(edit.decay<=0?EnvelopeStage::Sustain:EnvelopeStage::Decay):EnvelopeStage::Attack;
    }
    void release(){
        if(envelopeStage==EnvelopeStage::Idle||envelopeStage==EnvelopeStage::Release)return;
        if(edit.release<=0){SampleVoice::stop();return;}
        releaseStep=envelope/(std::max(.0001,edit.release*edit.release*4.)*lab::Rate);envelopeStage=EnvelopeStage::Release;
    }
    void stop()override{AudIO::AudioPlayback::stop();envelope=0;envelopeStage=EnvelopeStage::Idle;}
    bool renderDry(float* const* out){
        for(int c=0;c<2;++c)std::fill_n(out[c],lab::Block,0.f);
        renderSamples(out,2);
        const bool envelopeWasRunning=envelopeStage!=EnvelopeStage::Idle;
        for(int n=0;n<lab::Block;++n){
            advanceEnvelope();
            for(int c=0;c<2;++c)out[c][n]=float(out[c][n]*envelope);
        }
        const bool sounded=isPlaying()||envelopeWasRunning;
        if(!isPlaying()){envelope=0;envelopeStage=EnvelopeStage::Idle;}
        return sounded;
    }
private:
    enum class EnvelopeStage { Idle,Attack,Decay,Sustain,Release };
    void advanceEnvelope(){
        if(envelopeStage==EnvelopeStage::Attack){
            envelope+=1./(std::max(.0001,edit.attack*edit.attack*2.)*lab::Rate);
            if(envelope>=1.){envelope=1.;envelopeStage=edit.decay<=0?EnvelopeStage::Sustain:EnvelopeStage::Decay;}
        }else if(envelopeStage==EnvelopeStage::Decay){
            const double target=std::clamp(edit.sustain,0.,1.);
            envelope-=(1.-target)/(std::max(.0001,edit.decay*edit.decay*2.)*lab::Rate);
            if(envelope<=target){envelope=target;envelopeStage=EnvelopeStage::Sustain;}
        }else if(envelopeStage==EnvelopeStage::Sustain)envelope=std::clamp(edit.sustain,0.,1.);
        else if(envelopeStage==EnvelopeStage::Release){envelope-=releaseStep;if(envelope<=0){envelope=0;envelopeStage=EnvelopeStage::Idle;AudIO::AudioPlayback::stop();}}
    }
    double envelope=0,releaseStep=0;
    EnvelopeStage envelopeStage=EnvelopeStage::Idle;
};

class PadPlayback : public SampleVoice {
    struct MelodyVoice : SampleVoice {
        const AudioFile<float>* source=nullptr;
        uint64_t token=0, age=0;
        int pitch=0, gate=0, ratchets=0, holdFrames=0, fadeFrames=0;
        double velocity=1., interval=0., untilRatchet=0.;
        bool reverse=false, extendedPitch=false, waiting=false, rendered=false, releasePending=false, timed=false;
        void prepare(){AudioPlayback::prepareToPlay(lab::Rate,lab::Block);}
        void start(){
            waiting=false;
            borrowFile(source);
            trigger(pitch,velocity,reverse,extendedPitch);
        }
        void clear(){
            stop();borrowFile(nullptr);source=nullptr;token=0;
            gate=ratchets=holdFrames=fadeFrames=0;waiting=rendered=releasePending=false;
        }
    };
public:
    lab::ModularTone* tone = nullptr;
    double tonePosition = 0.;
    bool toneClockRunning = false;
    std::unique_ptr<PadEffects> effects=std::make_unique<PadEffects>(edit);
    void trigger(double transpose=0,double velocity=1.,bool reverse=false,bool extendedPitch=false){
        SampleVoice::trigger(transpose,velocity,reverse,extendedPitch);
        tail=effects->tailBlocks();
    }
    void release(){
        SampleVoice::release();
        if(edit.release<=0)tail=effects->tailBlocks();
    }
    void stopMelody(){if(tone)tone->stop();for(auto& voice:voices)voice.clear();}
    void stop()override{SampleVoice::stop();stopMelody();tail=0;melodyTail=false;}
    void resetMix(){stop();gain=edit.gain;}
    void setTrackMix(double level,double pan){trackLevel=std::clamp(level,0.,1.);trackPan=std::clamp(pan,-1.,1.);}
    float* stemOutput=nullptr;
    float outputPeak()const{return meterPeak;}
    bool isPlaying()const {
        return (tone&&tone->active())||SampleVoice::isPlaying()||std::any_of(voices.begin(),voices.end(),[](const auto& voice){return voice.isPlaying();});
    }
    double progress()const {
        if(SampleVoice::isPlaying())return SampleVoice::progress();
        for(const auto& voice:voices)if(voice.isPlaying())return voice.progress();
        return SampleVoice::progress();
    }
    void triggerMelody(const AudioFile<float>* source,int pitch,double velocity,bool reverse,
                       uint64_t token,const lab::StepEvent& event,double interval,bool extendedPitch,int holdFrames,int fadeFrames){
        auto voice=std::find_if(voices.begin(),voices.end(),[&](const auto& candidate){
            return candidate.source&&!token&&!candidate.token&&candidate.pitch==pitch;
        });
        if(voice==voices.end())voice=std::find_if(voices.begin(),voices.end(),[](const auto& candidate){return !candidate.source;});
        if(voice==voices.end())voice=std::min_element(voices.begin(),voices.end(),[](const auto& a,const auto& b){return a.age<b.age;});
        voice->clear();voice->source=source;voice->token=token;voice->age=++voiceAge;
        voice->edit=edit;voice->projectTempo=projectTempo;voice->pitch=pitch;
        voice->velocity=velocity;voice->reverse=reverse;voice->extendedPitch=extendedPitch;
        voice->holdFrames=holdFrames;voice->fadeFrames=fadeFrames;voice->timed=event.timed;
        voice->gate=token||fadeFrames?0:event.length;voice->ratchets=token?0:event.ratchet-1;
        voice->interval=voice->untilRatchet=interval;
        voice->waiting=token&&edit.samplePlay==lab::SamplePlayType::NoteOff;
        if(!voice->waiting)voice->start();
    }
    void releaseMelody(uint64_t token){
        if(tone){tone->release(token);return;}
        for(auto& voice:voices){
            if(voice.token!=token)continue;
            voice.token=0;
            if(voice.waiting)voice.start();
            else if(voice.edit.samplePlay==lab::SamplePlayType::NoteOn){
                if(voice.rendered)voice.release();
                else voice.releasePending=true;
            }
            return;
        }
    }
    void advanceMelodyGates(){
        if(tone)tone->advanceStep();
        for(auto& voice:voices)if(voice.gate>0&&--voice.gate==0&&(voice.timed||voice.edit.samplePlay==lab::SamplePlayType::NoteOn))voice.release();
    }
protected:
    void prepareToPlay(uint32_t rate,uint32_t block)override{
        SampleVoice::prepareToPlay(rate,block);
        for(auto& voice:voices)voice.prepare();
    }
    void process(AudIO::Buffer<float>& buffer)override {
        float* out[2]={buffer.getOutputBuffer(0),buffer.getOutputBuffer(1)};
        bool sounded=renderDry(out);
        const bool toneSounded=tone&&tone->render(out[0],out[1],projectTempo,tonePosition,toneClockRunning);
        sounded=sounded||toneSounded;
        const bool drumSounded=sounded;
        float* scratchChannels[2]={scratch[0].data(),scratch[1].data()};
        bool mixedMelody=false;
        for(auto& voice:voices){
            if(!voice.source||voice.waiting)continue;
            if(voice.rendered&&voice.ratchets>0){
                voice.untilRatchet-=lab::Block;
                while(voice.ratchets>0&&voice.untilRatchet<=0){
                    voice.start();--voice.ratchets;voice.untilRatchet+=voice.interval;
                }
            }
            if(voice.renderDry(scratchChannels)){
                if(!mixedMelody){
                    buffer.applyGain(float(velocityGain));
                    mixedMelody=true;
                }
                for(int n=0;n<lab::Block;++n){
                    const double gain=voice.fadeFrames?std::min(1.,double(voice.holdFrames)/voice.fadeFrames):1.;
                    for(int c=0;c<2;++c)out[c][n]+=float(scratchChannels[c][n]*voice.velocityGain*gain);
                    if(voice.holdFrames>0)--voice.holdFrames;
                }
                sounded=true;
            }
            voice.rendered=true;
            if(voice.releasePending){voice.release();voice.releasePending=false;}
            if((voice.fadeFrames&&!voice.holdFrames)||(!voice.isPlaying()&&!voice.ratchets))voice.clear();
        }
        if(mixedMelody||toneSounded)melodyTail=true;
        else if(drumSounded)melodyTail=false;
        if(sounded)tail=effects->tailBlocks();else if(tail>0)--tail;
        if(tail>0)effects->render(buffer);
        const double left=trackLevel*(trackPan>0?1.-trackPan:1.);
        const double right=trackLevel*(trackPan<0?1.+trackPan:1.);
        const double velocity=melodyTail?1.:velocityGain;
        meterPeak=0;
        for(int n=0;n<lab::Block;++n){
            gain+=(edit.gain-gain)*.004;
            out[0][n]=(tail>0||sounded)?float(out[0][n]*gain*velocity*left):0.f;
            out[1][n]=(tail>0||sounded)?float(out[1][n]*gain*velocity*right):0.f;
            meterPeak=std::max(meterPeak,std::max(std::abs(out[0][n]),std::abs(out[1][n])));
            if(stemOutput){
                stemOutput[n*2]=out[0][n];
                stemOutput[n*2+1]=out[1][n];
            }
        }
    }
private:
    std::array<MelodyVoice,lab::MelodyPolyphony> voices;
    std::array<std::array<float,lab::Block>,2> scratch;
    uint64_t voiceAge=0;
    double gain=1.,trackLevel=1.,trackPan=0.;
    float meterPeak=0;
    int tail=0;
    bool melodyTail=false;
};
