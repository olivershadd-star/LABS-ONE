# The bricks of MODULAR, one by one.
target_sources(cartridge PRIVATE bricks.cpp)
target_include_directories(cartridge PRIVATE "${SOURCE}/plugin" "${SOURCE}/src")
target_include_directories(cartridge SYSTEM PRIVATE "${SOURCE}/third_party/surge/include" "${SOURCE}/third_party")
target_compile_definitions(cartridge PRIVATE FMT_HEADER_ONLY=1 SIMDE_UNAVAILABLE=1 _USE_MATH_DEFINES=1)
target_link_libraries(cartridge PRIVATE juce::juce_audio_processors juce::juce_recommended_config_flags)
