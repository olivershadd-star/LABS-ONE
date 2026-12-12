// SPDX-License-Identifier: AGPL-3.0-or-later
#include "engine.hpp"
#include <string_view>
#include <utility>
#include "sample_library.hpp"
#include <random>
#include <thread> // Missing from the original AudIO amalgamation.
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <cmath>
#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <optional>
#include <stdexcept>
#include <tuple>
#include "AudIO.cpp"
// DawInserts normally gets this shared empty value from DawEngine.cpp.  The
// Windows prototype deliberately keeps the much larger DAW core disabled.
namespace AudIO { const std::string _emptyStr{""}; }
#include "Daw/DawInserts.cpp"
#include "Objects/PlayBack.cpp"
#include "pad_voice.hpp"

void linkKickEffects1();
void linkKickEffects2();
void linkKickEffects3();

namespace lab {
const std::array<InsertEffectInfo,InsertEffectCount>& insertEffectCatalog(){
    static const auto catalog=[]{
        linkKickEffects1();
        linkKickEffects2();
        linkKickEffects3();
        std::array<InsertEffectInfo,InsertEffectCount> entries={{
        {InsertEffect::Lowpass,"Lowpass","Filter",3,{"Lowpass","Soft/Hard","Dry/Wet"},{1,.5,1},32},
        {InsertEffect::PurestDrive,"PurestDrive","Saturation",1,{"Drive","",""},{0,0,0},32},
        {InsertEffect::Highpass,"Highpass","Filter",3,{"Highpass","Loose/Tight","Dry/Wet"},{0,.5,1},32},
        {InsertEffect::Isolator,"Isolator","Filter",3,{"Freq","High","Low"},{1,0,1},32},
        {InsertEffect::Tube2,"Tube2","Saturation",2,{"Input","Tube",""},{.5,.5,0},32},
        {InsertEffect::Mojo,"Mojo","Saturation",1,{"Input","",""},{.5,0,0},32},
        {InsertEffect::DrumSlam,"DrumSlam","Dynamics",3,{"Drive","Output","Dry/Wet"},{0,1,1},32},
        {InsertEffect::ButterComp2,"ButterComp2","Dynamics",3,{"Compress","Output","Dry/Wet"},{0,.5,1},32},
        {InsertEffect::SoftGate,"SoftGate","Dynamics",3,{"Thresh","Darken","Silence"},{.5,.5,0},32},
        {InsertEffect::Chorus,"Chorus","Ambience",3,{"Speed","Range","Dry/Wet"},{.5,.5,.5},96},
        {InsertEffect::StarChild,"StarChild","Ambience",3,{"Sustain","Grain","Dry/Wet"},{1,.7,.2},750},
        {InsertEffect::Reverb,"Reverb","Reverb",2,{"Big","Wet",""},{.5,.5,0},750},
        {InsertEffect::Loud,"Loud","Distortion",3,{"Boost","Output Level","Dry/Wet"},{0,1,1},32},
        {InsertEffect::Mackity,"Mackity","Distortion",2,{"In Trim","Out Pad"},{.1,1},32},
        {InsertEffect::Baxandall2,"Baxandall2","EQ",2,{"Treble","Bass"},{.5,.5},32},
        {InsertEffect::Biquad2,"Biquad2","Filter",5,{"Type","Freq","Q","Output","Inv/Wet"},{1,.5,.5,1,1},32},
        {InsertEffect::Pressure5,"Pressure5","Dynamics",6,{"Pressure","Speed","Mewiness","PawClaw","Output","Dry/Wet"},{0,.25,1,.5,.5,1},32},
        {InsertEffect::Pop2,"Pop2","Dynamics",5,{"Compress","Attack","Release","Drive","Dry/Wet"},{.5,.5,.5,.5,1},32},
        {InsertEffect::AutoPan,"AutoPan","Modulation",4,{"Rate","Phase","Width","Dry/Wet"},{.1,.5,0,1},32},
        {InsertEffect::ChorusEnsemble,"ChorusEnsemble","Modulation",3,{"Speed","Range","Dry/Wet"},{.5,.5,.8},96},
        {InsertEffect::PurestEcho,"PurestEcho","Delay",5,{"Time","Tap 1","Tap 2","Tap 3","Tap 4"},{1,1,0,0,0},1500},
        {InsertEffect::TapeDelay2,"TapeDelay2","Delay",6,{"Time","Regen","Freq","Reso","Flutter","Dry/Wet"},{1,0,.5,0,0,1},1500},
        {InsertEffect::Chamber2,"Chamber2","Reverb",4,{"Delay","Regen","Thick","Wet"},{.34,.31,.28,.25},1500},
        {InsertEffect::Galactic,"Galactic","Reverb",5,{"Replace","Brightness","Detune","Bigness","Dry/Wet"},{.5,.5,.5,1,1},1500},
        {InsertEffect::DeRez2,"DeRez2","Lo-Fi",4,{"Rate","Resolution","Hard","Dry/Wet"},{1,1,1,1},32},
        {InsertEffect::BitGlitter,"BitGlitter","Lo-Fi",4,{"Input","Glitter","Output","Dry/Wet"},{.5,0,.5,1},32},
        {InsertEffect::PurestGain,"PurestGain","Utility / Gain",2,{"Gain","Slow Fade"},{.5,1},32},
        {InsertEffect::EveryTrim,"EveryTrim","Utility / Gain",5,{"Left","Right","Mid","Side","Master"},{.5,.5,.5,.5,.5},32},
        {InsertEffect::GlitchShifter,"GlitchShifter","Pitch / Glitch",5,{"Note","Trim","Tighten","Feedback","Dry/Wet"},{.5,.5,.5,0,1},256},
        {InsertEffect::TremoSquare,"TremoSquare","Rhythmic",2,{"Frequency","Dry/Wet"},{.5,1},32},
        {InsertEffect::Fracture,"Fracture","Creative",4,{"Drive","Fracture","Output","Dry/Wet"},{.25,.5,.5,1},32},
#define KICK_EFFECT(name,category,tail) {InsertEffect::name,#name,category,0,{},{},tail},
#include "airwindows_catalog.inc"
#undef KICK_EFFECT
        }};
        static std::array<std::array<std::string,InsertParameters>,InsertEffectCount-31> names;
        for(std::size_t index=31;index<entries.size();++index){
            auto& effect=entries[index];
            auto processor=CREATE_OBJECT(effect.name);
            if(!processor)throw std::runtime_error(std::string("Effet absent du moteur : ")+effect.name);
            const auto& parameters=processor->getParameters();
            if(parameters.size()>InsertParameters)throw std::runtime_error(std::string("Trop de paramètres : ")+effect.name);
            effect.parameterCount=int(parameters.size());
            for(int i=0;i<effect.parameterCount;++i){
                auto& name=names[index-31][i];
                name=parameters[i].name;
                if(name.empty())name="Param "+std::to_string(i+1);
                effect.parameterNames[i]=name.c_str();
                effect.defaults[i]=std::clamp<double>(parameters[i].value,0.,1.);
            }
            // Their wet-only factory settings can be silent before an
            // excitation or until the long delay fills. Start with dry signal
            // audible when these effects are inserted on a pad.
            if(effect.effect==InsertEffect::Air2)effect.defaults[4]=.65;
            if(effect.effect==InsertEffect::BrightAmbience3)effect.defaults[3]=.65;
        }
        return entries;
    }();
    return catalog;
}
const InsertEffectInfo* effectInfo(InsertEffect effect){
    const int id=static_cast<int>(effect);
    return id>0&&id<static_cast<int>(InsertEffect::Count)?&insertEffectCatalog()[id-1]:nullptr;
}
const char* insertEffectName(InsertEffect effect){auto info=effectInfo(effect);return info?info->name:"";}
int insertParameterCount(InsertEffect effect){auto info=effectInfo(effect);return info?info->parameterCount:0;}
const char* insertParameterName(InsertEffect effect,int parameter){
    auto info=effectInfo(effect);return info&&parameter>=0&&parameter<info->parameterCount?info->parameterNames[parameter]:"";
}
InsertState defaultInsertState(InsertEffect effect){
    InsertState state;state.effect=effect;if(auto info=effectInfo(effect))for(int parameter=0;parameter<info->parameterCount;++parameter)state.parameters[parameter]=info->defaults[parameter];return state;
}
namespace {
unsigned u16(const std::vector<uint8_t>& v,size_t i) { return v.at(i)|(unsigned(v.at(i+1))<<8); }
unsigned u32(const std::vector<uint8_t>& v,size_t i) { return u16(v,i)|(u16(v,i+2)<<16); }
std::shared_ptr<AudioFile<float>> decode(const std::string& path) {
    std::ifstream in(std::filesystem::u8path(path),std::ios::binary|std::ios::ate);
    if(!in) throw std::runtime_error("Impossible d'ouvrir ce fichier.");
    auto length=in.tellg();
    if(length<44 || length>64*1024*1024) throw std::runtime_error("WAV invalide ou trop volumineux (maximum 64 Mo).");
    std::vector<uint8_t> raw(static_cast<size_t>(length)); in.seekg(0);
    if(!in.read(reinterpret_cast<char*>(raw.data()),length)) throw std::runtime_error("Lecture du fichier impossible.");
    if(memcmp(raw.data(),"RIFF",4)||memcmp(raw.data()+8,"WAVE",4))
        throw std::runtime_error("Utilise un WAV RIFF PCM 16/24/32 bits ou flottant 32 bits.");
    // Some writers leave a placeholder or append bytes outside the RIFF body.
    const auto riffSize=u32(raw,4);
    size_t riffEnd=raw.size();
    if(riffSize!=0&&riffSize!=0xffffffffu){
        if(riffSize<4||riffSize>raw.size()-8)throw std::runtime_error("Taille RIFF invalide ou WAV tronque.");
        riffEnd=8+size_t(riffSize);
    }
    size_t fmt=0,data=0,bytes=0; bool seenFmt=false,seenData=false;
    for(size_t p=12;p+8<=riffEnd;) {
        size_t n=u32(raw,p+4);
        if(n>riffEnd-p-8) throw std::runtime_error("WAV tronque.");
        if(!memcmp(raw.data()+p,"fmt ",4)) { if(seenFmt||n<16) throw std::runtime_error("Format WAV invalide."); fmt=p;seenFmt=true; }
        if(!memcmp(raw.data()+p,"data",4)) { if(seenData) throw std::runtime_error("Plusieurs blocs audio non pris en charge.");data=p;bytes=n;seenData=true; }
        p+=8+n+(n&1);
    }
    if(!fmt||!data) throw std::runtime_error("Blocs WAV manquants.");
    unsigned encoding=u16(raw,fmt+8),ch=u16(raw,fmt+10),rate=u32(raw,fmt+12),bits=u16(raw,fmt+22);
    if(encoding==0xfffe){
        const size_t fmtBytes=u32(raw,fmt+4);if(fmtBytes<40||u16(raw,fmt+24)<22)throw std::runtime_error("En-tête WAV Extensible incomplet.");
        static const uint8_t guidTail[12]={0,0,16,0,128,0,0,170,0,56,155,113};
        if(std::memcmp(raw.data()+fmt+36,guidTail,12))throw std::runtime_error("Sous-format WAV Extensible non pris en charge.");
        encoding=u16(raw,fmt+32);
    }
    if((encoding!=1 && encoding!=3)||(encoding==3 && bits!=32)||(bits!=16 && bits!=24 && bits!=32)||ch<1||ch>2||rate<8000||rate>192000)
        throw std::runtime_error("WAV mono/stereo PCM 16/24/32 ou flottant 32 requis (8 a 192 kHz).");
    unsigned align=ch*bits/8;
    if(u16(raw,fmt+20)!=align||u32(raw,fmt+16)!=rate*align||bytes%align||bytes==0||bytes/align>rate*60)
        throw std::runtime_error("WAV incoherent, vide ou de plus de 60 secondes.");
    // Feed a canonical header to the bundled decoder; omit optional metadata.
    std::vector<uint8_t> canonical(44+bytes+(bytes&1),0);
    auto put16=[&](size_t o,unsigned n){canonical[o]=n&255;canonical[o+1]=(n>>8)&255;};
    auto put32=[&](size_t o,unsigned n){put16(o,n&65535);put16(o+2,n>>16);};
    memcpy(canonical.data(),"RIFF",4);put32(4,unsigned(canonical.size()-8));memcpy(canonical.data()+8,"WAVEfmt ",8);
    put32(16,16);put16(20,encoding);put16(22,ch);put32(24,rate);put32(28,rate*align);put16(32,align);put16(34,bits);
    memcpy(canonical.data()+36,"data",4);put32(40,unsigned(bytes));memcpy(canonical.data()+44,raw.data()+data+8,bytes);
    AudioFile<float> source;
    if(!source.loadFromMemory(canonical)) throw std::runtime_error("Le decodeur AudioFile ne peut pas lire ce WAV.");
    size_t frames=source.getNumSamplesPerChannel();
    size_t target=std::max<size_t>(1,static_cast<size_t>(std::llround(double(frames)*Rate/rate)));
    auto result=std::make_unique<AudioFile<float>>(); result->setAudioBufferSize(2,int(target));result->setSampleRate(Rate);
    for(int c=0;c<2;++c) for(size_t n=0;n<target;++n) {
        double pos=double(n)*rate/Rate;size_t a=std::min<size_t>(size_t(pos),frames-1), b=std::min(a+1,frames-1);
        float value=float(source.samples[std::min<unsigned>(c,ch-1)][a]*(1-(pos-a))+source.samples[std::min<unsigned>(c,ch-1)][b]*(pos-a));
        if(!std::isfinite(value)) throw std::runtime_error("Le WAV contient des valeurs audio non finies.");
        result->samples[c][n]=std::clamp(value,-1.f,1.f);
    }
    return result;
}
bool detectLoopAndBpm(const std::string& path,double duration,double projectTempo,double& bpm){
    const auto toLower=[](std::string text){
        std::transform(text.begin(),text.end(),text.begin(),[](unsigned char c){return char(std::tolower(c));});
        return text;
    };
    const auto lower=toLower(std::filesystem::u8path(path).stem().u8string());
    // A library folder such as XloopsX can classify a file as a loop, but pack
    // directory names and dates must never be interpreted as the file's tempo.
    const bool loopName=toLower(path).find("loop")!=std::string::npos;
    bool named=false;double namedBpm=0;
    for(size_t begin=0;begin<lower.size();){
        while(begin<lower.size()&&!std::isdigit(static_cast<unsigned char>(lower[begin])))++begin;if(begin>=lower.size())break;
        size_t end=begin;while(end<lower.size()&&std::isdigit(static_cast<unsigned char>(lower[end])))++end;
        if(end-begin>3){begin=end;continue;}
        int value=0;
        for(size_t digit=begin;digit<end;++digit)value=value*10+(lower[digit]-'0');
        const size_t nearEnd=std::min(lower.size(),end+4);
        const bool marked=lower.substr(end,nearEnd-end).find("bpm")!=std::string::npos||(begin>=3&&lower.substr(begin-3,3)=="bpm");
        if(value>=40&&value<=240&&(marked||loopName)){named=true;namedBpm=value;if(marked)break;}begin=end;
    }
    if(named){bpm=namedBpm;return true;}
    if(!loopName||duration<=0)return false;
    double best=projectTempo,bestDistance=1e9;
    for(int bars:{1,2,4,8,16}){const double candidate=bars*4.*60./duration;if(candidate<40||candidate>240)continue;const double distance=std::abs(std::log(candidate/projectTempo));if(distance<bestDistance){bestDistance=distance;best=candidate;}}
    bpm=std::clamp(best,40.,240.);return true;
}
bool safeRelativePath(const std::filesystem::path& path){
    if(path.empty()||path.is_absolute())return false;
    for(const auto& part:path)if(part=="..")return false;
    return true;
}
void writePadSettings(std::ostream& stream,const PadEdit& edit){
    stream<<' '<<edit.start<<' '<<edit.end<<' '<<edit.gain<<' '<<edit.semitones<<' '<<edit.fadeMs
          <<' '<<edit.attack<<' '<<edit.decay<<' '<<edit.sustain<<' '<<edit.release
          <<' '<<edit.loopSync<<' '<<edit.sourceBpm<<' '<<edit.insertsBypass;
    for(const auto& insert:edit.inserts){
        const int count=insertParameterCount(insert.effect);
        stream<<' '<<int(insert.effect)<<' '<<insert.bypass<<' '<<count;
        for(int parameter=0;parameter<count;++parameter)stream<<' '<<insert.parameters[parameter];
    }
}
bool readPadSettings(std::istream& stream,PadEdit& edit,std::string& error){
    if(!(stream>>edit.start>>edit.end>>edit.gain>>edit.semitones>>edit.fadeMs
              >>edit.attack>>edit.decay>>edit.sustain>>edit.release
              >>edit.loopSync>>edit.sourceBpm>>edit.insertsBypass)){
        error="Reglages du pad incomplets.";return false;
    }
    for(auto& insert:edit.inserts){
        int effect=0,count=0;bool bypass=false;
        if(!(stream>>effect>>bypass>>count)||effect<int(InsertEffect::None)||effect>=int(InsertEffect::Count)
           ||count<0||count>InsertParameters||count!=insertParameterCount(InsertEffect(effect))){
            error="Insert de kit invalide.";return false;
        }
        InsertState parsed;parsed.effect=InsertEffect(effect);parsed.bypass=bypass;
        for(int parameter=0;parameter<count;++parameter){
            if(!(stream>>parsed.parameters[parameter])||!std::isfinite(parsed.parameters[parameter])
               ||parsed.parameters[parameter]<0||parsed.parameters[parameter]>1){
                error="Parametre d'insert de kit invalide.";return false;
            }
        }
        insert=parsed;
    }
    const double values[]={edit.start,edit.end,edit.gain,edit.semitones,edit.fadeMs,edit.attack,edit.decay,edit.sustain,edit.release,edit.sourceBpm};
    for(double value:values)if(!std::isfinite(value)){error="Reglages du kit non finis.";return false;}
    if(edit.start<0||edit.end>1||edit.end-edit.start<.000999||edit.gain<0||edit.gain>2
       ||edit.semitones< -24||edit.semitones>24||edit.fadeMs<0||edit.fadeMs>20
       ||edit.attack<0||edit.attack>1||edit.decay<0||edit.decay>1||edit.sustain<0||edit.sustain>1
       ||edit.release<0||edit.release>1||edit.sourceBpm<40||edit.sourceBpm>240){
        error="Reglages du kit hors limites.";return false;
    }
    return true;
}
}
namespace {
std::mutex& audioPoolMutex(){
    static std::mutex mutex;
    return mutex;
}

void initialiseAudioPool(){
    // AudIO's buffers share a process-wide allocator. Its backing storage
    // must outlive every graph, including graphs created during tests.
    static constexpr int Blocks=4096;
    static std::array<float,Blocks*Block> backing{};
    static const bool initialised=[]{
        AudIO::MemoryPool<float>::get().initialize(backing.data(),Blocks,Block);
        return true;
    }();
    (void)initialised;
}
}

struct Engine::Impl {
    struct PadLayer {
        std::string name="Vide",path;
        std::vector<float> waveform;
        double duration=0;
        std::shared_ptr<AudioFile<float>> file;
        bool loaded=false;
        int velocityStart=1,velocityEnd=127;
        bool reverse=false;
    };
    struct SampleRegion {
        double start=0,end=1;
    };
    struct SampleUndo {
        std::string path;
        SampleRegion region;
    };
    struct SampleReplacement {
        int program,pad,layer;
        bool resetEdit=false;
        std::optional<double> detectedBpm;
        // An expected source identifies a waveform edit or undo. These
        // preserve playback settings and restore/update the region explicitly.
        std::string expectedSource;
        SampleRegion region;
        std::optional<SampleUndo> undo;
    };
    struct BankPad {
        std::array<PadLayer,PadLayers> layers{};
        PadEdit edit;
        KeyZone zone;
        std::unique_ptr<PadEffects> effects;
        std::optional<TonePatch> tone;
        int activeLayer=0,cycleLayer=-1;
        std::optional<SampleUndo> sampleUndo;
    };
    std::unique_ptr<AudIO::Design> graph;
    std::unique_ptr<AudIO::Buffer<float>> buffer;
    std::array<PadPlayback*,Pads> players{};
    using TonePlayers=std::array<std::array<std::unique_ptr<ModularTone>,2>,Pads>;
    TonePlayers tonePlayers{};
    PadPlayback* previewPlayer{};
    // 1000 means no trigger; otherwise the value is a per-trigger semitone offset.
    std::array<std::atomic<int>,Pads> pendingPitch{};
    std::array<std::atomic<int>,Pads> pendingVelocity{};
    // Programs own the samples and pad processing. Patterns only reference a
    // Program, so the same kit can be reused by any number of patterns.
    std::array<std::array<BankPad,Pads>,Programs> banks{};
    Snapshot state;
    std::array<std::unique_ptr<Engine>,3> synthTracks;
    std::array<bool,3> synthStarted{};
    std::array<double,4> busLevel{1.,1.,1.,1.},smoothedBus{1.,1.,1.,1.};
    bool dedicatedSynth=false;
    std::unique_ptr<Engine> rightDeck;
    bool rightStarted=false;
    double mixPosition=0.;
    // Waveform/string copies belong to the UI, never the render lock.
    std::mutex mutex, metadataMutex, audioMutex;
    std::array<bool,Pads> loaded{};
    float currentVolume=.65f;
    float limiterGain=1.f;
    std::array<int,Pads> trackMeterHold{};
    int mixMeterHold=0,preMeterHold=0,outMeterHold=0;
    LoopCaptureInfo capture;
    std::vector<float> captureAudio;
    int captureTempo=120;
    bool captureOverdub=false;
    double untilStep=0;
    int nextStep=0;
    int recordingSequence=-1,recordingStep=-1;
    double recordingClock=0;
    uint64_t nextMelodyId=0;
    struct HeldMelodyNote {
        uint64_t id=0;
        int note=-1;
        double pressedAt=0;
        double suppressThrough=-1;
        int pad=-1;
    };
    using HeldMelodyStep=std::array<HeldMelodyNote,MelodyPolyphony+Pads>;
    std::array<std::array<HeldMelodyStep,MaxSequenceSteps>,Sequences> heldMelody{};
    int preparedProgram=-1;
    std::array<std::unique_ptr<PadEffects>,Pads> preparedEffects{};
    int repeatPad=-1,repeatPitch=0,repeatVelocity=127,arpSource=0;
    std::array<std::atomic<int>,Pads> heldPitch{};
    std::array<int,Pads> ratchetRemaining{},ratchetPitch{},ratchetVelocity{},gateRemaining{};
    std::array<double,Pads> ratchetUntil{},ratchetInterval{};
    uint32_t randomState=0x6d2b79f5u;
    double untilRepeat=0;
    std::array<unsigned,128> arpHeld{},arpPhysical{};
    std::array<int,128> arpVelocity{};
    uint64_t arpGeneration=1;
    unsigned arpPulse=0;
    uint32_t arpRandom=0x9e3779b9u;
    std::array<uint64_t,128> arpOrder{};
    uint64_t arpKeyOrder=0;
    bool arpLatch=false;

    bool arpHasKeys()const{return std::any_of(arpHeld.begin(),arpHeld.end(),[](unsigned held){return held!=0;});}

    void playArpeggio(){
        const auto& sequence=state.sequences[state.sequence];
        const auto& arp=sequence.arp;
        std::array<int,128> pitches{},velocities{};
        int count=0;
        for(int note=0;note<128;++note)if(arpHeld[note])pitches[count++]=note;
        if(arp.order==ArpOrder::AsPlayed)
            std::sort(pitches.begin(),pitches.begin()+count,[&](int a,int b){return arpOrder[a]<arpOrder[b];});
        for(int index=0;index<count;++index)velocities[index]=arpVelocity[pitches[index]];
        const unsigned pulse=arpPulse++;
        const auto note=arpeggioNote(arp,pitches.data(),velocities.data(),count,pulse,arpRandom);
        const int division=ArpDivisions[arp.rate];
        const double base=Rate*60./state.tempo*4./division;
        const double interval=base*(pulse%2?100-arp.swing:arp.swing)/50.;
        if(note.pitch>=0){
            StepEvent event;
            const int duration=std::max(1,int(std::lround(interval*arp.gate/100.)));
            triggerMelody(arpSource,note.pitch,sequence.rootNote,note.velocity,0,event,interval,duration,std::min(duration,144));
        }
        untilRepeat+=interval;
    }

    std::array<std::array<std::array<int,InsertParameters>,InsertSlots>,Pads> appliedEffectAutomation{};
    Impl(){
        std::lock_guard<std::mutex> poolLock(audioPoolMutex());
        initialiseAudioPool();
        for(auto& pad:appliedEffectAutomation)for(auto& slot:pad)slot.fill(-2);
        graph=std::make_unique<AudIO::Design>(0,2);
        auto bus=graph->createBus();
        for(int i=0;i<Pads;++i) {
            auto player=std::make_unique<PadPlayback>();players[i]=player.get();
            auto id=graph->createObject(std::move(player));
            if(!graph->sendToBus(bus,id,1.f)) throw std::runtime_error("Echec du routage AudIO.");
            state.names[i]="Vide";
            pendingPitch[i].store(1000);pendingVelocity[i].store(127);heldPitch[i].store(0);
            for(int program=0;program<Programs;++program)implColor(program,i);
            state.edits[i]=banks[0][i].edit;
        }
        for(int i=0;i<Programs;++i){state.programs[i].name=i<Groups?"Drum Program "+std::string(1,char('A'+i)):"Program "+std::to_string(i+1);state.programs[i].used=i<Groups;}
        for(int i=0;i<Sequences;++i){state.sequences[i].name=i<Groups?"Pattern "+std::string(1,char('A'+i)):"Sequence "+std::to_string(i+1);state.sequences[i].program=i<Groups?i:0;}
        auto preview=std::make_unique<PadPlayback>();previewPlayer=preview.get();
        auto previewId=graph->createObject(std::move(preview));
        if(!graph->sendToBus(bus,previewId,1.f)) throw std::runtime_error("Echec du routage de la preecoute AudIO.");
        // The graph is not live yet, so force its output to unity.  AudIO's
        // default non-forced route change starts at silence and ramps for
        // 12000 samples; that hidden startup fade made the mixer bus disagree
        // with the per-track meters and made short drum hits look too quiet.
        graph->setDesignOutput(bus,true);graph->setBypass(false);graph->prepareToPlay(Rate,Block);
        buffer=std::make_unique<AudIO::Buffer<float>>(0,false,2,true);
    }
    void implColor(int program,int pad){banks[program][pad].edit.color=(pad/4)%4;}
    void cancelPreparedProgram(){
        if(preparedProgram>=0&&preparedProgram<Programs)for(int pad=0;pad<Pads;++pad)if(preparedEffects[pad])banks[preparedProgram][pad].effects=std::move(preparedEffects[pad]);
        preparedProgram=-1;state.queuedProgram=-1;
    }
    void prepareProgram(int requested){
        requested=std::clamp(requested,0,Programs-1);cancelPreparedProgram();
        if(requested==state.program)return;
        preparedProgram=requested;
        for(int pad=0;pad<Pads;++pad){auto& stored=banks[requested][pad].effects;preparedEffects[pad]=stored?std::move(stored):std::make_unique<PadEffects>(banks[requested][pad].edit);}
    }
    void bindTone(int pad,const std::optional<TonePatch>& patch){
        auto* tone=patch?tonePlayers[pad][int(patch->instrument)].get():nullptr;
        if(players[pad]->tone!=tone){
            ratchetRemaining[pad]=0;
            gateRemaining[pad]=0;
        }
        if(tone)tone->setPatch(*patch);
        players[pad]->tone=tone;
    }
    void activatePreparedProgram(){
        if(preparedProgram<0||preparedProgram>=Programs||preparedProgram==state.program){cancelPreparedProgram();return;}
        const int requested=preparedProgram,previous=state.program;
        for(int pad=0;pad<Pads;++pad){
            players[pad]->stop();pendingPitch[pad].store(1000);ratchetRemaining[pad]=0;gateRemaining[pad]=0;
            auto& oldPad=banks[previous][pad];auto& oldLayer=oldPad.layers[oldPad.activeLayer];oldLayer.file=players[pad]->replaceFile({});oldLayer.loaded=loaded[pad];oldPad.effects=std::move(players[pad]->effects);
            auto& newPad=banks[requested][pad];newPad.activeLayer=std::clamp(newPad.activeLayer,0,PadLayers-1);auto& newLayer=newPad.layers[newPad.activeLayer];players[pad]->replaceFile(std::move(newLayer.file));loaded[pad]=newLayer.loaded;players[pad]->effects=std::move(preparedEffects[pad]);
            bindTone(pad,newPad.tone);
            state.edits[pad]=newPad.edit;state.active[pad]=false;state.progress[pad]=0;players[pad]->edit=newPad.edit;players[pad]->resetMix();
        }
        state.program=requested;preparedProgram=-1;state.queuedProgram=-1;
        for(auto& pad:appliedEffectAutomation)for(auto& slot:pad)slot.fill(-2);
    }
    int selectLayer(int pad,int velocity){
        auto& bank=banks[state.program][pad];std::array<int,PadLayers> valid{};int count=0;for(int layer=0;layer<PadLayers;++layer)if(bank.layers[layer].loaded)valid[count++]=layer;if(!count)return -1;
        if(bank.edit.layerPlay==LayerPlayType::Velocity){for(int i=0;i<count;++i){const auto& candidate=bank.layers[valid[i]];if(velocity>=candidate.velocityStart&&velocity<=candidate.velocityEnd)return valid[i];}return valid[0];}
        if(bank.edit.layerPlay==LayerPlayType::Cycle){bank.cycleLayer=(bank.cycleLayer+1)%count;return valid[bank.cycleLayer];}
        randomState=randomState*1664525u+1013904223u;return valid[(randomState>>16)%uint32_t(count)];
    }
    int keyZoneForNote(int note)const {
        int selected=-1,nearest=128;
        for(int pad=0;pad<Pads;++pad){
            const auto& bank=banks[state.program][pad];
            if(note<bank.zone.low||note>bank.zone.high)continue;
            const int distance=std::abs(bank.zone.root-note);
            if(distance>=nearest)continue;
            if(std::none_of(bank.layers.begin(),bank.layers.end(),[](const auto& layer){return layer.loaded;}))continue;
            selected=pad;
            nearest=distance;
        }
        return selected;
    }
    void triggerPad(int pad,int pitch,int velocity,bool extendedPitch=false){
        auto& bank=banks[state.program][pad];
        if(bank.edit.mute)return;
        if(bank.tone){players[pad]->tone->play(std::clamp(state.sequences[state.sequence].rootNote+pitch,0,127),velocity,0,0,0,0.);return;}
        const int layer=selectLayer(pad,velocity);if(layer<0)return;
        if(bank.edit.chokeGroup>=0)for(int other=0;other<Pads;++other)if(other!=pad&&banks[state.program][other].edit.chokeGroup==bank.edit.chokeGroup)players[other]->stop();
        if(layer!=bank.activeLayer){auto& previous=bank.layers[bank.activeLayer];previous.file=players[pad]->replaceFile({});previous.loaded=loaded[pad];bank.activeLayer=layer;auto& selected=bank.layers[layer];players[pad]->replaceFile(std::move(selected.file));loaded[pad]=selected.loaded;}
        const auto& selected=bank.layers[layer];const double velocityGain=bank.edit.layerPlay==LayerPlayType::Velocity?1.:velocity/127.;players[pad]->trigger(pitch,velocityGain,selected.reverse,extendedPitch);
    }
    int triggerMelody(int pad,int note,int root,int velocity,uint64_t token,const StepEvent& event={},double interval=0.,int holdFrames=0,int fadeFrames=0){
        if(auto& bank=banks[state.program][pad];bank.tone){
            if(!bank.edit.mute)players[pad]->tone->play(note,velocity,token,token?0:event.length,token?0:event.ratchet-1,interval,holdFrames,fadeFrames);
            return pad;
        }
        const bool keygroup=state.programs[state.program].keyZones;
        if(keygroup){
            const int zone=keyZoneForNote(note);
            if(zone<0)return pad;
            pad=zone;
            root=banks[state.program][pad].zone.root;
        }
        auto& bank=banks[state.program][pad];
        if(bank.edit.mute)return pad;
        const int layer=selectLayer(pad,velocity);
        if(layer<0)return pad;
        if(bank.edit.chokeGroup>=0)
            for(int other=0;other<Pads;++other)
                if(other!=pad&&banks[state.program][other].edit.chokeGroup==bank.edit.chokeGroup)players[other]->stop();
        auto& player=*players[pad];
        const auto& selected=bank.layers[layer];
        const auto* file=layer==bank.activeLayer?player.file():selected.file.get();
        if(file){
            player.projectTempo=state.tempo;
            const double gain=bank.edit.layerPlay==LayerPlayType::Velocity?1.:velocity/127.;
            const int pitch=token&&!keygroup?std::clamp(note-root,-48,48):note-root;
            player.triggerMelody(file,pitch,gain,selected.reverse,token,event,interval,keygroup,holdFrames,fadeFrames);
        }
        return pad;
    }
    void resetArpeggio(){
        arpHeld.fill(0);
        arpPhysical.fill(0);
        arpPulse=0;
        arpRandom=0x9e3779b9u;
        arpLatch=false;
        ++arpGeneration;
    }
    // Caller holds mutex. Held peaks belong to the previous pad gain/FX.
    void clearPadMeters(int pad){
        state.trackPeaks[pad]=0;
        trackMeterHold[pad]=0;
        state.mixPeak=state.preLimiterPeak=state.peak=state.limiterReductionDb=0;
        mixMeterHold=preMeterHold=outMeterHold=0;
    }
    // These helpers are called with mutex held.
    void queuePadPress(int pad,int pitch,int velocity){
        heldPitch[pad].store(pitch);
        pendingVelocity[pad].store(velocity);
        pendingPitch[pad].store(!players[pad]->tone&&state.edits[pad].samplePlay==SamplePlayType::NoteOff?1000:pitch);
    }
    void releasePad(int pad){
        const auto play=state.edits[pad].samplePlay;
        pendingPitch[pad].store(1000);
        if(auto* tone=players[pad]->tone){tone->release(0);return;}
        if(play==SamplePlayType::NoteOn)players[pad]->release();
        else if(play==SamplePlayType::NoteOff)triggerPad(pad,heldPitch[pad].load(),pendingVelocity[pad].exchange(127));
    }
    void cancelMelodyEdits(int sequence,int first=0,int end=MaxSequenceSteps){
        auto& steps=heldMelody[sequence];
        std::fill(steps.begin()+first,steps.begin()+end,HeldMelodyStep{});
    }
    void cancelMelodyNote(int sequence,int step,int note){
        for(auto& held:heldMelody[sequence][step])if(held.pad<0&&held.note==note){held={};return;}
    }
    void reserveMelodyNote(int sequence,int step,HeldMelodyNote note){
        auto& notes=heldMelody[sequence][step];
        auto found=std::find_if(notes.begin(),notes.end(),[&](const auto& held){return note.pad>=0?held.pad==note.pad:held.pad<0&&held.note==note.note;});
        if(found==notes.end())found=std::find_if(notes.begin(),notes.end(),[](const auto& held){return held.note<0;});
        if(found!=notes.end())*found=note;
    }
    bool consumeMelodySuppression(int sequence,int step,int note,int pad=-1){
        for(auto& held:heldMelody[sequence][step]){
            if(held.note!=note||held.pad!=pad)continue;
            const bool sounded=held.suppressThrough>=recordingClock;
            held.suppressThrough=-1;
            if(!held.id)held={};
            return sounded;
        }
        return false;
    }
    bool finishMelodyStep(int sequence,int step,uint64_t id){
        if(!id)return false;
        for(auto& held:heldMelody[sequence][step]){
            if(held.id!=id)continue;
            auto& data=state.sequences[sequence];
            auto* event=held.pad<0?data.melodyEvent(step,held.note):
                data.drum[held.pad][step]&&data.drumEvents[held.pad][step].pitch==held.note
                    ?&data.drumEvents[held.pad][step]:nullptr;
            const int length=std::clamp(int(std::lround(std::clamp(recordingClock-held.pressedAt,0.,double(MaxSequenceSteps)))),1,MaxSequenceSteps);
            held.id=0;
            if(held.suppressThrough<recordingClock)held={};
            if(!event)return false;
            const bool changed=event->length!=length;
            event->length=length;
            event->fade=std::min(event->fade,length);
            return changed;
        }
        return false;
    }
    void finishMelodyRecording(bool clearSuppression){
        for(int sequence=0;sequence<Sequences;++sequence){
            for(int step=0;step<MaxSequenceSteps;++step){
                for(auto& held:heldMelody[sequence][step]){
                    finishMelodyStep(sequence,step,held.id);
                    if(clearSuppression)held={};
                }
            }
        }
    }
    bool installSample(SampleReplacement target,const std::string& path,
                       std::shared_ptr<AudioFile<float>> file,std::string& error);
    ~Impl(){
        std::lock_guard<std::mutex> poolLock(audioPoolMutex());
        graph->teardown();
        buffer.reset();
        graph.reset();
    }
};
Engine::Engine():impl(std::make_unique<Impl>()) {} Engine::~Engine()=default;
void Engine::resetProject(){impl=std::make_unique<Impl>();}
bool Engine::load(int pad,const std::string& path,std::string& error,bool preserveEdit) {
    return loadLayerImpl(pad,0,path,error,!preserveEdit);
}
bool Engine::loadLayer(int pad,int layer,const std::string& path,std::string& error){
    return loadLayerImpl(pad,layer,path,error,false);
}
bool Engine::relocateSampleReferences(const std::string& from,const std::string& to,bool directory,int copiedPad){
    if(from.empty()||to.empty()||copiedPad>=Pads)return false;
    namespace fs=std::filesystem;
    const auto source=fs::absolute(fs::u8path(from)).lexically_normal();
    const auto destination=fs::absolute(fs::u8path(to)).lexically_normal();
    const auto relocate=[&](const std::string& path){
        if(path.empty())return fs::path{};
        return pathAfterLibraryMove(fs::absolute(fs::u8path(path)),source,destination,directory);
    };
    bool changed=false;
    std::scoped_lock lock(impl->mutex,impl->metadataMutex);
    const int active=impl->state.program;
    for(int program=0;program<Programs;++program)for(int pad=0;pad<Pads;++pad){
        if(copiedPad>=0&&(program!=active||pad!=copiedPad))continue;
        auto& bank=impl->banks[program][pad];
        for(int layer=0;layer<(copiedPad>=0?1:PadLayers);++layer){
            auto& item=bank.layers[layer];
            const auto mapped=relocate(item.path);
            if(mapped.empty()||item.path==mapped.u8string())continue;
            item.path=mapped.u8string();
            item.name=mapped.stem().u8string();
            if(program==active&&layer==0){
                impl->state.paths[pad]=item.path;
                impl->state.names[pad]=item.name;
            }
            changed=true;
        }
        if(copiedPad<0&&bank.sampleUndo){
            const auto mapped=relocate(bank.sampleUndo->path);
            if(!mapped.empty())bank.sampleUndo->path=mapped.u8string();
        }
    }
    return changed;
}
bool Engine::loadLayerImpl(int pad,int layer,const std::string& path,std::string& error,bool resetEdit){
    if(pad<0||pad>=Pads||layer<0||layer>=PadLayers){error="Pad ou couche invalide.";return false;}
    try{
        int program;
        double projectTempo;
        {
            std::lock_guard<std::mutex> lock(impl->mutex);
            program=impl->state.program;
            projectTempo=impl->state.tempo;
        }
        auto file=decode(path);
        Impl::SampleReplacement target{program,pad,layer};
        target.resetEdit=resetEdit;
        double sourceBpm=0;
        if(layer==0&&detectLoopAndBpm(path,double(file->samples[0].size())/Rate,projectTempo,sourceBpm))
            target.detectedBpm=sourceBpm;
        return impl->installSample(std::move(target),path,std::move(file),error);
    }catch(const std::exception& exception){error=exception.what();return false;}
}
bool Engine::Impl::installSample(SampleReplacement target,const std::string& path,
                                 std::shared_ptr<AudioFile<float>> file,std::string& error){
    const int program=target.program,pad=target.pad,layer=target.layer;
    std::vector<float> waveform(320,0);
    const auto& samples=file->samples[0];
    for(size_t i=0;i<samples.size();++i){
        const size_t point=std::min<size_t>(319,i*320/samples.size());
        waveform[point]=std::max(waveform[point],std::abs(samples[i]));
    }
    auto layerName=std::filesystem::u8path(path).stem().u8string();
    auto layerPath=path;
    auto primaryName=layer==0?layerName:std::string{};
    auto primaryPath=layer==0?path:std::string{};
    auto primaryWaveform=layer==0?waveform:std::vector<float>{};
    const double duration=double(samples.size())/Rate;
    // Prepare the new chain before locking or publishing any pad change.
    auto replacementEffects=target.resetEdit?std::make_unique<PadEffects>(PadEdit{}):nullptr;
    std::shared_ptr<AudioFile<float>> retired;
    {
        std::scoped_lock lock(mutex,metadataMutex,audioMutex);
        if(state.program!=program){
            error="Le Program actif a changé pendant le chargement.";
            return false;
        }
        auto& bank=banks[program][pad];
        auto& destination=bank.layers[layer];
        if(!target.expectedSource.empty()&&destination.path!=target.expectedSource){
            error="Le sample du pad a changé pendant l'édition.";
            return false;
        }
        auto& player=*players[pad];
        player.stopMelody();
        if(layer==0&&target.expectedSource.empty()&&bank.tone){
            bank.tone.reset();
            bindTone(pad,{});
            pendingPitch[pad].store(1000);
        }
        const bool wasLoaded=destination.loaded;
        destination.name=std::move(layerName);
        destination.path=std::move(layerPath);
        destination.waveform=std::move(waveform);
        destination.duration=duration;
        destination.loaded=true;
        if(layer==bank.activeLayer){
            retired=player.replaceFile(std::move(file));
            loaded[pad]=true;
        }else{
            retired=std::move(destination.file);
            destination.file=std::move(file);
        }
        if(!wasLoaded){
            std::array<int,PadLayers> valid{};
            int count=0;
            for(int i=0;i<PadLayers;++i)if(bank.layers[i].loaded)valid[count++]=i;
            for(int i=0;i<count;++i){
                bank.layers[valid[i]].velocityStart=1+i*127/count;
                bank.layers[valid[i]].velocityEnd=(i+1)*127/count;
            }
        }
        if(layer==0){
            auto edit=target.resetEdit&&!state.programs[program].keyZones?PadEdit{}:bank.edit;
            edit.color=bank.edit.color;
            if(target.expectedSource.empty()){
                edit.loopSync=target.detectedBpm.has_value();
                if(target.detectedBpm)edit.sourceBpm=*target.detectedBpm;
            }else{
                edit.start=target.region.start;
                edit.end=target.region.end;
            }
            bank.sampleUndo=std::move(target.undo);
            bank.edit=state.edits[pad]=player.edit=edit;
            state.names[pad]=std::move(primaryName);
            state.paths[pad]=std::move(primaryPath);
            state.waveforms[pad]=std::move(primaryWaveform);
            state.durations[pad]=duration;
        }
        if(replacementEffects){
            player.effects.swap(replacementEffects);
            for(auto& slot:appliedEffectAutomation[pad])slot.fill(-2);
            clearPadMeters(pad);
        }
        state.active[pad]=false;
        state.progress[pad]=0;
    }
    return true;
}
#include "sample_edit.inc"
bool Engine::preview(const std::string& path,std::string& error){
    try{
        auto file=decode(path);std::shared_ptr<AudioFile<float>> retired;
        {std::lock_guard<std::mutex> lock(impl->audioMutex);impl->previewPlayer->stop();retired=impl->previewPlayer->replaceFile(std::move(file));impl->previewPlayer->edit={};impl->previewPlayer->resetMix();impl->previewPlayer->trigger();}
        return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
void Engine::stopPreview(){std::lock_guard<std::mutex> lock(impl->audioMutex);impl->previewPlayer->stop();}
void Engine::trigger(int pad){triggerPitch(pad,0);}
void Engine::triggerPitch(int pad,int semitones){triggerVelocity(pad,semitones,127);}
void Engine::triggerVelocity(int pad,int semitones,int velocity){
    if(pad<0||pad>=Pads)return;
    std::lock_guard<std::mutex> lock(impl->mutex);
    impl->queuePadPress(pad,std::clamp(semitones,-48,48),std::clamp(velocity,1,127));
}
void Engine::release(int pad){
    if(pad<0||pad>=Pads)return;
    std::scoped_lock lock(impl->mutex,impl->audioMutex);
    impl->releasePad(pad);
}
void Engine::releasePerformancePad(int){int source=0;{std::lock_guard<std::mutex> lock(impl->mutex);source=impl->state.sequences[impl->state.sequence].sourcePad;}release(source);}
void Engine::setEdit(int pad,const PadEdit& requested){
    if(pad<0||pad>=Pads)return;
    const double values[]={requested.start,requested.end,requested.gain,requested.pan,requested.semitones,requested.fadeMs,requested.attack,requested.decay,requested.sustain,requested.release,requested.sourceBpm};
    for(double v:values)if(!std::isfinite(v))return;
    PadEdit edit=requested;
    edit.start=std::clamp(edit.start,0.,.999);edit.end=std::clamp(edit.end,edit.start+.001,1.);
    edit.gain=std::clamp(edit.gain,0.,2.);edit.pan=std::clamp(edit.pan,-1.,1.);edit.semitones=std::clamp(edit.semitones,-24.,24.);
    edit.fadeMs=std::clamp(edit.fadeMs,0.,20.);
    edit.attack=std::clamp(edit.attack,0.,1.);edit.decay=std::clamp(edit.decay,0.,1.);edit.sustain=std::clamp(edit.sustain,0.,1.);edit.release=std::clamp(edit.release,0.,1.);
    edit.sourceBpm=std::clamp(edit.sourceBpm,40.,240.);
    edit.samplePlay=SamplePlayType(std::clamp(int(edit.samplePlay),int(SamplePlayType::OneShot),int(SamplePlayType::NoteOn)));
    edit.layerPlay=LayerPlayType(std::clamp(int(edit.layerPlay),int(LayerPlayType::Cycle),int(LayerPlayType::Random)));
    edit.chokeGroup=std::clamp(edit.chokeGroup,-1,15);edit.color=std::clamp(edit.color,0,PadColors-1);
    for(auto& insert:edit.inserts){int type=int(insert.effect);if(type<int(InsertEffect::None)||type>=int(InsertEffect::Count))return;for(double& value:insert.parameters){if(!std::isfinite(value))return;value=std::clamp(value,0.,1.);}}
    bool rebuild=false;{std::lock_guard<std::mutex> lock(impl->mutex);for(int slot=0;slot<InsertSlots;++slot)if(impl->state.edits[pad].inserts[slot].effect!=edit.inserts[slot].effect)rebuild=true;}
    std::unique_ptr<PadEffects> replacement;if(rebuild)replacement=std::make_unique<PadEffects>(edit);
    std::scoped_lock lock(impl->mutex,impl->audioMutex);
    impl->state.edits[pad]=edit;impl->banks[impl->state.program][pad].edit=edit;impl->players[pad]->edit=edit;if(edit.mute)impl->players[pad]->stop();if(replacement)impl->players[pad]->effects.swap(replacement);else impl->players[pad]->effects->sync(edit);for(auto& slot:impl->appliedEffectAutomation[pad])slot.fill(-2);
    // A held peak from the previous gain/FX setting is no longer meaningful.
    // Clear it immediately so lowering a pad does not keep showing a red value
    // for seconds and falsely suggest that the new setting still clips.
    impl->clearPadMeters(pad);
}
void Engine::setLayerVelocityRange(int pad,int layer,int start,int end){
    if(pad<0||pad>=Pads||layer<0||layer>=PadLayers)return;start=std::clamp(start,1,127);end=std::clamp(end,start,127);
    std::scoped_lock lock(impl->mutex,impl->metadataMutex);auto& item=impl->banks[impl->state.program][pad].layers[layer];item.velocityStart=start;item.velocityEnd=end;
}
void Engine::setLayerReverse(int pad,int layer,bool reverse){
    if(pad<0||pad>=Pads||layer<0||layer>=PadLayers)return;std::scoped_lock lock(impl->mutex,impl->metadataMutex);impl->banks[impl->state.program][pad].layers[layer].reverse=reverse;
}
void Engine::setPadLevel(int pad,double level){if(pad<0||pad>=Pads||!std::isfinite(level))return;auto edit=snapshot().edits[pad];edit.gain=std::clamp(level,0.,2.);setEdit(pad,edit);}
void Engine::setPadPan(int pad,double pan){if(pad<0||pad>=Pads||!std::isfinite(pan))return;auto edit=snapshot().edits[pad];edit.pan=std::clamp(pan,-1.,1.);setEdit(pad,edit);}
void Engine::setPadMute(int pad,bool mute){
    if(pad<0||pad>=Pads)return;std::array<int,Pads> targets{};int count=0;{
        std::lock_guard<std::mutex> lock(impl->mutex);const auto& edits=impl->state.edits;const int group=edits[pad].chokeGroup;if(group<0)targets[count++]=pad;else for(int candidate=0;candidate<Pads;++candidate)if(edits[candidate].chokeGroup==group)targets[count++]=candidate;
    }
    const auto current=snapshot();for(int index=0;index<count;++index){const int target=targets[index];auto edit=current.edits[target];edit.mute=mute;setEdit(target,edit);}
}
void Engine::togglePadMute(int pad){if(pad<0||pad>=Pads)return;const auto current=snapshot();setPadMute(pad,!current.edits[pad].mute);}
void Engine::setInsertEffect(int pad,int slot,InsertEffect effect){if(pad<0||pad>=Pads||slot<0||slot>=InsertSlots)return;PadEdit edit;{std::lock_guard<std::mutex> lock(impl->mutex);edit=impl->state.edits[pad];}edit.inserts[slot]=defaultInsertState(effect);setEdit(pad,edit);}
void Engine::setInsertBypass(int pad,int slot,bool bypass){if(pad<0||pad>=Pads||slot<0||slot>=InsertSlots)return;PadEdit edit;{std::lock_guard<std::mutex> lock(impl->mutex);edit=impl->state.edits[pad];}edit.inserts[slot].bypass=bypass;setEdit(pad,edit);}
void Engine::setInsertsBypass(int pad,bool bypass){if(pad<0||pad>=Pads)return;PadEdit edit;{std::lock_guard<std::mutex> lock(impl->mutex);edit=impl->state.edits[pad];}edit.insertsBypass=bypass;setEdit(pad,edit);}
void Engine::setInsertParameter(int pad,int slot,int parameter,double value){if(pad<0||pad>=Pads||slot<0||slot>=InsertSlots||!std::isfinite(value))return;PadEdit edit;{std::lock_guard<std::mutex> lock(impl->mutex);edit=impl->state.edits[pad];}if(parameter<0||parameter>=insertParameterCount(edit.inserts[slot].effect))return;edit.inserts[slot].parameters[parameter]=std::clamp(value,0.,1.);setEdit(pad,edit);}
namespace {
constexpr std::array<int,7> MajorScale={0,2,4,5,7,9,11};
constexpr std::array<int,7> MinorScale={0,2,3,5,7,8,10};
constexpr std::array<int,Pads> ProgressionDegrees={
    0,4,5,3,  // I–V–VI–IV
    5,3,0,4,  // VI–IV–I–V
    1,4,0,5,  // II–V–I–VI
    0,5,1,4   // I–VI–II–V
};
int scaleOffset(bool minor,int degree){
    return (minor?MinorScale:MajorScale)[degree%7]+12*(degree/7);
}
int mappedPerformanceNote(PerformanceMode mode,int root,int pad){
    const bool tonal=mode==PerformanceMode::Major||mode==PerformanceMode::Minor;
    const int offset=tonal?scaleOffset(mode==PerformanceMode::Minor,pad):pad;
    return std::clamp(root+offset,0,127);
}
}
MelodyNotes chordForPad(const SequenceData& sequence,int pad,int playedNote){
    MelodyNotes notes=NoMelodyNotes;
    const auto& settings=sequence.chords;
    if(settings.bank==ChordBank::Free){
        if(playedNote<0&&(pad<0||pad>=Pads))return notes;
        const int root=playedNote>=0?playedNote:mappedPerformanceNote(sequence.mode,sequence.rootNote,pad);
        const int third=sequence.mode==PerformanceMode::Minor?3:4;
        notes={root,root+third,root+7,-1};
    }else{
        if(pad<0||pad>=Pads)return notes;
        const int degree=settings.bank==ChordBank::Progressions?ProgressionDegrees[pad]:pad;
        const int count=settings.sevenths?PadChordVoices:3;
        for(int voice=0;voice<count;++voice)
            notes[voice]=settings.tonic+scaleOffset(settings.minor,degree+2*voice);
    }
    for(int& note:notes)if(note>127)note=-1;
    return notes;
}
int sequencerNote(const SequenceData& sequence,int pad){
    if(pad<0||pad>=Pads)return 0;
    const auto& chords=sequence.chords;
    if(chords.bank==ChordBank::Free)return mappedPerformanceNote(sequence.mode,sequence.rootNote,pad);
    return std::clamp(chords.tonic+scaleOffset(chords.minor,pad),0,127);
}
void Engine::toggle(int p,int step){
    if(p<0||p>=Pads||step<0||step>=Steps)return;std::lock_guard<std::mutex> lock(impl->mutex);auto& state=impl->state;auto& sequence=state.sequences[state.sequence];const int absolute=state.viewBar*Steps+step;
    if(sequence.mode==PerformanceMode::Drum){sequence.drum[p][absolute]=!sequence.drum[p][absolute];if(!sequence.drum[p][absolute])sequence.drumEvents[p][absolute]={};}
    else {
        const int note=sequencerNote(sequence,p);
        impl->cancelMelodyNote(state.sequence,absolute,note);
        if(!sequence.removeMelodyNote(absolute,note)){
            const auto event=sequence.melody[absolute]<0?sequence.melodyEvents[absolute]:StepEvent{};
            sequence.putMelodyNote(absolute,note,event);
        }
    }
}
bool Engine::togglePadStep(int pad,int absoluteStep,int pitch){
    if(pad<0||pad>=Pads||absoluteStep<0||pitch< -1||pitch>127)return false;
    std::lock_guard<std::mutex> lock(impl->mutex);
    auto& sequence=impl->state.sequences[impl->state.sequence];
    if(absoluteStep>=sequence.bars*Steps)return false;
    auto& active=sequence.drum[pad][absoluteStep];
    active=!active;
    sequence.drumEvents[pad][absoluteStep]={};
    if(active)sequence.drumEvents[pad][absoluteStep].pitch=pitch;
    for(auto& held:impl->heldMelody[impl->state.sequence][absoluteStep])if(held.pad==pad)held={};
    return true;
}

bool Engine::setPadStepPitch(int pad,int absoluteStep,int pitch){
    if(pad<0||pad>=Pads||absoluteStep<0||pitch<0||pitch>127)return false;
    std::lock_guard<std::mutex> lock(impl->mutex);
    auto& sequence=impl->state.sequences[impl->state.sequence];
    if(absoluteStep>=sequence.bars*Steps||!sequence.drum[pad][absoluteStep])return false;
    auto& event=sequence.drumEvents[pad][absoluteStep];
    if(event.pitch==pitch)return false;
    event.pitch=pitch;
    for(auto& held:impl->heldMelody[impl->state.sequence][absoluteStep])if(held.pad==pad)held={};
    return true;
}
void Engine::setStepEvent(int track,int absoluteStep,const StepEvent& requested,bool melodic,int note){
    if(track<0||track>=Pads||absoluteStep<0||absoluteStep>=MaxSequenceSteps)return;StepEvent event=requested;event.velocity=std::clamp(event.velocity,1,127);event.probability=std::clamp(event.probability,0,100);event.ratchet=std::clamp(event.ratchet,1,8);event.length=std::clamp(event.length,1,MaxSequenceSteps);event.fade=std::clamp(event.fade,0,event.length);std::lock_guard<std::mutex> lock(impl->mutex);auto& sequence=impl->state.sequences[impl->state.sequence];if(!melodic){event.pitch=sequence.drumEvents[track][absoluteStep].pitch;sequence.drumEvents[track][absoluteStep]=event;return;}
    const int pitch=note<0?sequence.melody[absoluteStep]:note;
    if(auto* existing=sequence.melodyEvent(absoluteStep,pitch)){
        impl->cancelMelodyNote(impl->state.sequence,absoluteStep,pitch);
        *existing=event;
    }else if(pitch<0)sequence.melodyEvents[absoluteStep]=event;
}
bool Engine::insertStepEvent(int trackOrNote,int absoluteStep,bool melodic){
    if(absoluteStep<0||absoluteStep>=MaxSequenceSteps||trackOrNote<0||trackOrNote>(melodic?127:Pads-1))return false;
    std::lock_guard<std::mutex> lock(impl->mutex);auto& sequence=impl->state.sequences[impl->state.sequence];if(absoluteStep>=sequence.bars*Steps)return false;
    if(melodic)return !sequence.melodyEvent(absoluteStep,trackOrNote)&&sequence.putMelodyNote(absoluteStep,trackOrNote,{});
    if(sequence.drum[trackOrNote][absoluteStep])return false;
    sequence.drum[trackOrNote][absoluteStep]=true;
    sequence.drumEvents[trackOrNote][absoluteStep]={};
    return true;
}
bool Engine::moveToneStep(int pad,int sourceStep,int destinationStep,int pitch){
    if(pad<0||pad>=Pads||sourceStep<0||destinationStep<0||pitch<0||pitch>127)return false;
    std::lock_guard<std::mutex> lock(impl->mutex);
    auto& sequence=impl->state.sequences[impl->state.sequence];
    const int count=sequence.bars*Steps;
    if(sourceStep>=count||destinationStep>=count||!sequence.drum[pad][sourceStep])return false;
    if(sourceStep!=destinationStep){
        if(sequence.drum[pad][destinationStep])return false;
        sequence.drum[pad][destinationStep]=true;
        sequence.drum[pad][sourceStep]=false;
        sequence.drumEvents[pad][destinationStep]=std::exchange(sequence.drumEvents[pad][sourceStep],StepEvent{});
    }
    sequence.drumEvents[pad][destinationStep].pitch=pitch;
    for(auto& held:impl->heldMelody[impl->state.sequence][sourceStep])if(held.pad==pad)held={};
    return true;
}
bool Engine::moveStepEvent(int sourceTrack,int sourceStep,int destinationTrackOrNote,int destinationStep,bool melodic,int sourceNote){
    if(sourceStep<0||sourceStep>=MaxSequenceSteps||destinationStep<0||destinationStep>=MaxSequenceSteps||sourceTrack<0||sourceTrack>=Pads||destinationTrackOrNote<0||destinationTrackOrNote>(melodic?127:Pads-1))return false;
    std::lock_guard<std::mutex> lock(impl->mutex);auto& sequence=impl->state.sequences[impl->state.sequence];if(sourceStep>=sequence.bars*Steps||destinationStep>=sequence.bars*Steps)return false;
    if(melodic){
        if(sourceNote<0)sourceNote=sequence.melody[sourceStep];
        const auto* existing=sequence.melodyEvent(sourceStep,sourceNote);
        if(!existing)return false;
        if(sourceStep==destinationStep&&sourceNote==destinationTrackOrNote)return true;
        if(sequence.melodyEvent(destinationStep,destinationTrackOrNote))return false;
        const auto event=*existing;
        if(sourceStep==destinationStep){
            if(sequence.melody[sourceStep]==sourceNote)sequence.melody[sourceStep]=destinationTrackOrNote;
            else for(auto it=sequence.harmonyAt(sourceStep);it!=sequence.harmony.end()&&it->step==sourceStep;++it){
                if(it->note==sourceNote){it->note=destinationTrackOrNote;break;}
            }
        }else{
            if(!sequence.putMelodyNote(destinationStep,destinationTrackOrNote,event))return false;
            sequence.removeMelodyNote(sourceStep,sourceNote);
        }
        impl->cancelMelodyNote(impl->state.sequence,sourceStep,sourceNote);
        return true;
    }
    else {if(!sequence.drum[sourceTrack][sourceStep])return false;if((destinationTrackOrNote!=sourceTrack||destinationStep!=sourceStep)&&sequence.drum[destinationTrackOrNote][destinationStep])return false;const auto event=sequence.drumEvents[sourceTrack][sourceStep];sequence.drum[sourceTrack][sourceStep]=false;sequence.drumEvents[sourceTrack][sourceStep]={};sequence.drum[destinationTrackOrNote][destinationStep]=true;sequence.drumEvents[destinationTrackOrNote][destinationStep]=event;}
    return true;
}
bool Engine::deleteStepEvent(int track,int absoluteStep,bool melodic,int note){
    if(track<0||track>=Pads||absoluteStep<0||absoluteStep>=MaxSequenceSteps)return false;std::lock_guard<std::mutex> lock(impl->mutex);auto& sequence=impl->state.sequences[impl->state.sequence];
    if(melodic){
        if(note<0)note=sequence.melody[absoluteStep];
        if(!sequence.removeMelodyNote(absoluteStep,note))return false;
        impl->cancelMelodyNote(impl->state.sequence,absoluteStep,note);
    }
    else {if(!sequence.drum[track][absoluteStep])return false;sequence.drum[track][absoluteStep]=false;sequence.drumEvents[track][absoluteStep]={};}
    return true;
}
void Engine::clearPattern(){std::lock_guard<std::mutex> lock(impl->mutex);impl->cancelMelodyEdits(impl->state.sequence);auto& sequence=impl->state.sequences[impl->state.sequence];sequence.drum={};sequence.melody.fill(-1);sequence.harmony.clear();sequence.drumEvents={};sequence.melodyEvents={};sequence.trackAutomation={};sequence.effectAutomation={};}
void Engine::demoPattern(){std::lock_guard<std::mutex> lock(impl->mutex);impl->cancelMelodyEdits(impl->state.sequence);auto& sequence=impl->state.sequences[impl->state.sequence];sequence.drum={};sequence.melody.fill(-1);sequence.harmony.clear();sequence.drumEvents={};sequence.melodyEvents={};sequence.trackAutomation={};sequence.effectAutomation={};sequence.bars=1;impl->state.viewBar=0;for(int s:{0,4,8,12})sequence.drum[0][s]=true;for(int s:{4,12})sequence.drum[1][s]=true;for(int s=0;s<16;s+=2)sequence.drum[2][s]=true;sequence.drum[3][14]=true;sequence.sourcePad=12;sequence.rootNote=48;const int notes[8]={48,48,50,55,53,50,48,55};for(int i=0;i<8;++i)sequence.melody[i*2]=notes[i];}
void Engine::selectSequence(int requested){
    requested=std::clamp(requested,0,Sequences-1);std::scoped_lock lock(impl->mutex,impl->audioMutex);auto& s=impl->state;
    impl->finishMelodyRecording(true);impl->recordingSequence=-1;
    impl->prepareProgram(s.sequences[requested].program);impl->activatePreparedProgram();
    s.sequence=requested;s.queuedSequence=-1;s.queuedProgram=-1;s.viewBar=0;s.playBar=0;s.step=-1;s.songPlaying=false;s.songPosition=-1;impl->nextStep=0;impl->untilStep=0;impl->ratchetRemaining.fill(0);impl->gateRemaining.fill(0);
}
void Engine::queueSequence(int requested){
    requested=std::clamp(requested,0,Sequences-1);bool playing=false;
    {std::scoped_lock lock(impl->mutex,impl->audioMutex);auto& s=impl->state;playing=s.playing;if(playing){impl->prepareProgram(s.sequences[requested].program);s.queuedProgram=s.sequences[requested].program;s.queuedSequence=requested;s.songPlaying=false;}}
    if(!playing)selectSequence(requested);
}
bool Engine::renameSequence(int sequence,const std::string& name){
    if(sequence<0||sequence>=Sequences||name.empty()||name.size()>128)return false;
    std::lock_guard<std::mutex> lock(impl->mutex);
    impl->state.sequences[sequence].name=name;
    return true;
}
void Engine::copySequence(int source,int destination){
    if(source<0||source>=Sequences||destination<0||destination>=Sequences||source==destination)return;
    std::lock_guard<std::mutex> lock(impl->mutex);const auto name=impl->state.sequences[destination].name;const int program=impl->state.sequences[destination].program;
    impl->cancelMelodyEdits(destination);
    impl->state.sequences[destination]=impl->state.sequences[source];impl->state.sequences[destination].name=name;impl->state.sequences[destination].program=program;
}
bool Engine::createDrumVariation(int source,int destination,int track,int fillsPerBar,unsigned seed){
    if(source<0||source>=Sequences||destination<0||destination>=Sequences||source==destination||track<0||track>=Pads)return false;
    std::lock_guard<std::mutex> lock(impl->mutex);
    auto& state=impl->state;
    if(state.playing&&destination==state.sequence)return false;
    auto variation=state.sequences[source];
    if(variation.mode!=PerformanceMode::Drum)return false;
    auto& output=state.sequences[destination];
    variation.name=output.name;
    std::mt19937 random(seed);
    bool changed=false;
    for(int bar=0;bar<variation.bars;++bar){
        const int first=bar*Steps;
        std::array<int,Steps/2> available{};
        int count=0;
        for(int step=1;step<Steps;step+=2)
            if(!variation.drum[track][first+step])available[count++]=first+step;
        std::shuffle(available.begin(),available.begin()+count,random);
        const int fills=std::min(count,std::clamp(fillsPerBar,1,4));
        for(int i=0;i<fills;++i){
            const int step=available[i];
            variation.drum[track][step]=true;
            auto& event=variation.drumEvents[track][step];
            event=StepEvent{};
            event.velocity=std::uniform_int_distribution<int>(45,85)(random);
            changed=true;
        }
    }
    if(!changed)return false;
    impl->cancelMelodyEdits(destination);
    output=std::move(variation);
    return true;
}
void Engine::setSequenceSwing(int swing){
    std::lock_guard<std::mutex> lock(impl->mutex);
    auto& state=impl->state;
    state.sequences[state.sequence].swing=std::clamp(swing,50,75);
}
static double sequenceStepSamples(double tempo,int swing,int step){
    const double offset=(swing-50)/50.;
    return Rate*60./tempo/4.*(1.+((step%2==0)?offset:-offset));
}
bool Engine::copyBar(int sourceSequence,int sourceBar,int destinationSequence,int destinationBar){
    if(sourceSequence<0||sourceSequence>=Sequences||destinationSequence<0||destinationSequence>=Sequences
       ||sourceBar<0||sourceBar>=MaxBars||destinationBar<0||destinationBar>=MaxBars)return false;
    std::lock_guard<std::mutex> lock(impl->mutex);
    const auto& source=impl->state.sequences[sourceSequence];auto& destination=impl->state.sequences[destinationSequence];
    if(sourceBar>=source.bars)return false;
    if(destinationBar>=destination.bars)destination.bars=destinationBar+1;
    const int sourceFirst=sourceBar*Steps,destinationFirst=destinationBar*Steps;
    std::vector<HarmonyNote> extraNotes(source.harmonyAt(sourceFirst),source.harmonyAt(sourceFirst+Steps));
    for(auto& note:extraNotes)note.step+=destinationFirst-sourceFirst;
    destination.harmony.erase(destination.harmonyAt(destinationFirst),destination.harmonyAt(destinationFirst+Steps));
    destination.harmony.insert(destination.harmonyAt(destinationFirst),extraNotes.begin(),extraNotes.end());
    impl->cancelMelodyEdits(destinationSequence,destinationFirst,destinationFirst+Steps);
    for(int step=0;step<Steps;++step){
        const int from=sourceFirst+step,to=destinationFirst+step;
        destination.melody[to]=source.melody[from];destination.melodyEvents[to]=source.melodyEvents[from];
        for(int track=0;track<Pads;++track){destination.drum[track][to]=source.drum[track][from];destination.drumEvents[track][to]=source.drumEvents[track][from];destination.trackAutomation[track].level[to]=source.trackAutomation[track].level[from];destination.trackAutomation[track].pan[to]=source.trackAutomation[track].pan[from];}
    }
    for(const auto& sourceLane:source.effectAutomation){
        if(sourceLane.pad<0)continue;EffectAutomationLane* destinationLane=nullptr;
        for(auto& lane:destination.effectAutomation)if(lane.pad==sourceLane.pad&&lane.slot==sourceLane.slot&&lane.parameter==sourceLane.parameter){destinationLane=&lane;break;}
        if(!destinationLane)for(auto& lane:destination.effectAutomation)if(lane.pad<0||std::all_of(lane.values.begin(),lane.values.end(),[](int point){return point==AutomationUnset;})){lane=EffectAutomationLane{};lane.pad=sourceLane.pad;lane.slot=sourceLane.slot;lane.parameter=sourceLane.parameter;destinationLane=&lane;break;}
        if(!destinationLane)continue;for(int step=0;step<Steps;++step)destinationLane->values[destinationFirst+step]=sourceLane.values[sourceFirst+step];
    }
    return true;
}
bool Engine::clearBar(int sequenceIndex,int bar){
    if(sequenceIndex<0||sequenceIndex>=Sequences||bar<0||bar>=MaxBars)return false;
    std::lock_guard<std::mutex> lock(impl->mutex);auto& sequence=impl->state.sequences[sequenceIndex];if(bar>=sequence.bars)return false;
    const int first=bar*Steps;sequence.harmony.erase(sequence.harmonyAt(first),sequence.harmonyAt(first+Steps));
    impl->cancelMelodyEdits(sequenceIndex,first,first+Steps);for(int step=0;step<Steps;++step){const int absolute=first+step;sequence.melody[absolute]=-1;sequence.melodyEvents[absolute]={};for(int track=0;track<Pads;++track){sequence.drum[track][absolute]=false;sequence.drumEvents[track][absolute]={};sequence.trackAutomation[track].level[absolute]=AutomationUnset;sequence.trackAutomation[track].pan[absolute]=AutomationUnset;}for(auto& lane:sequence.effectAutomation)lane.values[absolute]=AutomationUnset;}
    return true;
}
int Engine::createProgram(const std::string& requestedName,ProgramType type){
    if(int(type)<0||int(type)>int(ProgramType::Keygroup))return -1;std::scoped_lock lock(impl->mutex,impl->metadataMutex,impl->audioMutex);
    int slot=-1;for(int i=0;i<Programs;++i)if(!impl->state.programs[i].used){slot=i;break;}if(slot<0)return -1;
    impl->banks[slot]={};
    for(int pad=0;pad<Pads;++pad){
        impl->implColor(slot,pad);
        if(type==ProgramType::Keygroup){
            auto& bank=impl->banks[slot][pad];
            bank.zone.root=60+pad;
            bank.edit.samplePlay=SamplePlayType::NoteOn;
            bank.edit.release=.12;
        }
    }
    auto name=requestedName.empty()?(type==ProgramType::Keygroup?"Keygroup ":"Program ")+std::to_string(slot+1):requestedName;
    if(name.size()>64)name.resize(64);
    impl->state.programs[slot]={name,type,true};
    impl->state.programs[slot].keyZones=type==ProgramType::Keygroup;
    return slot;
}
int Engine::duplicateProgram(int source,const std::string& requestedName){
    if(source<0||source>=Programs)return -1;std::array<std::array<PadLayerInfo,PadLayers>,Pads> layers;std::array<PadEdit,Pads> edits;std::array<KeyZone,Pads> zones{};std::array<std::optional<TonePatch>,Pads> tones;ProgramInfo info;
    {std::scoped_lock lock(impl->mutex,impl->metadataMutex);info=impl->state.programs[source];if(!info.used)return -1;for(int p=0;p<Pads;++p){const auto& bank=impl->banks[source][p];edits[p]=bank.edit;zones[p]=bank.zone;tones[p]=bank.tone;for(int l=0;l<PadLayers;++l){const auto& from=impl->banks[source][p].layers[l];layers[p][l]={from.name,from.path,from.duration,from.velocityStart,from.velocityEnd,from.reverse,from.loaded};}}}
    int destination=createProgram(requestedName.empty()?info.name+" Copy":requestedName,info.type);if(destination<0)return -1;
    std::array<Impl::BankPad,Pads> parsed;
    try{for(int p=0;p<Pads;++p){auto& pad=parsed[p];pad.edit=edits[p];pad.zone=zones[p];pad.tone=tones[p];pad.effects=std::make_unique<PadEffects>(pad.edit);for(int l=0;l<PadLayers;++l){auto& to=pad.layers[l];const auto& from=layers[p][l];to.name=from.name;to.path=from.path;to.duration=from.duration;to.velocityStart=from.velocityStart;to.velocityEnd=from.velocityEnd;to.reverse=from.reverse;to.loaded=from.loaded;if(from.path.empty())continue;to.file=decode(from.path);to.loaded=true;to.waveform.assign(320,0.f);const auto& audio=to.file->samples[0];for(size_t n=0;n<audio.size();++n){const size_t j=std::min<size_t>(319,n*320/audio.size());to.waveform[j]=std::max(to.waveform[j],std::abs(audio[n]));}}}}
    catch(...){std::scoped_lock lock(impl->mutex,impl->metadataMutex);impl->banks[destination]={};impl->state.programs[destination]={};return -1;}
    {std::scoped_lock lock(impl->mutex,impl->metadataMutex);impl->banks[destination]=std::move(parsed);impl->state.programs[destination].emptyPadColor=info.emptyPadColor;impl->state.programs[destination].padOffColor=info.padOffColor;impl->state.programs[destination].padOnColor=info.padOnColor;impl->state.programs[destination].keyZones=info.keyZones;}return destination;
}
bool Engine::renameProgram(int program,const std::string& requestedName){if(program<0||program>=Programs||requestedName.empty()||requestedName.size()>64)return false;std::lock_guard<std::mutex> lock(impl->mutex);if(!impl->state.programs[program].used)return false;impl->state.programs[program].name=requestedName;return true;}
bool Engine::deleteProgram(int program){
    if(program<0||program>=Programs)return false;std::scoped_lock lock(impl->mutex,impl->metadataMutex,impl->audioMutex);auto& s=impl->state;if(program==s.program||!s.programs[program].used)return false;for(const auto& sequence:s.sequences)if(sequence.program==program)return false;impl->banks[program]={};s.programs[program]={};return true;
}
bool Engine::assignProgramToSequence(int sequence,int program){
    if(sequence<0||sequence>=Sequences||program<0||program>=Programs)return false;bool active=false;
    {std::lock_guard<std::mutex> lock(impl->mutex);if(!impl->state.programs[program].used)return false;impl->state.sequences[sequence].program=program;active=sequence==impl->state.sequence;}
    if(active)queueSequence(sequence);return true;
}
bool Engine::setKeyZone(int pad,KeyZone zone){
    if(pad<0||pad>=Pads||zone.root<0||zone.root>127||zone.low<0||zone.high>127||zone.low>zone.high)return false;
    std::lock_guard<std::mutex> lock(impl->mutex);
    const int program=impl->state.program;
    if(!impl->state.programs[program].keyZones)return false;
    impl->banks[program][pad].zone=zone;
    return true;
}
bool Engine::copyProgramPad(int sourcePad,int destinationPad,std::string& error){
    if(sourcePad<0||sourcePad>=Pads||destinationPad<0||destinationPad>=Pads){error="Pad source ou destination invalide.";return false;}if(sourcePad==destinationPad)return true;
    int program=0;PadEdit edit;KeyZone zone;std::optional<TonePatch> tone;std::array<PadLayerInfo,PadLayers> layers;
    {std::scoped_lock lock(impl->mutex,impl->metadataMutex);program=impl->state.program;const auto& source=impl->banks[program][sourcePad];edit=source.edit;zone=source.zone;tone=source.tone;for(int layer=0;layer<PadLayers;++layer){const auto& item=source.layers[layer];layers[layer]={item.name,item.path,item.duration,item.velocityStart,item.velocityEnd,item.reverse,item.loaded};}}
    Impl::BankPad parsed;parsed.edit=edit;parsed.zone=zone;parsed.effects=std::make_unique<PadEffects>(edit);
    parsed.tone=tone;
    std::unique_ptr<ModularTone> preparedTone;
    try{if(tone)preparedTone=std::make_unique<ModularTone>(*tone);for(int layer=0;layer<PadLayers;++layer){const auto& source=layers[layer];auto& destination=parsed.layers[layer];destination.name=source.name;destination.path=source.path;destination.duration=source.duration;destination.velocityStart=source.velocityStart;destination.velocityEnd=source.velocityEnd;destination.reverse=source.reverse;if(source.path.empty())continue;destination.file=decode(source.path);destination.loaded=true;destination.duration=double(destination.file->getNumSamplesPerChannel())/Rate;destination.waveform.assign(320,0.f);const auto& audio=destination.file->samples[0];for(size_t sample=0;sample<audio.size();++sample){const size_t point=std::min<size_t>(319,sample*320/audio.size());destination.waveform[point]=std::max(destination.waveform[point],std::abs(audio[sample]));}}}
    catch(const std::exception& exception){error=std::string("Copie du pad impossible : ")+exception.what();return false;}
    Impl::BankPad retiredBank;std::shared_ptr<AudioFile<float>> retiredFile;std::unique_ptr<PadEffects> retiredEffects=std::move(parsed.effects);
    {std::scoped_lock lock(impl->mutex,impl->metadataMutex,impl->audioMutex);if(impl->state.program!=program){error="Le Program actif a changé pendant la copie.";return false;}impl->players[destinationPad]->stop();impl->pendingPitch[destinationPad].store(1000);retiredBank=std::move(impl->banks[program][destinationPad]);parsed.activeLayer=0;retiredFile=impl->players[destinationPad]->replaceFile(std::move(parsed.layers[0].file));impl->loaded[destinationPad]=parsed.layers[0].loaded;impl->banks[program][destinationPad]=std::move(parsed);auto& bank=impl->banks[program][destinationPad];if(preparedTone&&!impl->tonePlayers[destinationPad][int(tone->instrument)])impl->tonePlayers[destinationPad][int(tone->instrument)]=std::move(preparedTone);impl->bindTone(destinationPad,bank.tone);impl->players[destinationPad]->edit=bank.edit;impl->players[destinationPad]->effects.swap(retiredEffects);impl->players[destinationPad]->resetMix();const auto& primary=bank.layers[0];impl->state.names[destinationPad]=primary.name;impl->state.paths[destinationPad]=primary.path;impl->state.waveforms[destinationPad]=primary.waveform;impl->state.durations[destinationPad]=primary.duration;impl->state.edits[destinationPad]=bank.edit;impl->state.active[destinationPad]=false;impl->state.progress[destinationPad]=0;for(int layer=0;layer<PadLayers;++layer){const auto& item=bank.layers[layer];impl->state.layers[destinationPad][layer]={item.name,item.path,item.duration,item.velocityStart,item.velocityEnd,item.reverse,item.loaded};}}
    return true;
}
bool Engine::deleteProgramPad(int pad,bool keepSettings){
    if(pad<0||pad>=Pads)return false;
    Impl::BankPad empty,retiredBank;
    std::shared_ptr<AudioFile<float>> retiredFile;
    std::unique_ptr<PadEffects> effects;
    std::scoped_lock lock(impl->mutex,impl->metadataMutex,impl->audioMutex);
    auto& bank=impl->banks[impl->state.program][pad];
    auto& player=*impl->players[pad];
    const bool contained=bool(bank.tone)||std::any_of(bank.layers.begin(),bank.layers.end(),
        [](const auto& layer){return layer.loaded;});
    if(keepSettings&&!contained)return false;
    empty.edit.color=3;
    if(keepSettings){empty.edit=bank.edit;empty.zone=bank.zone;}
    effects=std::make_unique<PadEffects>(empty.edit);
    player.stop();
    impl->pendingPitch[pad].store(1000);
    impl->ratchetRemaining[pad]=impl->gateRemaining[pad]=0;
    retiredBank=std::exchange(bank,std::move(empty));
    retiredFile=player.replaceFile({});
    impl->loaded[pad]=false;
    player.tone=nullptr;
    player.edit=bank.edit;
    player.effects.swap(effects);
    player.resetMix();
    impl->state.names[pad]="Vide";
    impl->state.paths[pad].clear();
    impl->state.waveforms[pad].clear();
    impl->state.durations[pad]=0;
    impl->state.layers[pad]={};
    impl->state.edits[pad]=bank.edit;
    impl->state.active[pad]=false;
    impl->state.progress[pad]=0;
    return contained;
}
int Engine::eraseNotes(int sequenceIndex,int track,int firstStep,int lastStep){
    if(sequenceIndex<0||sequenceIndex>=Sequences||track<0||track>=Pads)return 0;std::lock_guard<std::mutex> lock(impl->mutex);auto& sequence=impl->state.sequences[sequenceIndex];const int total=sequence.bars*Steps;if(total<=0)return 0;firstStep=std::clamp(firstStep,0,total-1);lastStep=std::clamp(lastStep,0,total-1);if(firstStep>lastStep)std::swap(firstStep,lastStep);int erased=0;
    if(sequence.mode==PerformanceMode::Drum){for(int step=firstStep;step<=lastStep;++step)if(sequence.drum[track][step]){sequence.drum[track][step]=false;sequence.drumEvents[track][step]={};++erased;}}
    else {
        const auto first=sequence.harmonyAt(firstStep),end=sequence.harmonyAt(lastStep+1);
        erased+=int(end-first);
        sequence.harmony.erase(first,end);
        impl->cancelMelodyEdits(sequenceIndex,firstStep,lastStep+1);for(int step=firstStep;step<=lastStep;++step)if(sequence.melody[step]>=0){sequence.melody[step]=-1;sequence.melodyEvents[step]={};++erased;}}
    return erased;
}
void Engine::setProgramPadColor(int pad,int color,bool allPads){
    if(pad<0||pad>=Pads||color<0||color>=PadColors)return;
    std::lock_guard<std::mutex> lock(impl->mutex);const int program=impl->state.program;
    for(int candidate=0;candidate<Pads;++candidate){if(!allPads&&candidate!=pad)continue;impl->banks[program][candidate].edit.color=color;impl->state.edits[candidate].color=color;}
}
void Engine::resetProgramPadColors(){setProgramPadColor(0,3,true);}
void Engine::setProgramColorModes(EmptyPadColorMode emptyMode,PadOffColorMode offMode,PadOnColorMode onMode){
    if(int(emptyMode)<0||int(emptyMode)>int(EmptyPadColorMode::Dim)||int(offMode)<0||int(offMode)>int(PadOffColorMode::Dim)||int(onMode)<0||int(onMode)>int(PadOnColorMode::Full))return;
    std::lock_guard<std::mutex> lock(impl->mutex);auto& program=impl->state.programs[impl->state.program];program.emptyPadColor=emptyMode;program.padOffColor=offMode;program.padOnColor=onMode;
}
void Engine::setSequenceBars(int bars){std::lock_guard<std::mutex> lock(impl->mutex);auto& s=impl->state;auto& sequence=s.sequences[s.sequence];sequence.bars=std::clamp(bars,1,MaxBars);impl->cancelMelodyEdits(s.sequence,sequence.bars*Steps);s.viewBar=std::min(s.viewBar,sequence.bars-1);if(impl->nextStep>=sequence.bars*Steps)impl->nextStep=0;}
void Engine::setViewBar(int bar){std::lock_guard<std::mutex> lock(impl->mutex);auto& s=impl->state;s.viewBar=std::clamp(bar,0,s.sequences[s.sequence].bars-1);}
void Engine::setGroup(int requested){
    requested=std::clamp(requested,0,Groups-1);
    std::scoped_lock lock(impl->mutex,impl->audioMutex);auto& state=impl->state;const int targetProgram=state.sequences[requested].program;
    if(state.playing){impl->prepareProgram(targetProgram);state.queuedProgram=targetProgram;state.queuedGroup=requested;state.queuedSequence=requested;state.songPlaying=false;return;}
    impl->recordingSequence=-1;
    impl->prepareProgram(targetProgram);impl->activatePreparedProgram();state.group=requested;state.queuedGroup=-1;state.sequence=requested;state.queuedSequence=-1;state.viewBar=state.playBar=0;state.step=-1;impl->nextStep=0;impl->untilStep=0;
}
void Engine::setPerformanceMode(PerformanceMode mode){if(int(mode)<0||int(mode)>int(PerformanceMode::Minor))return;std::lock_guard<std::mutex> lock(impl->mutex);impl->state.sequences[impl->state.sequence].mode=mode;}
namespace {
bool validTonePatch(const TonePatch& patch){
    if(patch.instrument==ToneInstrument::Ms1)
        return std::all_of(patch.ms1.begin(),patch.ms1.end(),[](const auto& page){
            return std::all_of(page.begin(),page.end(),[](double value){return std::isfinite(value)&&value>=0.&&value<=1.;});
        });
    if(patch.instrument!=ToneInstrument::Modular)return false;
    if(patch.waveform<0||patch.waveform>5||patch.order<0||patch.order>=40320)return false;
    const auto& g=patch.modular;
    const auto in=[](double v,double lo,double hi){return std::isfinite(v)&&v>=lo&&v<=hi;};
    return in(g.inputDb,-24,24)&&in(g.outputDb,-24,24)&&in(g.attack,0,1)&&in(g.release,.01,4)&&
           in(g.root,0,127)&&in(g.fm[0],.125,16)&&in(g.fm[1],0,12)&&in(g.fm[2],0,.95)&&
           in(g.fm[3],.001,2)&&in(g.fm[4],.005,8)&&in(g.fm[5],0,1)&&in(g.fm[6],.005,8)&&
           in(g.fm[7],0,1)&&in(g.fm[8],.005,8)&&in(g.fm[9],0,1)&&std::all_of(patch.slots.begin(),patch.slots.end(),validModularSlot);
}
}

std::optional<TonePatch> Engine::tonePatch(int pad) const {
    if(pad<0||pad>=Pads)return {};
    std::lock_guard<std::mutex> lock(impl->mutex);
    return impl->banks[impl->state.program][pad].tone;
}

bool Engine::setTonePatch(int pad,const std::optional<TonePatch>& patch){
    if(pad<0||pad>=Pads||(patch&&!validTonePatch(*patch)))return false;
    int program;
    {
        std::scoped_lock lock(impl->mutex,impl->audioMutex);
        program=impl->state.program;
        auto& current=impl->banks[program][pad].tone;
        if(!patch||impl->tonePlayers[pad][int(patch->instrument)]){
            if(bool(current)!=bool(patch)||(current&&patch&&current->instrument!=patch->instrument)){
                impl->players[pad]->stop();
                impl->pendingPitch[pad].store(1000);
            }
            current=patch;
            impl->bindTone(pad,patch);
            return true;
        }
    }
    auto prepared=std::make_unique<ModularTone>(*patch);
    {
        std::scoped_lock lock(impl->mutex,impl->audioMutex);
        if(program!=impl->state.program)return false;
        auto& player=*impl->players[pad];
        player.stop();
        impl->pendingPitch[pad].store(1000);
        auto& runtime=impl->tonePlayers[pad][int(patch->instrument)];
        if(!runtime)runtime=std::move(prepared);
        impl->banks[program][pad].tone=patch;
        impl->bindTone(pad,patch);
    }
    return true;
}

void Engine::setMelodicSourcePad(int pad){if(pad<0||pad>=Pads)return;std::lock_guard<std::mutex> lock(impl->mutex);impl->state.sequences[impl->state.sequence].sourcePad=pad;}
void Engine::setRootNote(int note){std::lock_guard<std::mutex> lock(impl->mutex);impl->state.sequences[impl->state.sequence].rootNote=std::clamp(note,0,101);}
void Engine::setChordSettings(ChordSettings settings){
    if(int(settings.bank)<int(ChordBank::Free)||int(settings.bank)>int(ChordBank::Progressions))return;
    settings.tonic=std::clamp(settings.tonic,0,127);
    std::lock_guard<std::mutex> lock(impl->mutex);
    impl->state.sequences[impl->state.sequence].chords=settings;
}
void Engine::selectTrack(int track){std::lock_guard<std::mutex> lock(impl->mutex);impl->state.selectedTrack=std::clamp(track,0,Pads-1);}
void Engine::setTrackLevel(int track,double level){if(track<0||track>=Pads||!std::isfinite(level))return;std::lock_guard<std::mutex> lock(impl->mutex);impl->state.sequences[impl->state.sequence].tracks[track].level=std::clamp(level,0.,1.);impl->state.trackPeaks[track]=0;impl->trackMeterHold[track]=0;impl->state.mixPeak=impl->state.preLimiterPeak=impl->state.peak=impl->state.limiterReductionDb=0;impl->mixMeterHold=impl->preMeterHold=impl->outMeterHold=0;}
void Engine::setTrackPan(int track,double pan){if(track<0||track>=Pads||!std::isfinite(pan))return;std::lock_guard<std::mutex> lock(impl->mutex);impl->state.sequences[impl->state.sequence].tracks[track].pan=std::clamp(pan,-1.,1.);}
void Engine::setTrackMute(int track,bool mute){if(track<0||track>=Pads)return;std::lock_guard<std::mutex> lock(impl->mutex);impl->state.sequences[impl->state.sequence].tracks[track].mute=mute;}
void Engine::setTrackSolo(int track,bool solo){if(track<0||track>=Pads)return;std::lock_guard<std::mutex> lock(impl->mutex);impl->state.sequences[impl->state.sequence].tracks[track].solo=solo;}
void Engine::setTrackArmed(int track,bool armed){if(track<0||track>=Pads)return;std::lock_guard<std::mutex> lock(impl->mutex);impl->state.sequences[impl->state.sequence].tracks[track].armed=armed;}
void Engine::setTrackProgram(int track,ProgramType program){if(track<0||track>=Pads||int(program)<0||int(program)>int(ProgramType::Keygroup))return;std::lock_guard<std::mutex> lock(impl->mutex);impl->state.sequences[impl->state.sequence].tracks[track].program=program;}
void Engine::setTrackAutomationPoint(int track,int absoluteStep,TrackAutomationParameter parameter,double value){
    if(track<0||track>=Pads||absoluteStep<0||absoluteStep>=MaxSequenceSteps||!std::isfinite(value))return;
    std::lock_guard<std::mutex> lock(impl->mutex);auto& sequence=impl->state.sequences[impl->state.sequence];
    if(absoluteStep>=sequence.bars*Steps)return;
    auto& lane=parameter==TrackAutomationParameter::Level?sequence.trackAutomation[track].level:sequence.trackAutomation[track].pan;
    lane[absoluteStep]=std::clamp(int(std::lround(std::clamp(value,0.,1.)*AutomationResolution)),0,AutomationResolution);
}
void Engine::clearTrackAutomationPoint(int track,int absoluteStep,TrackAutomationParameter parameter){
    if(track<0||track>=Pads||absoluteStep<0||absoluteStep>=MaxSequenceSteps)return;
    std::lock_guard<std::mutex> lock(impl->mutex);auto& automation=impl->state.sequences[impl->state.sequence].trackAutomation[track];
    (parameter==TrackAutomationParameter::Level?automation.level:automation.pan)[absoluteStep]=AutomationUnset;
}
void Engine::clearTrackAutomation(int track,TrackAutomationParameter parameter){
    if(track<0||track>=Pads)return;std::lock_guard<std::mutex> lock(impl->mutex);auto& automation=impl->state.sequences[impl->state.sequence].trackAutomation[track];
    (parameter==TrackAutomationParameter::Level?automation.level:automation.pan).fill(AutomationUnset);
}
void Engine::setEffectAutomationPoint(int pad,int slot,int parameter,int absoluteStep,double value){
    if(pad<0||pad>=Pads||slot<0||slot>=InsertSlots||parameter<0||parameter>=InsertParameters||absoluteStep<0||absoluteStep>=MaxSequenceSteps||!std::isfinite(value))return;
    std::lock_guard<std::mutex> lock(impl->mutex);auto& sequence=impl->state.sequences[impl->state.sequence];if(absoluteStep>=sequence.bars*Steps)return;
    EffectAutomationLane* target=nullptr;for(auto& lane:sequence.effectAutomation)if(lane.pad==pad&&lane.slot==slot&&lane.parameter==parameter){target=&lane;break;}
    if(!target)for(auto& lane:sequence.effectAutomation)if(lane.pad<0||std::all_of(lane.values.begin(),lane.values.end(),[](int point){return point==AutomationUnset;})){lane=EffectAutomationLane{};lane.pad=pad;lane.slot=slot;lane.parameter=parameter;target=&lane;break;}
    if(target)target->values[absoluteStep]=std::clamp(int(std::lround(std::clamp(value,0.,1.)*AutomationResolution)),0,AutomationResolution);
}
void Engine::clearEffectAutomationPoint(int pad,int slot,int parameter,int absoluteStep){
    if(absoluteStep<0||absoluteStep>=MaxSequenceSteps)return;std::lock_guard<std::mutex> lock(impl->mutex);auto& sequence=impl->state.sequences[impl->state.sequence];
    for(auto& lane:sequence.effectAutomation)if(lane.pad==pad&&lane.slot==slot&&lane.parameter==parameter){lane.values[absoluteStep]=AutomationUnset;return;}
}
void Engine::clearEffectAutomation(int pad,int slot,int parameter){
    std::lock_guard<std::mutex> lock(impl->mutex);auto& sequence=impl->state.sequences[impl->state.sequence];
    for(auto& lane:sequence.effectAutomation)if(lane.pad==pad&&lane.slot==slot&&lane.parameter==parameter){lane=EffectAutomationLane{};return;}
}
int Engine::performanceNote(int pad)const{if(pad<0||pad>=Pads)return 0;std::lock_guard<std::mutex> lock(impl->mutex);const auto& sequence=impl->state.sequences[impl->state.sequence];return mappedPerformanceNote(sequence.mode,sequence.rootNote,pad);}
bool Engine::recordHit(int pad,int note,int quantizeDivision,int velocity){
    if(pad<0||pad>=Pads||(note>=0&&(note>127)))return false;
    std::lock_guard<std::mutex> lock(impl->mutex);auto& state=impl->state;if(!state.playing||state.step<0)return false;
    auto& sequence=state.sequences[state.sequence];const int length=std::max(Steps,sequence.bars*Steps);
    const int quantum=quantizeDivision<=4?4:quantizeDivision<=8?2:1;
    const double stepSamples=sequenceStepSamples(state.tempo,sequence.swing,state.step);const double elapsed=std::clamp(1.-impl->untilStep/stepSamples,0.,1.);
    const double position=state.playBar*Steps+state.step+elapsed;int target=int(std::floor((position+quantum*.5)/quantum))*quantum;target%=length;if(target<0)target+=length;
    StepEvent event;event.velocity=std::clamp(velocity,1,127);if(note<0||impl->players[pad]->tone){event.pitch=note;sequence.drum[pad][target]=true;sequence.drumEvents[pad][target]=event;}else{if(!sequence.putMelodyNote(target,note,event))return false;impl->cancelMelodyNote(state.sequence,target,note);}
    return true;
}
LiveMelodyNote Engine::pressMelody(int pad,int note,int rootNote,int velocity,int quantizeDivision,bool record){
    return pressMelodyNotes(pad,{note,-1,-1,-1},rootNote,velocity,quantizeDivision,record)[0];
}

std::array<LiveMelodyNote,PadChordVoices> Engine::pressMelodyNotes(int pad,const MelodyNotes& notes,int rootNote,
                                                    int velocity,int quantizeDivision,bool record){
    std::array<LiveMelodyNote,PadChordVoices> pressed{};
    if(pad<0||pad>=Pads)return pressed;
    std::scoped_lock lock(impl->mutex,impl->audioMutex);
    const auto& state=impl->state;
    auto& sequence=impl->state.sequences[state.sequence];
    velocity=std::clamp(velocity,1,127);
    rootNote=std::clamp(rootNote,0,127);
    const bool recording=record&&state.playing&&impl->recordingSequence==state.sequence;
    int target=-1;
    double suppressThrough=-1.;
    if(recording){
        const int quantum=quantizeDivision<=4?4:quantizeDivision<=8?2:1;
        const double stepSamples=sequenceStepSamples(state.tempo,sequence.swing,impl->recordingStep);
        const double withinStep=std::clamp(1.-impl->untilStep/stepSamples,0.,1.);
        const double position=impl->recordingStep+withinStep;
        const int quantized=int(std::floor((position+quantum*.5)/quantum))*quantum;
        target=quantized%(sequence.bars*Steps);
        // A quantized hit ahead of the clock has already sounded live.
        // Suppress that first playback occurrence while keeping future loops.
        if(quantized>position)suppressThrough=impl->recordingClock+quantized-position+Block/stepSamples;
    }
    StepEvent event;
    event.velocity=velocity;
    const bool tone=bool(impl->players[pad]->tone)&&!impl->dedicatedSynth;
    bool recordedTone=false;
    for(size_t index=0;index<notes.size();++index){
        const int note=notes[index];
        if(note<0||note>127)continue;
        auto& press=pressed[index];
        press={++impl->nextMelodyId,pad};
        press.pad=impl->triggerMelody(pad,note,rootNote,velocity,press.id);
        if(recording&&tone&&!recordedTone){
            event.pitch=note;
            sequence.drum[pad][target]=true;
            sequence.drumEvents[pad][target]=event;
            press.sequence=state.sequence;
            press.step=target;
            impl->reserveMelodyNote(state.sequence,target,{press.id,note,impl->recordingClock,suppressThrough,pad});
            recordedTone=true;
        }else if(recording&&!tone&&sequence.putMelodyNote(target,note,event)){
            press.sequence=state.sequence;
            press.step=target;
            impl->reserveMelodyNote(state.sequence,target,{press.id,note,impl->recordingClock,suppressThrough});
        }
    }
    return pressed;
}

bool Engine::releaseMelody(LiveMelodyNote note){
    if(!note||note.pad<0||note.pad>=Pads)return false;
    std::scoped_lock lock(impl->mutex,impl->audioMutex);
    impl->players[note.pad]->releaseMelody(note.id);
    return note.sequence>=0&&note.sequence<Sequences&&note.step>=0&&note.step<MaxSequenceSteps
        &&impl->finishMelodyStep(note.sequence,note.step,note.id);
}

void Engine::finishMelodyRecording(){
    std::lock_guard<std::mutex> lock(impl->mutex);
    impl->finishMelodyRecording(false);
    for(auto& track:impl->synthTracks)if(track)track->finishMelodyRecording();
}
void Engine::addSongStep(int sequence,int repeats){std::lock_guard<std::mutex> lock(impl->mutex);auto& s=impl->state;if(s.songLength>=MaxSongSteps)return;s.song[s.songLength++]={std::clamp(sequence,0,Sequences-1),std::clamp(repeats,1,128)};}
void Engine::editSongStep(int position,int sequence,int repeats){std::lock_guard<std::mutex> lock(impl->mutex);auto& s=impl->state;if(position<0||position>=s.songLength)return;s.song[position]={std::clamp(sequence,0,Sequences-1),std::clamp(repeats,1,128)};}
void Engine::deleteSongStep(int position){std::lock_guard<std::mutex> lock(impl->mutex);auto& s=impl->state;if(position<0||position>=s.songLength)return;for(int i=position;i+1<s.songLength;++i)s.song[i]=s.song[i+1];s.song[--s.songLength]={};if(s.songPosition>=s.songLength)s.songPosition=s.songLength-1;}
void Engine::clearSong(){std::lock_guard<std::mutex> lock(impl->mutex);auto& s=impl->state;s.song={};s.songLength=0;s.songPlaying=false;s.songPosition=-1;s.songRepeat=0;}
void Engine::playSong(){
    int first=-1;{std::lock_guard<std::mutex> lock(impl->mutex);if(impl->state.songLength)first=impl->state.song[0].sequence;}if(first<0)return;
    selectSequence(first);std::lock_guard<std::mutex> lock(impl->mutex);auto& s=impl->state;if(impl->rightStarted){impl->rightDeck->stop();impl->rightStarted=false;}s.songPlaying=true;s.songPosition=0;s.songRepeat=0;s.playing=true;
}
void Engine::setPlaying(bool playing){
    std::scoped_lock lock(impl->mutex,impl->audioMutex);
    if(!playing){
        impl->finishMelodyRecording(true);
        for(auto* player:impl->players)if(player->tone)player->tone->release(0);
    }
    impl->state.playing=playing;
}
void Engine::stop(){std::scoped_lock lock(impl->mutex,impl->audioMutex);auto& s=impl->state;if(impl->rightDeck)impl->rightDeck->stop();for(auto& track:impl->synthTracks)if(track)track->stop();impl->synthStarted={};impl->rightStarted=false;s.crossfade.rightPlaying=false;s.crossfade.rightStep=-1;impl->finishMelodyRecording(true);impl->recordingSequence=-1;impl->cancelPreparedProgram();s.playing=false;s.songPlaying=false;s.noteRepeat=false;s.arpeggiator=false;s.songPosition=-1;s.songRepeat=0;s.queuedSequence=-1;s.queuedGroup=-1;s.step=-1;s.playBar=0;s.mixPeak=s.peak=s.preLimiterPeak=s.limiterReductionDb=0;s.trackPeaks={};impl->trackMeterHold={};impl->mixMeterHold=impl->preMeterHold=impl->outMeterHold=0;impl->limiterGain=1;impl->untilStep=impl->untilRepeat=0;impl->nextStep=0;impl->repeatPad=-1;impl->resetArpeggio();impl->ratchetRemaining.fill(0);impl->gateRemaining.fill(0);for(int p=0;p<Pads;++p){impl->players[p]->stop();impl->pendingPitch[p].store(1000);}impl->previewPlayer->stop();}
void Engine::setTempo(double t){
    if(!std::isfinite(t))return;
    std::lock_guard<std::mutex> lock(impl->mutex);
    const double next=std::clamp(t,40.,240.);
    if(impl->rightStarted||impl->dedicatedSynth||
       std::any_of(impl->synthStarted.begin(),impl->synthStarted.end(),[](bool playing){return playing;})){
        const double scale=impl->state.tempo/next;
        impl->untilStep*=scale;
        if(impl->rightStarted)impl->rightDeck->impl->untilStep*=scale;
    }
    impl->state.tempo=next;
}
void Engine::setVolume(double v){if(!std::isfinite(v))return;std::lock_guard<std::mutex> lock(impl->mutex);impl->state.volume=std::clamp(v,0.,1.);impl->state.preLimiterPeak=impl->state.peak=impl->state.limiterReductionDb=0;impl->preMeterHold=impl->outMeterHold=0;}
void Engine::resetMeters(){std::lock_guard<std::mutex> lock(impl->mutex);impl->state.trackPeaks={};impl->state.mixPeak=impl->state.preLimiterPeak=impl->state.peak=impl->state.limiterReductionDb=0;impl->trackMeterHold={};impl->mixMeterHold=impl->preMeterHold=impl->outMeterHold=0;}
void Engine::setNoteRepeat(bool enabled,bool arpeggiator){
    std::scoped_lock lock(impl->mutex,impl->audioMutex);
    const bool nextArp=enabled&&arpeggiator;
    if(!enabled||impl->state.arpeggiator!=nextArp){impl->resetArpeggio();impl->repeatPad=-1;}
    impl->state.noteRepeat=enabled;
    impl->state.arpeggiator=nextArp;
    impl->untilRepeat=0;
    if(!enabled)impl->repeatPad=-1;
}
void Engine::setRepeatDivision(int division){std::lock_guard<std::mutex> lock(impl->mutex);impl->state.repeatDivision=division<=4?4:division<=8?8:division<=16?16:32;impl->untilRepeat=0;}
void Engine::setRepeatVoice(int pad,int semitones,bool held,int velocity){if(pad<0||pad>=Pads)return;std::scoped_lock lock(impl->mutex,impl->audioMutex);if(held){impl->repeatPad=pad;impl->repeatPitch=std::clamp(semitones,-48,48);impl->repeatVelocity=std::clamp(velocity,1,127);impl->untilRepeat=0;}else if(impl->repeatPad==pad)impl->repeatPad=-1;}
void Engine::setArpeggio(const ArpSettings& settings){
    if(!validArp(settings))return;
    std::lock_guard<std::mutex> lock(impl->mutex);
    impl->state.sequences[impl->state.sequence].arp=settings;
}
void Engine::latchArpeggio(bool hold){
    std::lock_guard<std::mutex> lock(impl->mutex);
    if(!hold)impl->resetArpeggio();
    else impl->arpLatch=true;
}
void Engine::holdArpeggioNote(int pad,int note,bool held){
    const MelodyNotes chord{note,-1,-1,-1};
    if(held)holdArpeggioNotes(pad,chord);
    else{
        std::lock_guard<std::mutex> lock(impl->mutex);
        if(note>=0&&note<128){impl->arpPhysical[note]=0;if(!impl->arpLatch)impl->arpHeld[note]=0;}
    }
}
bool Engine::writeArpeggio(int pad,const MelodyNotes& notes,int first){
    if(pad<0||pad>=Pads||first<0)return false;
    std::lock_guard<std::mutex> lock(impl->mutex);
    auto& sequence=impl->state.sequences[impl->state.sequence];
    const auto& arp=sequence.arp;
    const int division=ArpDivisions[arp.rate];
    if(division>16||16%division||first>=sequence.bars*Steps)return false;
    std::array<int,128> pitches{},velocities{};
    int count=0;
    const bool live=impl->arpHasKeys()&&impl->arpSource==pad;
    if(live){
        for(int note=0;note<128;++note)if(impl->arpHeld[note])pitches[count++]=note;
        if(arp.order==ArpOrder::AsPlayed)
            std::sort(pitches.begin(),pitches.begin()+count,[&](int a,int b){return impl->arpOrder[a]<impl->arpOrder[b];});
    }else{
        for(int note:notes)if(note>=0&&note<128&&std::find(pitches.begin(),pitches.begin()+count,note)==pitches.begin()+count)pitches[count++]=note;
        if(arp.order!=ArpOrder::AsPlayed)std::sort(pitches.begin(),pitches.begin()+count);
    }
    if(!count)return false;
    for(int index=0;index<count;++index)velocities[index]=live?impl->arpVelocity[pitches[index]]:100;
    const bool tone=bool(impl->banks[impl->state.program][pad].tone);
    if(!tone&&sequence.sourcePad!=pad&&
       std::any_of(sequence.melody.begin(),sequence.melody.end(),[](int note){return note>=0;}))return false;
    uint32_t random=0x9e3779b9u;
    bool changed=false;
    for(int step=first,pulse=0;step<sequence.bars*Steps;step+=16/division,++pulse){
        const auto note=arpeggioNote(arp,pitches.data(),velocities.data(),count,unsigned(pulse),random);
        if(note.pitch<0)continue;
        StepEvent event;
        event.velocity=note.velocity;
        event.length=std::max(1,int(std::lround((16/division)*arp.gate/100.)));
        event.timed=true;
        if(tone){
            if(sequence.drum[pad][step])continue;
            event.pitch=note.pitch;
            sequence.drum[pad][step]=true;
            sequence.drumEvents[pad][step]=event;
        }else{
            if(sequence.melodyEvent(step,note.pitch)||!sequence.putMelodyNote(step,note.pitch,event))continue;
            sequence.sourcePad=pad;
        }
        changed=true;
    }
    return changed;
}
uint64_t Engine::holdArpeggioNotes(int sourcePad,const MelodyNotes& notes,int velocity){
    if(sourcePad<0||sourcePad>=Pads||notes.front()<0)return 0;
    std::scoped_lock lock(impl->mutex,impl->audioMutex);
    if(!impl->state.arpeggiator)return 0;
    impl->arpSource=sourcePad;
    const bool newPhrase=impl->arpLatch&&std::none_of(impl->arpPhysical.begin(),impl->arpPhysical.end(),
        [](unsigned held){return held!=0;});
    if(newPhrase)impl->arpHeld.fill(0);
    const bool active=impl->arpHasKeys();
    for(int note:notes)if(note>=0&&note<128){
        if(!impl->arpHeld[note])impl->arpOrder[note]=++impl->arpKeyOrder;
        ++impl->arpHeld[note];
        ++impl->arpPhysical[note];
        impl->arpVelocity[note]=std::clamp(velocity,1,127);
    }
    if(!active){impl->untilRepeat=0;impl->arpPulse=0;}
    return impl->arpGeneration;
}
void Engine::releaseArpeggioNotes(const MelodyNotes& notes,uint64_t generation){
    if(!generation)return;
    std::scoped_lock lock(impl->mutex,impl->audioMutex);
    if(generation!=impl->arpGeneration)return;
    for(int note:notes){
        if(note<0||note>=128||!impl->arpHeld[note])continue;
        if(impl->arpPhysical[note])--impl->arpPhysical[note];
        if(!impl->arpLatch)--impl->arpHeld[note];
    }
}
Engine& Engine::synthTrack(int track){
    if(track<0||track>=int(impl->synthTracks.size()))throw std::out_of_range("Piste synthé invalide.");
    {
        std::lock_guard<std::mutex> lock(impl->mutex);
        if(impl->synthTracks[track])return *impl->synthTracks[track];
    }
    auto created=std::make_unique<Engine>();
    created->impl->dedicatedSynth=true;
    for(auto& pattern:created->impl->state.sequences){
        pattern.program=0;
        pattern.sourcePad=0;
        pattern.rootNote=60;
        pattern.mode=PerformanceMode::Chromatic;
    }
    std::lock_guard<std::mutex> lock(impl->mutex);
    auto& lane=impl->synthTracks[track];
    if(!lane)lane=std::move(created);
    return *lane;
}

void Engine::setBusLevel(int bus,double level){
    if(bus<0||bus>=4||!std::isfinite(level))return;
    std::lock_guard<std::mutex> lock(impl->mutex);
    impl->busLevel[bus]=std::clamp(level,0.,1.);
}

std::array<double,4> Engine::busLevels() const{
    std::lock_guard<std::mutex> lock(impl->mutex);
    return impl->busLevel;
}

bool Engine::prepareCrossfadeBlock(int group,std::string& error){
    if(group<0||group>=Groups)return false;
    try{
        std::array<Impl::BankPad,Pads> captured;
        SequenceData sequence;
        ProgramInfo info;
        {
            std::scoped_lock lock(impl->mutex,impl->metadataMutex,impl->audioMutex);
            sequence=impl->state.sequences[group];
            const int program=sequence.program;
            info=impl->state.programs[program];
            for(int pad=0;pad<Pads;++pad){
                const auto& bank=impl->banks[program][pad];
                auto& copy=captured[pad];
                copy.layers=bank.layers;
                if(program==impl->state.program)copy.layers[bank.activeLayer].file=impl->players[pad]->sharedFile();
                copy.edit=bank.edit;
                copy.zone=bank.zone;
                copy.tone=bank.tone;
            }
        }
        auto deck=std::make_unique<Engine>();
        auto& next=*deck->impl;
        sequence.program=0;
        next.state.sequences[0]=std::move(sequence);
        next.state.programs[0]=std::move(info);
        for(int pad=0;pad<Pads;++pad){
            auto& bank=next.banks[0][pad];
            bank=std::move(captured[pad]);
            auto& player=*next.players[pad];
            auto& primary=bank.layers[0];
            next.loaded[pad]=primary.loaded;
            player.replaceFile(std::move(primary.file));
            player.edit=bank.edit;
            next.state.edits[pad]=bank.edit;
            player.effects=std::make_unique<PadEffects>(bank.edit);
            player.resetMix();
            if(bank.tone){
                next.tonePlayers[pad][int(bank.tone->instrument)]=std::make_unique<ModularTone>(*bank.tone);
                next.bindTone(pad,bank.tone);
            }
        }
        {
            std::lock_guard<std::mutex> lock(impl->mutex);
            auto& crossfade=impl->state.crossfade;
            crossfade.rightBlock=group;
            crossfade.rightPlaying=false;
            crossfade.rightBar=0;
            crossfade.rightStep=-1;
            impl->rightStarted=false;
            impl->mixPosition=0.;
            impl->rightDeck.swap(deck);
        }
        return true;
    }catch(const std::exception& exception){
        error=exception.what();
        return false;
    }
}

void Engine::setCrossfadeMode(CrossfadeMode mode){
    if(mode<CrossfadeMode::Off||mode>CrossfadeMode::Scenes)return;
    std::lock_guard<std::mutex> lock(impl->mutex);
    auto& crossfade=impl->state.crossfade;
    if(crossfade.mode==mode)return;
    if(impl->rightStarted){
        impl->rightDeck->stop();
        impl->rightStarted=false;
        crossfade.rightPlaying=false;
        crossfade.rightStep=-1;
    }
    crossfade.mode=mode;
    impl->mixPosition=mode==CrossfadeMode::Scenes?crossfade.position:0.;
    if(mode!=CrossfadeMode::Blocks)crossfade.rightPlaying=false;
}

void Engine::setCrossfadePosition(double position){
    if(!std::isfinite(position))return;
    std::lock_guard<std::mutex> lock(impl->mutex);
    impl->state.crossfade.position=std::clamp(position,0.,1.);
}

void Engine::captureMixScene(int side){
    if(side<0||side>1)return;
    std::lock_guard<std::mutex> lock(impl->mutex);
    auto& state=impl->state;
    auto& sequence=state.sequences[state.sequence];
    auto& scene=sequence.scenes[side];
    scene.stored=true;
    for(int pad=0;pad<Pads;++pad){
        const auto& track=sequence.tracks[pad];
        scene.tracks[pad]={track.level,track.pan,state.edits[pad].inserts};
    }
}

void Engine::snapshotInto(Snapshot& result){
    // Audio can change the active sample layer at a pattern boundary or on a
    // velocity/cycle trigger. Keep state and layer metadata under one coherent
    // lock scope so the UI never observes half of two different Programs.
    {std::scoped_lock lock(impl->mutex,impl->metadataMutex);const auto& state=impl->state;result.crossfade=state.crossfade;result.active=state.active;result.edits=state.edits;result.progress=state.progress;result.sequences=state.sequences;result.programs=state.programs;result.song=state.song;
     result.tempo=state.tempo;result.volume=state.volume;result.playing=state.playing;result.songPlaying=state.songPlaying;result.noteRepeat=state.noteRepeat;result.arpeggiator=state.arpeggiator;result.repeatDivision=state.repeatDivision;result.step=state.step;result.playBar=state.playBar;result.viewBar=state.viewBar;result.sequence=state.sequence;result.queuedSequence=state.queuedSequence;result.group=state.group;result.queuedGroup=state.queuedGroup;result.program=state.program;result.queuedProgram=state.queuedProgram;result.selectedTrack=state.selectedTrack;result.songLength=state.songLength;result.songPosition=state.songPosition;result.songRepeat=state.songRepeat;result.mixPeak=state.mixPeak;result.peak=state.peak;result.preLimiterPeak=state.preLimiterPeak;result.limiterReductionDb=state.limiterReductionDb;result.trackPeaks=state.trackPeaks;
     const auto& sequence=state.sequences[state.sequence];const int first=state.viewBar*Steps;result.melody.fill(-1);for(int p=0;p<Pads;++p)for(int step=0;step<Steps;++step)result.pattern[p][step]=sequence.drum[p][first+step];for(int step=0;step<Steps;++step)result.melody[step]=sequence.melody[first+step];
     for(int pad=0;pad<Pads;++pad){const auto& bank=impl->banks[result.program][pad];result.keyZones[pad]=bank.zone;result.modular[pad]=bool(bank.tone);const auto& primary=bank.layers[0];result.names[pad]=bank.tone?(bank.tone->instrument==ToneInstrument::Ms1?"MS1":"Modular"):primary.name;result.paths[pad]=primary.path;result.waveforms[pad]=primary.waveform;result.durations[pad]=primary.duration;for(int layer=0;layer<PadLayers;++layer){const auto& source=bank.layers[layer];result.layers[pad][layer]={source.name,source.path,source.duration,source.velocityStart,source.velocityEnd,source.reverse,source.loaded};}}}
}
Snapshot Engine::snapshot(){Snapshot result;snapshotInto(result);return result;}
bool Engine::refreshRuntimeSnapshot(Snapshot& result){
    std::lock_guard<std::mutex> lock(impl->mutex);const auto& state=impl->state;
    if(result.sequence!=state.sequence||result.group!=state.group||result.program!=state.program||result.viewBar!=state.viewBar)return false;
    result.crossfade=state.crossfade;result.active=state.active;result.progress=state.progress;result.trackPeaks=state.trackPeaks;
    result.tempo=state.tempo;result.volume=state.volume;result.playing=state.playing;result.songPlaying=state.songPlaying;result.noteRepeat=state.noteRepeat;result.arpeggiator=state.arpeggiator;result.repeatDivision=state.repeatDivision;
    result.step=state.step;result.playBar=state.playBar;result.queuedSequence=state.queuedSequence;result.queuedGroup=state.queuedGroup;result.queuedProgram=state.queuedProgram;result.selectedTrack=state.selectedTrack;
    result.songPosition=state.songPosition;result.songRepeat=state.songRepeat;result.mixPeak=state.mixPeak;result.peak=state.peak;result.preLimiterPeak=state.preLimiterPeak;result.limiterReductionDb=state.limiterReductionDb;
    return true;
}
void Engine::render(float* out){renderBlock(out,nullptr,false);}
void Engine::renderBlock(float* out,StemBlock* stems,bool offline,bool preMaster){
    std::fill(out,out+Block*2,0.f);
    // Never drop an audio block or pause the sample clock because the UI is reading.
    std::scoped_lock lock(impl->mutex,impl->audioMutex);
    auto& s=impl->state;
    const auto fadeMode=s.crossfade.mode;
    const bool dual=!offline&&fadeMode==CrossfadeMode::Blocks&&bool(impl->rightDeck)&&!s.songPlaying;
    if(!s.playing&&s.step<0&&impl->rightStarted){
        impl->rightDeck->stop();
        impl->rightStarted=false;
        impl->mixPosition=0.;
    }
    const bool startRight=dual&&s.playing&&!impl->rightStarted&&impl->untilStep<=0&&impl->nextStep%Steps==0;
    if(startRight){
        auto& right=*impl->rightDeck->impl;
        right.untilStep=impl->untilStep;
        right.recordingClock=impl->recordingClock;
        impl->rightStarted=true;
    }
    const bool mixRight=dual&&impl->rightStarted;
    s.crossfade.rightPlaying=mixRight&&s.playing;
    const double scenePosition=impl->mixPosition;
    if(fadeMode==CrossfadeMode::Scenes){
        const double change=1.-std::exp(-double(Block)/(.008*Rate));
        impl->mixPosition+=(s.crossfade.position-impl->mixPosition)*change;
    }
    std::array<std::array<float,Block*2>,3> synthAudio{};
    for(size_t index=0;index<impl->synthTracks.size();++index){
        auto* lane=impl->synthTracks[index].get();
        if(!lane)continue;
        lane->setTempo(s.tempo);
        bool wasPlaying=false;
        {
            std::lock_guard<std::mutex> laneLock(lane->impl->mutex);
            if(!impl->synthStarted[index]&&s.playing&&impl->untilStep<=0&&impl->nextStep%Steps==0){
                lane->impl->untilStep=impl->untilStep;
                impl->synthStarted[index]=true;
            }
            wasPlaying=lane->impl->state.playing;
        }
        const bool playing=s.playing&&impl->synthStarted[index];
        if(wasPlaying!=playing)lane->setPlaying(playing);
        lane->renderBlock(synthAudio[index].data(),nullptr,offline,true);
    }
    const bool transportWasPlaying=s.playing;
    // The old pattern has completed. Swap its Program at the exact boundary
    // before triggering step 1 of the queued pattern; transport never stops.
    if(s.playing&&impl->untilStep<=0&&impl->nextStep==0&&s.queuedProgram>=0&&s.sequences[s.sequence].program==s.queuedProgram)impl->activatePreparedProgram();
    if(s.playing&&impl->untilStep<=0&&impl->nextStep==0&&s.queuedGroup>=0&&s.sequence==s.queuedGroup){s.group=s.queuedGroup;s.queuedGroup=-1;}
    auto automationValue=[](const std::array<int,MaxSequenceSteps>& lane,int total,int step,double fallback){
        if(step<0||total<1)return fallback;
        for(int offset=0;offset<total;++offset){const int index=(step-offset+total)%total;if(lane[index]!=AutomationUnset)return lane[index]/double(AutomationResolution);}
        return fallback;
    };
    bool anySolo=false;
    for(const auto& track:s.sequences[s.sequence].tracks)anySolo=anySolo||track.solo;
    auto applyTrackMix=[&](int absoluteStep){
        const auto& sequence=s.sequences[s.sequence];const int total=sequence.bars*Steps;
        for(int p=0;p<Pads;++p){const auto& track=sequence.tracks[p];const auto& edit=s.edits[p];const auto& automation=sequence.trackAutomation[p];
            double level=automationValue(automation.level,total,absoluteStep,track.level);
            double pan=automationValue(automation.pan,total,absoluteStep,(track.pan+1.)*.5)*2.-1.;
            if(fadeMode==CrossfadeMode::Scenes){
                const auto& a=sequence.scenes[0];
                const auto& b=sequence.scenes[1];
                const double leftLevel=a.stored?a.tracks[p].level:level,rightLevel=b.stored?b.tracks[p].level:level;
                const double leftPan=a.stored?a.tracks[p].pan:pan,rightPan=b.stored?b.tracks[p].pan:pan;
                level=leftLevel+(rightLevel-leftLevel)*scenePosition;
                pan=leftPan+(rightPan-leftPan)*scenePosition;
            }
            impl->players[p]->projectTempo=s.tempo;impl->players[p]->setTrackMix(level*((edit.mute||(impl->players[p]->tone&&(track.mute||(anySolo&&!track.solo))))?0.:1.),std::clamp(pan+edit.pan,-1.,1.));
        }
    };
    auto applyEffectAutomation=[&](int absoluteStep){
        const auto& sequence=s.sequences[s.sequence];const int total=sequence.bars*Steps;
        std::array<std::array<std::array<int,InsertParameters>,InsertSlots>,Pads> desired{};for(auto& pad:desired)for(auto& slot:pad)slot.fill(AutomationUnset);
        if(absoluteStep>=0)for(const auto& lane:sequence.effectAutomation)if(lane.pad>=0&&lane.pad<Pads&&lane.slot>=0&&lane.slot<InsertSlots&&lane.parameter>=0&&lane.parameter<InsertParameters){const double held=automationValue(lane.values,total,absoluteStep,-1.);if(held>=0)desired[lane.pad][lane.slot][lane.parameter]=std::clamp(int(std::lround(held*AutomationResolution)),0,AutomationResolution);}
        for(int pad=0;pad<Pads;++pad)for(int slot=0;slot<InsertSlots;++slot){
            const auto& insert=s.edits[pad].inserts[slot];
            const int count=insertParameterCount(insert.effect);
            for(int parameter=0;parameter<count;++parameter){
                auto& requested=desired[pad][slot][parameter];
                if(fadeMode==CrossfadeMode::Scenes){
                    const double fallback=requested==AutomationUnset?insert.parameters[parameter]:double(requested)/AutomationResolution;
                    const auto valueFor=[&](const MixScene& scene){
                        const auto& saved=scene.tracks[pad].inserts[slot];
                        return scene.stored&&saved.effect==insert.effect?saved.parameters[parameter]:fallback;
                    };
                    const double a=valueFor(sequence.scenes[0]),b=valueFor(sequence.scenes[1]);
                    requested=int(std::lround((a+(b-a)*scenePosition)*AutomationResolution));
                }
                auto& applied=impl->appliedEffectAutomation[pad][slot][parameter];
                if(requested==applied)continue;
                const double value=requested==AutomationUnset?insert.parameters[parameter]:double(requested)/AutomationResolution;
                impl->players[pad]->effects->setEffectParameter(slot,parameter,float(value));
                applied=requested;
            }
        }
    };

    applyTrackMix(s.playing?std::max(0,s.playBar*Steps+std::max(0,s.step)):-1);
    applyEffectAutomation(s.playing?std::max(0,s.playBar*Steps+std::max(0,s.step)):-1);
    for(int p=0;p<Pads;++p){
        const int pitch=impl->pendingPitch[p].exchange(1000);
        if(pitch==1000)continue;
        impl->triggerPad(p,pitch,impl->pendingVelocity[p].exchange(127));
    }
    for(int p=0;p<Pads;++p)if(impl->ratchetRemaining[p]>0){impl->ratchetUntil[p]-=Block;while(impl->ratchetRemaining[p]>0&&impl->ratchetUntil[p]<=0){impl->triggerPad(p,impl->ratchetPitch[p],impl->ratchetVelocity[p],impl->ratchetPitch[p]!=0);--impl->ratchetRemaining[p];impl->ratchetUntil[p]+=impl->ratchetInterval[p];}}
    if(!offline&&s.noteRepeat){
        if(impl->untilRepeat<=0){
            if(s.arpeggiator&&impl->arpHasKeys())impl->playArpeggio();
            else{
                if(!s.arpeggiator&&impl->repeatPad>=0)
                    impl->triggerPad(impl->repeatPad,impl->repeatPitch,impl->repeatVelocity);
                impl->untilRepeat+=Rate*60./s.tempo*4./s.repeatDivision;
            }
        }
        impl->untilRepeat-=Block;
    }else impl->untilRepeat=0;
    if(s.playing){
        if(impl->untilStep<=0){
            auto& sequence=s.sequences[s.sequence];const int absolute=impl->nextStep;s.step=absolute%Steps;s.playBar=absolute/Steps;applyTrackMix(absolute);
            if(!offline&&impl->capture.state==LoopCaptureState::Armed&&absolute%Steps==0)
                impl->capture.state=LoopCaptureState::Recording;
            impl->recordingSequence=s.sequence;
            impl->recordingStep=absolute;
            applyEffectAutomation(absolute);
            const double stepSamples=sequenceStepSamples(s.tempo,sequence.swing,absolute);auto passes=[&](int probability){if(probability>=100)return true;if(probability<=0)return false;impl->randomState=impl->randomState*1664525u+1013904223u;return int((impl->randomState>>16)%100u)<probability;};
            const auto playNote=[&](int pad,int note,const StepEvent& event){
                double length=0.,fade=0.;
                if(event.fade){
                    for(int offset=0;offset<event.length;++offset){
                        const auto frames=sequenceStepSamples(s.tempo,sequence.swing,absolute+offset);
                        length+=frames;
                        if(offset>=event.length-event.fade)fade+=frames;
                    }
                }
                impl->triggerMelody(pad,note,sequence.rootNote,event.velocity,0,event,
                    stepSamples/event.ratchet,int(std::lround(length)),int(std::lround(fade)));
            };
            for(int p=0;p<Pads;++p)if(impl->gateRemaining[p]>0&&--impl->gateRemaining[p]==0&&impl->banks[s.program][p].edit.samplePlay==SamplePlayType::NoteOn)impl->players[p]->release();
            for(auto* player:impl->players)player->advanceMelodyGates();
            for(int p=0;p<Pads;++p){
                const auto& track=sequence.tracks[p];
                const auto& event=sequence.drumEvents[p][absolute];
                if(!sequence.drum[p][absolute]||track.mute||(anySolo&&!track.solo))continue;
                const int note=event.pitch>=0?event.pitch:sequence.rootNote;
                if(impl->consumeMelodySuppression(s.sequence,absolute,note,p)||!passes(event.probability))continue;
                if(impl->players[p]->tone){
                    playNote(p,note,event);
                    continue;
                }
                const int pitch=event.pitch>=0?event.pitch-sequence.rootNote:0;
                impl->triggerPad(p,pitch,event.velocity,event.pitch>=0);
                impl->gateRemaining[p]=event.length;
                impl->ratchetRemaining[p]=event.ratchet-1;
                impl->ratchetPitch[p]=pitch;
                impl->ratchetVelocity[p]=event.velocity;
                impl->ratchetInterval[p]=stepSamples/event.ratchet;
                impl->ratchetUntil[p]=impl->ratchetInterval[p];
            }
            const int source=sequence.sourcePad;
            const auto& sourceTrack=sequence.tracks[source];
            const bool toneMuted=impl->players[source]->tone&&(sourceTrack.mute||(anySolo&&!sourceTrack.solo));
            sequence.forMelodyNotes(absolute,[&](int note,const StepEvent& event){
                if(toneMuted)return;
                if(impl->consumeMelodySuppression(s.sequence,absolute,note)||!passes(event.probability))return;
                playNote(source,note,event);
            });
            if(++impl->nextStep>=sequence.bars*Steps){
                impl->nextStep=0;
                if(s.songPlaying){
                    ++s.songRepeat;const int repeats=s.song[s.songPosition].repeats;
                    if(s.songRepeat>=repeats){s.songRepeat=0;++s.songPosition;if(s.songPosition>=s.songLength){s.playing=false;s.songPlaying=false;s.songPosition=-1;}else{const int nextSequence=s.song[s.songPosition].sequence;const int nextProgram=s.sequences[nextSequence].program;impl->prepareProgram(nextProgram);s.queuedProgram=nextProgram;s.sequence=nextSequence;s.viewBar=s.playBar=0;}}
                }else if(s.queuedSequence>=0){s.sequence=s.queuedSequence;s.queuedSequence=-1;s.viewBar=s.playBar=0;}
            }
            impl->untilStep+=stepSamples;
        }
        impl->untilStep-=Block;
        impl->recordingClock+=Block*s.tempo*4./(Rate*60.);
        if(!s.playing)impl->finishMelodyRecording(true);
    }
    for(auto* player:impl->players)if(player->tone){
        player->toneClockRunning=transportWasPlaying;
        player->tonePosition=impl->recordingClock*.25;
    }
    if(stems)for(int pad=0;pad<Pads;++pad){
        (*stems)[pad].fill(0.f);
        impl->players[pad]->stemOutput=(*stems)[pad].data();
    }
    {
        std::lock_guard<std::mutex> poolLock(audioPoolMutex());
        impl->graph->process(*impl->buffer);
    }
    if(stems)for(auto* player:impl->players)player->stemOutput=nullptr;
    if(preMaster){
        for(int frame=0;frame<Block;++frame)for(int channel=0;channel<2;++channel)
            out[frame*2+channel]=impl->buffer->getOutputBuffer(channel)[frame];
        return;
    }
    std::array<float,Block*2> rightAudio{};
    if(mixRight){
        auto& deck=*impl->rightDeck;
        deck.impl->state.tempo=s.tempo;
        if(deck.impl->state.playing!=s.playing)deck.setPlaying(s.playing);
        deck.renderBlock(rightAudio.data(),nullptr,false,true);
        s.crossfade.rightBar=deck.impl->state.playBar;
        s.crossfade.rightStep=deck.impl->state.step;
    }
    float mixPeak=0,preLimiterPeak=0;
    for(int frame=0;frame<Block;++frame){
        impl->currentVolume+=(float(s.volume)-impl->currentVolume)*.004f;
        const float master=s.volume==0?0.f:impl->currentVolume;
        for(int bus=0;bus<4;++bus)
            impl->smoothedBus[bus]+=(impl->busLevel[bus]-impl->smoothedBus[bus])*.004;
        double position=0.;
        if(mixRight){
            impl->mixPosition+=(s.crossfade.position-impl->mixPosition)*.004;
            if(std::abs(s.crossfade.position-impl->mixPosition)<.00001)impl->mixPosition=s.crossfade.position;
            position=impl->mixPosition;
        }
        for(int channel=0;channel<2;++channel){
            float mixed=impl->buffer->getOutputBuffer(channel)[frame];
            if(!std::isfinite(mixed))mixed=0;
            const size_t index=frame*2+channel;
            if(mixRight&&std::isfinite(rightAudio[index]))
                mixed=float(mixed*(1.-position)+rightAudio[index]*position);
            const float rhythmLevel=float(impl->smoothedBus[0]);
            mixed*=rhythmLevel;
            if(stems)for(int pad=0;pad<Pads;++pad)(*stems)[pad][index]*=rhythmLevel;
            for(size_t lane=0;lane<synthAudio.size();++lane)
                if(std::isfinite(synthAudio[lane][index]))
                    {
                    const float contribution=float(synthAudio[lane][index]*impl->smoothedBus[lane+1]);
                    if(stems)(*stems)[Pads+lane][index]=contribution;
                    mixed+=contribution;
                }
            mixPeak=std::max(mixPeak,std::abs(mixed));
            out[index]=mixed*master;
            preLimiterPeak=std::max(preLimiterPeak,std::abs(out[index]));
        }
    }
    // Stereo-linked sample peak limiter.  The previous block-wide limiter
    // reduced the complete 5.3 ms block from one isolated transient and then
    // recovered for roughly a third of a second.  On drums this audibly
    // pumped and made the output weak.  Attack only at the offending sample;
    // release smoothly over 50 ms while keeping the hard ceiling as a final
    // numerical safety net.
    // 1 - exp(-1 / (48000 * 0.050)); written explicitly because std::exp is
    // not constexpr in the C++17 mode used by the MSVC release build.
    constexpr float limiterRelease=.0004165799f;
    float postLimiterPeak=0,minimumLimiterGain=1;
    for(int frame=0;frame<Block;++frame){
        const float framePeak=std::max(std::abs(out[frame*2]),std::abs(out[frame*2+1]));
        const float targetGain=framePeak>MasterCeiling?MasterCeiling/framePeak:1.f;
        if(targetGain<1.f)impl->limiterGain=std::min(impl->limiterGain,targetGain);
        else impl->limiterGain+=(1.f-impl->limiterGain)*limiterRelease;
        impl->limiterGain=std::clamp(impl->limiterGain,0.f,1.f);minimumLimiterGain=std::min(minimumLimiterGain,impl->limiterGain);
        for(int channel=0;channel<2;++channel){auto& sample=out[frame*2+channel];sample=std::clamp(sample*impl->limiterGain,-MasterCeiling,MasterCeiling);postLimiterPeak=std::max(postLimiterPeak,std::abs(sample));}
    }
    if(!offline&&transportWasPlaying&&impl->capture.state==LoopCaptureState::Recording){
        auto& capture=impl->capture;
        const int count=std::min(Block,capture.total-capture.frames);
        auto destination=impl->captureAudio.begin()+capture.frames*2;
        if(impl->captureOverdub){
            for(int i=0;i<count*2;++i)
                destination[i]=std::clamp(destination[i]+out[i],-MasterCeiling,MasterCeiling);
        }else std::copy_n(out,count*2,destination);
        capture.frames+=count;
        if(capture.frames==capture.total)capture.state=LoopCaptureState::Ready;
    }
    // A deterministic 250 ms peak hold makes short drums readable without
    // leaving an obsolete red peak on screen after a fader was lowered.
    constexpr int meterHoldBlocks=47;constexpr float meterRelease=.95f;
    auto updateMeter=[&](float current,float& held,int& hold){if(current>=held){held=current;hold=meterHoldBlocks;}else if(hold>0)--hold;else held=std::max(current,held*meterRelease);};
    updateMeter(mixPeak,s.mixPeak,impl->mixMeterHold);updateMeter(preLimiterPeak,s.preLimiterPeak,impl->preMeterHold);updateMeter(postLimiterPeak,s.peak,impl->outMeterHold);s.limiterReductionDb=minimumLimiterGain<1.f?float(-20.*std::log10(std::max(minimumLimiterGain,1e-6f))):0.f;
    for(int p=0;p<Pads;++p){s.active[p]=impl->players[p]->isPlaying();s.progress[p]=impl->players[p]->progress();float current=impl->players[p]->outputPeak();updateMeter(current,s.trackPeaks[p],impl->trackMeterHold[p]);}
}
namespace {
bool usesModularFields(const TonePatch& patch){
    return patch.instrument==ToneInstrument::Modular&&(patch.waveform==0||patch.waveform==5||patch.source||patch.modular.inputDb!=0||patch.modular.outputDb!= -6||
        patch.modular.attack!=0||patch.modular.release!=.12||patch.modular.root!=60||patch.modular.loop||patch.modular.legacyFm||
        std::any_of(patch.slots.begin(),patch.slots.end(),[](const auto& slot){return !slot.fields.empty()||(slot.type!=0&&slot.type!=2&&slot.type!=3&&slot.type!=5);}));
}
void writeTonePatch(std::ostream& output,const TonePatch& patch){
    if(patch.instrument==ToneInstrument::Ms1){
        output<<6;
        for(const auto& page:patch.ms1)for(double value:page)output<<' '<<value;
        output<<'\n';
        return;
    }
    const bool extended=usesModularFields(patch);
    if(extended)output<<"7 ";
    output<<patch.waveform<<' '<<patch.order;
    if(extended){
        const auto& g=patch.modular;
        output<<' '<<g.inputDb<<' '<<g.outputDb<<' '<<g.attack<<' '<<g.release<<' '<<g.root<<' '<<g.loop<<' '<<g.legacyFm;
        for(double value:g.fm)output<<' '<<value;
        output<<' '<<std::quoted(patch.source?modularSourceEncoding(*patch.source):std::string{});
    }
    output<<'\n';
    for(const auto& slot:patch.slots){
        output<<slot.type<<' '<<slot.bypass;
        for(double value:slot.values)output<<' '<<value;
        if(extended){
            output<<' '<<slot.fields.size();
            for(float value:slot.fields)output<<' '<<value;
        }
        output<<'\n';
    }
}
bool readTonePatch(std::istream& input,TonePatch& patch,bool allowMs1,bool allowPages,bool allowModularFields){
    if(!(input>>patch.waveform))return false;
    if(allowMs1&&patch.waveform==5){
        patch.waveform=1;
        patch.instrument=ToneInstrument::Ms1;
        auto legacy=LegacyMs1Defaults;
        for(auto& value:legacy)if(!(input>>value))return false;
        patch.ms1=migrateMs1Controls(legacy);
        return validTonePatch(patch);
    }
    if(allowPages&&patch.waveform==6){
        patch.waveform=1;
        patch.instrument=ToneInstrument::Ms1;
        for(auto& page:patch.ms1)for(auto& value:page)if(!(input>>value))return false;
        return validTonePatch(patch);
    }
    const bool extended=allowModularFields&&patch.waveform==7;
    if(extended&&!(input>>patch.waveform))return false;
    if(!extended&&(patch.waveform<1||patch.waveform>4))return false;
    if(!(input>>patch.order))return false;
    if(extended){
        auto& g=patch.modular;
        std::string source;
        if(!(input>>g.inputDb>>g.outputDb>>g.attack>>g.release>>g.root>>g.loop>>g.legacyFm))return false;
        for(auto& value:g.fm)if(!(input>>value))return false;
        if(!(input>>std::quoted(source)))return false;
        if(!source.empty()){
            patch.source=decodeModularSource(std::move(source));
            if(!patch.source)return false;
        }
    }
    for(auto& slot:patch.slots){
        if(!(input>>slot.type>>slot.bypass))return false;
        for(auto& value:slot.values)if(!(input>>value))return false;
        if(extended){
            size_t count=0;
            if(!(input>>count)||(count!=0&&count!=ModularFieldCount))return false;
            slot.fields.resize(count);
            for(auto& value:slot.fields)if(!(input>>value))return false;
        }
    }
    return validTonePatch(patch);
}
bool readKeyZone(std::istream& input,KeyZone& zone){
    return bool(input>>zone.root>>zone.low>>zone.high)&&zone.root>=0&&zone.root<=127
        &&zone.low>=0&&zone.high<=127&&zone.low<=zone.high;
}
void writeKeyZone(std::ostream& output,const KeyZone& zone){
    output<<zone.root<<' '<<zone.low<<' '<<zone.high<<'\n';
}
}

bool Engine::save(const std::string& path,std::string& error){
    std::vector<std::tuple<int,int,TonePatch>> tones;
    auto s=snapshot();std::array<std::array<std::array<PadLayerInfo,PadLayers>,Pads>,Programs> layers;std::array<std::array<PadEdit,Pads>,Programs> edits;
    std::array<std::array<KeyZone,Pads>,Programs> zones{};
    {std::scoped_lock lock(impl->mutex,impl->metadataMutex);for(int program=0;program<Programs;++program)for(int pad=0;pad<Pads;++pad){const auto& bank=impl->banks[program][pad];if(bank.tone)tones.emplace_back(program,pad,*bank.tone);edits[program][pad]=bank.edit;zones[program][pad]=bank.zone;for(int layer=0;layer<PadLayers;++layer){const auto& source=bank.layers[layer];layers[program][pad][layer]={source.name,source.path,source.duration,source.velocityStart,source.velocityEnd,source.reverse,source.loaded};}}}
    std::vector<std::tuple<int,int,int,int>> pitches;
    for(int seq=0;seq<Sequences;++seq)for(int pad=0;pad<Pads;++pad)
        for(int step=0;step<MaxSequenceSteps;++step){
            const auto& sequence=s.sequences[seq];
            if(sequence.drum[pad][step]&&sequence.drumEvents[pad][step].pitch>=0)
                pitches.emplace_back(seq,pad,step,sequence.drumEvents[pad][step].pitch);
        }
    const bool hasMs1=std::any_of(tones.begin(),tones.end(),[](const auto& tone){return std::get<2>(tone).instrument==ToneInstrument::Ms1;});
    const bool hasModularFields=std::any_of(tones.begin(),tones.end(),[](const auto& tone){return usesModularFields(std::get<2>(tone));});
    const auto extended=[](const StepEvent& event){return event.length>16||event.fade>0||event.timed;};
    std::array<Engine*,3> savedTracks{};
    const auto levels=busLevels();
    {
        std::lock_guard<std::mutex> lock(impl->mutex);
        for(size_t i=0;i<savedTracks.size();++i)savedTracks[i]=impl->synthTracks[i].get();
    }
    const bool tracksFormat=levels!=std::array<double,4>{1.,1.,1.,1.}||
        std::any_of(savedTracks.begin(),savedTracks.end(),[](auto* track){return track!=nullptr;});
    const bool crossfadeFormat=tracksFormat||s.crossfade.mode!=CrossfadeMode::Off||s.crossfade.rightBlock>=0||
        s.crossfade.position!=0.||std::any_of(s.sequences.begin(),s.sequences.end(),[](const auto& seq){
            return seq.scenes[0].stored||seq.scenes[1].stored;
        });
    const bool arpFormat=crossfadeFormat||std::any_of(s.sequences.begin(),s.sequences.end(),[](const auto& sequence){return !(sequence.arp==ArpSettings{});});
    const bool pianoFormat=arpFormat||std::any_of(s.sequences.begin(),s.sequences.end(),[&](const auto& sequence){
        if(std::any_of(sequence.melodyEvents.begin(),sequence.melodyEvents.end(),extended))return true;
        if(std::any_of(sequence.harmony.begin(),sequence.harmony.end(),[&](const auto& note){return extended(note.event);}))return true;
        return std::any_of(sequence.drumEvents.begin(),sequence.drumEvents.end(),[&](const auto& track){
            return std::any_of(track.begin(),track.end(),extended);
        });
    });
    const bool newFormat=pianoFormat||hasModularFields||hasMs1||!pitches.empty();
    const bool writeToneSections=newFormat||!tones.empty();
    const bool hasHarmony=std::any_of(s.sequences.begin(),s.sequences.end(),[](const auto& sequence){return !sequence.harmony.empty();});
    const int keygroupCount=int(std::count_if(s.programs.begin(),s.programs.end(),[](const auto& program){return program.keyZones;}));
    const bool hasChordSettings=std::any_of(s.sequences.begin(),s.sequences.end(),[](const auto& sequence){return !sequence.chords.isDefault();});
    const bool hasSwing=std::any_of(s.sequences.begin(),s.sequences.end(),[](const auto& sequence){return sequence.swing!=50;});
    std::ofstream f(std::filesystem::u8path(path));if(!f){error="Impossible d'enregistrer.";return false;}f<<std::setprecision(17)<<"KICKLAB "<<(tracksFormat?28:crossfadeFormat?27:arpFormat?26:pianoFormat?25:hasModularFields?24:hasMs1?23:newFormat?22:writeToneSections?21:hasSwing?20:hasChordSettings?19:keygroupCount?18:hasHarmony?17:16)<<'\n'<<s.tempo<<' '<<s.volume<<' '<<s.group<<' '<<s.selectedTrack<<'\n';
    const auto projectDirectory=std::filesystem::absolute(std::filesystem::u8path(path)).parent_path().lexically_normal();
    auto storedSamplePath=[&](const std::string& sample){
        if(!writeToneSections||sample.empty())return sample;
        const auto absolute=std::filesystem::absolute(std::filesystem::u8path(sample)).lexically_normal();
        const auto relative=absolute.lexically_relative(projectDirectory);
        return safeRelativePath(relative)?relative.generic_u8string():absolute.u8string();
    };
    f<<"PROGRAMS "<<Programs<<'\n';for(int program=0;program<Programs;++program){const auto& info=s.programs[program];f<<"PROGRAM "<<program<<' '<<info.used<<' '<<int(info.type)<<' '<<std::quoted(info.name)<<' '<<int(info.emptyPadColor)<<' '<<int(info.padOffColor)<<' '<<int(info.padOnColor)<<'\n';for(int p=0;p<Pads;++p){const auto& e=edits[program][p];f<<"PAD "<<p<<' '<<int(e.samplePlay)<<' '<<int(e.layerPlay)<<' '<<e.chokeGroup<<' '<<e.color;writePadSettings(f,e);f<<' '<<e.pan<<' '<<e.mute<<'\n';for(int layer=0;layer<PadLayers;++layer){const auto& item=layers[program][p][layer];f<<"LAYER "<<layer<<' '<<std::quoted(storedSamplePath(item.path))<<' '<<item.velocityStart<<' '<<item.velocityEnd<<' '<<item.reverse<<'\n';}}}
    if(keygroupCount||hasChordSettings||hasSwing||writeToneSections){
        f<<"KEYGROUPS "<<keygroupCount<<'\n';
        for(int program=0;program<Programs;++program){
            if(!s.programs[program].keyZones)continue;
            f<<"KEYGROUP "<<program<<'\n';
            for(const auto& zone:zones[program])writeKeyZone(f,zone);
        }
    }
    const auto writeEvent=[&](const StepEvent& event){
        f<<' '<<event.velocity<<' '<<event.probability<<' '<<event.ratchet<<' '<<event.length;
        if(pianoFormat)f<<' '<<event.fade<<' '<<event.timed;
    };
    f<<"SEQUENCES "<<Sequences<<' '<<s.sequence<<' '<<s.viewBar<<'\n';
    for(int index=0;index<Sequences;++index){
        const auto& sequence=s.sequences[index];
        f<<"SEQ "<<index<<' '<<std::quoted(sequence.name)<<' '<<sequence.bars<<' '<<int(sequence.mode)
            <<' '<<sequence.sourcePad<<' '<<sequence.rootNote<<' '<<sequence.program<<'\n'<<"TRACKS "<<Pads<<'\n';
        for(int track=0;track<Pads;++track){
            const auto& t=sequence.tracks[track];
            f<<"TRACK "<<track<<' '<<std::quoted(t.name)<<' '<<int(t.program)<<' '<<t.sourcePad<<' '<<t.level
                <<' '<<t.pan<<' '<<t.mute<<' '<<t.solo<<' '<<t.armed<<'\n';
        }
        f<<"DRUM";
        for(const auto& track:sequence.drum){
            unsigned long long bits=0;
            for(int step=0;step<MaxSequenceSteps;++step)if(track[step])bits|=1ull<<step;
            f<<' '<<bits;
        }
        f<<"\nMELO";
        for(int note:sequence.melody)f<<' '<<note;
        f<<"\nEVENTS\n";
        for(int pad=0;pad<Pads;++pad){
            f<<"DEVT "<<pad;
            for(const auto& event:sequence.drumEvents[pad])writeEvent(event);
            f<<'\n';
        }
        f<<"MEVT";
        for(const auto& event:sequence.melodyEvents)writeEvent(event);
        f<<"\nAUTOMATION\n";
        for(int track=0;track<Pads;++track){
            f<<"TAUTO "<<track;
            for(int step=0;step<MaxSequenceSteps;++step)
                f<<' '<<sequence.trackAutomation[track].level[step]<<' '<<sequence.trackAutomation[track].pan[step];
            f<<'\n';
        }
        f<<"FXAUTOMATION "<<MaxEffectAutomationLanes<<'\n';
        for(int lane=0;lane<MaxEffectAutomationLanes;++lane){
            const auto& automation=sequence.effectAutomation[lane];
            f<<"FXAUTO "<<lane<<' '<<automation.pad<<' '<<automation.slot<<' '<<automation.parameter;
            for(int value:automation.values)f<<' '<<value;
            f<<'\n';
        }
    }
    if(hasHarmony||keygroupCount||hasChordSettings||hasSwing||writeToneSections){
        f<<"HARMONY\n";
        for(const auto& sequence:s.sequences){
            f<<sequence.harmony.size()<<'\n';
            for(const auto& note:sequence.harmony){
                const auto& event=note.event;
                f<<note.step<<' '<<note.note;writeEvent(event);f<<'\n';
            }
        }
    }
    if(hasChordSettings||hasSwing||writeToneSections){
        f<<"PADCHORDS "<<Sequences<<'\n';
        for(const auto& sequence:s.sequences){
            const auto& settings=sequence.chords;
            f<<int(settings.bank)<<' '<<settings.tonic<<' '<<settings.minor<<' '<<settings.sevenths<<'\n';
        }
    }
    if(hasSwing||writeToneSections){
        f<<"SWING "<<Sequences;
        for(const auto& sequence:s.sequences)f<<' '<<sequence.swing;
        f<<'\n';
    }
    if(writeToneSections){
        f<<"TONES "<<tones.size()<<'\n';
        for(const auto& [program,pad,patch]:tones){
            f<<"TONE "<<program<<' '<<pad<<' ';
            writeTonePatch(f,patch);
        }
    }
    if(newFormat){
        f<<"PADPITCHES "<<pitches.size()<<'\n';
        for(const auto& [seq,pad,step,pitch]:pitches)f<<seq<<' '<<pad<<' '<<step<<' '<<pitch<<'\n';
    }
    if(arpFormat){
        f<<"ARPEGGIATORS "<<Sequences<<'\n';
        for(const auto& sequence:s.sequences){
            const auto& arp=sequence.arp;
            f<<int(arp.order)<<' '<<arp.rate<<' '<<arp.octaves<<' '<<arp.gate<<' '<<arp.swing<<' '<<arp.length;
            for(const auto& step:arp.steps)f<<' '<<step.enabled<<' '<<step.transpose<<' '<<step.velocity<<' '<<step.chance;
            f<<'\n';
        }
    }
    if(crossfadeFormat){
        f<<"CROSSFADE "<<int(s.crossfade.mode)<<' '<<s.crossfade.rightBlock<<' '<<s.crossfade.position<<'\n';
        for(const auto& sequence:s.sequences)for(const auto& scene:sequence.scenes){
            f<<"SCENE "<<scene.stored<<'\n';
            if(!scene.stored)continue;
            for(const auto& track:scene.tracks){
                f<<track.level<<' '<<track.pan;
                for(const auto& insert:track.inserts){
                    f<<' '<<int(insert.effect);
                    for(int i=0;i<insertParameterCount(insert.effect);++i)f<<' '<<insert.parameters[i];
                }
                f<<'\n';
            }
        }
    }
    f<<"SONG "<<s.songLength<<'\n';for(int index=0;index<s.songLength;++index)f<<"STEP "<<s.song[index].sequence<<' '<<s.song[index].repeats<<'\n';
    if(tracksFormat){
        f<<"SYNTH_TRACKS";
        for(double level:levels)f<<' '<<level;
        f<<'\n';
        for(auto* track:savedTracks){
            f<<"LANE "<<bool(track)<<'\n';
            if(!track)continue;
            const auto view=track->snapshot();
            const auto tone=track->tonePatch(0);
            f<<view.group<<' '<<bool(tone)<<'\n';
            if(tone)writeTonePatch(f,*tone);
            for(int group=0;group<Groups;++group){
                const auto& pattern=view.sequences[group];
                int notes=0;
                for(int step=0;step<MaxSequenceSteps;++step)pattern.forMelodyNotes(step,[&](int,const StepEvent&){++notes;});
                f<<"RIFF "<<pattern.bars<<' '<<pattern.swing<<' '<<notes<<'\n';
                for(int step=0;step<MaxSequenceSteps;++step)pattern.forMelodyNotes(step,[&](int pitch,const StepEvent& event){
                    f<<step<<' '<<pitch<<' '<<event.velocity<<' '<<event.length<<' '<<event.fade<<' '
                     <<event.probability<<' '<<event.ratchet<<'\n';
                });
            }
        }
    }
    if(!f){error="Erreur d'ecriture.";return false;}return true;
}
bool Engine::saveKit(const std::string& path,const std::string& sampleRoot,std::string& error){
    std::array<std::array<PadLayerInfo,PadLayers>,Pads> layers;std::array<PadEdit,Pads> edits;int program=0;ProgramInfo programInfo;
    std::array<KeyZone,Pads> zones{};
    std::array<std::optional<TonePatch>,Pads> tones;
    {std::scoped_lock lock(impl->mutex,impl->metadataMutex);program=impl->state.program;programInfo=impl->state.programs[program];for(int pad=0;pad<Pads;++pad){const auto& bank=impl->banks[program][pad];edits[pad]=bank.edit;zones[pad]=bank.zone;tones[pad]=bank.tone;for(int layer=0;layer<PadLayers;++layer){const auto& source=bank.layers[layer];layers[pad][layer]={source.name,source.path,source.duration,source.velocityStart,source.velocityEnd,source.reverse,source.loaded};}}}
    const auto root=std::filesystem::absolute(std::filesystem::u8path(sampleRoot)).lexically_normal();
    std::ofstream file(std::filesystem::u8path(path),std::ios::trunc);if(!file){error="Impossible d'enregistrer le kit.";return false;}
    const int toneCount=int(std::count_if(tones.begin(),tones.end(),[](const auto& patch){return bool(patch);}));
    const bool hasMs1=std::any_of(tones.begin(),tones.end(),[](const auto& patch){return patch&&patch->instrument==ToneInstrument::Ms1;});
    const bool hasModularFields=std::any_of(tones.begin(),tones.end(),[](const auto& patch){return patch&&usesModularFields(*patch);});
    file<<std::setprecision(17)<<"KICKKIT "<<(hasModularFields?9:hasMs1?8:toneCount?6:programInfo.keyZones?5:4)<<'\n';
    file<<"COLOURS "<<int(programInfo.emptyPadColor)<<' '<<int(programInfo.padOffColor)<<' '<<int(programInfo.padOnColor)<<'\n';
    if(toneCount)file<<"ZONES "<<programInfo.keyZones<<'\n';
    if(programInfo.keyZones){
        file<<"KEYGROUP\n";
        for(const auto& zone:zones)writeKeyZone(file,zone);
    }
    for(int pad=0;pad<Pads;++pad){
        const auto& edit=edits[pad];file<<"PAD "<<pad<<' '<<int(edit.samplePlay)<<' '<<int(edit.layerPlay)<<' '<<edit.chokeGroup<<' '<<edit.color;writePadSettings(file,edit);file<<' '<<edit.pan<<' '<<edit.mute<<'\n';
        for(int layer=0;layer<PadLayers;++layer){char location='E';std::string stored;const auto& source=layers[pad][layer];if(!source.path.empty()){const auto absolute=std::filesystem::absolute(std::filesystem::u8path(source.path)).lexically_normal();const auto relative=absolute.lexically_relative(root);if(safeRelativePath(relative)){location='R';stored=relative.generic_u8string();}else{location='A';stored=absolute.u8string();}}file<<"LAYER "<<layer<<' '<<location<<' '<<std::quoted(stored)<<' '<<source.velocityStart<<' '<<source.velocityEnd<<' '<<source.reverse<<'\n';}
    }
    if(toneCount){
        file<<"TONES "<<toneCount<<'\n';
        for(int pad=0;pad<Pads;++pad)if(tones[pad]){
            file<<"TONE "<<pad<<' ';
            writeTonePatch(file,*tones[pad]);
        }
    }
    if(!file){error="Erreur d'ecriture du kit.";return false;}return true;
}
bool Engine::openKit(const std::string& path,const std::string& sampleRoot,std::string& error){
    std::ifstream file(std::filesystem::u8path(path),std::ios::ate);
    if(!file||file.tellg()>384*1024*1024){error="Kit introuvable ou trop volumineux.";return false;}file.seekg(0);
    std::string tag;int version=0;if(!(file>>tag>>version)||tag!="KICKKIT"||(version<1||version>9)){error="Fichier KICKKIT invalide.";return false;}
    const auto root=std::filesystem::absolute(std::filesystem::u8path(sampleRoot)).lexically_normal();
    EmptyPadColorMode emptyMode=EmptyPadColorMode::Off;PadOffColorMode offMode=PadOffColorMode::Dim;PadOnColorMode onMode=PadOnColorMode::Velocity;
    if(version>=4){int empty=0,off=0,on=0;if(!(file>>tag>>empty>>off>>on)||tag!="COLOURS"||empty<0||empty>1||off<0||off>1||on<0||on>2){error="Modes de couleur KICKKIT invalides.";return false;}emptyMode=EmptyPadColorMode(empty);offMode=PadOffColorMode(off);onMode=PadOnColorMode(on);}
    std::array<KeyZone,Pads> zones{};
    bool keygroup=version==5;
    if(version>=6&&(!(file>>tag>>keygroup)||tag!="ZONES")){error="Liste des zones KICKKIT invalide.";return false;}
    if(keygroup){
        if(!(file>>tag)||tag!="KEYGROUP"){error="Zones KICKKIT manquantes.";return false;}
        for(auto& zone:zones)if(!readKeyZone(file,zone)){error="Zone KICKKIT invalide.";return false;}
    }
    std::array<std::array<std::string,PadLayers>,Pads> paths{};std::array<PadEdit,Pads> edits{};std::array<std::array<int,PadLayers>,Pads> velocityStart{},velocityEnd{};std::array<std::array<bool,PadLayers>,Pads> reverse{};
    for(auto& row:velocityStart)row.fill(1);for(auto& row:velocityEnd)row.fill(127);
    SampleLibrary library(root);
    library.readMoves();
    for(int expected=0;expected<Pads;++expected){
        int pad=-1;if(!(file>>tag>>pad)||tag!="PAD"||pad!=expected){error="Liste de pads KICKKIT invalide.";return false;}
        if(version==1){char location=0;std::string stored;if(!(file>>location>>std::quoted(stored))||(location!='E'&&location!='R'&&location!='A')){error="Chemin KICKKIT invalide.";return false;}if(location=='R'){const auto relative=std::filesystem::u8path(stored);if(!safeRelativePath(relative)){error="Chemin relatif KICKKIT invalide.";return false;}paths[pad][0]=(root/relative).lexically_normal().u8string();}else if(location=='A'){const auto absolute=std::filesystem::u8path(stored);if(!absolute.is_absolute()){error="Chemin absolu KICKKIT invalide.";return false;}paths[pad][0]=absolute.lexically_normal().u8string();}else if(!stored.empty()){error="Pad vide KICKKIT invalide.";return false;}if(!readPadSettings(file,edits[pad],error)){error="Pad "+std::to_string(pad+1)+" : "+error;return false;}}
        else{int samplePlay=0,layerPlay=0;if(!(file>>samplePlay>>layerPlay>>edits[pad].chokeGroup>>edits[pad].color)||samplePlay<0||samplePlay>2||layerPlay<0||layerPlay>2||edits[pad].chokeGroup< -1||edits[pad].chokeGroup>15||edits[pad].color<0||edits[pad].color>=PadColors){error="Comportement de pad invalide.";return false;}edits[pad].samplePlay=SamplePlayType(samplePlay);edits[pad].layerPlay=LayerPlayType(layerPlay);if(!readPadSettings(file,edits[pad],error)){error="Pad "+std::to_string(pad+1)+" : "+error;return false;}if(version>=3&&(!(file>>edits[pad].pan>>edits[pad].mute)||!std::isfinite(edits[pad].pan)||edits[pad].pan< -1||edits[pad].pan>1)){error="Mixage de pad KICKKIT invalide.";return false;}for(int expectedLayer=0;expectedLayer<PadLayers;++expectedLayer){int layer=-1,start=1,end=127;bool backwards=false;char location=0;std::string stored;if(!(file>>tag>>layer>>location>>std::quoted(stored)>>start>>end>>backwards)||tag!="LAYER"||layer!=expectedLayer||(location!='E'&&location!='R'&&location!='A')||start<1||end>127||start>end){error="Couche KICKKIT invalide.";return false;}velocityStart[pad][layer]=start;velocityEnd[pad][layer]=end;reverse[pad][layer]=backwards;if(location=='R'){const auto relative=std::filesystem::u8path(stored);if(!safeRelativePath(relative)){error="Chemin relatif KICKKIT invalide.";return false;}paths[pad][layer]=(root/relative).lexically_normal().u8string();}else if(location=='A'){const auto absolute=std::filesystem::u8path(stored);if(!absolute.is_absolute()){error="Chemin absolu KICKKIT invalide.";return false;}paths[pad][layer]=absolute.lexically_normal().u8string();}else if(!stored.empty()){error="Couche vide KICKKIT invalide.";return false;}}}
    }
    std::array<Impl::BankPad,Pads> parsed;
    std::array<std::unique_ptr<ModularTone>,Pads> newTones;
    if(version>=6){
        int count=0;
        if(!(file>>tag>>count)||tag!="TONES"||count<1||count>Pads){error="Liste Tone du kit invalide.";return false;}
        try{
            for(int i=0;i<count;++i){
                int pad=-1;
                TonePatch patch;
                if(!(file>>tag>>pad)||tag!="TONE"||pad<0||pad>=Pads||parsed[pad].tone||!readTonePatch(file,patch,version>=7,version>=8,version>=9)){
                    error="Patch Tone du kit invalide.";return false;
                }
                parsed[pad].tone=patch;
                newTones[pad]=std::make_unique<ModularTone>(patch);
            }
        }catch(const std::exception& e){error=std::string("Patch Tone du kit non chargé : ")+e.what();return false;}
    }
    for(int pad=0;pad<Pads;++pad){auto& destination=parsed[pad];destination.edit=edits[pad];destination.zone=zones[pad];for(int layer=0;layer<PadLayers;++layer){auto& item=destination.layers[layer];item.path=library.resolve(paths[pad][layer]);item.velocityStart=velocityStart[pad][layer];item.velocityEnd=velocityEnd[pad][layer];item.reverse=reverse[pad][layer];if(item.path.empty())continue;try{item.file=decode(item.path);item.loaded=true;item.name=std::filesystem::u8path(item.path).stem().u8string();item.duration=double(item.file->getNumSamplesPerChannel())/Rate;item.waveform.assign(320,0.f);const auto& audio=item.file->samples[0];for(size_t sample=0;sample<audio.size();++sample){const size_t point=std::min<size_t>(319,sample*320/audio.size());item.waveform[point]=std::max(item.waveform[point],std::abs(audio[sample]));}}catch(const std::exception& exception){error="Kit non charge, pad "+std::to_string(pad+1)+", couche "+std::to_string(layer+1)+" : "+exception.what();return false;}}}
    std::array<std::unique_ptr<PadEffects>,Pads> effects;for(int pad=0;pad<Pads;++pad)effects[pad]=std::make_unique<PadEffects>(edits[pad]);
    std::array<std::shared_ptr<AudioFile<float>>,Pads> retired;
    {std::scoped_lock lock(impl->mutex,impl->metadataMutex,impl->audioMutex);impl->cancelPreparedProgram();const int program=impl->state.program;
        auto& info=impl->state.programs[program];
        if(keygroup)info.type=ProgramType::Keygroup;
        else if(info.keyZones)info.type=ProgramType::Drum;
        info.keyZones=keygroup;
        impl->state.programs[program].emptyPadColor=emptyMode;impl->state.programs[program].padOffColor=offMode;impl->state.programs[program].padOnColor=onMode;
        for(int pad=0;pad<Pads;++pad){
            impl->players[pad]->stop();impl->pendingPitch[pad].store(1000);auto& incoming=parsed[pad];incoming.activeLayer=0;retired[pad]=impl->players[pad]->replaceFile(std::move(incoming.layers[0].file));impl->loaded[pad]=incoming.layers[0].loaded;
            auto& bank=impl->banks[program][pad];bank=std::move(incoming);bank.effects.reset();const auto& primary=bank.layers[0];
            impl->state.names[pad]=primary.name;impl->state.paths[pad]=primary.path;impl->state.waveforms[pad]=primary.waveform;impl->state.durations[pad]=primary.duration;impl->state.edits[pad]=bank.edit;impl->state.active[pad]=false;impl->state.progress[pad]=0;
            if(newTones[pad]){
                auto& runtime=impl->tonePlayers[pad][int(bank.tone->instrument)];
                if(!runtime)runtime=std::move(newTones[pad]);
            }
            impl->bindTone(pad,bank.tone);impl->players[pad]->edit=bank.edit;impl->players[pad]->effects.swap(effects[pad]);impl->players[pad]->resetMix();
        }
    }
    return true;
}
bool Engine::exportCurrentPatternWav(const std::string& path,std::string& error){
    return exportWav(path,error,false);
}
bool Engine::exportSongWav(const std::string& path,std::string& error){
    return exportWav(path,error,true);
}
bool Engine::exportSequenceWav(int sequence,const std::string& path,std::string& error){
    return exportWav(path,error,false,sequence);
}
bool Engine::exportStemsWav(const std::string& directory,std::string& error,bool song,int sequence){
    return exportWav(directory,error,song,sequence,true);
}
namespace {
void writeWavHeader(std::ostream& file,uint32_t frames){
    auto writeWord=[&](uint32_t value,int bytes){
        for(int byte=0;byte<bytes;++byte)file.put(char((value>>(byte*8))&255));
    };
    const uint32_t dataBytes=frames*6;
    file.write("RIFF",4);writeWord(36+dataBytes,4);file.write("WAVEfmt ",8);writeWord(16,4);
    writeWord(1,2);writeWord(2,2);writeWord(Rate,4);writeWord(Rate*6,4);writeWord(6,2);writeWord(24,2);
    file.write("data",4);writeWord(dataBytes,4);
}
void writeWavBlock(std::ostream& file,const float* samples,int frames){
    std::array<char,Block*6> pcm;
    for(int sample=0;sample<frames*2;++sample){
        const double value=std::isfinite(samples[sample])?std::clamp(double(samples[sample]),-1.,1.):0.;
        const uint32_t word=static_cast<uint32_t>(std::llround(value*8388607.));
        for(int byte=0;byte<3;++byte)pcm[sample*3+byte]=char((word>>(byte*8))&255);
    }
    file.write(pcm.data(),frames*6);
}
}
bool Engine::exportWav(const std::string& path,std::string& error,bool song,int sequence,bool stems){
    const auto before=snapshot();
    if(sequence<0)sequence=before.sequence;
    if(sequence>=Sequences){error="Séquence invalide.";return false;}
    int bars=before.sequences[sequence].bars;
    if(song){
        if(!before.songLength){error="Ajoute une séquence dans Song avant d'exporter.";return false;}
        bars=0;
        for(int i=0;i<before.songLength;++i){
            const auto& step=before.song[i];
            bars+=before.sequences[step.sequence].bars*step.repeats;
        }
    }
    const auto frameCount=std::llround(bars*4.*Rate*60./before.tempo);
    if(frameCount>(std::numeric_limits<uint32_t>::max()-36)/6){
        error="L'arrangement dépasse la taille maximale d'un WAV RIFF.";
        return false;
    }
    const auto frames=uint32_t(frameCount);
    const auto destination=std::filesystem::u8path(path);
    std::error_code fileError;
    if(stems&&!std::filesystem::create_directory(destination,fileError)){
        error="Impossible de créer un nouveau dossier pour les pistes.";
        return false;
    }
    const bool includeSynths=std::any_of(impl->synthTracks.begin(),impl->synthTracks.end(),[](const auto& track){return bool(track);});
    const int fileCount=stems?Pads+(includeSynths?3:0):1;
    std::array<std::filesystem::path,Pads+3> outputs;
    for(int pad=0;pad<fileCount;++pad){
        if(!stems){outputs[pad]=destination;break;}
        if(pad>=Pads){outputs[pad]=destination/("Tone-"+std::to_string(pad-Pads+2)+".wav");continue;}
        auto name="Pad-"+std::string(pad<9?"0":"")+std::to_string(pad+1);
        if(!song){
            const auto& pattern=before.sequences[sequence];
            const auto& settings=impl->banks[pattern.program][pad];
            const auto& track=pattern.tracks[pad].name;
            std::string label=track!="Track "+std::to_string(pad+1)?track:
                settings.tone?(settings.tone->instrument==ToneInstrument::Ms1?"MS1":"Modular"):
                settings.layers[0].loaded?settings.layers[0].name:"";
            // ASCII punctuation and controls forbidden in Windows filenames.
            for(auto& c:label)if(static_cast<unsigned char>(c)<32||std::string_view("<>:\"/\\|?*").find(c)!=std::string_view::npos)c='_';
            // Keep the entire name valid UTF-8 when limiting very long samples.
            if(label.size()>96){
                size_t length=96;
                while((static_cast<unsigned char>(label[length])&0xc0)==0x80)--length;
                label.resize(length);
            }
            if(!label.empty())name+="-"+label;
        }
        outputs[pad]=destination/std::filesystem::u8path(name+".wav");
    }
    std::array<std::ofstream,Pads+3> files;
    auto finishFiles=[&](bool success){
        for(int file=0;file<fileCount;++file)if(files[file].is_open()){
            files[file].close();
            success=success&&bool(files[file]);
        }
        if(!success){
            if(stems){
                for(const auto& output:outputs)if(!output.empty())std::filesystem::remove(output,fileError);
                std::filesystem::remove(destination,fileError);
            }else if(files[0].fail())std::filesystem::remove(destination,fileError);
            error="Impossible de terminer l'export WAV.";
        }
        return success;
    };
    for(int file=0;file<fileCount;++file){
        files[file].open(outputs[file],std::ios::binary|std::ios::trunc);
        if(!files[file]){
            if(!stems){error="Impossible de créer le fichier WAV.";return false;}
            return finishFiles(false);
        }
        writeWavHeader(files[file],frames);
        if(!files[file])return finishFiles(false);
    }

    stop();
    const auto oldRandom=impl->randomState;
    const auto oldClock=impl->recordingClock;
    impl->randomState=0x6d2b79f5u;
    impl->recordingClock=0;
    impl->currentVolume=float(before.volume);
    if(song)playSong();
    else{
        if(sequence!=before.sequence)selectSequence(sequence);
        setPlaying(true);
    }
    std::array<float,Block*2> master{};
    StemBlock tracks{};
    bool success=true;
    for(uint32_t written=0;written<frames&&success;){
        renderBlock(master.data(),stems?&tracks:nullptr,true);
        const int count=int(std::min<uint32_t>(Block,frames-written));
        for(int file=0;file<fileCount;++file){
            writeWavBlock(files[file],stems?tracks[file].data():master.data(),count);
            success=success&&bool(files[file]);
        }
        written+=count;
    }
    stop();
    impl->randomState=oldRandom;
    impl->recordingClock=oldClock;
    if(song||sequence!=before.sequence)selectSequence(before.sequence);
    setViewBar(before.viewBar);
    setRepeatDivision(before.repeatDivision);
    if(before.noteRepeat)setNoteRepeat(true,before.arpeggiator);
    if(before.songPlaying)playSong();else if(before.playing)setPlaying(true);
    if(before.queuedGroup>=0)setGroup(before.queuedGroup);
    else if(before.queuedSequence>=0)queueSequence(before.queuedSequence);
    return finishFiles(success);
}
bool Engine::open(const std::string& path,std::string& error,const std::string& sampleRoot){
    std::ifstream f(std::filesystem::u8path(path),std::ios::ate);if(!f||f.tellg()>384*1024*1024){error="Projet introuvable ou trop volumineux.";return false;}f.seekg(0);
    std::string tag;int version;Snapshot s;
    for(int index=0;index<Programs;++index){s.programs[index].name=index<Groups?"Drum Program "+std::string(1,char('A'+index)):"Program "+std::to_string(index+1);s.programs[index].used=index<Groups;}
    for(int index=0;index<Sequences;++index){s.sequences[index].name="Sequence "+std::to_string(index+1);s.sequences[index].program=index<Groups?index:0;}
    std::vector<std::tuple<int,int,TonePatch>> tones;
    if(!(f>>tag>>version>>s.tempo>>s.volume)||tag!="KICKLAB"||(version<1||version>28)||!std::isfinite(s.tempo)||!std::isfinite(s.volume)||s.tempo<40||s.tempo>240||s.volume<0||s.volume>1){error="Projet KICKLAB invalide.";return false;}
    std::array<std::array<std::array<std::string,PadLayers>,Pads>,Programs> bankPaths{};std::array<std::array<PadEdit,Pads>,Programs> bankEdits{};
    std::array<std::array<std::array<int,PadLayers>,Pads>,Programs> velocityStart{},velocityEnd{};std::array<std::array<std::array<bool,PadLayers>,Pads>,Programs> reverse{};
    for(auto& program:velocityStart)for(auto& pad:program)pad.fill(1);for(auto& program:velocityEnd)for(auto& pad:program)pad.fill(127);
    if(version>=10){
        if(!(f>>s.group>>s.selectedTrack)||s.group<0||s.group>=Groups||s.selectedTrack<0||s.selectedTrack>=Pads){error="État actif invalide.";return false;}
        int programCount=0;if(!(f>>tag>>programCount)||tag!="PROGRAMS"||programCount!=Programs){error="Liste de Programs invalide.";return false;}
        for(int program=0;program<Programs;++program){int parsed=-1,type=0;bool used=false;if(!(f>>tag>>parsed>>used>>type>>std::quoted(s.programs[program].name))||tag!="PROGRAM"||parsed!=program||type<0||type>int(ProgramType::Keygroup)||s.programs[program].name.size()>64){error="Program invalide.";return false;}s.programs[program].used=used;s.programs[program].type=ProgramType(type);if(version>=14){int empty=0,off=0,on=0;if(!(f>>empty>>off>>on)||empty<0||empty>1||off<0||off>1||on<0||on>2){error="Modes de couleur de Program invalides.";return false;}s.programs[program].emptyPadColor=EmptyPadColorMode(empty);s.programs[program].padOffColor=PadOffColorMode(off);s.programs[program].padOnColor=PadOnColorMode(on);}
            for(int p=0;p<Pads;++p){int parsedPad=-1;if(!(f>>tag>>parsedPad)||tag!="PAD"||parsedPad!=p){error="Pad de Program invalide.";return false;}auto& edit=bankEdits[program][p];if(version==10){if(!(f>>std::quoted(bankPaths[program][p][0]))){error="Chemin de pad invalide.";return false;}}else{int samplePlay=0,layerPlay=0;if(!(f>>samplePlay>>layerPlay>>edit.chokeGroup>>edit.color)||samplePlay<0||samplePlay>2||layerPlay<0||layerPlay>2||edit.chokeGroup< -1||edit.chokeGroup>15||edit.color<0||edit.color>=PadColors){error="Comportement de pad invalide.";return false;}edit.samplePlay=SamplePlayType(samplePlay);edit.layerPlay=LayerPlayType(layerPlay);}if(!readPadSettings(f,edit,error)){error="Program "+std::to_string(program+1)+", pad "+std::to_string(p+1)+" : "+error;return false;}if(version>=13&&(!(f>>edit.pan>>edit.mute)||!std::isfinite(edit.pan)||edit.pan< -1||edit.pan>1)){error="Mixage de pad de Program invalide.";return false;}if(version>=11)for(int expectedLayer=0;expectedLayer<PadLayers;++expectedLayer){int layer=-1,start=1,end=127;bool backwards=false;std::string layerPath;if(!(f>>tag>>layer>>std::quoted(layerPath)>>start>>end>>backwards)||tag!="LAYER"||layer!=expectedLayer||start<1||end>127||start>end){error="Couche de Program invalide.";return false;}bankPaths[program][p][layer]=std::move(layerPath);velocityStart[program][p][layer]=start;velocityEnd[program][p][layer]=end;reverse[program][p][layer]=backwards;}}
        }
    }else if(version>=6){if(!(f>>s.group)||s.group<0||s.group>=Groups){error="Groupe actif invalide.";return false;}if(version>=7&&(!(f>>s.selectedTrack)||s.selectedTrack<0||s.selectedTrack>=Pads)){error="Piste sélectionnée invalide.";return false;}
        for(int group=0;group<Groups;++group){int parsedGroup=-1;if(!(f>>tag>>parsedGroup)||tag!="GROUP"||parsedGroup!=group){error="Banque de pads invalide.";return false;}for(int p=0;p<Pads;++p){int parsedPad=-1;if(!(f>>tag>>parsedPad>>std::quoted(bankPaths[group][p][0]))||tag!="PAD"||parsedPad!=p){error="Pad de banque invalide.";return false;}auto& e=bankEdits[group][p];if(!(f>>e.start>>e.end>>e.gain>>e.semitones>>e.fadeMs>>e.attack>>e.decay>>e.sustain>>e.release)){error="Reglages du pad invalides.";return false;}if(version>=9){if(!(f>>e.loopSync>>e.sourceBpm)){error="Synchronisation du pad invalide.";return false;}}if(!(f>>e.insertsBypass)){error="Reglages du pad invalides.";return false;}for(auto& insert:e.inserts){int effect=0,count=0;bool bypass=false;if(!(f>>effect>>bypass>>count)||effect<int(InsertEffect::None)||effect>=int(InsertEffect::Count)||count<0||count>InsertParameters||count!=insertParameterCount(InsertEffect(effect))){error="Insert invalide.";return false;}InsertState parsed;parsed.effect=InsertEffect(effect);parsed.bypass=bypass;for(int parameter=0;parameter<count;++parameter){if(!(f>>parsed.parameters[parameter])||!std::isfinite(parsed.parameters[parameter])||parsed.parameters[parameter]<0||parsed.parameters[parameter]>1){error="Parametre d'insert invalide.";return false;}}insert=parsed;}const double values[]={e.start,e.end,e.gain,e.semitones,e.fadeMs,e.attack,e.decay,e.sustain,e.release,e.sourceBpm};for(double value:values)if(!std::isfinite(value)){error="Reglages non finis.";return false;}if(e.start<0||e.end>1||e.end-e.start<.000999||e.gain<0||e.gain>2||e.semitones< -24||e.semitones>24||e.fadeMs<0||e.fadeMs>20||e.attack<0||e.attack>1||e.decay<0||e.decay>1||e.sustain<0||e.sustain>1||e.release<0||e.release>1||e.sourceBpm<40||e.sourceBpm>240){error="Reglages hors limites.";return false;}}}
    }else for(int p=0;p<Pads;++p){unsigned bits;if(!(f>>bits>>std::quoted(s.paths[p]))||bits>65535){error="Pattern invalide.";return false;}for(int k=0;k<Steps;++k)s.pattern[p][k]=(bits&(1u<<k))!=0;
        auto& e=s.edits[p];
        if(version==2){double filterOpen=1,drive=0;bool bypass=false;if(!(f>>e.start>>e.end>>e.gain>>e.semitones>>e.fadeMs>>filterOpen>>drive>>bypass)||!std::isfinite(filterOpen)||!std::isfinite(drive)||filterOpen<0||filterOpen>1||drive<0||drive>1){error="Reglages du pad invalides.";return false;}e.insertsBypass=bypass;e.inserts[0].parameters[0]=filterOpen;e.inserts[0].bypass=filterOpen>=.9999;e.inserts[1].parameters[0]=drive;e.inserts[1].bypass=drive<=.0001;}
        if(version>=3){if(!(f>>e.start>>e.end>>e.gain>>e.semitones>>e.fadeMs)){error="Reglages du pad invalides.";return false;}if(version>=4&&!(f>>e.attack>>e.decay>>e.sustain>>e.release)){error="Enveloppe du pad invalide.";return false;}if(!(f>>e.insertsBypass)){error="Reglages du pad invalides.";return false;}for(auto& insert:e.inserts){int effect=0,count=0;bool bypass=false;if(!(f>>effect>>bypass>>count)||effect<int(InsertEffect::None)||effect>=int(InsertEffect::Count)||count<0||count>InsertParameters||count!=insertParameterCount(InsertEffect(effect))){error="Insert invalide.";return false;}InsertState parsed;parsed.effect=InsertEffect(effect);parsed.bypass=bypass;for(int parameter=0;parameter<count;++parameter){if(!(f>>parsed.parameters[parameter])||!std::isfinite(parsed.parameters[parameter])||parsed.parameters[parameter]<0||parsed.parameters[parameter]>1){error="Parametre d'insert invalide.";return false;}}insert=parsed;}
        }
        const double v[]={e.start,e.end,e.gain,e.semitones,e.fadeMs,e.attack,e.decay,e.sustain,e.release};for(double x:v)if(!std::isfinite(x)){error="Reglages non finis.";return false;}
        if(e.start<0||e.end>1||e.end-e.start<.000999||e.gain<0||e.gain>2||e.semitones< -24||e.semitones>24||e.fadeMs<0||e.fadeMs>20||e.attack<0||e.attack>1||e.decay<0||e.decay>1||e.sustain<0||e.sustain>1||e.release<0||e.release>1){error="Reglages hors limites.";return false;}bankPaths[0][p][0]=s.paths[p];bankEdits[0][p]=s.edits[p];}
    std::array<std::array<KeyZone,Pads>,Programs> zones{};
    if(version>=18){
        int count=0;
        if(!(f>>tag>>count)||tag!="KEYGROUPS"||count<(version==18?1:0)||count>Programs){error="Liste des Keygroups invalide.";return false;}
        for(int index=0;index<count;++index){
            int program=-1;
            if(!(f>>tag>>program)||tag!="KEYGROUP"||program<0||program>=Programs
               ||!s.programs[program].used||s.programs[program].type!=ProgramType::Keygroup||s.programs[program].keyZones){
                error="Keygroup invalide.";
                return false;
            }
            for(auto& zone:zones[program])if(!readKeyZone(f,zone)){error="Zone de Keygroup invalide.";return false;}
            s.programs[program].keyZones=true;
        }
    }
    if(version<5){for(int p=0;p<Pads;++p)for(int step=0;step<Steps;++step)s.sequences[0].drum[p][step]=s.pattern[p][step];}
    else {
        int count=0,current=0,view=0;if(!(f>>tag>>count>>current>>view)||tag!="SEQUENCES"||count!=Sequences||current<0||current>=Sequences){error="Liste de sequences invalide.";return false;}s.sequence=current;
        const auto readEvent=[&](StepEvent& event){
            return bool(f>>event.velocity>>event.probability>>event.ratchet>>event.length)
                &&(version<25||bool(f>>event.fade>>event.timed))
                &&event.velocity>=1&&event.velocity<=127&&event.probability>=0&&event.probability<=100
                &&event.ratchet>=1&&event.ratchet<=8&&event.length>=1&&event.length<=(version<25?16:MaxSequenceSteps)
                &&event.fade>=0&&event.fade<=event.length;
        };
        for(int expected=0;expected<Sequences;++expected){int index=0,bars=0,mode=0,source=0,root=0,program=expected<Groups?expected:0;bool read=bool(f>>tag>>index>>std::quoted(s.sequences[expected].name)>>bars>>mode>>source>>root);if(version>=10)read=read&&bool(f>>program);if(!read||tag!="SEQ"||index!=expected||s.sequences[expected].name.size()>128||bars<1||bars>MaxBars||mode<0||mode>int(PerformanceMode::Minor)||source<0||source>=Pads||root<0||root>101||program<0||program>=Programs||!s.programs[program].used){error="Sequence invalide.";return false;}auto& sequence=s.sequences[expected];sequence.bars=bars;sequence.mode=PerformanceMode(mode);sequence.sourcePad=source;sequence.rootNote=root;sequence.program=program;
            if(version>=7){int trackCount=0;if(!(f>>tag>>trackCount)||tag!="TRACKS"||trackCount!=Pads){error="Liste de pistes invalide.";return false;}for(int expectedTrack=0;expectedTrack<Pads;++expectedTrack){int parsedTrack=-1,program=0,sourcePad=0;auto& track=sequence.tracks[expectedTrack];if(!(f>>tag>>parsedTrack>>std::quoted(track.name)>>program>>sourcePad>>track.level>>track.pan>>track.mute>>track.solo>>track.armed)||tag!="TRACK"||parsedTrack!=expectedTrack||track.name.size()>128||program<0||program>int(ProgramType::Keygroup)||sourcePad<0||sourcePad>=Pads||!std::isfinite(track.level)||!std::isfinite(track.pan)||track.level<0||track.level>1||track.pan< -1||track.pan>1){error="Piste invalide.";return false;}track.program=ProgramType(program);track.sourcePad=sourcePad;}}
            if(!(f>>tag)||tag!="DRUM"){error="Pistes de sequence manquantes.";return false;}for(int p=0;p<Pads;++p){unsigned long long bits=0;if(!(f>>bits)){error="Piste de batterie invalide.";return false;}for(int step=0;step<MaxSequenceSteps;++step)sequence.drum[p][step]=(bits&(1ull<<step))!=0;}
            if(!(f>>tag)||tag!="MELO"){error="Piste melodique manquante.";return false;}for(int& note:sequence.melody)if(!(f>>note)||note< -1||note>127){error="Note melodique invalide.";return false;}if(version>=12){if(!(f>>tag)||tag!="EVENTS"){error="Données Events manquantes.";return false;}for(int expectedTrack=0;expectedTrack<Pads;++expectedTrack){int parsedTrack=-1;if(!(f>>tag>>parsedTrack)||tag!="DEVT"||parsedTrack!=expectedTrack){error="Events de piste invalides.";return false;}for(auto& event:sequence.drumEvents[expectedTrack])if(!readEvent(event)){error="Paramètres d'Event invalides.";return false;}}if(!(f>>tag)||tag!="MEVT"){error="Events mélodiques manquants.";return false;}for(auto& event:sequence.melodyEvents)if(!readEvent(event)){error="Event mélodique invalide.";return false;}}
            if(version>=15){if(!(f>>tag)||tag!="AUTOMATION"){error="Automation de piste manquante.";return false;}for(int expectedTrack=0;expectedTrack<Pads;++expectedTrack){int parsedTrack=-1;if(!(f>>tag>>parsedTrack)||tag!="TAUTO"||parsedTrack!=expectedTrack){error="Automation de piste invalide.";return false;}for(int step=0;step<MaxSequenceSteps;++step){auto& automation=sequence.trackAutomation[expectedTrack];if(!(f>>automation.level[step]>>automation.pan[step])||automation.level[step]<AutomationUnset||automation.level[step]>AutomationResolution||automation.pan[step]<AutomationUnset||automation.pan[step]>AutomationResolution){error="Point d'automation invalide.";return false;}}}}
            if(version>=16){int laneCount=0;if(!(f>>tag>>laneCount)||tag!="FXAUTOMATION"||laneCount!=MaxEffectAutomationLanes){error="Automation d'effets manquante.";return false;}for(int expectedLane=0;expectedLane<MaxEffectAutomationLanes;++expectedLane){int parsed=-1;if(!(f>>tag>>parsed)||tag!="FXAUTO"||parsed!=expectedLane){error="Lane d'automation d'effet invalide.";return false;}auto& lane=sequence.effectAutomation[expectedLane];if(!(f>>lane.pad>>lane.slot>>lane.parameter)||lane.pad< -1||lane.pad>=Pads||lane.slot<0||lane.slot>=InsertSlots||lane.parameter<0||lane.parameter>=InsertParameters){error="Cible d'automation d'effet invalide.";return false;}for(auto& value:lane.values)if(!(f>>value)||value<AutomationUnset||value>AutomationResolution){error="Point d'automation d'effet invalide.";return false;}}}
        }
        if(version>=17){
            if(!(f>>tag)||tag!="HARMONY"){error="Notes polyphoniques manquantes.";return false;}
            for(auto& sequence:s.sequences){
                int count=0;
                if(!(f>>count)||count<0||count>MaxSequenceSteps*(MelodyPolyphony-1)){
                    error="Nombre de notes polyphoniques invalide.";
                    return false;
                }
                for(int i=0;i<count;++i){
                    int step=0,note=0;
                    StepEvent event;
                    if(!(f>>step>>note)||!readEvent(event)
                       ||step<0||step>=MaxSequenceSteps||note<0||note>127
                       ||sequence.melody[step]<0||sequence.melodyEvent(step,note)
                       ||!sequence.putMelodyNote(step,note,event)){
                        error="Note polyphonique invalide.";
                        return false;
                    }
                }
            }
        }
        if(version>=19){
            int count=0;
            if(!(f>>tag>>count)||tag!="PADCHORDS"||count!=Sequences){error="Réglages de Pad Perform manquants.";return false;}
            for(auto& sequence:s.sequences){
                int bank=-1;
                auto& settings=sequence.chords;
                if(!(f>>bank>>settings.tonic>>settings.minor>>settings.sevenths)||
                   bank<int(ChordBank::Free)||bank>int(ChordBank::Progressions)||settings.tonic<0||settings.tonic>127){
                    error="Réglages de Pad Perform invalides.";
                    return false;
                }
                settings.bank=ChordBank(bank);
            }
        }
        if(version>=20){
            int count=0;
            if(!(f>>tag>>count)||tag!="SWING"||count!=Sequences){error="Swing manquant.";return false;}
            for(auto& sequence:s.sequences)
                if(!(f>>sequence.swing)||sequence.swing<50||sequence.swing>75){error="Swing invalide.";return false;}
        }
        if(version>=21){
            int count=0;
            std::array<std::array<bool,Pads>,Programs> seen{};
            if(!(f>>tag>>count)||tag!="TONES"||count<(version==21?1:0)||count>Programs*Pads){error="Liste Tone invalide.";return false;}
            for(int i=0;i<count;++i){
                int program=-1,pad=-1;
                TonePatch patch;
                if(!(f>>tag>>program>>pad)||tag!="TONE"||program<0||program>=Programs||
                   pad<0||pad>=Pads||!s.programs[program].used||seen[program][pad]||!readTonePatch(f,patch,version>=22,version>=23,version>=24)){
                    error="Patch Tone du projet invalide.";return false;
                }
                seen[program][pad]=true;
                tones.emplace_back(program,pad,patch);
            }
        }
        if(version>=22){
            int count=0;
            if(!(f>>tag>>count)||tag!="PADPITCHES"||count<0||count>Sequences*Pads*MaxSequenceSteps){
                error="Liste de hauteurs invalide.";return false;
            }
            for(int i=0;i<count;++i){
                int seq=-1,pad=-1,step=-1,pitch=-1;
                if(!(f>>seq>>pad>>step>>pitch)||seq<0||seq>=Sequences||pad<0||pad>=Pads||
                   step<0||step>=MaxSequenceSteps||pitch<0||pitch>127||!s.sequences[seq].drum[pad][step]||
                   s.sequences[seq].drumEvents[pad][step].pitch>=0){
                    error="Hauteur de pas invalide.";return false;
                }
                s.sequences[seq].drumEvents[pad][step].pitch=pitch;
            }
        }
        if(version>=26){
            int count=0;
            if(!(f>>tag>>count)||tag!="ARPEGGIATORS"||count!=Sequences){error="Liste d’arpégiateurs invalide.";return false;}
            for(auto& sequence:s.sequences){
                auto& arp=sequence.arp;
                int order=0;
                if(!(f>>order>>arp.rate>>arp.octaves>>arp.gate>>arp.swing>>arp.length)){error="Arpégiateur invalide.";return false;}
                arp.order=ArpOrder(order);
                for(auto& step:arp.steps)if(!(f>>step.enabled>>step.transpose>>step.velocity>>step.chance)){
                    error="Pas d’arpégiateur invalide.";return false;
                }
                if(!validArp(arp)){error="Arpégiateur hors limites.";return false;}
            }
        }
        if(version>=27){
            int mode=0;
            auto& fade=s.crossfade;
            if(!(f>>tag>>mode>>fade.rightBlock>>fade.position)||tag!="CROSSFADE"||mode<0||mode>2||
               fade.rightBlock< -1||fade.rightBlock>=Groups||!std::isfinite(fade.position)||fade.position<0||fade.position>1){
                error="Crossfader invalide.";return false;
            }
            fade.mode=CrossfadeMode(mode);
            for(auto& sequence:s.sequences)for(auto& scene:sequence.scenes){
                if(!(f>>tag>>scene.stored)||tag!="SCENE"){error="Scène invalide.";return false;}
                if(!scene.stored)continue;
                for(auto& track:scene.tracks){
                    if(!(f>>track.level>>track.pan)||!std::isfinite(track.level)||track.level<0||track.level>1||
                       !std::isfinite(track.pan)||track.pan< -1||track.pan>1){error="Mix de scène invalide.";return false;}
                    for(auto& insert:track.inserts){
                        int effect=0;
                        if(!(f>>effect)||effect<0||effect>=int(InsertEffect::Count)){error="Insert de scène invalide.";return false;}
                        insert.effect=InsertEffect(effect);
                        for(int i=0;i<insertParameterCount(insert.effect);++i){
                            auto& value=insert.parameters[i];
                            if(!(f>>value)||!std::isfinite(value)||value<0||value>1){error="Valeur de scène invalide.";return false;}
                        }
                    }
                }
            }
        }
        s.viewBar=std::clamp(view,0,s.sequences[s.sequence].bars-1);if(!(f>>tag>>s.songLength)||tag!="SONG"||s.songLength<0||s.songLength>MaxSongSteps){error="Arrangement Song invalide.";return false;}for(int index=0;index<s.songLength;++index){if(!(f>>tag>>s.song[index].sequence>>s.song[index].repeats)||tag!="STEP"||s.song[index].sequence<0||s.song[index].sequence>=Sequences||s.song[index].repeats<1||s.song[index].repeats>128){error="Etape Song invalide.";return false;}}
    }
    std::array<std::unique_ptr<Engine>,3> loadedTracks;
    std::array<double,4> loadedLevels{1.,1.,1.,1.};
    if(version>=28){
        error="Pistes synthé invalides.";
        if(!(f>>tag)||tag!="SYNTH_TRACKS")return false;
        for(auto& level:loadedLevels)if(!(f>>level)||!std::isfinite(level)||level<0.||level>1.)return false;
        for(auto& track:loadedTracks){
            bool present=false;
            if(!(f>>tag>>present)||tag!="LANE")return false;
            if(!present)continue;
            int group=0;bool hasTone=false;
            if(!(f>>group>>hasTone)||group<0||group>=Groups)return false;
            track=std::make_unique<Engine>();
            auto& lane=*track->impl;
            lane.dedicatedSynth=true;
            for(auto& pattern:lane.state.sequences){
                pattern.program=0;pattern.sourcePad=0;pattern.rootNote=60;pattern.mode=PerformanceMode::Chromatic;
            }
            if(hasTone){
                TonePatch patch;
                if(!readTonePatch(f,patch,true,true,true)||!track->setTonePatch(0,patch))return false;
            }
            for(int index=0;index<Groups;++index){
                auto& pattern=lane.state.sequences[index];
                int count=0;
                if(!(f>>tag>>pattern.bars>>pattern.swing>>count)||tag!="RIFF"||pattern.bars<1||pattern.bars>MaxBars||
                   pattern.swing<50||pattern.swing>75||count<0||count>MaxSequenceSteps*MelodyPolyphony)return false;
                for(int n=0;n<count;++n){
                    int step=0,pitch=0;StepEvent event;event.timed=true;
                    if(!(f>>step>>pitch>>event.velocity>>event.length>>event.fade>>event.probability>>event.ratchet)||
                       step<0||step>=MaxSequenceSteps||pitch<0||pitch>127||event.velocity<1||event.velocity>127||
                       event.length<1||event.length>MaxSequenceSteps||event.fade<0||event.fade>event.length||
                       event.probability<0||event.probability>100||event.ratchet<1||event.ratchet>8||
                       pattern.melodyEvent(step,pitch)||!pattern.putMelodyNote(step,pitch,event))return false;
                }
            }
            track->setGroup(group);
        }
        error.clear();
    }
    s.queuedSequence=-1;s.queuedProgram=-1;s.queuedGroup=-1;s.songPlaying=false;s.songPosition=-1;s.songRepeat=0;s.step=-1;s.playBar=0;s.program=s.sequences[s.sequence].program;
    if(version>=21){
        const auto directory=std::filesystem::absolute(std::filesystem::u8path(path)).parent_path();
        for(auto& program:bankPaths)for(auto& pad:program)for(auto& sample:pad){
            if(sample.empty())continue;
            const auto stored=std::filesystem::u8path(sample);
            if(stored.is_absolute())continue;
            if(!safeRelativePath(stored)){error="Chemin de sample relatif invalide.";return false;}
            sample=(directory/stored).lexically_normal().u8string();
        }
    }
    if(!sampleRoot.empty()){
        SampleLibrary library(std::filesystem::u8path(sampleRoot));
        library.readMoves();
        for(auto& program:bankPaths)for(auto& pad:program)for(auto& path:pad)path=library.resolve(path);
    }
    std::array<std::array<std::array<std::shared_ptr<AudioFile<float>>,PadLayers>,Pads>,Programs> clips;
    try{for(int program=0;program<Programs;++program)for(int p=0;p<Pads;++p)for(int layer=0;layer<PadLayers;++layer)if(!bankPaths[program][p][layer].empty())clips[program][p][layer]=decode(bankPaths[program][p][layer]);}catch(const std::exception& e){error=std::string("Projet non charge : ")+e.what();return false;}
    std::array<std::array<Impl::BankPad,Pads>,Programs> parsedBanks;
    Impl::TonePlayers preparedTones;
    try{
        for(const auto& [program,pad,patch]:tones){
            parsedBanks[program][pad].tone=patch;
            auto& engine=preparedTones[pad][int(patch.instrument)];
            if(!engine)engine=std::make_unique<ModularTone>(patch);
        }
    }catch(const std::exception& e){error=std::string("Patch Tone non chargé : ")+e.what();return false;}
    for(int program=0;program<Programs;++program)for(int p=0;p<Pads;++p){auto& bank=parsedBanks[program][p];bank.edit=bankEdits[program][p];bank.zone=zones[program][p];for(int layer=0;layer<PadLayers;++layer){auto& item=bank.layers[layer];item.path=bankPaths[program][p][layer];item.velocityStart=velocityStart[program][p][layer];item.velocityEnd=velocityEnd[program][p][layer];item.reverse=reverse[program][p][layer];item.loaded=bool(clips[program][p][layer]);if(clips[program][p][layer]){item.duration=double(clips[program][p][layer]->getNumSamplesPerChannel())/Rate;item.name=std::filesystem::u8path(item.path).stem().u8string();item.waveform.assign(320,0.f);auto& audio=clips[program][p][layer]->samples[0];for(size_t n=0;n<audio.size();++n){size_t j=std::min<size_t>(319,n*320/audio.size());item.waveform[j]=std::max(item.waveform[j],std::abs(audio[n]));}item.file=std::move(clips[program][p][layer]);}}}
    for(int p=0;p<Pads;++p){const auto& bank=parsedBanks[s.program][p];const auto& primary=bank.layers[0];s.paths[p]=primary.path;s.edits[p]=bank.edit;s.durations[p]=primary.duration;s.names[p]=primary.name;s.waveforms[p]=primary.waveform;for(int layer=0;layer<PadLayers;++layer){const auto& item=bank.layers[layer];s.layers[p][layer]={item.name,item.path,item.duration,item.velocityStart,item.velocityEnd,item.reverse,item.loaded};}}
    std::array<std::unique_ptr<PadEffects>,Pads> fx;for(int p=0;p<Pads;++p)fx[p]=std::make_unique<PadEffects>(s.edits[p]);
    std::array<std::shared_ptr<AudioFile<float>>,Pads> old;
    std::unique_ptr<Engine> oldDeck;
    const auto fade=s.crossfade;
    {std::scoped_lock lock(impl->mutex,impl->metadataMutex,impl->audioMutex);
     oldDeck.swap(impl->rightDeck);
     impl->synthTracks.swap(loadedTracks);
     impl->synthStarted={};
     impl->busLevel=impl->smoothedBus=loadedLevels;
     impl->rightStarted=false;impl->mixPosition=fade.mode==CrossfadeMode::Scenes?fade.position:0.;
     for(int p=0;p<Pads;++p){auto& active=parsedBanks[s.program][p];active.activeLayer=0;impl->loaded[p]=active.layers[0].loaded;impl->players[p]->stopMelody();old[p]=impl->players[p]->replaceFile(std::move(active.layers[0].file));impl->pendingPitch[p].store(1000);impl->players[p]->edit=s.edits[p];impl->players[p]->effects.swap(fx[p]);impl->players[p]->resetMix();}
     impl->tonePlayers.swap(preparedTones);
     for(int p=0;p<Pads;++p)impl->bindTone(p,parsedBanks[s.program][p].tone);
     impl->banks=std::move(parsedBanks);std::swap(impl->state,s);impl->untilStep=0;impl->nextStep=0;
     impl->heldMelody={};impl->recordingSequence=-1;impl->resetArpeggio();}
    if(fade.rightBlock>=0&&!prepareCrossfadeBlock(fade.rightBlock,error)){
        std::lock_guard<std::mutex> lock(impl->mutex);
        impl->state.crossfade.rightBlock=-1;
        impl->state.crossfade.mode=CrossfadeMode::Off;
    }
    // Retired clips and metadata are destroyed here, on the loading thread.

    return true;
}
}
