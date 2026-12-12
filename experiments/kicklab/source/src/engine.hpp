#include "arpeggiator.hpp"
#include "modular_tone.hpp"
#include <optional>
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <array>
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace lab {
constexpr int Pads=16, Groups=8, Programs=16, PadLayers=4, PadColors=18, Steps=16, Block=256, Rate=48000, InsertSlots=4, InsertParameters=16;
constexpr float MasterCeiling=0.89125094f; // -1 dBFS sample-peak ceiling.
constexpr int Sequences=16, MaxBars=4, MaxSequenceSteps=Steps*MaxBars, MaxSongSteps=32;
constexpr int AutomationUnset=-1, AutomationResolution=1000, MaxEffectAutomationLanes=32;
enum class ProgramType { Drum=0, Keygroup=1 };
enum class EmptyPadColorMode { Off=0, Dim=1 };
enum class PadOffColorMode { Off=0, Dim=1 };
enum class PadOnColorMode { Off=0, Velocity=1, Full=2 };
enum class SamplePlayType { OneShot=0, NoteOff=1, NoteOn=2 };
enum class LayerPlayType { Cycle=0, Velocity=1, Random=2 };
struct ProgramInfo {
    std::string name;
    ProgramType type=ProgramType::Drum;
    bool used=false;
    // These are the three independent controls exposed by KICK's Color
    // Editor. They belong to the Program just like the individual pad colors.
    EmptyPadColorMode emptyPadColor=EmptyPadColorMode::Off;
    PadOffColorMode padOffColor=PadOffColorMode::Dim;
    PadOnColorMode padOnColor=PadOnColorMode::Velocity;
    // Older projects used the Keygroup type for single-pad transposition.
    bool keyZones=false;
};
struct KeyZone {
    int root=60, low=0, high=127;
};
struct TrackData {
    std::string name;
    ProgramType program=ProgramType::Drum;
    int sourcePad=0;
    double level=1;
    double pan=0;
    bool mute=false;
    bool solo=false;
    bool armed=false;
};
// Values 1 and 2 are kept stable for KICKLAB 3 projects written by 0.2.3.
enum class InsertEffect {
    None=0, Lowpass=1, PurestDrive=2, Highpass=3, Isolator=4,
    Tube2=5, Mojo=6, DrumSlam=7, ButterComp2=8, SoftGate=9,
    Chorus=10, StarChild=11, Reverb=12, Loud=13, Mackity=14,
    Baxandall2=15, Biquad2=16, Pressure5=17, Pop2=18,
    AutoPan=19, ChorusEnsemble=20, PurestEcho=21, TapeDelay2=22,
    Chamber2=23, Galactic=24, DeRez2=25, BitGlitter=26,
    PurestGain=27, EveryTrim=28, GlitchShifter=29, TremoSquare=30,
    Fracture=31,
#define KICK_EFFECT(name, category, tail) name,
#include "airwindows_catalog.inc"
#undef KICK_EFFECT
    Count
};
struct InsertState {
    InsertEffect effect=InsertEffect::None;
    bool bypass=false;
    std::array<double,InsertParameters> parameters{};
};
struct InsertEffectInfo {
    InsertEffect effect;
    const char* name;
    const char* category;
    int parameterCount;
    std::array<const char*,InsertParameters> parameterNames;
    std::array<double,InsertParameters> defaults;
    int tailBlocks;
};
inline constexpr std::size_t InsertEffectCount=static_cast<int>(InsertEffect::Count)-1;
const std::array<InsertEffectInfo,InsertEffectCount>& insertEffectCatalog();
InsertState defaultInsertState(InsertEffect effect);
struct PadEdit {
    double start=0, end=1, gain=1, semitones=0, fadeMs=2;
    // Program-level mixer values. These belong to the pad sound, independently
    // of the sequence Track Mixer.
    double pan=0;
    bool mute=false;
    double attack=0, decay=0, sustain=1, release=0;
    // Loop Sync changes playback speed so a loop recorded at sourceBpm follows
    // the project tempo. It remains opt-in for ordinary one-shots.
    bool loopSync=false;
    double sourceBpm=120;
    SamplePlayType samplePlay=SamplePlayType::OneShot;
    LayerPlayType layerPlay=LayerPlayType::Velocity;
    int chokeGroup=-1;
    int color=0;
    bool insertsBypass=false;
    std::array<InsertState,InsertSlots> inserts{};
    PadEdit(){inserts[0]=defaultInsertState(InsertEffect::Lowpass);inserts[0].bypass=true;inserts[1]=defaultInsertState(InsertEffect::PurestDrive);inserts[1].bypass=true;}
};
struct PadLayerInfo {
    std::string name="Vide",path;
    double duration=0;
    int velocityStart=1,velocityEnd=127;
    bool reverse=false,loaded=false;
};
struct StepEvent {
    int velocity=127;
    int probability=100;
    int ratchet=1;
    int length=1;
    int pitch=-1;
    int fade=0;
    bool timed=false;
};
inline constexpr int MelodyPolyphony=8;
inline constexpr int PadChordVoices=4;
using MelodyNotes=std::array<int,PadChordVoices>;
inline constexpr MelodyNotes NoMelodyNotes={-1,-1,-1,-1};
enum class ChordBank { Free, Degrees, Progressions };
struct ChordSettings {
    ChordBank bank=ChordBank::Free;
    int tonic=60;
    bool minor=false,sevenths=false;
    bool isDefault()const{return bank==ChordBank::Free&&tonic==60&&!minor&&!sevenths;}
};
struct HarmonyNote {
    int step=0,note=0;
    StepEvent event;
};
struct LiveMelodyNote {
    uint64_t id=0;
    int pad=-1,sequence=-1,step=-1;
    explicit operator bool()const{return id!=0;}
};
enum class TrackAutomationParameter { Level=0, Pan=1 };
enum class LoopCaptureState { Empty, Armed, Recording, Ready };
struct LoopCaptureInfo {
    LoopCaptureState state=LoopCaptureState::Empty;
    int frames=0, total=0;
};
enum class SampleEditAction { KeepRegion, Reverse, FadeIn, FadeOut };
struct TrackAutomation {
    // -1 means that no point exists at this step. Values use a fixed 0..1000
    // range so projects are deterministic and the audio thread never needs to
    // allocate while reading automation.
    std::array<int,MaxSequenceSteps> level{};
    std::array<int,MaxSequenceSteps> pan{};
    TrackAutomation(){level.fill(AutomationUnset);pan.fill(AutomationUnset);}
};
struct EffectAutomationLane {
    // Sparse sequence-local lane.  Thirty-two simultaneous automated FX
    // parameters are enough for a performance while keeping Snapshot small
    // and deterministic (the audio thread never allocates).
    int pad=-1,slot=0,parameter=0;
    std::array<int,MaxSequenceSteps> values{};
    EffectAutomationLane(){values.fill(AutomationUnset);}
};
enum class PerformanceMode { Drum=0, Chromatic=1, Major=2, Minor=3 };
struct SceneTrack {
    double level=1.,pan=0.;
    std::array<InsertState,InsertSlots> inserts{};
};
struct MixScene {
    bool stored=false;
    std::array<SceneTrack,Pads> tracks{};
};
enum class CrossfadeMode { Off, Blocks, Scenes };
struct CrossfadeState {
    CrossfadeMode mode=CrossfadeMode::Off;
    int rightBlock=-1;
    double position=0.;
    bool rightPlaying=false;
    int rightBar=0,rightStep=-1;
};
struct SequenceData {
    std::string name;
    // A pattern contains events only. Its sounds and pad settings live in the
    // independently reusable Program referenced here.
    int program=0;
    int bars=1;
    int swing=50;
    PerformanceMode mode=PerformanceMode::Drum;
    int sourcePad=12;
    int rootNote=48;
    ChordSettings chords;
    ArpSettings arp;
    std::array<MixScene,2> scenes{};
    std::array<std::array<bool,MaxSequenceSteps>,Pads> drum{};
    std::array<int,MaxSequenceSteps> melody{};
    std::array<std::array<StepEvent,MaxSequenceSteps>,Pads> drumEvents{};
    std::array<StepEvent,MaxSequenceSteps> melodyEvents{};
    // Additional notes share the existing melody lane, sorted by step.
    std::vector<HarmonyNote> harmony;
    std::array<TrackData,Pads> tracks{};
    std::array<TrackAutomation,Pads> trackAutomation{};
    std::array<EffectAutomationLane,MaxEffectAutomationLanes> effectAutomation{};
    SequenceData(){
        melody.fill(-1);
        for(int track=0;track<Pads;++track){tracks[track].name="Track "+std::to_string(track+1);tracks[track].sourcePad=track;}
    }
    auto harmonyAt(int step){
        return std::lower_bound(harmony.begin(),harmony.end(),step,
            [](const HarmonyNote& note,int target){return note.step<target;});
    }
    auto harmonyAt(int step)const{
        return std::lower_bound(harmony.begin(),harmony.end(),step,
            [](const HarmonyNote& note,int target){return note.step<target;});
    }
    template<class Visit> void forMelodyNotes(int step,Visit visit)const{
        if(melody[step]>=0)visit(melody[step],melodyEvents[step]);
        for(auto it=harmonyAt(step);it!=harmony.end()&&it->step==step;++it)visit(it->note,it->event);
    }
    template<class Sequence> static auto findMelodyEvent(Sequence& sequence,int step,int note)
        -> decltype(&sequence.melodyEvents[step]){
        if(sequence.melody[step]>=0&&(note<0||sequence.melody[step]==note))return &sequence.melodyEvents[step];
        for(auto it=sequence.harmonyAt(step);it!=sequence.harmony.end()&&it->step==step;++it)
            if(it->note==note)return &it->event;
        return nullptr;
    }
    StepEvent* melodyEvent(int step,int note) {return findMelodyEvent(*this,step,note);}
    const StepEvent* melodyEvent(int step,int note)const{return findMelodyEvent(*this,step,note);}
    bool putMelodyNote(int step,int note,StepEvent event){
        if(auto* existing=melodyEvent(step,note)){*existing=event;return true;}
        if(melody[step]<0){melody[step]=note;melodyEvents[step]=event;return true;}
        const auto next=harmonyAt(step+1);
        if(next-harmonyAt(step)>=MelodyPolyphony-1)return false;
        harmony.insert(next,{step,note,event});
        return true;
    }
    bool removeMelodyNote(int step,int note){
        auto it=harmonyAt(step);
        if(melody[step]>=0&&(note<0||melody[step]==note)){
            if(it!=harmony.end()&&it->step==step){
                melody[step]=it->note;melodyEvents[step]=it->event;harmony.erase(it);
            }else{melody[step]=-1;melodyEvents[step]={};}
            return true;
        }
        for(;it!=harmony.end()&&it->step==step;++it){
            if(it->note==note){harmony.erase(it);return true;}
        }
        return false;
    }
};
struct SongStep {
    int sequence=0;
    int repeats=1;
};
MelodyNotes chordForPad(const SequenceData& sequence,int pad,int playedNote=-1);
int sequencerNote(const SequenceData& sequence,int pad);
const char* insertEffectName(InsertEffect effect);
int insertParameterCount(InsertEffect effect);
const char* insertParameterName(InsertEffect effect,int parameter);
struct Snapshot {
    CrossfadeState crossfade;
    std::array<std::string,Pads> names{},paths{};
    std::array<bool,Pads> modular{};
    // Projection of the selected sequence and visible bar for the Windows grid.
    std::array<std::array<bool,Steps>,Pads> pattern{};
    std::array<int,Steps> melody{};
    std::array<SequenceData,Sequences> sequences{};
    std::array<ProgramInfo,Programs> programs{};
    std::array<SongStep,MaxSongSteps> song{};
    std::array<std::vector<float>,Pads> waveforms{};
    std::array<std::array<PadLayerInfo,PadLayers>,Pads> layers{};
    std::array<KeyZone,Pads> keyZones{};
    std::array<bool,Pads> active{};
    std::array<PadEdit,Pads> edits{};
    std::array<double,Pads> durations{}, progress{};
    std::array<float,Pads> trackPeaks{};
    double tempo=120,volume=.65;
    bool playing=false,songPlaying=false,noteRepeat=false,arpeggiator=false;
    int repeatDivision=16;
    int step=-1,playBar=0,viewBar=0,sequence=0,queuedSequence=-1,group=0,queuedGroup=-1;
    int program=0,queuedProgram=-1;
    int selectedTrack=0;
    int songLength=0,songPosition=-1,songRepeat=0;
    // mixPeak is the summed floating-point bus before the Master fader;
    // preLimiterPeak is after that fader; peak is the final limited output.
    float mixPeak=0,peak=0,preLimiterPeak=0,limiterReductionDb=0;
};
class Engine {
public:
    Engine(); ~Engine();
    Engine(const Engine&)=delete;
    Engine& operator=(const Engine&)=delete;
    bool load(int pad,const std::string& path,std::string& error,bool preserveEdit=false);
    bool loadLayer(int pad,int layer,const std::string& path,std::string& error);
    bool relocateSampleReferences(const std::string& from,const std::string& to,bool directory,int copiedPad=-1);
    bool editSample(int pad,SampleEditAction action,const std::string& folder,std::string& error);
    bool splitSampleRegion(int pad,int slices,const std::string& folder,std::string& error);
    bool canUndoSampleEdit(int pad);
    bool undoSampleEdit(int pad,std::string& error);
    bool preview(const std::string& path,std::string& error);
    void stopPreview();
    void trigger(int pad);
    void triggerPitch(int pad,int semitones);
    void triggerVelocity(int pad,int semitones,int velocity);
    void release(int pad);
    void releasePerformancePad(int performancePad);
    void setEdit(int pad, const PadEdit& edit);
    void setLayerVelocityRange(int pad,int layer,int start,int end);
    void setLayerReverse(int pad,int layer,bool reverse);
    void setPadLevel(int pad,double level);
    void setPadPan(int pad,double pan);
    void setPadMute(int pad,bool mute);
    void togglePadMute(int pad);
    void setInsertEffect(int pad,int slot,InsertEffect effect);
    void setInsertBypass(int pad,int slot,bool bypass);
    void setInsertsBypass(int pad,bool bypass);
    void setInsertParameter(int pad,int slot,int parameter,double value);
    void toggle(int pad,int step);
    bool togglePadStep(int pad,int absoluteStep,int pitch=-1);
    bool setPadStepPitch(int pad,int absoluteStep,int pitch);
    void setStepEvent(int track,int absoluteStep,const StepEvent& event,bool melodic=false,int note=-1);
    bool insertStepEvent(int trackOrNote,int absoluteStep,bool melodic=false);
    bool moveToneStep(int pad,int sourceStep,int destinationStep,int pitch);
    bool moveStepEvent(int sourceTrack,int sourceStep,int destinationTrackOrNote,int destinationStep,bool melodic=false,int sourceNote=-1);
    bool deleteStepEvent(int track,int absoluteStep,bool melodic=false,int note=-1);
    void clearPattern(); void demoPattern();
    void resetProject();
    void selectSequence(int sequence);
    void queueSequence(int sequence);
    bool renameSequence(int sequence,const std::string& name);
    void copySequence(int source,int destination);
    bool createDrumVariation(int source,int destination,int track,int fillsPerBar,unsigned seed);
    // Copy one complete 16-step bar, including all drum tracks, melodic notes
    // and their Events metadata.  Programs/kits remain independent.
    bool copyBar(int sourceSequence,int sourceBar,int destinationSequence,int destinationBar);
    bool clearBar(int sequence,int bar);
    int createProgram(const std::string& name,ProgramType type=ProgramType::Drum);
    int duplicateProgram(int source,const std::string& name="");
    bool renameProgram(int program,const std::string& name);
    bool deleteProgram(int program);
    bool assignProgramToSequence(int sequence,int program);
    bool setKeyZone(int pad,KeyZone zone);
    bool copyProgramPad(int sourcePad,int destinationPad,std::string& error);
    bool deleteProgramPad(int pad,bool keepSettings=false);
    int eraseNotes(int sequence,int track,int firstStep,int lastStep);
    void setProgramPadColor(int pad,int color,bool allPads=false);
    void resetProgramPadColors();
    void setProgramColorModes(EmptyPadColorMode emptyMode,PadOffColorMode offMode,PadOnColorMode onMode);
    void setSequenceBars(int bars);
    void setSequenceSwing(int swing);
    void setViewBar(int bar);
    void setGroup(int group);
    void setPerformanceMode(PerformanceMode mode);
    std::optional<TonePatch> tonePatch(int pad) const;
    bool setTonePatch(int pad, const std::optional<TonePatch>& patch);
    void setMelodicSourcePad(int pad);
    void setRootNote(int note);
    void setChordSettings(ChordSettings settings);
    void selectTrack(int track);
    void setTrackLevel(int track,double level);
    void setTrackPan(int track,double pan);
    void setTrackMute(int track,bool mute);
    void setTrackSolo(int track,bool solo);
    void setTrackArmed(int track,bool armed);
    void setTrackProgram(int track,ProgramType program);
    void setTrackAutomationPoint(int track,int absoluteStep,TrackAutomationParameter parameter,double value);
    void clearTrackAutomationPoint(int track,int absoluteStep,TrackAutomationParameter parameter);
    void clearTrackAutomation(int track,TrackAutomationParameter parameter);
    void setEffectAutomationPoint(int pad,int slot,int parameter,int absoluteStep,double value);
    void clearEffectAutomationPoint(int pad,int slot,int parameter,int absoluteStep);
    void clearEffectAutomation(int pad,int slot,int parameter);
    void resetMeters();
    int performanceNote(int performancePad)const;
    // Records onto the running sequence, snapped to 1/4, 1/8 or 1/16.
    // note < 0 records a drum hit on pad; otherwise it records the MIDI note.
    bool recordHit(int pad,int note,int quantizeDivision,int velocity=127);
    LiveMelodyNote pressMelody(int pad,int note,int rootNote,int velocity,int quantizeDivision,bool record);
    std::array<LiveMelodyNote,PadChordVoices> pressMelodyNotes(int pad,const MelodyNotes& notes,int rootNote,
                                                int velocity,int quantizeDivision,bool record);
    bool releaseMelody(LiveMelodyNote note);
    void finishMelodyRecording();
    void addSongStep(int sequence,int repeats);
    void editSongStep(int position,int sequence,int repeats);
    void deleteSongStep(int position);
    void clearSong();
    void playSong();
    void setPlaying(bool); void stop();
    void setTempo(double); void setVolume(double);
    Engine& synthTrack(int track);
    void setBusLevel(int bus,double level);
    std::array<double,4> busLevels() const;
    bool prepareCrossfadeBlock(int group,std::string& error);
    void setCrossfadeMode(CrossfadeMode mode);
    void setCrossfadePosition(double position);
    void captureMixScene(int side);
    void setArpeggio(const ArpSettings& settings);
    void latchArpeggio(bool hold);
    bool writeArpeggio(int pad,const MelodyNotes& notes,int first);
    void setNoteRepeat(bool enabled,bool arpeggiator=false);
    void setRepeatDivision(int division);
    void setRepeatVoice(int pad,int semitones,bool held,int velocity=127);
    void holdArpeggioNote(int sourcePad,int note,bool held);
    uint64_t holdArpeggioNotes(int sourcePad,const MelodyNotes& notes,int velocity=127);
    void releaseArpeggioNotes(const MelodyNotes& notes,uint64_t generation);
    Snapshot snapshot();
    // Fill an existing object so the Windows paint path can keep the large
    // project projection on the heap instead of constructing it on its stack.
    void snapshotInto(Snapshot& destination);
    // Refresh only transport, meters and voice progress. Returns false when a
    // Program/sequence/view change requires a new complete projection.
    bool refreshRuntimeSnapshot(Snapshot& destination);
    // Exactly Block stereo frames; UI waveform copies do not hold render locks.
    void render(float* interleaved);
    bool save(const std::string&,std::string& error);
    // Saves or replaces only the sixteen pads of the active Drum Program.
    // Patterns, Song and global project state are not part of a kit. Paths
    // inside sampleRoot are stored relatively.
    bool saveKit(const std::string&,const std::string& sampleRoot,std::string& error);
    bool openKit(const std::string&,const std::string& sampleRoot,std::string& error);
    // Renders exactly one cycle of the currently active sequence through the
    // real mixer and insert chain, as stereo 48 kHz / 24-bit PCM.
    bool exportCurrentPatternWav(const std::string&,std::string& error);
    bool armLoopCapture(int bars,bool overdub,std::string& error);
    void cancelLoopCapture();
    LoopCaptureInfo loopCaptureInfo();
    std::string saveInputCapture(const std::vector<int16_t>& samples,int channels,const std::string& folder,std::string& error);
    std::string saveLoopCapture(const std::string& folder,bool reverse,std::string& error);
    bool exportSequenceWav(int sequence,const std::string&,std::string& error);
    bool exportStemsWav(const std::string& newDirectory,std::string& error,bool song,int sequence=-1);
    bool exportSongWav(const std::string&,std::string& error);
    bool open(const std::string&,std::string& error,const std::string& sampleRoot={});
private:
    using StemBlock=std::array<std::array<float,Block*2>,Pads+3>;
    void renderBlock(float* output,StemBlock* stems,bool offline,bool preMaster=false);
    bool exportWav(const std::string&,std::string& error,bool song,int sequence=-1,bool stems=false);
    bool loadLayerImpl(int pad,int layer,const std::string& path,std::string& error,bool resetEdit);
    struct Impl; std::unique_ptr<Impl> impl;
};
}
