#pragma once

#include "ms1_controls.hpp"
#include <array>
#include <cstdint>
#include <memory>
#include <vector>
#include <string>

namespace lab {
struct ToneSlot {
    int type = 0;
    bool bypass = false;
    std::array<double, 8> values{};
    std::vector<float> fields;
};

enum class ToneInstrument { Modular, Ms1 };

struct ModularSource;
struct ModularSettings {
    double inputDb=0,outputDb=-6,attack=0,release=.12,root=60;
    bool loop=false,legacyFm=false;
    std::array<double,10> fm{2.,2.,0.,.005,.6,0.,.3,.5,.5,1.};
};
struct TonePatch {
    // Internal sine, triangle, saw or square source.
    int waveform = 1;
    int order = 0;
    std::array<ToneSlot, 8> slots{};
    ToneInstrument instrument = ToneInstrument::Modular;
    Ms1Controls ms1=DefaultMs1Controls;
    ModularSettings modular;
    std::shared_ptr<const ModularSource> source;
};

constexpr int ModularModuleCount=20;
constexpr int ModularFieldCount=134;
const char* modularModuleName(int type);
ToneSlot defaultModularSlot(int type);
bool validModularSlot(const ToneSlot&);
int modularControlPages(int type);
const char* modularControlLabel(const ToneSlot&,int page,int control);
std::string modularControlValue(const ToneSlot&,int page,int control);
double modularControlRatio(const ToneSlot&,int page,int control);
double modularControlStep(const ToneSlot&,int page,int control);
void setModularControl(ToneSlot&,int page,int control,double ratio);
const std::string& modularSourceEncoding(const ModularSource&);
std::shared_ptr<const ModularSource> decodeModularSource(std::string encoded);
std::shared_ptr<const ModularSource> loadModularAudio(const std::string& path,std::string& error);
bool importModularPreset(const std::string& path,TonePatch& patch,std::string& error);
const std::vector<std::string>& tonePresetNames(ToneInstrument);
TonePatch factoryTonePreset(ToneInstrument,int index);
int toneSlotIdentity(const TonePatch&, int slot);
void moveToneSlot(TonePatch&, int from, int to);

class ModularTone {
public:
    explicit ModularTone(const TonePatch&);
    ~ModularTone();
    void setPatch(const TonePatch&);
    void play(int note, int velocity, uint64_t token, int steps, int ratchets, double interval,int holdFrames=0,int fadeFrames=0);
    void release(uint64_t token);
    void advanceStep();
    void stop();
    bool active() const;
    bool render(float* left, float* right, double tempo, double ppq, bool playing);

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};
}
