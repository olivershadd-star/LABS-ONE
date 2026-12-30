# The moves of Beat Juggling, fed by the track instead of a file.
target_sources(cartridge PRIVATE platines.cpp)
target_include_directories(cartridge PRIVATE "${SOURCE}/Source")
target_link_libraries(cartridge PRIVATE juce::juce_audio_processors juce::juce_recommended_config_flags)
