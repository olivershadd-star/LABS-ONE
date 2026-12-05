cmake_minimum_required(VERSION 3.16)
project(KickLab VERSION 1.0.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Threads REQUIRED)
add_library(kicklab_engine STATIC
    src/engine.cpp src/sample_library.cpp
    src/airwindows_bank_1.cpp src/airwindows_bank_2.cpp src/airwindows_bank_3.cpp)
target_include_directories(kicklab_engine PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../../upstream/0700-AAM/AudIO/AudIO/airwindows/src")
target_include_directories(kicklab_engine PUBLIC src PRIVATE vendor/AudIO)
target_link_libraries(kicklab_engine PUBLIC Threads::Threads)
add_library(groovebox_modular STATIC src/modular_tone.cpp src/tone_presets.cpp)
target_compile_features(groovebox_modular PRIVATE cxx_std_20)
target_include_directories(groovebox_modular PRIVATE vendor/Modular/src vendor/Modular/third_party/surge/include)
target_compile_definitions(groovebox_modular PRIVATE FMT_HEADER_ONLY=1 SIMDE_UNAVAILABLE=1 _USE_MATH_DEFINES=1)
target_link_libraries(kicklab_engine PRIVATE groovebox_modular)
if(MSVC)
    target_compile_options(groovebox_modular PRIVATE /Zc:__cplusplus /utf-8)
endif()

if(WIN32)
    add_executable(KickLab WIN32 src/windows.cpp)
    set_target_properties(KickLab PROPERTIES OUTPUT_NAME LabsOne)
    target_link_libraries(KickLab PRIVATE kicklab_engine winmm avrt comdlg32 shell32 gdi32 gdiplus ole32)
    target_compile_definitions(KickLab PRIVATE UNICODE _UNICODE)
    if(MINGW)
        target_link_options(KickLab PRIVATE -static -municode -Wl,--stack,33554432)
    endif()
    add_custom_command(TARGET KickLab POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_CURRENT_SOURCE_DIR}/demo-kit $<TARGET_FILE_DIR:KickLab>/demo-kit)
endif()
if(MSVC)
    target_compile_options(kicklab_engine PRIVATE /utf-8)
    target_compile_definitions(kicklab_engine PRIVATE _CRT_SECURE_NO_WARNINGS)
    if(TARGET KickLab)
        target_compile_options(KickLab PRIVATE /utf-8)
        # Snapshot contains all 16 sequences and their per-step metadata. UI
        # command handlers keep some snapshots by value, so the 1 MiB default
        # Windows GUI stack can overflow as soon as a mouse click is routed.
        target_link_options(KickLab PRIVATE /STACK:33554432)
    endif()
endif()
add_executable(KickLab-Test tests/engine_test.cpp)
target_link_libraries(KickLab-Test PRIVATE kicklab_engine)
if(MSVC)
    # The exhaustive single-process test keeps several large Snapshot values in
    # one frame. KICKLAB 12 adds per-step event metadata, so reserve enough test
    # stack for MSVC's non-reused fixture locals.
    # Gain-stage tests keep additional complete Snapshot values alive in main.
    # MSVC reserves all of those large fixtures in one frame, so keep this
    # exhaustive test executable comfortably above that frame size.
    # FX Automation adds sparse per-pattern lanes to Snapshot. MSVC reserves
    # all exhaustive-test locals in main's frame instead of reusing their
    # scoped storage, so the test runner needs more stack than the GUI.
    target_compile_options(KickLab-Test PRIVATE /utf-8)
    target_link_options(KickLab-Test PRIVATE /STACK:134217728)
endif()
if(MINGW)
    target_link_options(KickLab-Test PRIVATE -static -Wl,--stack,134217728)
endif()
enable_testing()
add_test(NAME AudioEngine COMMAND KickLab-Test ${CMAKE_CURRENT_BINARY_DIR}/test-output)
