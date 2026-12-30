# RMC7 without its window and its sequencer: LABS ONE has its own.
target_sources(cartridge PRIVATE rmc7.cpp
    "${SOURCE}/Source/Core/Params.cpp" "${SOURCE}/Source/Core/Project.cpp" "${SOURCE}/Source/Core/Presets.cpp"
    "${SOURCE}/Source/Core/DrumSynth.cpp" "${SOURCE}/Source/Engine/ToneEngine.cpp" "${SOURCE}/Source/Engine/DrumEngine.cpp"
    "${SOURCE}/Source/Engine/Mfx.cpp" "${SOURCE}/Source/Engine/Scatter.cpp" "${SOURCE}/Source/DSP/Wavetables.cpp")
target_include_directories(cartridge PRIVATE "${SOURCE}/Source")
target_link_libraries(cartridge PRIVATE juce::juce_audio_processors juce::juce_audio_formats juce::juce_dsp
    juce::juce_recommended_config_flags)
