// Copied from MODULAR 1.17 (plugin/ModuleFieldCatalog.h) for BBD Lab, which left MODULAR before it.
#pragma once
#include "RackSchema.h"
#include "RackTypes.h"
namespace modular_control {
inline bool classicField(const anks::RackField& f, int type, bool eq) {
    using namespace anks;
    return f.group == 0 || (f.group == 100 &&
           (type == Module::RingMod || type == Module::Phaser || type == Module::Comb)
           && (type != Module::RingMod || juce::String(f.id) == "fx_frequency"))
           || (type == Module::Phaser && f.group == 6) || f.group == 100 + type
           || (type < Module::RingMod && f.group == type)
           || (type == Module::Resonator && (f.group == 10 || f.group == 11))
           || (type == Module::Filter && eq && f.group == 12)
           || ((type == Module::Saturation || type == Module::Delay) && f.group == 30);
}
inline bool generatorField(const anks::RackField& f, int type) {
    using namespace anks;
    const juce::String key(f.id);
    if (type >= Module::SurgeWaveshaper)
        return f.group == 0 || (type == Module::SurgeWaveshaper && f.group == 116)
               || (type == Module::SurgeTreemonster &&
                   (f.group == 117 || key == "sg_low" || key == "sg_high"))
               || (type == Module::SurgeRotary && (f.group == 118 || key == "sg_drive"))
               || (type == Module::SurgeCombulator && f.group == 119);
    return f.group == 0 || (type == Module::Fm && (key.startsWith("gen_")
           || key.startsWith("fm_input_"))) || (type == Module::Wavetable &&
           (key.startsWith("wt_") || key == "gen_tune" || key == "gen_index"));
}
inline bool detailField(const anks::RackField& f, int type, bool eq) {
    using namespace anks;
    const juce::String key(f.id);
    bool show = type >= Module::Fm ? generatorField(f, type) : classicField(f, type, eq);
    if (type < Module::Fm && f.group == 114)
        show = key == "color" ? (type == Module::FrequencyShifter || type == Module::SpectralFreeze
               || type == Module::RingMod || type == Module::BitCrusher || type == Module::Comb)
               : (type == Module::FrequencyShifter || type == Module::RingMod || type == Module::Comb);
    if (type == Module::Delay && key == "input_hp")
        show = true;
    if (type == Module::Filter && eq && f.group == 2 && key != "filter_mode")
        show = false;
    if (key == "dsp_v2" && type != Module::FrequencyShifter && type != Module::SpectralFreeze
        && type != Module::Fm)
        show = false;
    if (key.startsWith("fm_input_") && type != Module::Fm)
        show = false;
    return show && type < Module::LowPassGate;
}
} // namespace modular_control
