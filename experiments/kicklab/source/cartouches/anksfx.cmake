# The 23 effects of ANKS FX in one library. Every file believes it is alone:
# the names that JUCE asks for are renamed for each of them.
set(effects Ring Shaper Shift Gate Formant PhaseMod Resonator Grain Stutter Tape Crush TripleDrive Tracker Filter
    DoubleFilter TripleFold MultibandDrive Sandwich CrushDrive SatChain OctaveFuzz FeedbackDrive Exciter)
target_sources(cartridge PRIVATE anksfx.cpp)
foreach(effect ${effects})
    set(file "${SOURCE}/plugins/${effect}/Plugin.cpp")
    file(WRITE "${CMAKE_BINARY_DIR}/fx/${effect}.cpp" "#define createPluginFilter createPluginFilter_${effect}
#define JucePlugin_Name \"${effect}\"
#include \"${file}\"
juce::AudioProcessor* labsMake_${effect}() { return createPluginFilter(); }
")
    target_sources(cartridge PRIVATE "${CMAKE_BINARY_DIR}/fx/${effect}.cpp")
endforeach()
target_include_directories(cartridge PRIVATE "${SOURCE}/core")
target_link_libraries(cartridge PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
