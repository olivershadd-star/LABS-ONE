// SPDX-License-Identifier: AGPL-3.0-or-later
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <mmsystem.h>
#include <avrt.h>
#include <commdlg.h>
#include <shellapi.h>
#include <shlobj.h>
#include <objidl.h>
#include <array>
#include <thread>
#include <atomic>
#include <filesystem>
#include <vector>
#include <string>
#include <algorithm>
#include <cmath>
#include <chrono>
#include <cwchar>
#include <cwctype>
#include <fstream>
#include <future>
#include <iomanip>
#include <memory>
#include <unordered_map>
#include <utility>
#include "engine.hpp"
#include "audio_queue.hpp"
#include "control_surface.hpp"
#include "sample_library.hpp"
#include "wave_input.hpp"

namespace {
std::wstring wide(const std::string& s){if(s.empty())return {};int n=MultiByteToWideChar(CP_UTF8,0,s.data(),int(s.size()),nullptr,0);std::wstring r(n,0);MultiByteToWideChar(CP_UTF8,0,s.data(),int(s.size()),r.data(),n);return r;}
std::string utf8(const std::wstring& s){if(s.empty())return {};int n=WideCharToMultiByte(CP_UTF8,0,s.data(),int(s.size()),nullptr,0,nullptr,nullptr);std::string r(n,0);WideCharToMultiByte(CP_UTF8,0,s.data(),int(s.size()),r.data(),n,nullptr,nullptr);return r;}
struct Box {int x,y,w,h;bool contains(int a,int b)const{return a>=x&&a<x+w&&b>=y&&b<y+h;} RECT rect()const{return {x,y,x+w,y+h};}};
constexpr COLORREF bg=RGB(13,13,14);
constexpr COLORREF screen=RGB(19,19,21),recess=RGB(23,23,25),panel=RGB(27,27,30);
constexpr COLORREF rowDark=RGB(31,31,34),rowLight=RGB(36,36,39);
constexpr COLORREF metal=RGB(43,43,47),metalRaised=RGB(53,53,57),line=RGB(71,71,76),steel=RGB(96,96,101);
constexpr COLORREF ink=RGB(242,241,239),muted=RGB(169,168,166),darkInk=RGB(22,20,16);
constexpr COLORREF accent=RGB(250,214,44),gold=RGB(185,156,62),goldShade=RGB(61,53,30);
constexpr COLORREF carmine=RGB(218,73,98),carmineShade=RGB(66,30,39);
constexpr int DesignWidth=1600,DesignHeight=900;

COLORREF programPadColor(int index){
    static constexpr std::array<COLORREF,lab::PadColors> colors={
        RGB(135,135,139),RGB(146,146,150),RGB(157,157,161),RGB(169,169,174),
        RGB(111,111,116),RGB(187,187,190),RGB(211,211,213),RGB(108,105,101),
        RGB(179,172,156),gold,accent,RGB(244,227,144),
        RGB(160,131,64),RGB(182,143,109),RGB(179,107,114),carmine,
        RGB(234,131,146),RGB(147,50,73)
    };
    return colors[std::clamp(index,0,lab::PadColors-1)];
}
COLORREF dimColor(COLORREF color,double amount=.3){
    amount=std::clamp(amount,0.,1.);
    return RGB(int(GetRValue(color)*amount),int(GetGValue(color)*amount),int(GetBValue(color)*amount));
}
COLORREF onPadColor(COLORREF color){
    const int brightness=(GetRValue(color)*299+GetGValue(color)*587+GetBValue(color)*114)/1000;
    return brightness>145?darkInk:ink;
}
std::wstring number(int n){return std::to_wstring(n);}
std::wstring padName(int p){return (p<9?L"0":L"")+number(p+1);}
std::wstring pitchName(int note){
    static const std::array<const wchar_t*,12> names={L"C",L"C#",L"D",L"D#",L"E",L"F",L"F#",L"G",L"G#",L"A",L"A#",L"B"};
    return names[std::clamp(note,0,127)%12];
}
std::wstring noteName(int note){note=std::clamp(note,0,127);return pitchName(note)+number(note/12-1);}
std::wstring performanceModeName(lab::PerformanceMode mode){switch(mode){case lab::PerformanceMode::Chromatic:return L"Chromatique";case lab::PerformanceMode::Major:return L"Gamme majeure";case lab::PerformanceMode::Minor:return L"Gamme mineure";default:return L"Drum";}}
const std::array<int,16> keys={'A','Z','E','R','Q','S','D','F','W','X','C','V','1','2','3','4'};
const std::array<std::wstring,16> labels={L"A",L"Z",L"E",L"R",L"Q",L"S",L"D",L"F",L"W",L"X",L"C",L"V",L"1",L"2",L"3",L"4"};
constexpr UINT SurfaceMessage=WM_APP+42;
constexpr UINT MidiMessage=WM_APP+43;

struct BrowserEntry {
    std::filesystem::path path;
    bool directory=false;
};

struct BrowserState {
    int selected=0;
    int scroll=0;
    // Mirrors the original KICK Browser: 0=OFF, 1=AUTO, 2=MAN.
    int auditionMode=1;
    bool external=false;
    std::filesystem::path directory, libraryDirectory, externalDirectory;
    std::vector<BrowserEntry> entries;
};

class AudioOutput {
public:
    explicit AudioOutput(lab::Engine& e):engine(e){}
    ~AudioOutput(){stop();}
    std::atomic<unsigned> error{0},renderPermille{0},lateBlocks{0};std::atomic<bool> running{false};
    void start(UINT id){stop();error=0;renderPermille=0;lateBlocks=0;alive=true;thread=std::thread([this,id]{run(id);});}
    void stop(){alive=false;if(thread.joinable())thread.join();running=false;}
private:
    lab::Engine& engine;std::thread thread;std::atomic<bool> alive{false};
    void run(UINT id){
        // Windows scheduling is not a sample clock. Wait for the driver instead
        // of Sleep(1), which may take a full scheduler tick under UI load.
        HANDLE ready=CreateEventW(nullptr,FALSE,FALSE,nullptr);
        if(!ready){error=MMSYSERR_NOMEM;return;}
        DWORD taskIndex=0;
        HANDLE task=AvSetMmThreadCharacteristicsW(L"Pro Audio",&taskIndex);
        if(task)AvSetMmThreadPriority(task,AVRT_PRIORITY_HIGH);
        // Two engine blocks per waveOut buffer halves the former ~85 ms queue
        // while retaining four buffers for stability on ordinary Windows
        // drivers. This keeps Maschine pad audition and live recording usable.
        constexpr int Frames=lab::Block*2, Buffers=4;
        WAVEFORMATEX fmt{};fmt.wFormatTag=WAVE_FORMAT_PCM;fmt.nChannels=2;fmt.nSamplesPerSec=lab::Rate;fmt.wBitsPerSample=16;fmt.nBlockAlign=4;fmt.nAvgBytesPerSec=lab::Rate*4;
        HWAVEOUT device{};MMRESULT result=waveOutOpen(&device,id,&fmt,reinterpret_cast<DWORD_PTR>(ready),0,CALLBACK_EVENT);
        if(result){error=result;if(task)AvRevertMmThreadCharacteristics(task);CloseHandle(ready);return;}
        std::array<WAVEHDR,Buffers> headers{};
        std::array<std::array<short,Frames*2>,Buffers> data{};
        std::array<bool,Buffers> prepared{};
        auto fill=[&](int b){
            float block[lab::Block*2];
            for(int offset=0;offset<Frames;offset+=lab::Block){
                const auto started=std::chrono::steady_clock::now();
                engine.render(block);
                const auto elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-started).count();const auto load=unsigned(std::min(9999.,elapsed/(double(lab::Block)/lab::Rate)*1000.));renderPermille=(renderPermille.load()*7+load)/8;if(load>1000)++lateBlocks;
                for(int i=0;i<lab::Block*2;++i)data[b][offset*2+i]=short(std::lround(block[i]*32767));
            }
        };
        // Prime the entire queue before playback starts.
        result=waveOutPause(device);
        if(result){error=result;alive=false;}
        for(int b=0;b<Buffers&&alive;++b){
            headers[b].lpData=reinterpret_cast<char*>(data[b].data());headers[b].dwBufferLength=sizeof(data[b]);
            result=waveOutPrepareHeader(device,&headers[b],sizeof(WAVEHDR));
            if(result){error=result;alive=false;break;}prepared[b]=true;
            fill(b);result=waveOutWrite(device,&headers[b],sizeof(WAVEHDR));
            if(result){error=result;alive=false;break;}
        }
        if(alive){result=waveOutRestart(device);if(result){error=result;alive=false;}}
        running=alive.load();
        // Refill in chronological order, including when multiple buffers finish
        // across the end of the ring during a single wakeup.
        lab::AudioQueue<Buffers> queue;
        while(alive){
            if(!queue.refill([&](std::size_t index){return alive&&(headers[index].dwFlags&WHDR_DONE);},
                [&](std::size_t index){fill(int(index));result=waveOutWrite(device,&headers[index],sizeof(WAVEHDR));if(result){error=result;return false;}return true;}))alive=false;
            if(alive)WaitForSingleObject(ready,50);
        }
        waveOutReset(device);
        for(int b=0;b<Buffers;++b)if(prepared[b])waveOutUnprepareHeader(device,&headers[b],sizeof(WAVEHDR));
        waveOutClose(device);running=false;
        if(task)AvRevertMmThreadCharacteristics(task);
        CloseHandle(ready);
    }
};

class App {
public:
    enum class MidiRole { Surface=0, Extension=1, Keyboard=2 };
    struct MidiPort { App* owner=nullptr;HMIDIIN handle{};int deviceId=-1;MidiRole role=MidiRole::Surface;std::wstring name;int index=-1; };
    struct MacroTarget { int pad=-1,slot=-1,parameter=-1;double value=.5; };
    lab::Engine engine;lab::SurfaceState surface;AudioOutput audio{engine};HWND window{};std::filesystem::path base,library,kitLibrary,midiProfile,portableMidiProfile,midiDeviceSettings,midiProfileSource,currentProject,appearanceDirectory,appearanceSettings;
    std::array<BrowserState,lab::SurfaceDisplays> browsers{};
    int selected=0,tab=0;bool smoke=false,smokeFailed=false;int smokeStep=0;ULONGLONG smokeDeadline=0;UINT audioId=WAVE_MAPPER;std::array<MidiPort,8> midiPorts{};int midiId=-1;
    int songChoice=0,songRepeats=1,songSelected=0,programSelected=0;
    std::array<lab::MidiCcBinding,lab::SurfaceMidiQLinks> midiQlinks{};std::array<lab::MidiPadBinding,lab::SurfaceMidiPads> midiPads{};std::array<lab::MidiCommandBinding,lab::MidiCommandCount> midiCommands{};int midiLearnTarget=-1,midiLearnPad=-1,midiLearnCommand=-1;unsigned midiLastPacked=0;unsigned midiMessageCount=0;bool midiProfileLoaded=false;std::wstring preferredMidiDevice;
    std::array<lab::MidiPadBinding,8> lpdPads{};std::array<lab::MidiCcBinding,8> lpdKnobs{};std::array<MacroTarget,8> macroTargets{};std::filesystem::path lpdProfile;int lpdLearnPad=-1,lpdLearnKnob=-1,lastEffectPad=-1,lastEffectSlot=-1,lastEffectParameter=-1;
    int selectedMacro=0,macroDrag=-1,macroDragY=0;
    int looperBars=1;bool looperReverse=false;
    ULONGLONG lastTempoTap=0;
    std::array<double,4> tempoTapIntervals{};
    int tempoTapCount=0;
    UINT inputId=WAVE_MAPPER;WaveInput waveInput;
    int fixedVelocity=0,variationSource=0,variationDestination=1,variationFills=1;
    struct LiveKeys {
        std::array<lab::LiveMelodyNote,lab::PadChordVoices> notes{};
        lab::MelodyNotes arpeggio=lab::NoMelodyNotes;
        uint64_t arpGeneration=0;
        int repeatPad=-1,liveTrack=0;
        explicit operator bool()const{return bool(notes.front())||arpGeneration!=0||repeatPad>=0;}
    };
    std::unordered_map<unsigned,LiveKeys> midiMelody;
    std::array<LiveKeys,lab::Pads> computerMelody{};
    LiveKeys mouseMelody;
    std::wstring status=L"Clique sur un pad pour jouer. Clic droit pour charger un WAV.";
    std::array<ULONGLONG,16> flashed{};int mouseX=-1,mouseY=-1;int width=DesignWidth,height=DesignHeight;
    // Physical layout state. 0=Pad, 1=Keyboard, 2=Chords, 3=Step.
    int padMode=0,padGroup=0,stepTrack=0,eventStep=0,listEditRow=0,colorSelection=3,mixerBank=0,mixerParameter=0,padMixerBank=0,padMixerParameter=0,duplicateSourceSequence=-1;
    int editSourcePad=0,editDestinationPad=1,editPadRole=0,eraseSequence=0,eraseTrack=0,eraseStartStep=0,eraseEndStep=15;
    bool colorAllPads=false,selectLatch=false,soloLatch=false,muteLatch=false,recordArmed=false,automationWrite=false,projectDirty=false,sequencerView=false,stepFollow=false;int recordQuantize=16,sequencerBar=0;
    int copiedBarSequence=-1,copiedBar=-1,copiedPattern=-1,copiedPad=-1,copiedPadProgram=-1,copiedKitProgram=-1;
    COLORREF themeBackground=bg,themeButtons=metal,themePads=rowLight;
    std::unique_ptr<lab::Snapshot> instrumentPaint=std::make_unique<lab::Snapshot>();
    std::unique_ptr<lab::Snapshot> paintSnapshot=std::make_unique<lab::Snapshot>();bool paintSnapshotDirty=true;
    explicit App(bool smokeRequested=false):smoke(smokeRequested){
        wchar_t path[32768];DWORD n=GetModuleFileNameW(nullptr,path,32768);base=std::filesystem::path(std::wstring(path,n)).parent_path();library=base/L"samples";kitLibrary=base/L"kits";portableMidiProfile=base/L"profiles"/L"MaschinePlus.kickmidi";lpdProfile=base/L"profiles"/L"LPD8.kickmidi";appearanceDirectory=base/L"appearance";appearanceSettings=appearanceDirectory/L"LabsOne.theme";
        wchar_t local[32768];DWORD localSize=GetEnvironmentVariableW(L"LOCALAPPDATA",local,32768);const auto settingsRoot=localSize&&localSize<32768?std::filesystem::path(std::wstring(local,localSize))/L"KICKLab":base;
        librarySettings=smoke?base/L"labs-one-smoke-library.txt":
            localSize&&localSize<32768?std::filesystem::path(std::wstring(local,localSize))/L"LABS ONE"/L"library.txt":base/L"library.txt";
        if(!smoke){loadLibraryPreference();loadCrossfadeMidi();}
        midiProfile=settingsRoot/L"profiles"/L"MaschinePlus.kickmidi";midiDeviceSettings=settingsRoot/L"midi-device.txt";
        std::error_code ec;std::filesystem::create_directories(base/L"samples",ec);std::filesystem::create_directories(kitLibrary/L"User",ec);std::filesystem::create_directories(appearanceDirectory,ec);for(auto& browser:browsers)browser.directory=library;std::filesystem::create_directories(midiProfile.parent_path(),ec);std::filesystem::create_directories(portableMidiProfile.parent_path(),ec);for(int i=0;i<8;++i){midiPorts[i].owner=this;midiPorts[i].index=i;lpdPads[i]={0,36+i};lpdKnobs[i].channel=0;lpdKnobs[i].cc=1+i;lpdKnobs[i].mode=lab::MidiCcMode::Absolute;}loadMidiDevicePreference();loadMidiProfile();loadLpdProfile();loadAppearance();SetCurrentDirectoryW(base.c_str());
    }
    ~App(){cancelLibraryImport=true;if(midiProfileLoaded||midiMessageCount)saveMidiProfile();saveLpdProfile();closeMidi();audio.stop();}
    void initialise(HWND h){window=h;int loaded=0;std::string error;for(int p=0;p<16;++p){const std::array<std::wstring,16> files={L"01-Kick.wav",L"02-Snare.wav",L"03-Closed-Hat.wav",L"04-Open-Hat.wav",L"05-Clap.wav",L"06-Low-Tom.wav",L"07-Mid-Tom.wav",L"08-High-Tom.wav",L"09-Rim.wav",L"10-Shaker.wav",L"11-Claves.wav",L"12-Cowbell.wav",L"13-Bass-C.wav",L"14-Bass-E.wav",L"15-Bass-G.wav",L"16-Chime.wav"};auto path=base/L"demo-kit"/files[p];if(engine.load(p,path.u8string(),error))++loaded;}if(smoke){std::error_code ec;const auto folder=library/L"DoubleClick";std::filesystem::create_directories(folder,ec);ec.clear();std::filesystem::copy_file(base/L"demo-kit"/L"01-Kick.wav",folder/L"Smoke.wav",std::filesystem::copy_options::overwrite_existing,ec);}if(loaded==16)status=L"Kit chargé. Pattern vide ; le bouton Démo charge le pattern d'exemple.";else status=L"Kit de démonstration incomplet : "+number(loaded)+L"/16 fichiers.";audio.start(audioId);if(!autoConnectMidi())status+=(midiProfileLoaded?L" · Profil MIDI chargé, entrée MIDI déconnectée.":L" · Aucun profil MIDI chargé.");if(libraryUnavailable)status+=L" · Dossier de bibliothèque indisponible. SOURCE permet de le choisir à nouveau.";updateProjectTitle();SetTimer(h,1,16,nullptr);DragAcceptFiles(h,TRUE);}
    void closeMidi(){for(auto& port:midiPorts)if(port.handle){midiInStop(port.handle);midiInReset(port.handle);midiInClose(port.handle);port.handle=nullptr;port.deviceId=-1;port.name.clear();}midiId=-1;}
    void closeMidiRole(MidiRole role){for(auto& port:midiPorts)if(port.handle&&port.role==role){midiInStop(port.handle);midiInReset(port.handle);midiInClose(port.handle);port.handle=nullptr;port.deviceId=-1;port.name.clear();}if(role==MidiRole::Surface){
        midiId=-1;
        for(auto& binding:midiQlinks)binding.lastValue=-1;
        for(auto& binding:midiCommands)binding.lastValue=-1;
    }}
    static void CALLBACK midiCallback(HMIDIIN,UINT message,DWORD_PTR instance,DWORD_PTR packed,DWORD_PTR){if(message==MIM_DATA){auto* port=reinterpret_cast<MidiPort*>(instance);if(port&&port->owner)PostMessageW(port->owner->window,MidiMessage,static_cast<WPARAM>(packed&0xffffff),static_cast<LPARAM>(port->index));}}
    std::wstring midiDeviceName(UINT id)const{MIDIINCAPSW cap{};return midiInGetDevCapsW(id,&cap,sizeof(cap))==MMSYSERR_NOERROR?std::wstring(cap.szPname):std::wstring();}
    void loadMidiDevicePreference(){std::ifstream file(midiDeviceSettings.u8string());std::string name;if(file&&std::getline(file,name))preferredMidiDevice=wide(name);}
    bool saveMidiDevicePreference(){std::error_code ec;std::filesystem::create_directories(midiDeviceSettings.parent_path(),ec);if(ec)return false;std::ofstream file(midiDeviceSettings.u8string(),std::ios::trunc);if(!file)return false;file<<utf8(preferredMidiDevice);return bool(file);}
    bool openMidiDevice(UINT id,MidiRole role,bool remember=false){
        for(const auto& port:midiPorts)if(port.handle&&port.deviceId==int(id))return true;if(role==MidiRole::Surface)closeMidiRole(role);MidiPort* target=nullptr;for(auto& port:midiPorts)if(!port.handle){target=&port;break;}if(!target){status=L"Nombre maximal d'entrées MIDI atteint.";return false;}target->role=role;target->deviceId=int(id);target->name=midiDeviceName(id);MMRESULT result=midiInOpen(&target->handle,id,reinterpret_cast<DWORD_PTR>(&midiCallback),reinterpret_cast<DWORD_PTR>(target),CALLBACK_FUNCTION);if(result!=MMSYSERR_NOERROR){target->handle=nullptr;target->deviceId=-1;status=L"Impossible d'ouvrir cette entrée MIDI.";return false;}
        result=midiInStart(target->handle);if(result!=MMSYSERR_NOERROR){midiInClose(target->handle);target->handle=nullptr;target->deviceId=-1;status=L"Entrée MIDI ouverte, mais impossible de la démarrer.";return false;}if(role==MidiRole::Surface){midiId=int(id);if(remember){preferredMidiDevice=target->name;saveMidiDevicePreference();}}status=L"MIDI connecté : "+target->name+(role==MidiRole::Surface?L" · surface principale.":role==MidiRole::Extension?L" · extension LPD8.":L" · clavier mélodique.");return true;
    }
    bool autoConnectMidi(){
        int preferred=-1,virtualMaschine=-1,onlyMaschine=-1,maschineCount=0;std::vector<int> extensions,keyboards;for(UINT id=0;id<midiInGetNumDevs();++id){const auto name=midiDeviceName(id);if(!preferredMidiDevice.empty()&&CompareStringOrdinal(name.c_str(),-1,preferredMidiDevice.c_str(),-1,TRUE)==CSTR_EQUAL)preferred=int(id);std::wstring lower=name;std::transform(lower.begin(),lower.end(),lower.begin(),[](wchar_t c){return wchar_t(std::towlower(c));});if(lower.find(L"maschine")!=std::wstring::npos){onlyMaschine=int(id);++maschineCount;if(lower.find(L"virtual")!=std::wstring::npos)virtualMaschine=int(id);}if(lower.find(L"lpd8")!=std::wstring::npos)extensions.push_back(int(id));if(lower.find(L"mpk mini")!=std::wstring::npos||lower.find(L"mpkmini")!=std::wstring::npos)keyboards.push_back(int(id));}
        const int choice=preferred>=0?preferred:preferredMidiDevice.empty()?(virtualMaschine>=0?virtualMaschine:(maschineCount==1?onlyMaschine:-1)):-1;bool opened=choice>=0&&openMidiDevice(UINT(choice),MidiRole::Surface,true);for(int id:extensions)opened=openMidiDevice(UINT(id),MidiRole::Extension)||opened;for(int id:keyboards)opened=openMidiDevice(UINT(id),MidiRole::Keyboard)||opened;return opened;
    }
    bool loadMidiProfileFile(const std::filesystem::path& source){
        std::ifstream file(source.u8string());if(!file)return false;
        std::string signature;int version=0;file>>signature>>version;if(signature!="KICKMIDI"||(version<1||version>7))return false;
        std::array<lab::MidiCcBinding,lab::SurfaceMidiQLinks> loadedQlinks{};std::array<lab::MidiPadBinding,lab::SurfaceMidiPads> loadedPads{};std::array<lab::MidiCommandBinding,lab::MidiCommandCount> loadedCommands{};
        const int storedQlinks=version>=4?lab::SurfaceMidiQLinks:8;for(int expected=0;expected<storedQlinks;++expected){char record='Q';int index=-1,channel=-1,cc=-1,mode=0;if(version>=2)file>>record;if(!(file>>index>>channel>>cc>>mode)||record!='Q'||index!=expected||channel< -1||channel>15||cc< -1||cc>127||mode<0||mode>(version>=7?3:2))return false;loadedQlinks[index].channel=channel;loadedQlinks[index].cc=cc;loadedQlinks[index].mode=static_cast<lab::MidiCcMode>(mode);}
        const int storedPads=version>=4?lab::SurfaceMidiPads:version==3?lab::SurfacePads:0;for(int expected=0;expected<storedPads;++expected){char record=0;int index=-1,channel=-1,note=-1;if(!(file>>record>>index>>channel>>note)||record!='P'||index!=expected||channel< -1||channel>15||note< -1||note>127)return false;loadedPads[index]={channel,note};}
        if(version>=2){const int storedCommands=version<3?int(lab::MidiCommandTarget::Turn)+1:version<4?int(lab::MidiCommandTarget::Back)+1:version<5?int(lab::MidiCommandTarget::Soft9):lab::MidiCommandCount;for(int expected=0;expected<storedCommands;++expected){char record=0;int index=-1,kind=0,channel=-1,numberValue=-1,mode=0,buttonMode=int(lab::midiDefaultButtonMode(static_cast<lab::MidiCommandTarget>(expected)));if(!(file>>record>>index>>kind>>channel>>numberValue>>mode)||record!='C'||index!=expected||kind<0||kind>2||channel< -1||channel>15||numberValue< -1||numberValue>127||mode<0||mode>(version>=7?3:2))return false;if(version>=6&&(!(file>>buttonMode)||buttonMode<0||buttonMode>2))return false;auto& binding=loadedCommands[index];binding.kind=static_cast<lab::MidiMessageKind>(kind);binding.channel=channel;binding.number=numberValue;binding.mode=static_cast<lab::MidiCcMode>(mode);binding.buttonMode=static_cast<lab::MidiButtonMode>(buttonMode);}}
        auto& turn=loadedCommands[int(lab::MidiCommandTarget::Turn)];
        if(turn.kind!=lab::MidiMessageKind::None){
            if(version<7&&turn.mode==lab::MidiCcMode::Absolute)turn.mode=lab::MidiCcMode::AbsoluteWrap;
            // A legacy Learn could assign the encoder CC to Left/Right as well.
            // One physical tick then both moved the cursor and left the current
            // browser folder. Rotation owns its CC exclusively.
            if(turn.kind==lab::MidiMessageKind::ControlChange)for(int target=0;target<lab::MidiCommandCount;++target){if(target==int(lab::MidiCommandTarget::Turn))continue;auto& other=loadedCommands[target];if(other.kind==turn.kind&&other.channel==turn.channel&&other.number==turn.number)other={};}
        }
        midiQlinks=loadedQlinks;midiPads=loadedPads;midiCommands=loadedCommands;midiProfileLoaded=true;midiProfileSource=source;return true;
    }
    bool writeMidiProfile(const std::filesystem::path& destination){
        std::error_code ec;std::filesystem::create_directories(destination.parent_path(),ec);if(ec)return false;
        auto temporary=destination;temporary+=L".tmp";std::ofstream file(temporary.u8string(),std::ios::trunc);if(!file)return false;
        file<<"KICKMIDI 7\n";for(int index=0;index<int(midiQlinks.size());++index){const auto& binding=midiQlinks[index];file<<"Q "<<index<<' '<<binding.channel<<' '<<binding.cc<<' '<<int(binding.mode)<<'\n';}for(int index=0;index<int(midiPads.size());++index){const auto& binding=midiPads[index];file<<"P "<<index<<' '<<binding.channel<<' '<<binding.note<<'\n';}for(int index=0;index<lab::MidiCommandCount;++index){const auto& binding=midiCommands[index];file<<"C "<<index<<' '<<int(binding.kind)<<' '<<binding.channel<<' '<<binding.number<<' '<<int(binding.mode)<<' '<<int(binding.buttonMode)<<'\n';}file.close();if(!file)return false;
        return MoveFileExW(temporary.c_str(),destination.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=FALSE;
    }
    bool saveMidiProfile(){const bool portable=writeMidiProfile(portableMidiProfile);const bool persistent=midiProfile==portableMidiProfile?portable:writeMidiProfile(midiProfile);if(portable||persistent){midiProfileLoaded=true;midiProfileSource=portable?portableMidiProfile:midiProfile;return true;}return false;}
    bool loadMidiProfile(){
        // The file beside the executable is authoritative for a portable build.
        // AppData remains a fallback/backup when the application directory is read-only.
        if(loadMidiProfileFile(portableMidiProfile)){if(midiProfile!=portableMidiProfile)writeMidiProfile(midiProfile);return true;}
        if(portableMidiProfile!=midiProfile&&loadMidiProfileFile(midiProfile)){writeMidiProfile(portableMidiProfile);return true;}
        std::filesystem::path newest;std::filesystem::file_time_type newestTime{};std::error_code ec;const auto parent=base.parent_path();
        for(std::filesystem::directory_iterator it(parent,ec),end;!ec&&it!=end;it.increment(ec)){if(!it->is_directory(ec))continue;auto candidate=it->path()/L"profiles"/L"MaschinePlus.kickmidi";if(candidate==portableMidiProfile||!std::filesystem::is_regular_file(candidate,ec))continue;auto changed=std::filesystem::last_write_time(candidate,ec);if(!ec&&(newest.empty()||changed>newestTime)){newest=candidate;newestTime=changed;}}
        if(!newest.empty()&&loadMidiProfileFile(newest)){saveMidiProfile();return true;}return false;
    }
    bool saveLpdProfile(){
        std::error_code ec;std::filesystem::create_directories(lpdProfile.parent_path(),ec);if(ec)return false;auto temporary=lpdProfile;temporary+=L".tmp";std::ofstream file(temporary.u8string(),std::ios::trunc);if(!file)return false;file<<std::setprecision(17)<<"KICKLPD8 1\n";for(int i=0;i<8;++i)file<<"P "<<i<<' '<<lpdPads[i].channel<<' '<<lpdPads[i].note<<'\n';for(int i=0;i<8;++i)file<<"K "<<i<<' '<<lpdKnobs[i].channel<<' '<<lpdKnobs[i].cc<<' '<<macroTargets[i].pad<<' '<<macroTargets[i].slot<<' '<<macroTargets[i].parameter<<' '<<macroTargets[i].value<<'\n';file.close();if(!file)return false;return MoveFileExW(temporary.c_str(),lpdProfile.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=FALSE;
    }
    bool loadLpdProfile(){
        std::ifstream file(lpdProfile.u8string());std::string signature;int version=0;if(!file||!(file>>signature>>version)||signature!="KICKLPD8"||version!=1)return false;
        auto pads=lpdPads;auto knobs=lpdKnobs;auto targets=macroTargets;for(int expected=0;expected<8;++expected){char record=0;int index=-1,channel=-1,note=-1;if(!(file>>record>>index>>channel>>note)||record!='P'||index!=expected||channel< -1||channel>15||note< -1||note>127)return false;pads[index]={channel,note};}for(int expected=0;expected<8;++expected){char record=0;int index=-1,channel=-1,cc=-1,pad=-1,slot=-1,parameter=-1;double value=.5;if(!(file>>record>>index>>channel>>cc>>pad>>slot>>parameter>>value)||record!='K'||index!=expected||channel< -1||channel>15||cc< -1||cc>127||pad< -1||pad>=lab::Pads||slot< -1||slot>=lab::InsertSlots||parameter< -1||parameter>=lab::InsertParameters||!std::isfinite(value))return false;knobs[index].channel=channel;knobs[index].cc=cc;knobs[index].mode=lab::MidiCcMode::Absolute;targets[index]={pad,slot,parameter,std::clamp(value,0.,1.)};}lpdPads=pads;lpdKnobs=knobs;macroTargets=targets;return true;
    }
    void setMacroValue(int macro,double value){
        if(macro<0||macro>=8)return;
        auto& target=macroTargets[macro];
        if(!validMacroTarget(engine.snapshot(),target)){
            status=L"M"+number(macro+1)+L" sans cible FX active. Ouvre MACROS pour l'assigner.";
            return;
        }
        target.value=std::clamp(value,0.,1.);
        engine.setInsertParameter(target.pad,target.slot,target.parameter,target.value);
        writeEffectAutomationPoint(target.pad,target.slot,target.parameter,target.value);
        markProjectDirty();
    }
    void midiKeyboardData(int type,int note,int velocity,unsigned sourceKey){
        if(type!=0x90||velocity==0)return;
        if(performanceTrack){startLiveMelody(midiMelody[sourceKey],0,{note,-1,-1,-1},60,inputVelocity(velocity));return;}
        const auto snapshot=engine.snapshot();
        const auto& sequence=snapshot.sequences[snapshot.sequence];
        int pad=snapshot.modular[selected]?selected:sequence.sourcePad;
        if(sequence.mode==lab::PerformanceMode::Drum&&!snapshot.modular[selected]){
            pad=selected;
            engine.setPerformanceMode(lab::PerformanceMode::Chromatic);
            engine.setMelodicSourcePad(pad);
            markProjectDirty();
        }
        const lab::MelodyNotes notes{note,-1,-1,-1};
        if(snapshot.modular[pad])lastTonePitch[pad]=note;
        if(snapshot.arpeggiator){
            startLiveArpeggio(midiMelody[sourceKey],pad,notes,inputVelocity(velocity));
        }else startLiveMelody(midiMelody[sourceKey],pad,notes,sequence.rootNote,inputVelocity(velocity));
    }
    bool midiExtensionData(int type,int channel,int data1,int data2){
        if(type==0x90&&data2>0&&lpdLearnPad>=0){const int learned=lpdLearnPad;lpdPads[learned]={channel,data1};lpdLearnPad=-1;saveLpdProfile();status=L"LPD8 — pad "+number(learned+1)+L" appris sur note "+number(data1)+L".";return true;}
        if(type==0xb0&&lpdLearnKnob>=0){const int learned=lpdLearnKnob;lpdKnobs[learned].channel=channel;lpdKnobs[learned].cc=data1;lpdKnobs[learned].mode=lab::MidiCcMode::Absolute;lpdLearnKnob=-1;saveLpdProfile();status=L"LPD8 — potentiomètre "+number(learned+1)+L" appris sur CC "+number(data1)+L".";return true;}
        if(type==0x90&&data2>0)for(int i=0;i<8;++i)if(lpdPads[i].matches(channel,data1)){selectPerformanceBlock(i);return true;}
        if(type==0xb0)for(int i=0;i<8;++i)if(lpdKnobs[i].channel==channel&&lpdKnobs[i].cc==data1){setMacroValue(i,data2/127.);return true;}return false;
    }
    void tapTempo(){
        const auto now=GetTickCount64();
        const auto interval=lastTempoTap?now-lastTempoTap:0;
        lastTempoTap=now;
        if(!interval||interval>1500){tempoTapCount=0;status=L"TAP · continue de marquer le tempo.";return;}
        if(interval<250)return;
        tempoTapIntervals[tempoTapCount%tempoTapIntervals.size()]=double(interval);
        ++tempoTapCount;
        const int count=std::min(tempoTapCount,int(tempoTapIntervals.size()));
        double sum=0;
        for(int i=0;i<count;++i)sum+=tempoTapIntervals[i];
        const double bpm=std::round(600000.*count/sum)/10.;
        engine.setTempo(bpm);
        markProjectDirty();
        status=L"TAP · tempo réglé sur "+number(int(std::lround(bpm)))+L" BPM.";
    }

    void restartPattern(){
        const auto snapshot=engine.snapshot();
        if(snapshot.songPlaying){engine.playSong();status=L"Song relancé depuis le début.";return;}
        engine.selectSequence(snapshot.sequence);
        engine.setPlaying(true);
        status=L"Pattern relancé depuis la première mesure.";
    }

    void dispatchMidiCommand(int target,bool pressed){
        using T=lab::MidiCommandTarget;switch(static_cast<T>(target)){
        case T::PlayPause:if(pressed)dispatch({lab::SurfaceAction::PlayPause});break;
        case T::Stop:if(pressed)dispatch({lab::SurfaceAction::Stop});break;
        case T::Shift:dispatch({lab::SurfaceAction::Shift,0,0,0,pressed});break;
        case T::Enter:if(pressed)dispatch({lab::SurfaceAction::CenterPush});break;
        case T::Up:if(pressed)dispatch({lab::SurfaceAction::CenterUp});break;
        case T::Down:if(pressed)dispatch({lab::SurfaceAction::CenterDown});break;
        case T::Left:if(pressed)dispatch({lab::SurfaceAction::CenterLeft});break;
        case T::Right:if(pressed)dispatch({lab::SurfaceAction::CenterRight});break;
        case T::ScreenA:if(pressed)dispatch({lab::SurfaceAction::PagePrevious});break;
        case T::ScreenB:if(pressed)dispatch({lab::SurfaceAction::PageNext});break;
        case T::Back:if(pressed)dispatch({lab::SurfaceAction::Back});break;
        case T::Soft1:case T::Soft2:case T::Soft3:case T::Soft4:case T::Soft5:case T::Soft6:case T::Soft7:case T::Soft8:if(pressed){const int soft=target-int(T::Soft1);activateSurfaceSoft(soft/4,soft%4,0);}break;
        case T::Soft9:case T::Soft10:case T::Soft11:case T::Soft12:case T::Soft13:case T::Soft14:case T::Soft15:case T::Soft16:if(pressed){const int soft=target-int(T::Soft9);activateSurfaceSoft(soft/4,soft%4,1);}break;
        case T::GroupA:case T::GroupB:case T::GroupC:case T::GroupD:case T::GroupE:case T::GroupF:case T::GroupG:case T::GroupH:if(pressed)selectPerformanceBlock(target-int(T::GroupA));break;
        case T::PadMode:if(pressed){performanceTrack=0;if(pianoOpen())showSurfaceHome();padMode=0;engine.setTrackProgram(stepTrack,lab::ProgramType::Drum);engine.setPerformanceMode(lab::PerformanceMode::Drum);markProjectDirty();status=L"MIDI — Pad Mode.";}break;
        case T::Keyboard:if(pressed)openPianoRoll();break;
        case T::Chords:if(pressed)showSurfaceChords(surface.focusedDisplay);break;
        case T::Step:if(pressed)enterStepMode();break;
        case T::Pattern:if(pressed)showSurfaceNextSequence(surface.focusedDisplay);break;
        case T::Events:if(pressed){if(surface.shift)showSurfaceListEdit();else showSurfaceEvents(surface.focusedDisplay);}break;
        case T::Duplicate:if(pressed){if(surface.shift)showSurfaceEditOperations();else {duplicateSourceSequence=engine.snapshot().sequence;status=L"MIDI — Duplicate armé ; choisis maintenant A–H.";}}break;
        case T::Select:selectLatch=pressed;if(pressed){soloLatch=muteLatch=false;selectTrack(selected);status=L"MIDI — Select maintenu ; frappe un pad pour choisir la piste Step.";}break;
        case T::Solo:if(pressed){soloLatch=!soloLatch;muteLatch=selectLatch=false;status=soloLatch?L"MIDI — Solo actif ; frappe un pad pour isoler une piste.":L"MIDI — Solo relâché.";}break;
        case T::Mute:if(surface.shift){if(pressed)showSurfacePadMute();}else if(pressed){muteLatch=!muteLatch;soloLatch=selectLatch=false;status=muteLatch?L"MIDI — Mute actif ; frappe un pad pour couper une piste.":L"MIDI — Mute relâché.";}break;
        case T::Perform:if(pressed)showSurfaceInserts(surface.focusedDisplay);break;
        case T::Notes:if(pressed){padMode=1;showSurfacePadPerform(surface.focusedDisplay);}break;
        case T::Channel:if(pressed)showSurfaceMidiControl(surface.focusedDisplay);break;
        case T::Plugin:if(pressed)showSurfacePrograms(surface.focusedDisplay);break;
        case T::Ideas:if(pressed)showSurfaceSong(surface.focusedDisplay);break;
        case T::Mixer:if(pressed){if(surface.shift)showSurfacePadMixer(0);else showPerformanceTracks(true);}break;
        case T::Browser:if(pressed)showSurfaceBrowser(surface.focusedDisplay);break;
        case T::Sampling:if(pressed)openSampleEditor();break;
        case T::FileSave:if(pressed){if(surface.shift)project(true);else fileMenu();}break;
        case T::Settings:if(pressed)settingsMenu();break;
        case T::Follow:if(pressed)cycleRecordQuantize();break;
        case T::Record:if(pressed)toggleRecord();break;
        case T::Pitch:if(pressed)showSurfaceProgram(surface.focusedDisplay);break;
        case T::Tempo:if(pressed)showSurfaceTempo(surface.focusedDisplay);break;
        case T::NoteRepeat:if(pressed){if(surface.shift)openArpeggiator();else openNoteRepeat();}break;
        case T::Erase:if(pressed)showSurfaceEditOperations();break;
        case T::FixedVelocity:if(pressed)openFixedVelocity();break;
        case T::Scene:if(pressed){if(surface.shift)showSurfaceSong(surface.focusedDisplay);else showCrossfade();}break;
        case T::Variation:if(pressed)showVariation();break;
        case T::Swing:if(pressed)openPerformancePage(lab::DisplayModule::Swing);break;
        case T::Restart:if(pressed)restartPattern();break;
        case T::Tap:if(pressed)tapTempo();break;
        case T::Volume:case T::Lock:case T::Mod:
            if(pressed)status=L"MIDI — "+midiCommandLabels[target]+L" : commande reçue, fonction à venir.";
            break;
        case T::Auto:if(pressed)handleAutomationCommand(surface.shift);break;
        case T::Macro:if(pressed)showMacros(surface.focusedDisplay);break;
        default:break;
        }
    }
    void midiData(unsigned packed,int portIndex=-1){
        midiLastPacked=packed&0xffffff;++midiMessageCount;
        const int midiStatus=packed&255,type=midiStatus&0xf0,channel=midiStatus&15,data1=(packed>>8)&127,data2=(packed>>16)&127;
        const MidiRole role=portIndex>=0&&portIndex<int(midiPorts.size())?midiPorts[portIndex].role:MidiRole::Surface;
        if(crossfadeMidi(type,channel,data1,data2))return;
        const unsigned sourceKey=(unsigned(portIndex+1)<<11)|(unsigned(channel)<<7)|unsigned(data1);
        if(type==0x80||(type==0x90&&data2==0)){
            const auto held=midiMelody.find(sourceKey);
            if(held!=midiMelody.end()){
                endLiveMelody(held->second);
                midiMelody.erase(held);
                return;
            }
        }
        if(role==MidiRole::Keyboard){midiKeyboardData(type,data1,data2,sourceKey);return;}
        if(role==MidiRole::Extension){midiExtensionData(type,channel,data1,data2);return;}
        if(midiLearnCommand>=0&&midiLearnCommand<lab::MidiCommandCount){const bool note=type==0x90&&data2>0,cc=type==0xb0;if(note||cc){if(midiLearnCommand==int(lab::MidiCommandTarget::Turn)&&!cc){status=L"MIDI Learn rotation : utilise un encodeur envoyant un CC.";return;}auto& binding=midiCommands[midiLearnCommand];binding.kind=cc?lab::MidiMessageKind::ControlChange:lab::MidiMessageKind::Note;binding.channel=channel;binding.number=data1;binding.lastValue=-1;binding.buttonMode=lab::midiDefaultButtonMode(static_cast<lab::MidiCommandTarget>(midiLearnCommand));if(midiLearnCommand==int(lab::MidiCommandTarget::Turn)&&binding.mode==lab::MidiCcMode::Absolute)binding.mode=lab::MidiCcMode::AbsoluteWrap;const int learned=midiLearnCommand;midiLearnCommand=-1;const bool saved=saveMidiProfile();status=L"MIDI Learn : commande "+number(learned+1)+L" assignée à "+(cc?L"CC ":L"note ")+number(data1)+(saved?L" · profil sauvegardé.":L" · sauvegarde impossible.");return;}}
        if(type==0x90&&data2>0&&midiLearnPad>=0&&midiLearnPad<int(midiPads.size())){const int learned=midiLearnPad;for(int pad=0;pad<int(midiPads.size());++pad)if(pad!=learned&&midiPads[pad].matches(channel,data1))midiPads[pad]={};midiPads[learned]={channel,data1};midiLearnPad=-1;const bool saved=saveMidiProfile();const std::wstring padLabel=std::wstring(1,wchar_t(L'A'+learned/lab::SurfacePads))+number(learned%lab::SurfacePads+1);status=L"MIDI Learn : note "+number(data1)+L" canal "+number(channel+1)+L" assignée au pad "+padLabel+(saved?L" · profil sauvegardé.":L" · sauvegarde impossible.");return;}
        if(type==0xb0&&midiLearnTarget>=0&&midiLearnTarget<int(midiQlinks.size())){
            auto& binding=midiQlinks[midiLearnTarget];binding.channel=channel;binding.cc=data1;
            const bool saved=saveMidiProfile();status=L"MIDI Learn : CC "+number(data1)+L" canal "+number(channel+1)+L" assigné à P"+number(midiLearnTarget+1)+(saved?L" · profil Maschine+ sauvegardé.":L" · impossible de sauvegarder le profil.");
            midiLearnTarget=-1;return;
        }
        if(type==0x90||type==0x80){
            bool commandNoteMatched=false;for(const auto& binding:midiCommands)if(binding.kind==lab::MidiMessageKind::Note&&binding.channel==channel&&binding.number==data1){commandNoteMatched=true;break;}
            const bool pressed=type==0x90&&data2>0;bool matched=commandNoteMatched;auto snapshot=engine.snapshot();const auto& sequence=snapshot.sequences[snapshot.sequence];
            if(!commandNoteMatched&&tab!=1&&performanceTrack){
                if(pressed){
                    const int local=melodicMidiPad(channel,data1);
                    const int note=local>=0?instrumentEngine().performanceNote(local):data1;
                    const auto view=instrumentEngine().snapshot();
                    const auto notes=padMode==2?lab::chordForPad(view.sequences[view.sequence],local,note):
                        lab::MelodyNotes{note,-1,-1,-1};
                    startLiveMelody(midiMelody[sourceKey],0,notes,60,inputVelocity(data2));
                }
                matched=true;
            }else if(!commandNoteMatched&&tab!=1&&(padMode==1||padMode==2)&&(sequence.mode!=lab::PerformanceMode::Drum||snapshot.modular[selected])){
                const bool chordBank=padMode==2&&sequence.chords.bank!=lab::ChordBank::Free;
                const bool usePadMapping=chordBank||snapshot.programs[snapshot.program].keyZones;
                const int local=usePadMapping?melodicMidiPad(channel,data1):-1;
                if(pressed&&(!chordBank||local>=0)){
                    const int note=local>=0?engine.performanceNote(local):data1;
                    const auto notes=padMode==2?lab::chordForPad(sequence,local,note):lab::MelodyNotes{note,-1,-1,-1};
                    startPadMelody(midiMelody[sourceKey],snapshot,notes,data2);
                    if(local>=0){stepTrack=snapshot.modular[selected]?selected:local;flashed[local]=GetTickCount64()+180;}
                }
                matched=true;
            }else if(!commandNoteMatched)for(int local=0;local<lab::SurfacePads;++local){const int target=padGroup*lab::SurfacePads+local;if(midiPads[target].matches(channel,data1)){dispatch({lab::SurfaceAction::PadPress,local,data2,0,pressed});matched=true;break;}}
            const int fallback=data1-36;if(!matched&&fallback>=0&&fallback<lab::SurfacePads&&midiPads[padGroup*lab::SurfacePads+fallback].note<0)dispatch({lab::SurfaceAction::PadPress,fallback,data2,0,pressed});
        }
        if(type==0x90||type==0x80){for(int target=0;target<lab::MidiCommandCount;++target){auto& binding=midiCommands[target];if(binding.kind!=lab::MidiMessageKind::Note||binding.channel!=channel||binding.number!=data1)continue;const int value=type==0x90?data2:0;bool pressed=false;if(binding.buttonMode==lab::MidiButtonMode::Toggle){if(type==0x90&&lab::midiCommandTransition(binding.buttonMode,binding.lastValue,value,pressed))dispatchMidiCommand(target,true);}else if(lab::midiCommandTransition(binding.buttonMode,binding.lastValue,value,pressed))dispatchMidiCommand(target,pressed);binding.lastValue=value;}}
        if(type==0xb0){
            auto& turn=midiCommands[int(lab::MidiCommandTarget::Turn)];const bool turnMatched=turn.kind==lab::MidiMessageKind::ControlChange&&turn.channel==channel&&turn.number==data1;
            if(turnMatched){const int delta=lab::midiEncoderDelta(turn.mode,turn.lastValue,data2);turn.lastValue=data2;if(delta)dispatch({lab::SurfaceAction::CenterTurn,0,delta});}
            else for(int target=0;target<lab::MidiCommandCount;++target){if(target==int(lab::MidiCommandTarget::Turn))continue;auto& binding=midiCommands[target];if(binding.kind!=lab::MidiMessageKind::ControlChange||binding.channel!=channel||binding.number!=data1)continue;bool pressed=false;if(lab::midiCommandTransition(binding.buttonMode,binding.lastValue,data2,pressed))dispatchMidiCommand(target,binding.buttonMode==lab::MidiButtonMode::Toggle?true:pressed);binding.lastValue=data2;}
            // Do not let a learned Q-Link or a stale directional binding execute
            // a second action from the same physical encoder tick.
            if(turnMatched)return;
        }
        if(type!=0xb0)return;
        for(int target=0;target<int(midiQlinks.size());++target){
            auto& binding=midiQlinks[target];if(binding.channel!=channel||binding.cc!=data1)continue;
            const int bank=target/8,logical=target%8,display=logical/4,knob=logical%4;
            if(surface.displays[display].module==lab::DisplayModule::Mixer&&mixerBank!=bank)showSurfaceMixer(bank);
            else if(surface.displays[display].module==lab::DisplayModule::PadMixer&&padMixerBank!=bank)showSurfacePadMixer(bank);
            const int delta=lab::midiEncoderDelta(binding.mode,binding.lastValue,data2);
            binding.lastValue=data2;
            if(delta){
                const int amount=binding.mode==lab::MidiCcMode::Absolute?(delta>0?1:-1):delta;
                dispatch({lab::SurfaceAction::QLinkTurn,knob,amount,display});
            }
        }
    }
    void midiMenu(){HMENU menu=CreatePopupMenu();AppendMenuW(menu,MF_STRING|(midiId<0?MF_CHECKED:0),500,L"Désactiver toutes les entrées");for(UINT i=0;i<midiInGetNumDevs();++i){bool active=false;for(const auto& port:midiPorts)active=active||(port.handle&&port.deviceId==int(i));AppendMenuW(menu,MF_STRING|(active?MF_CHECKED:0),501+i,midiDeviceName(i).c_str());}POINT p;GetCursorPos(&p);int choice=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,p.x,p.y,0,window,nullptr);DestroyMenu(menu);if(!choice)return;if(choice>500){const UINT id=UINT(choice-501);auto name=midiDeviceName(id),lower=name;std::transform(lower.begin(),lower.end(),lower.begin(),[](wchar_t c){return wchar_t(std::towlower(c));});const auto role=lower.find(L"lpd8")!=std::wstring::npos?MidiRole::Extension:(lower.find(L"mpk mini")!=std::wstring::npos||lower.find(L"mpkmini")!=std::wstring::npos)?MidiRole::Keyboard:MidiRole::Surface;openMidiDevice(id,role,role==MidiRole::Surface);}else{closeMidi();preferredMidiDevice.clear();saveMidiDevicePreference();status=L"MIDI désactivé.";}}
    void audioMenu(){HMENU menu=CreatePopupMenu();AppendMenuW(menu,MF_STRING|(audioId==WAVE_MAPPER?MF_CHECKED:0),600,L"Sortie Windows par défaut");for(UINT i=0;i<waveOutGetNumDevs();++i){WAVEOUTCAPSW cap{};waveOutGetDevCapsW(i,&cap,sizeof(cap));AppendMenuW(menu,MF_STRING|(i==audioId?MF_CHECKED:0),601+i,cap.szPname);}POINT p;GetCursorPos(&p);int choice=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,p.x,p.y,0,window,nullptr);DestroyMenu(menu);if(choice){audioId=choice==600?WAVE_MAPPER:UINT(choice-601);audio.start(audioId);status=L"Changement de sortie audio...";}}
    std::filesystem::path chooseMidiProfile(){std::vector<wchar_t> name(32768,0);OPENFILENAMEW dialog{};dialog.lStructSize=sizeof(dialog);dialog.hwndOwner=window;dialog.lpstrFile=name.data();dialog.nMaxFile=DWORD(name.size());dialog.lpstrFilter=L"Profil MIDI (*.kickmidi)\0*.kickmidi\0Tous les fichiers\0*.*\0\0";dialog.lpstrDefExt=L"kickmidi";dialog.Flags=OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|OFN_FILEMUSTEXIST;return GetOpenFileNameW(&dialog)?std::filesystem::path(name.data()):std::filesystem::path();}
    void importMidiProfile(){const auto source=chooseMidiProfile();if(source.empty())return;if(!loadMidiProfileFile(source)){MessageBoxW(window,L"Ce fichier n'est pas un profil KICKMIDI valide (versions 1 à 7).",L"Importer le profil MIDI",MB_OK|MB_ICONINFORMATION);return;}const bool saved=saveMidiProfile();status=L"Profil MIDI importé : "+source.filename().wstring()+(saved?L" · conservé pour les prochains lancements.":L" · chargé, mais copie permanente impossible.");}
    bool saveAppearance(){
        std::error_code error;
        std::filesystem::create_directories(appearanceDirectory,error);
        if(error)return false;
        std::ofstream file(appearanceSettings,std::ios::trunc);
        if(!file)return false;
        file<<"LABSONETHEME 1\n";
        const auto writeColor=[&](const char* key,COLORREF color){
            file<<key<<' '<<int(GetRValue(color))<<' '<<int(GetGValue(color))<<' '<<int(GetBValue(color))<<'\n';
        };
        writeColor("background",themeBackground);
        writeColor("buttons",themeButtons);
        writeColor("pads",themePads);
        return bool(file);
    }
    void loadAppearance(){
        std::ifstream file(appearanceSettings);
        std::string signature;
        int version=0;
        if(!(file>>signature>>version)||signature!="LABSONETHEME"||version!=1)return;
        std::string key;
        int r=0,g=0,b=0;
        while(file>>key>>r>>g>>b){
            const auto color=RGB(std::clamp(r,0,255),std::clamp(g,0,255),std::clamp(b,0,255));
            if(key=="background")themeBackground=color;
            else if(key=="buttons")themeButtons=color;
            else if(key=="pads")themePads=color;
        }
    }
    bool chooseAppearanceColor(COLORREF& color){
        static COLORREF custom[16]={};
        CHOOSECOLORW dialog{};
        dialog.lStructSize=sizeof(dialog);dialog.hwndOwner=window;dialog.rgbResult=color;
        dialog.lpCustColors=custom;dialog.Flags=CC_FULLOPEN|CC_RGBINIT;
        if(!ChooseColorW(&dialog))return false;
        color=dialog.rgbResult;
        saveAppearance();
        return true;
    }
    void appearanceMenu(){
        HMENU menu=CreatePopupMenu();
        AppendMenuW(menu,MF_STRING,922,L"Couleur du fond uni…");
        AppendMenuW(menu,MF_STRING,923,L"Couleur des boutons…");
        AppendMenuW(menu,MF_STRING,924,L"Couleur des pads au repos…");
        AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
        AppendMenuW(menu,MF_STRING,925,L"Rétablir la palette LABS ONE");
        POINT point{};
        GetCursorPos(&point);
        const int command=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,point.x,point.y,0,window,nullptr);
        DestroyMenu(menu);
        switch(command){
        case 922:chooseAppearanceColor(themeBackground);break;
        case 923:chooseAppearanceColor(themeButtons);break;
        case 924:chooseAppearanceColor(themePads);break;
        case 925:
            themeBackground=bg;
            themeButtons=metal;
            themePads=rowLight;
            saveAppearance();
            status=L"Palette LABS ONE rétablie.";
            break;
        }
        if(command)InvalidateRect(window,nullptr,FALSE);
    }
    HMENU preferencesMenu(){
        HMENU menu=CreatePopupMenu();
        AppendMenuW(menu,MF_STRING,900,L"Sortie audio Windows…");
        AppendMenuW(menu,MF_STRING,906,L"Apparence…");
        AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
        AppendMenuW(menu,MF_STRING,927,L"Choisir le dossier de bibliothèque…");
        AppendMenuW(menu,MF_STRING,928,L"Rescanner la bibliothèque");
        return menu;
    }
    HMENU midiSettingsMenu(){
        HMENU menu=CreatePopupMenu();
        AppendMenuW(menu,MF_STRING,901,L"Entrées MIDI et contrôleurs…");
        AppendMenuW(menu,MF_STRING,929,L"Affectations MIDI");
        AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
        AppendMenuW(menu,MF_STRING,902,L"Sauvegarder les profils MIDI");
        AppendMenuW(menu,MF_STRING,903,L"Ouvrir le dossier des profils MIDI");
        AppendMenuW(menu,MF_STRING,904,L"Importer un profil MIDI…");
        AppendMenuW(menu,MF_STRING,905,L"Ouvrir la sauvegarde AppData");
        return menu;
    }
    void showPopup(HMENU menu){
        POINT point{};
        GetCursorPos(&point);
        const int command=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,point.x,point.y,0,window,nullptr);
        DestroyMenu(menu);
        menuCommand(command);
    }
    void settingsMenu(){
        auto menu=preferencesMenu();
        AppendMenuW(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(midiSettingsMenu()),L"MIDI");
        showPopup(menu);
    }
    void settingsCommand(int choice){
        if(choice==900)audioMenu();else if(choice==901)midiMenu();else if(choice==906)appearanceMenu();else if(choice==902){const bool maschineSaved=saveMidiProfile(),lpdSaved=saveLpdProfile();status=maschineSaved&&lpdSaved?L"Profils Maschine+ et LPD8 sauvegardés dans le dossier portable.":L"Échec de sauvegarde d'un profil MIDI.";}else if(choice==903)ShellExecuteW(window,L"open",portableMidiProfile.parent_path().c_str(),nullptr,nullptr,SW_SHOWNORMAL);else if(choice==904)importMidiProfile();else if(choice==905)ShellExecuteW(window,L"open",midiProfile.parent_path().c_str(),nullptr,nullptr,SW_SHOWNORMAL);
        else if(choice==927){
            const auto directory=chooseLibraryFolder(L"Choisis ta bibliothèque de samples et de loops",library);
            if(!directory.empty())changeSampleLibrary(directory);
        }
        else if(choice==928)rescanSampleLibrary(surface.focusedDisplay);
        else if(choice==929)showSurfaceMidiControl(surface.focusedDisplay);
    }
    std::wstring choose(bool save,bool project,const std::filesystem::path& initial={},const std::wstring& suggested={}){std::vector<wchar_t> name(32768,0);if(!suggested.empty())std::copy_n(suggested.c_str(),std::min(suggested.size(),name.size()-1),name.data());auto initialText=initial.wstring();OPENFILENAMEW dialog{};dialog.lStructSize=sizeof(dialog);dialog.hwndOwner=window;dialog.lpstrFile=name.data();dialog.nMaxFile=DWORD(name.size());dialog.lpstrFilter=project?L"Projet LABS ONE (*.kicklab)\0*.kicklab\0\0":L"Audio WAV (*.wav)\0*.wav\0\0";dialog.lpstrDefExt=project?L"kicklab":L"wav";dialog.lpstrInitialDir=initialText.empty()?nullptr:initialText.c_str();dialog.Flags=OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);if(save?GetSaveFileNameW(&dialog):GetOpenFileNameW(&dialog))return name.data();return {};}
    std::filesystem::path chooseKit(bool save,const std::wstring& suggested={}){std::vector<wchar_t> name(32768,0);if(!suggested.empty())std::copy_n(suggested.c_str(),std::min(suggested.size(),name.size()-1),name.data());const auto initial=(kitLibrary/L"User").wstring();OPENFILENAMEW dialog{};dialog.lStructSize=sizeof(dialog);dialog.hwndOwner=window;dialog.lpstrFile=name.data();dialog.nMaxFile=DWORD(name.size());dialog.lpstrFilter=L"Kit de pads KICK (*.kickkit)\0*.kickkit\0\0";dialog.lpstrDefExt=L"kickkit";dialog.lpstrInitialDir=initial.c_str();dialog.Flags=OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);return (save?GetSaveFileNameW(&dialog):GetOpenFileNameW(&dialog))?std::filesystem::path(name.data()):std::filesystem::path();}
    void load(const std::wstring& path){if(path.empty())return;std::string error;if(engine.load(selected,utf8(path),error)){markProjectDirty();
        if(surface.displays[0].module==lab::DisplayModule::Tone&&surface.displays[0].pad==selected){padMode=0;showSurfaceTone();}
        status=L"WAV chargé sur le pad "+padName(selected)+L". Conversion à 48 kHz si nécessaire.";
        engine.trigger(selected);}else MessageBoxW(window,wide(error).c_str(),L"Chargement WAV",MB_OK|MB_ICONINFORMATION);}
    void clearPadSound(){
        if(!engine.deleteProgramPad(selected,true)){
            status=L"Le pad "+padName(selected)+L" est déjà vide.";
            return;
        }
        markProjectDirty();
        status=L"Pad "+padName(selected)+L" vidé · pas et réglages conservés.";
    }
    void sampleMenu(){
        HMENU menu=CreatePopupMenu();
        AppendMenuW(menu,MF_STRING,700,L"Factory Sample Library");
        AppendMenuW(menu,MF_STRING,701,L"Importer depuis l’ordinateur");
        AppendMenuW(menu,MF_STRING,702,L"Ouvrir le dossier de la bibliothèque");
        AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
        AppendMenuW(menu,MF_STRING,703,(L"Effacer le son du pad "+padName(selected)).c_str());
        showPopup(menu);
    }

    void updateProjectTitle(){if(!window)return;const auto name=currentProject.empty()?L"Nouveau projet":currentProject.filename().wstring();SetWindowTextW(window,(L"LABS ONE — "+name+(projectDirty?L" *":L"")).c_str());}
    void markProjectDirty(){if(!projectDirty){projectDirty=true;updateProjectTitle();}}
    bool saveProjectAs(){
        const auto suggested=currentProject.empty()?L"Nouveau-projet.kicklab":currentProject.filename().wstring();auto p=choose(true,true,currentProject.parent_path(),suggested);if(p.empty())return false;
        std::string error;if(!engine.save(utf8(p),error)){MessageBoxW(window,wide(error).c_str(),L"Enregistrer le projet LABS ONE",MB_OK|MB_ICONINFORMATION);return false;}
        currentProject=p;projectDirty=false;updateProjectTitle();status=L"Projet enregistré : "+currentProject.filename().wstring();return true;
    }
    bool saveProject(bool forceAs=false){
        if(forceAs||currentProject.empty())return saveProjectAs();std::string error;if(!engine.save(currentProject.u8string(),error)){MessageBoxW(window,wide(error).c_str(),L"Enregistrer le projet LABS ONE",MB_OK|MB_ICONINFORMATION);return false;}
        projectDirty=false;updateProjectTitle();status=L"Projet enregistré : "+currentProject.filename().wstring();return true;
    }
    bool confirmDiscard(){
        if(!projectDirty)return true;const int answer=MessageBoxW(window,L"Le projet contient des modifications non enregistrées.\n\nOui : enregistrer avant de continuer\nNon : abandonner les modifications\nAnnuler : rester dans le projet",L"Projet KICK modifié",MB_YESNOCANCEL|MB_ICONWARNING);
        if(answer==IDCANCEL)return false;if(answer==IDYES)return saveProject(false);return true;
    }
    void resetProjectUi(){
        performanceTrack=0;trackMixer=false;
        arpPreset=arpStep=0;arpHold=false;arpLastPad=-1;arpLastChord=lab::NoMelodyNotes;
        waveInput.stop(window);waveInput.clear();engine.cancelLoopCapture();looperBars=1;looperReverse=false;
        surface=lab::SurfaceState{};selected=tab=padGroup=stepTrack=eventStep=listEditRow=mixerBank=mixerParameter=padMixerBank=padMixerParameter=sequencerBar=0;colorSelection=3;colorAllPads=false;duplicateSourceSequence=-1;padMode=0;
        selectLatch=soloLatch=muteLatch=recordArmed=automationWrite=sequencerView=stepFollow=false;lastTonePitch={};editStepPitch=stepDetails=false;songChoice=songSelected=programSelected=0;songRepeats=1;
        editSourcePad=0;editDestinationPad=1;editPadRole=0;eraseSequence=eraseTrack=eraseStartStep=0;eraseEndStep=15;copiedBarSequence=copiedBar=copiedPattern=copiedPad=copiedPadProgram=copiedKitProgram=-1;
        selectedInsert=editorInsertPage=editorDrag=0;surfaceDragDisplay=surfaceDragKnob=-1;surfaceDragStartY=surfaceDragLastStep=0;
        midiLearnTarget=midiLearnPad=midiLearnCommand=lpdLearnPad=lpdLearnKnob=-1;lastEffectPad=lastEffectSlot=lastEffectParameter=-1;
        fixedVelocity=0;macroDrag=-1;selectedMacro=0;
        midiMelody.clear();computerMelody={};mouseMelody={};
        flashed.fill(0);mouseX=mouseY=-1;paintSnapshotDirty=true;
    }
    void newProject(){
        if(!confirmDiscard())return;audio.stop();engine.resetProject();resetProjectUi();currentProject.clear();projectDirty=false;audio.start(audioId);updateProjectTitle();status=L"Nouveau projet vide — la bibliothèque samples et le profil MIDI sont conservés.";
    }
    void openProject(){
        if(!confirmDiscard())return;auto p=choose(false,true,currentProject.parent_path());if(p.empty())return;engine.stopPreview();std::string error;if(!engine.open(utf8(p),error,library.u8string())){MessageBoxW(window,wide(error).c_str(),L"Ouvrir le projet LABS ONE",MB_OK|MB_ICONINFORMATION);return;}
        resetProjectUi();currentProject=p;projectDirty=false;auto snapshot=engine.snapshot();padGroup=snapshot.group;programSelected=snapshot.program;sequencerBar=snapshot.viewBar;const auto& sequence=snapshot.sequences[snapshot.sequence];padMode=sequence.mode==lab::PerformanceMode::Drum?0:sequence.chords.bank==lab::ChordBank::Free?1:2;selectTrack(snapshot.selectedTrack);updateProjectTitle();status=L"Projet chargé proprement : "+currentProject.filename().wstring()+L" · presse STEP ou KICK pour reprendre l'édition.";
    }
    void clearCurrentPattern(){if(MessageBoxW(window,L"Effacer toutes les notes du pattern actuellement sélectionné ?",L"Effacer le pattern",MB_YESNO|MB_ICONWARNING)!=IDYES)return;engine.clearPattern();markProjectDirty();status=L"Pattern courant effacé. Les autres patterns et les samples sont conservés.";}
    void exportAudio(bool song,int bank,bool stems){
        const auto snapshot=engine.snapshot();
        if(song&&!snapshot.songLength){
            MessageBoxW(window,L"Ajoute au moins un bloc dans Song avant d’exporter le clip.",L"Export audio",MB_OK|MB_ICONINFORMATION);
            return;
        }
        const auto source=song?L"Clip":bank<0?L"Pattern-"+number(snapshot.sequence+1):L"Banque-"+std::wstring(1,wchar_t(L'A'+bank));
        const auto name=L"LABS-ONE-"+source;
        std::filesystem::path destination;
        if(stems){
            const auto folder=chooseLibraryFolder(L"Choisis où créer le dossier des pistes WAV",currentProject.parent_path());
            if(folder.empty())return;
            const auto stemFolder=name+L"-Stems";
            destination=folder/stemFolder;
            std::error_code error;
            for(int suffix=2;std::filesystem::exists(destination,error)&&!error;++suffix)
                destination=folder/(stemFolder+L"-"+number(suffix));
        }else{
            destination=choose(true,false,currentProject.parent_path(),name+L".wav");
            if(destination.empty())return;
        }
        status=stems?L"Export des pistes WAV…":L"Export du master WAV…";
        InvalidateRect(window,nullptr,FALSE);
        UpdateWindow(window);
        const auto previousCursor=SetCursor(LoadCursor(nullptr,IDC_WAIT));
        audio.stop();
        std::string error;
        bool exported=false;
        try{
            exported=stems?engine.exportStemsWav(destination.u8string(),error,song,bank):
                song?engine.exportSongWav(destination.u8string(),error):engine.exportSequenceWav(bank,destination.u8string(),error);
        }catch(const std::exception& exception){error=exception.what();}
        audio.start(audioId);
        SetCursor(previousCursor);
        if(!exported){
            MessageBoxW(window,wide(error).c_str(),L"Export audio",MB_OK|MB_ICONINFORMATION);
            status=L"Échec de l’export WAV.";
            return;
        }
        status=(stems?L"Pistes exportées dans ":L"Master exporté : ")+destination.filename().wstring()+L" · stéréo 48 kHz, 24 bits.";
    }
    void saveCurrentKit(){
        const auto snapshot=engine.snapshot();const std::wstring suggested=wide(snapshot.programs[snapshot.program].name)+L".kickkit";const auto destination=chooseKit(true,suggested);if(destination.empty())return;
        std::string error;if(!engine.saveKit(destination.u8string(),library.u8string(),error)){MessageBoxW(window,wide(error).c_str(),L"Sauvegarder le kit",MB_OK|MB_ICONINFORMATION);return;}
        status=L"Program sauvegardé comme kit : "+destination.filename().wstring()+L" · aucun pattern ni WAV copié.";
    }
    void loadKit(){
        const auto source=chooseKit(false);if(source.empty())return;std::string error;
        if(!engine.openKit(source.u8string(),library.u8string(),error)){MessageBoxW(window,wide(error).c_str(),L"Charger un kit",MB_OK|MB_ICONINFORMATION);return;}
        markProjectDirty();selectPad(selected);
        const auto snapshot=engine.snapshot();
        if(snapshot.programs[snapshot.program].keyZones)showSurfaceKeygroups();
        else status=L"Kit chargé dans le Program actif : "+source.filename().wstring()+L" · patterns conservés.";
    }
    void project(bool save){if(save)saveProject(false);else openProject();}
    enum MenuCommand {
        CopyPad=940,PastePad,CopyPattern,PastePattern,CopyBar,PasteBar,CopyKit,PasteKit,
        RenamePattern,RenameProgram,
        ExportMaster=1000,ExportStems=1020
    };
    void appendExportSources(HMENU menu,int command){
        AppendMenuW(menu,MF_STRING,command,L"Pattern actif…");
        AppendMenuW(menu,MF_STRING,command+1,L"Clip complet (Song)…");
        AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
        for(int bank=0;bank<lab::Groups;++bank){
            const auto label=L"Banque "+std::wstring(1,wchar_t(L'A'+bank))+L"…";
            AppendMenuW(menu,MF_STRING,command+2+bank,label.c_str());
        }
    }
    HMENU projectMenu(){
        HMENU menu=CreatePopupMenu();
        AppendMenuW(menu,MF_STRING,909,L"Nouveau projet…");
        AppendMenuW(menu,MF_STRING,910,L"Ouvrir un projet…");
        AppendMenuW(menu,MF_STRING,911,L"Enregistrer");
        AppendMenuW(menu,MF_STRING,913,L"Enregistrer sous…");
        AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
        AppendMenuW(menu,MF_STRING,916,L"Charger un kit…");
        AppendMenuW(menu,MF_STRING,917,L"Enregistrer le programme actif comme kit…");
        AppendMenuW(menu,MF_STRING,918,L"Ouvrir le dossier des kits");
        AppendMenuW(menu,MF_STRING,912,L"Ouvrir la bibliothèque de samples");
        AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
        HMENU exportMenu=CreatePopupMenu(),master=CreatePopupMenu(),stems=CreatePopupMenu();
        appendExportSources(master,ExportMaster);
        appendExportSources(stems,ExportStems);
        AppendMenuW(exportMenu,MF_POPUP,reinterpret_cast<UINT_PTR>(master),L"Master stéréo");
        AppendMenuW(exportMenu,MF_POPUP,reinterpret_cast<UINT_PTR>(stems),L"Pistes séparées (stems)");
        AppendMenuW(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(exportMenu),L"Export audio");
        return menu;
    }
    HMENU editMenu(){
        HMENU menu=CreatePopupMenu();
        AppendMenuW(menu,MF_STRING,CopyPad,L"Copier le pad sélectionné");
        AppendMenuW(menu,MF_STRING,PastePad,L"Coller sur le pad sélectionné");
        AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
        AppendMenuW(menu,MF_STRING,CopyBar,L"Copier la mesure sélectionnée");
        AppendMenuW(menu,MF_STRING,PasteBar,L"Coller dans la mesure sélectionnée");
        AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
        AppendMenuW(menu,MF_STRING,CopyPattern,L"Copier le pattern actif");
        AppendMenuW(menu,MF_STRING,PastePattern,L"Coller dans le pattern actif");
        AppendMenuW(menu,MF_STRING,RenamePattern,L"Renommer le pattern actif…");
        AppendMenuW(menu,MF_STRING,914,L"Effacer le pattern actif…");
        AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
        AppendMenuW(menu,MF_STRING,CopyKit,L"Copier le kit du programme actif");
        AppendMenuW(menu,MF_STRING,PasteKit,L"Coller le kit dans un nouveau programme");
        AppendMenuW(menu,MF_STRING,RenameProgram,L"Renommer le programme actif…");
        return menu;
    }
    HMENU createMenuBar(){
        HMENU bar=CreateMenu();
        AppendMenuW(bar,MF_POPUP|MF_RIGHTJUSTIFY,reinterpret_cast<UINT_PTR>(projectMenu()),L"&Fichier");
        AppendMenuW(bar,MF_POPUP,reinterpret_cast<UINT_PTR>(editMenu()),L"&Édition");
        AppendMenuW(bar,MF_POPUP,reinterpret_cast<UINT_PTR>(midiSettingsMenu()),L"&MIDI");
        AppendMenuW(bar,MF_POPUP,reinterpret_cast<UINT_PTR>(preferencesMenu()),L"&Préférences");
        return bar;
    }
    void fileMenu(){showPopup(projectMenu());}
    void menuCommand(int command){
        if(command>=ExportMaster&&command<ExportMaster+2+lab::Groups){
            const int source=command-ExportMaster;
            exportAudio(source==1,source-2,false);
        }else if(command>=ExportStems&&command<ExportStems+2+lab::Groups){
            const int source=command-ExportStems;
            exportAudio(source==1,source-2,true);
        }else if(command>=900&&command<=906)settingsCommand(command);
        else if(command>=927&&command<=929)settingsCommand(command);
        else switch(command){
        case 700:load(choose(false,false,library));break;
        case 701:load(choose(false,false));break;
        case 702:ShellExecuteW(window,L"open",library.c_str(),nullptr,nullptr,SW_SHOWNORMAL);break;
        case 703:clearPadSound();break;
        case 909:newProject();break;
        case 910:openProject();break;
        case 911:saveProject(false);break;
        case 912:ShellExecuteW(window,L"open",library.c_str(),nullptr,nullptr,SW_SHOWNORMAL);break;
        case 913:saveProject(true);break;
        case 914:clearCurrentPattern();break;
        case 916:loadKit();break;
        case 917:saveCurrentKit();break;
        case 918:ShellExecuteW(window,L"open",kitLibrary.c_str(),nullptr,nullptr,SW_SHOWNORMAL);break;
        case CopyBar:copyCurrentBar();break;
        case PasteBar:pasteCurrentBar();break;
        case CopyPad:case PastePad:case CopyPattern:case PastePattern:
        case CopyKit:case PasteKit:case RenamePattern:case RenameProgram:editCommand(command);break;
        default:return;
        }
        InvalidateRect(window,nullptr,FALSE);
    }
    void editCommand(int command){
        auto snapshot=engine.snapshot();
        switch(command){
        case CopyPad:case PastePad:case CopyKit:case PasteKit:
            editPadOrKit(command,snapshot);
            break;
        case CopyPattern:case PastePattern:editPatternClipboard(command==CopyPattern,snapshot);break;
        case RenamePattern:case RenameProgram:{
            const bool pattern=command==RenamePattern;
            const auto& original=pattern?snapshot.sequences[snapshot.sequence].name:snapshot.programs[snapshot.program].name;
            const auto name=chooseLibraryName(pattern?L"Renommer le pattern":L"Renommer le programme",wide(original),false);
            if(name.empty())return;
            const bool renamed=pattern?engine.renameSequence(snapshot.sequence,utf8(name)):engine.renameProgram(snapshot.program,utf8(name));
            if(renamed){markProjectDirty();status=L"Nouveau nom · "+name;}
            else MessageBoxW(window,L"Le nom est trop long.",L"Renommer",MB_OK|MB_ICONINFORMATION);
            break;
        }
        default:break;
        }
    }
    void selectPad(int p){surface.selectPad(p);selected=surface.selectedPad;stepTrack=selected;engine.selectTrack(selected);}
    std::wstring recordQuantizeName()const{return L"1/"+number(recordQuantize);}
    void toggleRecord(){
        recordArmed=!recordArmed;
        if(!recordArmed)engine.finishMelodyRecording();
        status=recordArmed?L"REC armé · quantification "+recordQuantizeName()+L" · lance PLAY puis joue les pads.":L"REC désarmé.";
    }
    void cycleRecordQuantize(){
        recordQuantize=recordQuantize==16?8:recordQuantize==8?4:16;
        status=L"Grille d'enregistrement : "+recordQuantizeName()+L".";
    }
    int inputVelocity(int velocity)const{return fixedVelocity?fixedVelocity:velocity;}
    bool melodicPadMode()const{return padMode==1||padMode==2;}
    void openNoteRepeat(){
        const auto snapshot=engine.snapshot();
        engine.setNoteRepeat(!snapshot.noteRepeat||snapshot.arpeggiator,false);
        arpHold=false;
        openPerformancePage(lab::DisplayModule::NoteRepeat);
        status=L"NOTE REPEAT · choisis 1/4, 1/8, 1/16 ou 1/32, puis maintiens un pad.";
    }
    void openFixedVelocity(){
        fixedVelocity=fixedVelocity?0:127;
        openPerformancePage(lab::DisplayModule::FixedVelocity);
    }
    bool endLiveMelody(LiveKeys& held){
        const bool released=bool(held);
        if(held.repeatPad>=0)engine.setRepeatVoice(std::exchange(held.repeatPad,-1),0,false);
        if(held.arpGeneration){
            engine.releaseArpeggioNotes(held.arpeggio,held.arpGeneration);
            held.arpGeneration=0;
        }
        for(auto& note:held.notes){
            if(!note)continue;
            auto& lane=held.liveTrack?engine.synthTrack(held.liveTrack-1):engine;
            if(lane.releaseMelody(std::exchange(note,lab::LiveMelodyNote{})))markProjectDirty();
        }
        return released;
    }
    void startLiveMelody(LiveKeys& held,int pad,const lab::MelodyNotes& notes,int rootNote,int velocity){
        endLiveMelody(held);
        held.liveTrack=performanceTrack;
        held.notes=instrumentEngine().pressMelodyNotes(pad,notes,rootNote,velocity,recordQuantize,recordArmed);
        if(std::any_of(held.notes.begin(),held.notes.end(),[](const auto& key){return key.sequence>=0;}))markProjectDirty();
    }
    void startLiveArpeggio(LiveKeys& held,int pad,const lab::MelodyNotes& notes,int velocity){
        endLiveMelody(held);
        held.arpeggio=notes;
        held.arpGeneration=engine.holdArpeggioNotes(pad,notes,velocity);
        arpLastChord=notes;
        arpLastPad=pad;
    }
    void startPadMelody(LiveKeys& held,const lab::Snapshot& snapshot,const lab::MelodyNotes& notes,int velocity){
        const auto& sequence=snapshot.sequences[snapshot.sequence];
        if(notes.front()<0)return;
        const int pad=snapshot.modular[selected]?selected:sequence.sourcePad;
        if(snapshot.modular[pad])lastTonePitch[pad]=notes.front();
        velocity=inputVelocity(velocity);
        if(snapshot.arpeggiator){
            startLiveArpeggio(held,pad,notes,velocity);
        }else startLiveMelody(held,pad,notes,sequence.rootNote,velocity);
    }
    int melodicMidiPad(int channel,int note)const{
        const auto begin=midiPads.begin()+padGroup*lab::SurfacePads,end=begin+lab::SurfacePads;
        const auto mapped=std::find_if(begin,end,[&](const auto& pad){return pad.matches(channel,note);});
        if(mapped!=end)return int(mapped-begin);
        const int fallback=note-36;
        return fallback>=0&&fallback<lab::SurfacePads&&begin[fallback].note<0?fallback:-1;
    }
    void play(int p,int velocity=127,LiveKeys* held=nullptr){
        p=std::clamp(p,0,lab::Pads-1);const auto module=surface.displays[surface.focusedDisplay].module;auto snapshot=engine.snapshot();
        if(module==lab::DisplayModule::NextSequence){engine.queueSequence(p);status=snapshot.playing?L"Next Sequence en attente : "+number(p+1):L"Séquence sélectionnée : "+number(p+1);flashed[p]=GetTickCount64()+180;return;}
        if(module==lab::DisplayModule::Song){songChoice=p;status=L"Song : séquence "+number(p+1)+L" prête à être ajoutée.";flashed[p]=GetTickCount64()+180;return;}
        if(performanceTrack){
            auto& lane=instrumentEngine();
            const auto view=lane.snapshot();
            const auto notes=padMode==2?lab::chordForPad(view.sequences[view.sequence],p):
                lab::MelodyNotes{lane.performanceNote(p),-1,-1,-1};
            LiveKeys tap;
            startLiveMelody(held?*held:tap,0,notes,60,inputVelocity(velocity));
            if(!held)endLiveMelody(tap);
            flashed[p]=GetTickCount64()+180;
            return;
        }
        const auto& sequence=snapshot.sequences[snapshot.sequence];
        if((padMode==1||padMode==2)&&(sequence.mode!=lab::PerformanceMode::Drum||snapshot.modular[selected])){
            stepTrack=snapshot.modular[selected]?selected:p;
            const auto notes=padMode==2?lab::chordForPad(sequence,p):lab::MelodyNotes{snapshot.modular[selected]&&sequence.mode==lab::PerformanceMode::Drum?std::min(127,sequence.rootNote+p):engine.performanceNote(p),-1,-1,-1};
            LiveKeys tap;
            startPadMelody(held?*held:tap,snapshot,notes,velocity);
            if(!held)endLiveMelody(tap);
            flashed[p]=GetTickCount64()+180;
            return;
        }
        velocity=inputVelocity(velocity);
        if(snapshot.noteRepeat&&!snapshot.arpeggiator){
            selectPad(p);
            if(held){endLiveMelody(*held);held->repeatPad=p;engine.setRepeatVoice(p,0,true,velocity);}
            else engine.triggerVelocity(p,0,velocity);
            if(recordArmed&&engine.recordHit(p,-1,recordQuantize,velocity))markProjectDirty();
            flashed[p]=GetTickCount64()+180;
            return;
        }
        selectPad(p);engine.triggerVelocity(selected,0,velocity);if(recordArmed&&engine.recordHit(selected,-1,recordQuantize,velocity))markProjectDirty();flashed[selected]=GetTickCount64()+130;
    }
    void releasePad(int p){
        const auto module=surface.displays[surface.focusedDisplay].module;
        if(module==lab::DisplayModule::NextSequence||module==lab::DisplayModule::Song)return;
        const auto snapshot=engine.snapshot();
        if(snapshot.arpeggiator)return; // The original pitches were released by endLiveMelody.
        if(snapshot.noteRepeat)engine.setRepeatVoice(p,0,false);
        else if(snapshot.sequences[snapshot.sequence].mode!=lab::PerformanceMode::Drum)engine.releasePerformancePad(p);
        else engine.release(p);
    }
    void dispatch(const lab::SurfaceEvent& event,LiveKeys* mouseInput=nullptr){
        LiveKeys* held=nullptr;
        if(event.action==lab::SurfaceAction::PadPress&&event.index>=0&&event.index<lab::SurfacePads){
            held=mouseInput?mouseInput:&computerMelody[event.index];
            if(!event.pressed&&endLiveMelody(*held))return;
        }
        if(tab==1&&event.action==lab::SurfaceAction::PadPress&&event.index>=0&&event.index<lab::SurfacePads){
            if(event.pressed){
                selectPad(event.index);
                engine.triggerVelocity(event.index,0,inputVelocity(event.value>0?event.value:127));
            }else{
                engine.release(event.index);
            }
            return;
        }
        switch(event.action){
        case lab::SurfaceAction::PadPress:{if(event.index>=0&&event.index<lab::SurfacePads){const auto module=surface.displays[surface.focusedDisplay].module;if(event.pressed&&module==lab::DisplayModule::EditOperations){selectEditOperationPad(event.index);}else if(event.pressed&&module==lab::DisplayModule::Events){eventStep=event.index;auto& binding=surface.displays[surface.focusedDisplay];binding.slot=eventStep;binding.pad=stepTrack;status=L"Events — step "+number(eventStep+1)+L" sélectionné ; P1 vélocité, P2 probabilité, P3 ratchet, P4 longueur.";}else if(event.pressed&&module==lab::DisplayModule::ColorEditor){applySurfaceColor(event.index);}else if(event.pressed&&module==lab::DisplayModule::ListEdit){selectListEditTrack(event.index);}else if(event.pressed&&module==lab::DisplayModule::PadMute){selectPad(event.index);toggleProgramPadMute(event.index);}else if(event.pressed&&module==lab::DisplayModule::PadMixer){selectPad(event.index);status=L"Pad Mixer — pad "+padName(event.index)+L" sélectionné.";}else if(event.pressed&&module==lab::DisplayModule::TrackMute){selectTrack(event.index);if(surface.shift)toggleTrackSolo(event.index);else toggleTrackMute(event.index);}else if(event.pressed&&soloLatch){selectTrack(event.index);toggleTrackSolo(event.index);status=L"Solo piste "+number(event.index+1)+L" basculé.";}else if(event.pressed&&muteLatch){selectTrack(event.index);toggleTrackMute(event.index);status=L"Mute piste "+number(event.index+1)+L" basculé.";}else if(padMode==3){if(event.pressed&&(selectLatch||surface.shift)){selectTrack(event.index);const auto snapshot=engine.snapshot();if(usePadRows(snapshot))selectPad(event.index);if(selectLatch)selectLatch=false;status=L"Step — piste "+number(stepTrack+1)+L" sélectionnée.";}else if(event.pressed){eventStep=event.index;dispatch({lab::SurfaceAction::StepToggle,stepTrack,event.index});}}else if(event.pressed)play(event.index,event.value>0?event.value:127,held);else releasePad(event.index);}}break;
        case lab::SurfaceAction::StepToggle:
            if(event.index>=0&&event.index<lab::SurfacePads&&event.value>=0&&event.value<lab::SurfaceSteps){
                const auto snapshot=engine.snapshot();
                if(usePadRows(snapshot)){
                    selectPad(event.index);
                    engine.togglePadStep(event.index,snapshot.viewBar*lab::Steps+event.value,padEntryPitch(snapshot,event.index));
                }else engine.toggle(event.index,event.value);
                markProjectDirty();
            }
            break;
        case lab::SurfaceAction::PlayPause:{auto s=engine.snapshot();engine.setPlaying(!s.playing);break;}
        case lab::SurfaceAction::Stop:{
            engine.stop();recordArmed=false;arpHold=false;
            const auto capture=engine.loopCaptureInfo().state;
            if(capture==lab::LoopCaptureState::Armed||capture==lab::LoopCaptureState::Recording)
                engine.cancelLoopCapture();
            if(waveInput.recording())waveInput.stop(window);
            break;
        }
        case lab::SurfaceAction::TempoDelta:engine.setTempo(engine.snapshot().tempo+event.value);markProjectDirty();break;
        case lab::SurfaceAction::CenterTurn:if(tab==0)turnSurfaceMenu(event.value);break;
        case lab::SurfaceAction::CenterPush:if(tab==0)activateSurfaceMenu();break;
        case lab::SurfaceAction::CenterUp:if(tab==0)moveSurfaceMenu(0,-1);break;
        case lab::SurfaceAction::CenterDown:if(tab==0)moveSurfaceMenu(0,1);break;
        case lab::SurfaceAction::CenterLeft:if(tab==0)moveSurfaceMenu(-1,0);break;
        case lab::SurfaceAction::CenterRight:if(tab==0)moveSurfaceMenu(1,0);break;
        case lab::SurfaceAction::QLinkTurn:if(tab==0){const auto module=surface.displays[std::clamp(event.display,0,lab::SurfaceDisplays-1)].module;turnSurfaceQLink(event.display,event.index,event.value);if(module!=lab::DisplayModule::EditOperations)markProjectDirty();}break;
        case lab::SurfaceAction::QLinkSet:if(tab==0){const auto module=surface.displays[std::clamp(event.display,0,lab::SurfaceDisplays-1)].module;setSurfaceQLink(event.display,event.index,event.value/127.);if(module!=lab::DisplayModule::EditOperations)markProjectDirty();}break;
        case lab::SurfaceAction::FocusNext:if(tab==0)surface.focusDisplay(1-surface.focusedDisplay);break;
        case lab::SurfaceAction::PagePrevious:if(tab==0){if(surface.displays[0].module==lab::DisplayModule::Mixer||surface.displays[1].module==lab::DisplayModule::Mixer)showSurfaceMixer(0);else if(surface.displays[0].module==lab::DisplayModule::PadMixer||surface.displays[1].module==lab::DisplayModule::PadMixer)showSurfacePadMixer(0);else surface.focusDisplay(0);}break;
        case lab::SurfaceAction::PageNext:if(tab==0){if(surface.displays[0].module==lab::DisplayModule::Mixer||surface.displays[1].module==lab::DisplayModule::Mixer)showSurfaceMixer(1);else if(surface.displays[0].module==lab::DisplayModule::PadMixer||surface.displays[1].module==lab::DisplayModule::PadMixer)showSurfacePadMixer(1);else surface.focusDisplay(1);}break;
        case lab::SurfaceAction::Shift:surface.shift=event.pressed;break;
        case lab::SurfaceAction::Back:if(tab==0)closeSurfaceModule();break;
        default:break;
        }
    }
    void key(WPARAM key,LPARAM flags){if(flags&(1u<<30))return;if(tab==0){
        if(key==VK_F5&&toneChoice==0&&surface.displays[1].module==lab::DisplayModule::TonePicker){
            scanModularPresets();
            status=L"Presets Modular · "+number(int(modularPresetFiles.size()))+L" fichier(s).";
            return;
        }
        if(key==VK_F5&&surface.displays[surface.focusedDisplay].module==lab::DisplayModule::Browser){
            rescanSampleLibrary(surface.focusedDisplay);
            return;
        }
if(surface.displays[surface.focusedDisplay].module==lab::DisplayModule::Tone){
        const bool shift=(GetKeyState(VK_SHIFT)&0x8000)!=0;
        if(key==VK_PRIOR||key==VK_NEXT){
            selectToneSlot(surface.displays[surface.focusedDisplay].slot+(key==VK_NEXT?1:-1),shift);
            InvalidateRect(window,nullptr,FALSE);return;
        }
        if(shift&&key==VK_RETURN){toneAction(1,1);InvalidateRect(window,nullptr,FALSE);return;}
        if(key==VK_F2||key==VK_F3||key==VK_F4){
            toneAction(0,key==VK_F2?0:key==VK_F3?1:2);
            InvalidateRect(window,nullptr,FALSE);return;
        }
    }if((sequencerView||(padMode==3&&surface.focusedDisplay==0&&surface.displays[0].module==lab::DisplayModule::Sequencer))&&(key==VK_LEFT||key==VK_RIGHT)){const auto snapshot=engine.snapshot();const int bar=std::clamp(snapshot.viewBar+(key==VK_RIGHT?1:-1),0,snapshot.sequences[snapshot.sequence].bars-1);engine.setViewBar(bar);sequencerBar=bar;}else if(key==VK_UP)dispatch({lab::SurfaceAction::CenterUp});else if(key==VK_DOWN)dispatch({lab::SurfaceAction::CenterDown});else if(key==VK_LEFT)dispatch({lab::SurfaceAction::CenterLeft});else if(key==VK_RIGHT)dispatch({lab::SurfaceAction::CenterRight});else if(key==VK_RETURN)dispatch({lab::SurfaceAction::CenterPush});else if(key==VK_TAB)dispatch({lab::SurfaceAction::FocusNext});else if(key==VK_PRIOR)dispatch({lab::SurfaceAction::PagePrevious});else if(key==VK_NEXT)dispatch({lab::SurfaceAction::PageNext});else if(key==VK_ESCAPE)dispatch({lab::SurfaceAction::Back});else if(key==VK_SPACE)dispatch({lab::SurfaceAction::PlayPause});else for(int p=0;p<16;++p)if(key==WPARAM(keys[p])){dispatch({lab::SurfaceAction::PadPress,p});break;}}else{if(key==VK_SPACE)dispatch({lab::SurfaceAction::PlayPause});else if(key==VK_ESCAPE){tab=0;status=L"Retour à la surface principale.";}else for(int p=0;p<16;++p)if(key==WPARAM(keys[p])){dispatch({lab::SurfaceAction::PadPress,p});break;}}InvalidateRect(window,nullptr,FALSE);}
    Box padBox(int p)const{return {782+(p%4)*116,466+(3-p/4)*92,108,84};}
    #include "editor_ui.inc"
    #include "surface_ui.inc"
    #include "library_ui.inc"
    void click(int x,int y,bool right){
        if(brandHomeBox().contains(x,y)){tab=0;showSurfaceHome();return;}
        if(tab==1&&Box{1414,16,158,34}.contains(x,y)){tab=0;status=L"Retour à la surface principale.";return;}
        if(tab==1){editorClick(x,y,right);return;}
        if(maschineClick(x,y,right))return;
        if(surfaceClick(x,y,right))return;
    }
    void doubleClick(int x,int y){
        if(tab==0)surfaceBrowserDoubleClick(x,y);
    }
    void smokeClick(int designX,int designY){
        const int clientX=std::clamp(designX*std::max(1,width)/DesignWidth,0,std::max(0,width-1));
        const int clientY=std::clamp(designY*std::max(1,height)/DesignHeight,0,std::max(0,height-1));
        PostMessageW(window,WM_LBUTTONDOWN,0,MAKELPARAM(clientX,clientY));
    }
    void smokeDoubleClick(int designX,int designY){
        const int clientX=std::clamp(designX*std::max(1,width)/DesignWidth,0,std::max(0,width-1));
        const int clientY=std::clamp(designY*std::max(1,height)/DesignHeight,0,std::max(0,height-1));
        PostMessageW(window,WM_LBUTTONDBLCLK,MK_LBUTTON,MAKELPARAM(clientX,clientY));
    }
    static constexpr int InteractionSmokeSteps=40;
    void smokeTestMidiAutomation(){
        using T=lab::MidiCommandTarget;
        const auto savedCommands=midiCommands;
        const auto savedQlinks=midiQlinks;
        const auto savedCount=midiMessageCount;
        const auto savedPacked=midiLastPacked;
        midiCommands={};
        midiQlinks={};
        constexpr T inactive[]={T::Volume,T::Lock,T::Mod};
        const auto sendCc=[this](unsigned cc,unsigned value){
            SendMessageW(window,MidiMessage,0xb0u|(cc<<8)|(value<<16),-1);
        };
        automationWrite=false;
        for(const auto command:inactive){
            midiCommands[int(command)]={lab::MidiMessageKind::ControlChange,0,100};
            sendCc(100,0);
            if(automationWrite||status.find(midiCommandLabels[int(command)])==std::wstring::npos)smokeFailed=true;
            sendCc(100,127);
            if(automationWrite)smokeFailed=true;
            midiCommands[int(command)]={};
        }
        midiCommands[int(T::Auto)]={lab::MidiMessageKind::ControlChange,0,101};
        sendCc(101,0);
        if(!automationWrite)smokeFailed=true;
        sendCc(101,127);
        if(automationWrite)smokeFailed=true;
        using Module=lab::DisplayModule;
        surface.focusDisplay(0);
        const auto midiButtonIs=[&](T command,Module module){
            midiCommands[int(command)]={lab::MidiMessageKind::ControlChange,0,102};
            sendCc(102,0);
            if(surface.displays[0].module!=module)smokeFailed=true;
            midiCommands[int(command)]={};
        };
        midiButtonIs(T::Channel,Module::MidiControl);
        midiButtonIs(T::Macro,Module::Macros);
        midiButtonIs(T::Scene,Module::Song);
        midiButtonIs(T::NoteRepeat,Module::NoteRepeat);
        activateSurfaceSoft(0,3,0);
        if(engine.snapshot().repeatDivision!=32||!engine.snapshot().noteRepeat)smokeFailed=true;
        engine.setNoteRepeat(false);
        engine.setRepeatDivision(16);
        midiButtonIs(T::FixedVelocity,Module::FixedVelocity);
        activateSurfaceSoft(0,2,0);
        if(inputVelocity(30)!=96)smokeFailed=true;
        fixedVelocity=0;
        midiButtonIs(T::Swing,Module::Swing);
        midiButtonIs(T::Variation,Module::Variation);
        const auto savedTarget=macroTargets[0];
        engine.stop();
        engine.selectSequence(14);
        engine.clearPattern();
        selectPad(0);
        engine.setInsertEffect(0,0,lab::InsertEffect::PurestDrive);
        macroTargets[0]={0,0,0,.5};
        automationWrite=true;
        eventStep=2;
        setMacroValue(0,.3);
        eventStep=3;
        setMacroValue(0,.7);
        const auto snapshot=engine.snapshot();
        const auto& lane=snapshot.sequences[14].effectAutomation[0];
        if(lane.pad!=0||lane.values[2]!=300||lane.values[3]!=700)smokeFailed=true;
        macroTargets[0]=savedTarget;
        automationWrite=false;
        enterStepMode();
        const auto step=surfaceStepCell(1,2);
        click(step.x+2,step.y+2,false);
        setSurfaceQLink(1,1,.5);
        if(engine.snapshot().sequences[14].drumEvents[0][2].velocity!=64)smokeFailed=true;
        engine.setInsertEffect(0,0,lab::InsertEffect::None);
        engine.clearPattern();
        engine.selectSequence(0);
        padMode=0;
        showSurfaceHome();
        midiCommands=savedCommands;
        midiQlinks=savedQlinks;
        midiMessageCount=savedCount;
        midiLastPacked=savedPacked;
    }
    void smokeTestMelodyDuration(){
        audio.stop();
        engine.stop();
        engine.selectSequence(15);
        engine.clearPattern();
        engine.setPerformanceMode(lab::PerformanceMode::Chromatic);
        engine.setMelodicSourcePad(0);
        engine.setRootNote(60);
        engine.setTempo(120);
        tab=0;padMode=1;sequencerView=false;
        showSurfaceHome();
        recordArmed=true;
        recordQuantize=16;
        engine.setPlaying(true);
        float buffer[lab::Block*2];
        const auto render=[&](int blocks){for(int i=0;i<blocks;++i)engine.render(buffer);};

        // Use the actual Windows message paths and a simulated MPK input.
        auto& port=midiPorts.back();
        const auto savedRole=port.role;
        const auto savedCount=midiMessageCount;
        const auto savedPacked=midiLastPacked;
        port.role=MidiRole::Keyboard;
        render(1);
        SendMessageW(window,MidiMessage,0x90|(60<<8)|(91<<16),port.index);
        SendMessageW(window,MidiMessage,0x90|(64<<8)|(81<<16),port.index);
        render(24);
        SendMessageW(window,MidiMessage,0x80|(64<<8),port.index);
        render(46);
        SendMessageW(window,MidiMessage,0x90|(60<<8),port.index); // zero-velocity Note Off
        port.role=savedRole;
        midiMessageCount=savedCount;
        midiLastPacked=savedPacked;

        SendMessageW(window,WM_KEYDOWN,'Z',0);
        render(47);
        SendMessageW(window,WM_KEYUP,'Z',0);

        const auto pad=padBox(2);
        const auto coordinates=MAKELPARAM((pad.x+pad.w/2)*width/DesignWidth,
                                         (pad.y+pad.h/2)*height/DesignHeight);
        SendMessageW(window,WM_LBUTTONDOWN,MK_LBUTTON,coordinates);
        render(70);
        SendMessageW(window,WM_LBUTTONUP,0,coordinates);
        const auto state=engine.snapshot();
        const auto& sequence=state.sequences[15];
        if(sequence.melody[0]!=60||sequence.melodyEvents[0].length!=3||
           sequence.melodyEvents[0].velocity!=91||
           !sequence.melodyEvent(0,64)||sequence.melodyEvent(0,64)->length!=1||
           sequence.melodyEvent(0,64)->velocity!=81||
           sequence.melody[3]!=61||sequence.melodyEvents[3].length!=2||
           sequence.melody[5]!=62||sequence.melodyEvents[5].length!=3)smokeFailed=true;
        engine.stop();
        recordArmed=false;
    }
    void smokeTestKeygroup(){
        showSurfacePrograms();
        const auto create=surfaceSoftButtonBox(1,3);
        click(create.x+create.w/2,create.y+create.h/2,false);
        auto state=engine.snapshot();
        if(!state.programs[state.program].keyZones||padMode!=1||
           surface.displays[0].module!=lab::DisplayModule::Keygroups||
           surface.displays[1].module!=lab::DisplayModule::Sample){
            smokeFailed=true;
            return;
        }
        const auto browserLoad=[&]{
            browsers[1].directory=library/L"DoubleClick";
            activateSurfaceSoft(0,1);
            activateSurfaceSoft(1,2);
            closeSurfaceModule();
        };
        browserLoad();
        dispatch({lab::SurfaceAction::QLinkSet,3,63,0});
        const auto secondZone=surfaceDisplayItemBox(0,1);
        click(secondZone.x+secondZone.w/2,secondZone.y+secondZone.h/2,false);
        if(selected!=1||surface.displays[1].pad!=1)smokeFailed=true;
        browserLoad();
        dispatch({lab::SurfaceAction::QLinkSet,1,64,0});
        dispatch({lab::SurfaceAction::QLinkSet,2,64,0});
        state=engine.snapshot();
        if(state.paths[0].empty()||state.paths[1].empty()||state.keyZones[0].high!=63||
           state.keyZones[1].root!=64||state.keyZones[1].low!=64)smokeFailed=true;

        const auto savedCommands=midiCommands;
        const auto savedPad=midiPads[padGroup*lab::SurfacePads];
        auto& port=midiPorts.back();
        const auto savedRole=port.role;
        midiCommands={};
        midiPads[padGroup*lab::SurfacePads]={0,12};
        port.role=MidiRole::Keyboard;
        recordArmed=true;
        engine.setPlaying(true);
        float buffer[lab::Block*2]{};
        engine.render(buffer);
        midiData(0x90|(12<<8)|(96<<16));
        SendMessageW(window,MidiMessage,0x90|(64<<8)|(84<<16),port.index);
        engine.render(buffer);
        state=engine.snapshot();
        if(!state.active[0]||!state.active[1]||
           !state.sequences[state.sequence].melodyEvent(0,60)||
           !state.sequences[state.sequence].melodyEvent(0,64))smokeFailed=true;
        midiData(0x80|(12<<8));
        SendMessageW(window,MidiMessage,0x80|(64<<8),port.index);
        engine.stop();
        recordArmed=false;
        port.role=savedRole;
        midiPads[padGroup*lab::SurfacePads]=savedPad;
        midiCommands=savedCommands;
    }
    void smokeTestProgression(){
        engine.stop();
        engine.clearPattern();
        showSurfaceHome();
        const auto chords=modeBox(2);
        click(chords.x+chords.w/2,chords.y+chords.h/2,false);
        if(padMode!=2||surface.displays[0].module!=lab::DisplayModule::Chords){smokeFailed=true;return;}
        const auto progression=surfaceSoftButtonBox(0,2);
        click(progression.x+progression.w/2,progression.y+progression.h/2,false);
        dispatch({lab::SurfaceAction::QLinkSet,3,127,0});
        auto state=engine.snapshot();
        const int index=state.sequence;
        if(state.sequences[index].chords.bank!=lab::ChordBank::Progressions||
           !state.sequences[index].chords.sevenths){smokeFailed=true;return;}
        const auto savedMappings=midiPads;
        const auto savedCommands=midiCommands;
        midiCommands={};
        midiPads={};
        midiPads[padGroup*lab::SurfacePads]={0,12};
        recordArmed=true;
        engine.setPlaying(true);
        float buffer[lab::Block*2]{};
        engine.render(buffer);
        midiData(0x90|(12<<8)|(93<<16));
        for(int i=0;i<47;++i)engine.render(buffer);
        midiData(0x80|(12<<8));
        SendMessageW(window,WM_KEYDOWN,'Z',0);
        engine.render(buffer);
        SendMessageW(window,WM_KEYUP,'Z',0);
        engine.stop();
        recordArmed=false;
        midiPads=savedMappings;
        midiCommands=savedCommands;
        state=engine.snapshot();
        const auto& sequence=state.sequences[index];
        for(int note:{60,64,67,71}){
            const auto* event=sequence.melodyEvent(0,note);
            if(!event||event->length!=2||event->velocity!=93)smokeFailed=true;
        }
        for(int note:{67,71,74,77})if(!sequence.melodyEvent(2,note))smokeFailed=true;
    }
    void smokeTestExternalBrowser(){
        const auto previous=browsers[0].directory;
        const auto directory=base/L"demo-kit";
        setBrowserSource(0,true,directory);
        if(!browsers[0].external||browsers[0].entries.size()!=16)smokeFailed=true;
        selectPad(3);
        loadSurfaceBrowserSelection(0);
        const auto loaded=std::filesystem::u8path(engine.snapshot().paths[3]);
        if(loaded.parent_path()!=directory||loaded.filename()!=L"01-Kick.wav")smokeFailed=true;
        moveSurfaceBrowserCategory(0,-1);
        if(browsers[0].directory!=base)smokeFailed=true;
        setBrowserSource(0,false,previous);
        if(browsers[0].external||!lab::SampleLibrary(library).contains(browsers[0].directory))smokeFailed=true;
    }
    void smokeTestLibraryManagement(){
        const auto files=lab::SampleLibrary(library);
        const auto folder=files.createFolder(library,L"Library smoke "+std::to_wstring(GetTickCount64()));
        const auto source=files.copyWave(base/L"demo-kit"/L"13-Bass-C.wav",folder);
        for(int screen=0;screen<2;++screen){
            browsers[screen].directory=folder;
            showSurfaceBrowser(screen);
        }
        loadSurfaceBrowserSelection(0);
        if(engine.snapshot().paths[selected]!=source.u8string())smokeFailed=true;
        const auto renamed=folder/L"Bass édition.wav";
        files.move(source,renamed,false);
        libraryMoved(0,source,renamed,false,true);
        if(browsers[0].entries.size()!=1||browsers[1].entries.size()!=1||
           browsers[0].entries.front().path!=renamed||browsers[1].entries.front().path!=renamed||
           engine.snapshot().paths[selected]!=renamed.u8string())smokeFailed=true;
        const auto removed=files.trashWave(renamed);
        libraryMoved(1,renamed,removed,false,false);
        if(!browsers[0].entries.empty()||!browsers[1].entries.empty()||
           engine.snapshot().paths[selected]!=removed.u8string())smokeFailed=true;
        auto restore=lab::SampleLibrary(library);
        const auto restored=restore.restoreLastWave();
        if(restored.second!=renamed){smokeFailed=true;return;}
        libraryMoved(0,restored.first,restored.second,false,true);
        if(browsers[0].entries.size()!=1||engine.snapshot().paths[selected]!=renamed.u8string())smokeFailed=true;
    }
    void smokeTestLibraryRoot(){
        const auto folder=base/(L"Échantillons test "+std::to_wstring(GetTickCount64()));
        std::filesystem::create_directories(folder/L"Loops");
        showSurfaceBrowser(0);
        showSurfaceBrowser(1);
        if(!changeSampleLibrary(folder)||readLibraryPreference()!=folder||
           browsers[0].directory!=folder||browsers[1].directory!=folder)smokeFailed=true;
        const auto before=engine.snapshot().paths;
        const auto sample=folder/L"Nouveau.wav";
        std::filesystem::copy_file(base/L"demo-kit"/L"01-Kick.wav",sample);
        rescanSampleLibrary(0);
        for(const auto& browser:browsers){
            if(browser.entries.size()!=2||browser.entries[0].path!=folder/L"Loops"||
               browser.entries[1].path!=sample)smokeFailed=true;
        }
        std::filesystem::remove(sample);
        rescanSampleLibrary(1);
        if(browsers[0].entries.size()!=1||browsers[1].entries.size()!=1||
           engine.snapshot().paths!=before)smokeFailed=true;
        if(!changeSampleLibrary(base/L"samples")||!readLibraryPreference().empty())smokeFailed=true;
        std::filesystem::remove(folder/L"Loops");
        std::filesystem::remove(folder);
        std::filesystem::remove(librarySettings);
    }
    void smokeTestTone(){
        const auto press=[this](Box box){click(box.x+box.w/2,box.y+box.h/2,false);};
        tab=0;
        selectPad(15);
        press(performanceButtonBox(1));
        if(surface.displays[0].module!=lab::DisplayModule::TonePicker)smokeFailed=true;
        const bool hadPatch=bool(engine.tonePatch(15));
        press(toneChoiceBox(0));
        if(surface.displays[0].module!=lab::DisplayModule::TonePicker||bool(engine.tonePatch(15))!=hadPatch)smokeFailed=true;
        press(toneActionBox(1,2));
        if(!engine.tonePatch(15)){smokeFailed=true;return;}
        press(surfaceSoftButtonBox(1,2));
        if(surface.displays[0].slot!=6||surface.displays[1].slot!=6)smokeFailed=true;
        press(toneActionBox(1,0));
        setSurfaceQLink(1,0,1.);
        if(engine.tonePatch(15)->slots[6].type==19)smokeFailed=true;
        key(VK_RETURN,0);
        setSurfaceQLink(0,0,.7);
        setSurfaceQLink(1,2,.4);
        press(toneActionBox(1,1));
        press(toneActionBox(1,2));
        const auto patch=engine.tonePatch(15);
        if(!patch){smokeFailed=true;return;}
        const auto& slot=patch->slots[lab::toneSlotIdentity(*patch,7)];
        if(slot.type!=19||!slot.bypass||
           std::abs(lab::modularControlRatio(slot,0,0)-.7)>.01||
           std::abs(lab::modularControlRatio(slot,0,6)-.4)>.01)smokeFailed=true;
        selectPad(14);
        press(performanceButtonBox(1));
        key(VK_DOWN,0);
        const bool beforeMs1=bool(engine.tonePatch(14));
        press(toneListBox(1,1));
        if(surface.displays[0].module!=lab::DisplayModule::TonePicker||bool(engine.tonePatch(14))!=beforeMs1)smokeFailed=true;
        key(VK_RETURN,0);
        const auto ms1=engine.tonePatch(14);
        if(!ms1||ms1->instrument!=lab::ToneInstrument::Ms1)smokeFailed=true;
        for(int page=0;page<lab::Ms1PageCount;++page){
            press(surfaceSoftButtonBox(page/4,page%4));
            if(surface.displays[0].slot!=page||surface.displays[1].slot!=page)smokeFailed=true;
            press(ms1BankBox(0,0));
            setSurfaceQLink(0,0,.4);
            press(ms1BankBox(1,1));
            setSurfaceQLink(1,3,.75);
            const auto saved=engine.tonePatch(14);
            const int choicesA=ms1Choices(page,0),choicesB=ms1Choices(page,15);
            const double a=choicesA?std::round(.4*choicesA)/choicesA:.4;
            const double b=choicesB?std::round(.75*choicesB)/choicesB:.75;
            if(!saved||saved->ms1[page][0]!=a||saved->ms1[page][15]!=b)smokeFailed=true;
        }
        press(performanceButtonBox(1));
        press(toneChoiceBox(2));
        if(!engine.tonePatch(14))smokeFailed=true;
        press(toneActionBox(1,2));
        if(engine.tonePatch(14)||!engine.tonePatch(15))smokeFailed=true;
    }
    void logSmoke(const std::string& message){
        std::ofstream log(base/L"labs-one-smoke.log",std::ios::app);
        log<<message<<'\n';
    }
    void runSmokeStep(){
        const int step=smokeStep;
        logSmoke("Starting step "+std::to_string(step));
        const bool previousFailure=smokeFailed;
        smokeFailed=false;
        try{
            advanceInteractionSmokeTest();
        }catch(const std::exception& e){
            logSmoke("Exception at step "+std::to_string(step)+": "+e.what());
            smokeFailed=true;
        }catch(...){
            logSmoke("Unknown exception at step "+std::to_string(step));
            smokeFailed=true;
        }
        if(smokeFailed)logSmoke("Failed step "+std::to_string(step));
        smokeFailed=smokeFailed||previousFailure;
    }
    void advanceInteractionSmokeTest(){
        // Exercise the real Win32 mouse route rather than merely opening the
        // window. This catches regressions in hit testing, Pad/KICK switching,
        // Step context commands, and the graphical sequencer's shared data.
        switch(smokeStep++){
        case 0:smokeClick(136,345);break;              // KICK
        case 1:smokeClick(832,436);break;              // Pad Mode
        case 2:smokeClick(832,788);break;              // pad 1
        case 3:smokeClick(1170,436);break;             // Step mode
        case 4:smokeClick(1281,647);break;             // Copy Bar context key
        case 5:smokeClick(1357,729);break;             // Track + context key
        case 6:smokeClick(1357,811);break;             // Menu context key
        case 7:smokeClick(56,345);break;              // SEQ
        case 8:smokeClick(873,525);break;              // drum step
        case 9:smokeClick(948,436);break;              // Keyboard
        case 10:smokeClick(911,97);break;              // piano roll note
        case 11:smokeClick(1535,171);break;             // pattern B
        case 12:smokeClick(136,345);break;             // KICK again
        case 13:smokeClick(948,696);break;             // another pad
        case 14:smokeClick(76,153);break;              // Browser hardware button
        case 15:smokeDoubleClick(400,141);break;       // open nested folder
        case 16:smokeDoubleClick(400,141);break;       // load nested WAV
        case 17:{const auto file=std::filesystem::u8path(engine.snapshot().paths[selected]).filename().wstring();if(file!=L"Smoke.wav")smokeFailed=true;break;}
        case 18:smokeTestMidiAutomation();break;
        case 19:smokeClick(184,153);break;             // Sampling
        case 20:smokeClick(700,300);break;             // move the start marker
        case 21:SendMessageW(window,WM_LBUTTONUP,0,0);break;
        case 22:smokeClick(300,774);break;             // Keep region
        case 23:{
            const auto sample=engine.snapshot().paths[selected];
            if(tab!=1||std::filesystem::u8path(sample).parent_path()!=library/L"Editions"||
               !engine.canUndoSampleEdit(selected))smokeFailed=true;
            smokeClick(1260,774);                      // Undo
            break;
        }
        case 24:{
            const auto sample=std::filesystem::u8path(engine.snapshot().paths[selected]);
            if(sample.filename()!=L"Smoke.wav"||engine.canUndoSampleEdit(selected))smokeFailed=true;
            break;
        }
        case 25:smokeTestMelodyDuration();break;
        case 26:smokeTestKeygroup();break;
        case 27:smokeTestProgression();break;
        case 28:smokeTestLibraryManagement();break;
        case 29:smokeTestExternalBrowser();break;
        case 30:smokeTestTone();break;
        case 31:smokeTestLibraryRoot();break;
        case 32:{
            const auto bar=GetMenu(window);
            const auto file=GetSubMenu(bar,0);
            const auto exports=GetSubMenu(file,GetMenuItemCount(file)-1);
            const auto master=GetSubMenu(exports,0),stems=GetSubMenu(exports,1);
            if(GetMenuItemCount(bar)!=4||GetMenuItemID(master,0)!=ExportMaster||
               GetMenuItemID(stems,1)!=ExportStems+1)smokeFailed=true;
            const auto before=engine.snapshot();
            SendMessageW(window,WM_COMMAND,CopyPattern,0);
            if(copiedPattern!=before.sequence)smokeFailed=true;
            const auto style=GetWindowLongPtrW(window,GWL_STYLE);
            if((style&WS_OVERLAPPEDWINDOW)!=WS_OVERLAPPEDWINDOW)smokeFailed=true;
            break;
        }
        case 33:{
            tab=0;
            engine.stop();
            engine.selectSequence(14);
            engine.clearPattern();
            engine.setSequenceBars(4);
            selectPad(0);
            openPianoRoll();
            const auto grid=pianoGrid();
            click(grid.x+5,grid.y+5,false);
            const int pitch=pianoPitch;
            setSurfaceQLink(1,0,48./63.);
            setSurfaceQLink(1,2,1.);
            pressPianoEncoder();
            movePianoCursor(16,1);
            pressPianoEncoder();
            const auto snapshot=engine.snapshot();
            const auto* note=snapshot.sequences[14].melodyEvent(16,pitch+1);
            if(!note||note->length!=49||note->fade!=49||snapshot.viewBar!=1)smokeFailed=true;
            break;
        }
        case 34:{
            tab=0;
            selectPad(5);
            lab::TonePatch patch;
            patch.slots[2]=lab::defaultModularSlot(19);
            if(!engine.setTonePatch(5,patch)){smokeFailed=true;break;}
            showSurfaceTone();
            chooseSurfaceTone();
            showModularSourceBrowser();
            const auto directory=base/L"demo-kit";
            setBrowserSource(1,true,directory);
            auto& browser=browsers[1];
            const auto sample=std::find_if(browser.entries.begin(),browser.entries.end(),[](const auto& entry){
                return entry.path.filename()==L"01-Kick.wav";
            });
            if(sample==browser.entries.end()){smokeFailed=true;break;}
            browser.selected=int(sample-browser.entries.begin());
            loadSurfaceBrowserSelection(1);
            const auto loaded=engine.tonePatch(5);
            if(!loaded||!loaded->source||loaded->slots[2].type!=19||
               surface.displays[1].module!=lab::DisplayModule::Tone)smokeFailed=true;
            const auto folder=base/L"presets"/L"test-modular";
            const auto nested=folder/L"Pack";
            std::filesystem::create_directories(nested);
            const auto preset=nested/L"Demo.ANKSCHAIN";
            {std::ofstream file(preset);file<<"<ANKS_RECIPE/>";}
            if(!saveFolderPreference(modularPresetPreference(),folder))smokeFailed=true;
            scanModularPresets();
            if(modularPresetFiles.size()!=1||modularPresetFiles.front()!=preset)smokeFailed=true;
            std::filesystem::remove(preset);
            scanModularPresets();
            if(!modularPresetFiles.empty())smokeFailed=true;
            std::filesystem::remove(modularPresetPreference());
            std::filesystem::remove(nested);
            std::filesystem::remove(folder);
            break;
        }
        case 35:{
            tab=0;
            const auto group=brandPushBox(0);
            const auto macro=brandMacroBox(0);
            if(group.y+group.h>=macro.y)smokeFailed=true;
            const auto arp=smallControlBox(2,0);
            click(arp.x+arp.w/2,arp.y+arp.h/2,false);
            if(surface.displays[0].module!=lab::DisplayModule::Arpeggiator||
               surface.displays[1].module!=lab::DisplayModule::Arpeggiator)smokeFailed=true;
            const auto pattern=arpPresetBox(1);
            click(pattern.x+2,pattern.y+2,false);
            const auto step=arpStepBox(2);
            click(step.x+2,step.y+2,true);
            setSurfaceQLink(1,2,.75);
            const auto state=engine.snapshot();
            const auto& settings=state.sequences[state.sequence].arp;
            if(!state.arpeggiator||settings.order!=lab::ArpOrder::Down||
               settings.steps[2].enabled||settings.steps[2].transpose!=12)smokeFailed=true;
            break;
        }
        case 36:{
            tab=0;
            engine.stop();
            const auto open=crossfadePanelButton();
            click(open.x+open.w/2,open.y+open.h/2,false);
            if(surface.displays[1].module!=lab::DisplayModule::Crossfade)smokeFailed=true;
            const auto mode=crossfadeModeBox(1);
            click(mode.x+2,mode.y+2,false);
            const auto bank=crossfadeBankBox(1,3);
            click(bank.x+2,bank.y+2,false);
            const auto slider=crossfadeSlider();
            click(slider.x+slider.w/2,slider.y+20,false);
            SendMessageW(window,WM_LBUTTONUP,0,0);
            auto settings=engine.snapshot().crossfade;
            if(settings.mode!=lab::CrossfadeMode::Blocks||settings.rightBlock!=3||settings.position!=.5)smokeFailed=true;
            setSurfaceQLink(1,0,.75);
            if(engine.snapshot().crossfade.position!=.75)smokeFailed=true;
            break;
        }
        case 37:{
            const auto original=midiCommands;
            auto& turn=midiCommands[int(lab::MidiCommandTarget::Turn)];
            turn.kind=lab::MidiMessageKind::ControlChange;
            turn.channel=0;turn.number=19;turn.mode=lab::MidiCcMode::AbsoluteWrap;turn.lastValue=-1;
            showSurfaceBrowser(0);
            auto& browser=browsers[0];
            browser.auditionMode=0;
            browser.entries.assign(21,BrowserEntry{});
            browser.selected=18;
            const auto tick=[&](int value){midiData(0xb0u|(19u<<8)|(unsigned(value)<<16));};
            for(int value:{126,127,0,1,2})tick(value);
            if(browser.selected!=1)smokeFailed=true;
            for(int value:{1,0,127,126})tick(value);
            if(browser.selected!=18)smokeFailed=true;
            turn.mode=lab::MidiCcMode::Relative65;
            turn.lastValue=-1;
            for(int i=0;i<500;++i)tick(65);
            if(browser.selected!=(18+500)%21)smokeFailed=true;
            for(int i=0;i<500;++i)tick(63);
            if(browser.selected!=18)smokeFailed=true;
            const auto profile=base/L"encoder-smoke.kickmidi";
            const auto device=preferredMidiDevice;
            const auto profileSource=midiProfileSource;
            preferredMidiDevice=L"Maschine Virtual";
            if(!writeMidiProfile(profile)||!loadMidiProfileFile(profile)||
               midiCommands[int(lab::MidiCommandTarget::Turn)].mode!=lab::MidiCcMode::Relative65)smokeFailed=true;
            preferredMidiDevice=device;
            midiProfileSource=profileSource;
            std::filesystem::remove(profile);
            midiCommands=original;
            refreshSurfaceBrowser(0);
            break;
        }
        case 38:{
            tab=0;
            padMode=0;
            sequencerView=false;
            selectPad(0);
            const auto brand=brandHomeBox();
            const auto pad=padBox(0);
            const auto lastPad=padBox(15);
            if(pad.x<=sideCommandBox(0).x+sideCommandBox(0).w||
               lastPad.x+lastPad.w>=futureCommandBox(0).x)smokeFailed=true;
            HDC reference=GetDC(window);
            HDC canvas=CreateCompatibleDC(reference);
            HBITMAP image=CreateCompatibleBitmap(reference,DesignWidth,DesignHeight);
            if(canvas&&image){
                const auto oldBitmap=SelectObject(canvas,image);
                const int oldWidth=std::exchange(width,DesignWidth),oldHeight=std::exchange(height,DesignHeight);
                paint(canvas);
                width=oldWidth;
                height=oldHeight;
                for(const POINT pixel:std::array<POINT,3>{{{300,485},{614,732},{550,791}}})
                    if(GetPixel(canvas,pixel.x,pixel.y)!=themeBackground)smokeFailed=true;
                if(GetPixel(canvas,brand.x+brand.w/2,brand.y+82)!=accent||
                   GetPixel(canvas,pad.x+pad.w/2,pad.y+pad.h-8)!=accent)smokeFailed=true;
                SelectObject(canvas,oldBitmap);
            }else smokeFailed=true;
            if(image)DeleteObject(image);
            if(canvas)DeleteDC(canvas);
            if(reference)ReleaseDC(window,reference);
            break;
        }
        case 39:{
            engine.stop();
            tab=0;
            const auto open=tracksButton();
            click(open.x+8,open.y+8,false);
            const auto lane=trackRow(2);
            click(lane.x+8,lane.y+8,false);
            const auto riff=trackBlock(5);
            click(riff.x+8,riff.y+8,false);
            const auto grid=pianoGrid();
            click(grid.x+5,grid.y+5,false);
            setSurfaceQLink(0,2,.75);
            const auto view=engine.synthTrack(1).snapshot();
            if(performanceTrack!=2||view.group!=5||view.sequences[5].melody[0]<0||
               !engine.synthTrack(1).tonePatch(0)||engine.busLevels()[2]!=.75)smokeFailed=true;
            const auto tone=performanceButtonBox(1);
            click(tone.x+8,tone.y+8,false);
            if(surface.displays[0].module!=lab::DisplayModule::TonePicker||!canKeepTonePatch())smokeFailed=true;
            break;
        }
        default:break;
        }
    }
    void fill(HDC dc,Box b,COLORREF c){auto r=b.rect();HBRUSH brush=CreateSolidBrush(c);FillRect(dc,&r,brush);DeleteObject(brush);}
    void round(HDC dc,Box b,COLORREF c,COLORREF edge=line){HBRUSH brush=CreateSolidBrush(c);HPEN pen=CreatePen(PS_SOLID,1,edge);auto oldB=SelectObject(dc,brush),oldP=SelectObject(dc,pen);RoundRect(dc,b.x,b.y,b.x+b.w,b.y+b.h,12,12);SelectObject(dc,oldB);SelectObject(dc,oldP);DeleteObject(brush);DeleteObject(pen);}
    void text(HDC dc,Box b,const std::wstring& str,int size=15,COLORREF c=ink,int weight=FW_NORMAL,UINT format=DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS){HFONT font=CreateFontW(-size,0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");auto old=SelectObject(dc,font);SetTextColor(dc,c);SetBkMode(dc,TRANSPARENT);auto r=b.rect();DrawTextW(dc,str.c_str(),int(str.size()),&r,format|DT_NOPREFIX);SelectObject(dc,old);DeleteObject(font);}
    void button(HDC dc,Box b,const std::wstring& name,bool on=false){round(dc,b,on?accent:themeButtons,on?accent:line);text(dc,b,name,14,on?bg:ink,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);}
    void paint(HDC dc){
        SetMapMode(dc,MM_TEXT);
        fill(dc,{0,0,width,height},themeBackground);
        SetMapMode(dc,MM_ANISOTROPIC);SetWindowExtEx(dc,DesignWidth,DesignHeight,nullptr);SetViewportExtEx(dc,width,height,nullptr);
        if(paintSnapshotDirty||!engine.refreshRuntimeSnapshot(*paintSnapshot)){
            engine.snapshotInto(*paintSnapshot);
            paintSnapshotDirty=false;
        }
        const auto& s=*paintSnapshot;
        padGroup=s.group;
        if(performanceTrack)instrumentEngine().snapshotInto(*instrumentPaint);
        if(tab==1){button(dc,{1414,16,158,34},L"Retour aux pads",true);const int editorDc=SaveDC(dc);SetWindowOrgEx(dc,-EditorOffsetX,0,nullptr);paintEditor(dc,s);RestoreDC(dc,editorDc);return;}
        paintSurface(dc,s);
        paintMaschineControls(dc,s);
        unsigned error=audio.error.load();
        if(error){text(dc,{1384,542,172,72},L"Audio indisponible — ouvre MASTER et choisis une autre sortie.",9,carmine,FW_SEMIBOLD,DT_LEFT|DT_TOP|DT_WORDBREAK|DT_END_ELLIPSIS);}
    }
    void paintInfo(HDC dc){
        round(dc,{28,108,1144,594},panel);text(dc,{52,129,1080,40},L"Un premier accès au code. Pas encore la groovebox complète.",25,ink,FW_SEMIBOLD);
        text(dc,{52,184,1080,30},L"CE QUI VIENT DU DÉPÔT MUSIC TRIBE",13,accent,FW_SEMIBOLD);
        text(dc,{52,221,1080,28},L"AudIO::Design → 16 lecteurs AudioPlayback → AudIO::Bus → sortie stéréo",20,ink,FW_SEMIBOLD);
        text(dc,{52,258,1080,27},L"AudIO, AudioFile et les effets Airwindows Lowpass / PurestDrive viennent de 0700-AAM.",16,muted);
        text(dc,{52,310,1080,28},L"AJOUTS DE CE PROTOTYPE",13,accent,FW_SEMIBOLD);
        text(dc,{52,344,1080,28},L"Interface Windows, éditeur de sample, séquenceur simple, MIDI et sortie WinMM.",16,ink);
        text(dc,{52,377,1080,28},L"Kit de sons de démonstration créé pour ce prototype. Aucun sample d’usine Behringer.",16,muted);
        text(dc,{52,426,1080,28},L"CE QUI RESTE À PORTER",13,gold,FW_SEMIBOLD);
        text(dc,{52,460,1080,28},L"L’interface JUCE KICK, ses programmes avancés et sa banque complète d’effets.",16,ink);
        text(dc,{52,493,1080,28},L"Ce programme autonome n’est pas un VST3 et n’émule pas le firmware de la machine.",16,muted);
        text(dc,{52,542,1080,28},L"Pour chipoter : source/src/engine.cpp et windows.cpp. Détails dans LIRE-MOI.html.",16,ink);
        text(dc,{52,574,1080,28},L"Sources sous AGPL-3.0-or-later. Prototype indépendant, non officiel.",14,muted);
        button(dc,{52,624,250,42},L"Ouvrir les sources");button(dc,{322,624,250,42},L"Voir le dépôt d’origine");
        text(dc,{28,725,1144,40},L"Raccourcis : espace = lecture/pause · Échap = arrêt · clic droit sur un pad = charger un WAV",14,muted);
    }
};
LRESULT CALLBACK procedure(HWND h,UINT msg,WPARAM w,LPARAM l){auto* app=reinterpret_cast<App*>(GetWindowLongPtrW(h,GWLP_USERDATA));if(msg==WM_NCCREATE){app=static_cast<App*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(app));}if(!app)return DefWindowProcW(h,msg,w,l);switch(msg){
case WM_CREATE:app->initialise(h);return 0;
case WM_COMMAND:
    if(l)break;
    app->paintSnapshotDirty=true;
    try{app->menuCommand(LOWORD(w));}
    catch(const std::exception& error){
        MessageBoxW(h,wide(error.what()).c_str(),L"LABS ONE",MB_OK|MB_ICONERROR);
        app->smokeFailed=app->smoke;
    }
    return 0;
case WM_SIZE:app->width=std::max(1,int(LOWORD(l)));app->height=std::max(1,int(HIWORD(l)));InvalidateRect(h,nullptr,FALSE);return 0;
case WM_GETMINMAXINFO:{auto* m=reinterpret_cast<MINMAXINFO*>(l);m->ptMinTrackSize={720,480};return 0;}
case WM_ERASEBKGND:return 1;
case WM_PAINT:{
    PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);
    RECT client{};GetClientRect(h,&client);
    app->width=std::max(1,int(client.right-client.left));
    app->height=std::max(1,int(client.bottom-client.top));
    HDC buffer=CreateCompatibleDC(dc);
    HBITMAP bitmap=CreateCompatibleBitmap(dc,app->width,app->height);
    if(buffer&&bitmap){
        auto old=SelectObject(buffer,bitmap);
        // Painting maps the 1600x900 design into the full client area.
        // Restore pixel coordinates before copying: BitBlt also interprets the
        // source DC mapping, so leaving it scaled cancels/distorts the resize.
        int saved=SaveDC(buffer);
        app->paint(buffer);
        if(saved)RestoreDC(buffer,saved);else SetMapMode(buffer,MM_TEXT);
        BitBlt(dc,0,0,app->width,app->height,buffer,0,0,SRCCOPY);
        SelectObject(buffer,old);
    }
    if(bitmap)DeleteObject(bitmap);
    if(buffer)DeleteDC(buffer);
    EndPaint(h,&ps);return 0;
}
case WM_DPICHANGED:{
    auto* suggested=reinterpret_cast<RECT*>(l);
    SetWindowPos(h,nullptr,suggested->left,suggested->top,
        suggested->right-suggested->left,suggested->bottom-suggested->top,
        SWP_NOZORDER|SWP_NOACTIVATE);
    return 0;
}
case WM_TIMER:app->pollLibraryImport();if(app->smoke){if(app->smokeStep<App::InteractionSmokeSteps)app->runSmokeStep();if(GetTickCount64()>app->smokeDeadline){if(app->smokeStep<App::InteractionSmokeSteps)app->smokeFailed=true;DestroyWindow(h);return 0;}}if(app->stepFollow&&app->padMode==3){const auto snapshot=app->engine.snapshot();if(snapshot.playing&&snapshot.viewBar!=snapshot.playBar){app->engine.setViewBar(snapshot.playBar);app->sequencerBar=snapshot.playBar;app->paintSnapshotDirty=true;}}InvalidateRect(h,nullptr,FALSE);return 0;
case WM_LBUTTONDOWN:case WM_RBUTTONDOWN:app->paintSnapshotDirty=true;try{app->click(GET_X_LPARAM(l)*DesignWidth/std::max(1,app->width),GET_Y_LPARAM(l)*DesignHeight/std::max(1,app->height),msg==WM_RBUTTONDOWN);}catch(const std::exception& error){app->status=L"Erreur de commande : "+wide(error.what());app->smokeFailed=app->smoke;}catch(...){app->status=L"Erreur de commande Windows inconnue.";app->smokeFailed=app->smoke;}InvalidateRect(h,nullptr,FALSE);return 0;
case WM_LBUTTONDBLCLK:app->paintSnapshotDirty=true;try{app->doubleClick(GET_X_LPARAM(l)*DesignWidth/std::max(1,app->width),GET_Y_LPARAM(l)*DesignHeight/std::max(1,app->height));}catch(const std::exception& error){app->status=L"Erreur de double-clic : "+wide(error.what());app->smokeFailed=app->smoke;}catch(...){app->status=L"Erreur de double-clic Windows inconnue.";app->smokeFailed=app->smoke;}InvalidateRect(h,nullptr,FALSE);return 0;
case WM_MOUSEMOVE:{int x=GET_X_LPARAM(l)*DesignWidth/app->width,y=GET_Y_LPARAM(l)*DesignHeight/app->height;if(app->crossfadeDrag){app->paintSnapshotDirty=true;app->setCrossfadePosition(x);InvalidateRect(h,nullptr,FALSE);}else if(app->macroDrag>=0){app->paintSnapshotDirty=true;app->moveMacroDrag(y);InvalidateRect(h,nullptr,FALSE);}else if(app->surfaceDragDisplay>=0){app->paintSnapshotDirty=true;app->surfacePointer(y);InvalidateRect(h,nullptr,FALSE);}else if(app->editorDrag){app->paintSnapshotDirty=true;app->editorPointer(x,y);InvalidateRect(h,nullptr,FALSE);}return 0;}
case WM_LBUTTONUP:{
    if(app->crossfadeDrag){app->crossfadeDrag=false;ReleaseCapture();return 0;}
    if(app->pianoDragging){
        app->finishPianoDrag(GET_X_LPARAM(l)*DesignWidth/app->width,GET_Y_LPARAM(l)*DesignHeight/app->height);
        ReleaseCapture();
        app->paintSnapshotDirty=true;
        InvalidateRect(h,nullptr,FALSE);
        return 0;
    }
    const bool endedNote=app->endLiveMelody(app->mouseMelody);
    if(endedNote)app->paintSnapshotDirty=true;
    if(endedNote||app->editorDrag||app->surfaceDragDisplay>=0||app->macroDrag>=0){
        app->editorDrag=0;app->surfaceDragDisplay=-1;app->surfaceDragKnob=-1;app->macroDrag=-1;ReleaseCapture();
    }
    return 0;
}
case WM_CAPTURECHANGED:app->crossfadeDrag=false;app->pianoDragging=false;if(app->endLiveMelody(app->mouseMelody))app->paintSnapshotDirty=true;app->editorDrag=0;app->surfaceDragDisplay=-1;app->surfaceDragKnob=-1;app->macroDrag=-1;return 0;
case WM_KILLFOCUS:for(auto& held:app->computerMelody)if(app->endLiveMelody(held))app->paintSnapshotDirty=true;return 0;
case WM_MOUSEWHEEL:{app->paintSnapshotDirty=true;POINT point{GET_X_LPARAM(l),GET_Y_LPARAM(l)};ScreenToClient(h,&point);int x=point.x*DesignWidth/app->width,y=point.y*DesignHeight/app->height;if(!app->surfaceWheel(x,y,GET_WHEEL_DELTA_WPARAM(w))&&!app->editorWheel(x,y,GET_WHEEL_DELTA_WPARAM(w)))app->dispatch({lab::SurfaceAction::TempoDelta,0,GET_WHEEL_DELTA_WPARAM(w)>0?1:-1});InvalidateRect(h,nullptr,FALSE);return 0;}
case WM_KEYDOWN:app->paintSnapshotDirty=true;if(w==VK_SHIFT)app->dispatch({lab::SurfaceAction::Shift,0,0,0,true});else app->key(w,l);return 0;
case WM_KEYUP:app->paintSnapshotDirty=true;if(w==VK_SHIFT)app->dispatch({lab::SurfaceAction::Shift,0,0,0,false});else for(int p=0;p<16;++p)if(w==WPARAM(keys[p])){app->dispatch({lab::SurfaceAction::PadPress,p,0,0,false});break;}return 0;
case WM_CLOSE:if(app->confirmDiscard())DestroyWindow(h);return 0;
case WM_DROPFILES:{app->paintSnapshotDirty=true;HDROP drop=reinterpret_cast<HDROP>(w);wchar_t path[32768];POINT point{};DragQueryPoint(drop,&point);int x=point.x*DesignWidth/app->width,y=point.y*DesignHeight/app->height;if(app->tab==0&&!app->sequencerView&&app->padMode!=3){for(int p=0;p<16;++p)if(app->padBox(p).contains(x,y))app->selectPad(p);}else if(app->tab==1){for(int p=0;p<16;++p)if(Box{app->EditorOffsetX+28+p*71,110,65,42}.contains(x,y))app->selectPad(p);}if(DragQueryFileW(drop,0,path,32768))app->load(path);DragFinish(drop);InvalidateRect(h,nullptr,FALSE);return 0;}
case SurfaceMessage:app->paintSnapshotDirty=true;app->dispatch({static_cast<lab::SurfaceAction>(w),int(l)});InvalidateRect(h,nullptr,FALSE);return 0;
case MidiMessage:app->paintSnapshotDirty=true;app->midiData(unsigned(w),int(l));InvalidateRect(h,nullptr,FALSE);return 0;
case MM_WIM_DATA:{
    const auto result=app->waveInput.receive(h,reinterpret_cast<HWAVEIN>(w),reinterpret_cast<WAVEHDR*>(l));
    if(result!=MMSYSERR_NOERROR)app->status=L"Capture interrompue par le pilote audio.";
    InvalidateRect(h,nullptr,FALSE);return 0;
}
case WM_DESTROY:app->waveInput.stop(h);KillTimer(h,1);app->closeMidi();app->audio.stop();PostQuitMessage(app->smokeFailed?2:0);return 0;
}return DefWindowProcW(h,msg,w,l);}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR command,int show){
    try{
        // Use physical client dimensions on each monitor (Windows 10/11), with
        // a fallback for systems where the newer awareness API is unavailable.
        using SetDpiContext=BOOL(WINAPI*)(HANDLE);
        auto setDpi=reinterpret_cast<SetDpiContext>(GetProcAddress(GetModuleHandleW(L"user32.dll"),"SetProcessDpiAwarenessContext"));
        if(!setDpi||!setDpi(reinterpret_cast<HANDLE>(static_cast<INT_PTR>(-4))))SetProcessDPIAware();
        App app(std::wstring(command).find(L"--smoke-test")!=std::wstring::npos);
        if(app.smoke)app.smokeDeadline=GetTickCount64()+10000;
        WNDCLASSW c{};c.style=CS_DBLCLKS;c.hInstance=instance;c.lpfnWndProc=procedure;c.lpszClassName=L"KickLabWindow";c.hCursor=LoadCursor(nullptr,IDC_ARROW);c.hIcon=LoadIcon(nullptr,IDI_APPLICATION);RegisterClassW(&c);
        POINT cursor{};
        GetCursorPos(&cursor);
        MONITORINFO monitor{sizeof(MONITORINFO)};
        if(!GetMonitorInfoW(MonitorFromPoint(cursor,MONITOR_DEFAULTTOPRIMARY),&monitor))
            SystemParametersInfoW(SPI_GETWORKAREA,0,&monitor.rcWork,0);
        const auto& work=monitor.rcWork;
        const int availableWidth=std::max(1,int(work.right-work.left));
        const int availableHeight=std::max(1,int(work.bottom-work.top));
        const int initialWidth=std::min({1260,availableWidth,std::max(720,availableHeight*16/9)});
        const int initialHeight=std::min(initialWidth*9/16+44,availableHeight);
        HMENU menu=app.createMenuBar();
        HWND h=CreateWindowExW(0,c.lpszClassName,L"LABS ONE",WS_OVERLAPPEDWINDOW,
            work.left+(availableWidth-initialWidth)/2,work.top+(availableHeight-initialHeight)/2,
            initialWidth,initialHeight,nullptr,menu,instance,&app);
        if(!h){DestroyMenu(menu);throw std::runtime_error("Impossible de créer la fenêtre Windows.");}
        ShowWindow(h,show);UpdateWindow(h);MSG m;BOOL result;while((result=GetMessageW(&m,nullptr,0,0))>0){TranslateMessage(&m);DispatchMessageW(&m);}return result<0?1:0;
    }catch(const std::exception& e){MessageBoxW(nullptr,wide(e.what()).c_str(),L"LABS ONE",MB_OK|MB_ICONERROR);return 1;}
}
