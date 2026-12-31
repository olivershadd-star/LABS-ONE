cmake_minimum_required(VERSION 3.16)
project(LabsOne VERSION 0.13.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Threads REQUIRED)
add_library(kicklab_engine STATIC
    src/engine.cpp src/sample_library.cpp src/kick_project_import.cpp src/host_audio.cpp vendor/tinyxml2/tinyxml2.cpp
    src/airwindows_bank_1.cpp src/airwindows_bank_2.cpp src/airwindows_bank_3.cpp
    src/airwindows_bank_4.cpp src/airwindows_bank_5.cpp src/airwindows_bank_6.cpp
    src/airwindows_bank_7.cpp src/rack.cpp src/device.cpp src/facade.cpp src/facade_pages.cpp src/facade_song.cpp src/motion.cpp src/workers.cpp)
# The modules come from MODULAR, which needs C++20. Its headers stay in this library.
add_library(labs_modules STATIC src/modules.cpp src/synth.cpp)
set_target_properties(labs_modules PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
target_include_directories(labs_modules PUBLIC src)
target_include_directories(labs_modules SYSTEM PRIVATE vendor/modular/src vendor/modular/third_party/surge/include)
target_compile_definitions(labs_modules PRIVATE FMT_HEADER_ONLY=1 SIMDE_UNAVAILABLE=1 _USE_MATH_DEFINES=1)
target_link_libraries(kicklab_engine PUBLIC labs_modules)
target_link_libraries(labs_modules PUBLIC kicklab_engine)
target_include_directories(kicklab_engine PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../../upstream/0700-AAM/AudIO/AudIO/airwindows/src")
target_include_directories(kicklab_engine PUBLIC src PRIVATE vendor/AudIO vendor/tinyxml2)
target_link_libraries(kicklab_engine PUBLIC Threads::Threads ${CMAKE_DL_LIBS})
if(WIN32)
    add_executable(LabsOne WIN32 src/windows.cpp)
    target_link_libraries(LabsOne PRIVATE kicklab_engine winmm avrt comdlg32 shell32 gdi32 gdiplus ole32 advapi32 uuid)
    target_compile_definitions(LabsOne PRIVATE UNICODE _UNICODE LABS_VERSION=L"${PROJECT_VERSION}")
    if(MINGW)
        target_link_options(LabsOne PRIVATE -static -municode)
    endif()
    add_custom_command(TARGET LabsOne POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_CURRENT_SOURCE_DIR}/demo-kit $<TARGET_FILE_DIR:LabsOne>/demo-kit)
endif()
# The same application on two 480x272 displays, for Linux and Maschine+.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    # GCC 11.4 and earlier cannot turn accented file names into paths.
    if(NOT CMAKE_CROSSCOMPILING)
        include(CheckCXXSourceRuns)
        check_cxx_source_runs("#include <filesystem>
            int main(){return std::filesystem::path(std::wstring(1,wchar_t(0xe9))).string().size()==2?0:1;}" KICK_WIDE_PATHS)
    elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL 12.3)
        set(KICK_WIDE_PATHS TRUE)
    endif()
endif()
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND NOT KICK_WIDE_PATHS)
    message(WARNING "LabsOne-Linux is skipped: this compiler breaks accented file names. Use GCC 12.3 or newer.")
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    add_executable(LabsOne-Linux linux/labs_linux.cpp linux/compat/draw.cpp linux/compat/system.cpp)
    target_include_directories(LabsOne-Linux PRIVATE linux/compat)
    target_compile_definitions(LabsOne-Linux PRIVATE LABS_FONTS="${CMAKE_CURRENT_SOURCE_DIR}/linux/fonts" LABS_VERSION=L"${PROJECT_VERSION}")
    target_link_libraries(LabsOne-Linux PRIVATE kicklab_engine ${CMAKE_DL_LIBS})
    # The device may have an older C++ library than the build computer.
    target_link_options(LabsOne-Linux PRIVATE -static-libstdc++ -static-libgcc)
    set_property(SOURCE linux/compat/draw.cpp APPEND PROPERTY OBJECT_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/linux/fonts/OpenSans-Regular.ttf;${CMAKE_CURRENT_SOURCE_DIR}/linux/fonts/OpenSans-Semibold.ttf")
    add_custom_command(TARGET LabsOne-Linux POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_CURRENT_SOURCE_DIR}/demo-kit $<TARGET_FILE_DIR:LabsOne-Linux>/demo-kit)
endif()
if(MSVC)
    target_compile_options(kicklab_engine PRIVATE /utf-8)
    target_compile_definitions(kicklab_engine PRIVATE _CRT_SECURE_NO_WARNINGS)
    target_compile_options(labs_modules PRIVATE /utf-8 /bigobj /Zc:__cplusplus)
    target_compile_definitions(labs_modules PRIVATE _CRT_SECURE_NO_WARNINGS NOMINMAX)
    if(TARGET LabsOne)
        target_compile_options(LabsOne PRIVATE /utf-8)
        # Snapshot contains all 16 sequences and their per-step metadata. UI
        # command handlers keep some snapshots by value, so the 1 MiB default
        # Windows GUI stack can overflow as soon as a mouse click is routed.
        target_link_options(LabsOne PRIVATE /STACK:8388608)
    endif()
endif()
add_executable(LabsOne-Test tests/engine_test.cpp)
target_link_libraries(LabsOne-Test PRIVATE kicklab_engine)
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
    target_compile_options(LabsOne-Test PRIVATE /utf-8)
    target_link_options(LabsOne-Test PRIVATE /STACK:134217728)
endif()
if(MINGW)
    target_link_options(LabsOne-Test PRIVATE -static)
endif()
enable_testing()
# MIDI decoding and screen bindings shared by the app and the VST3 editor.
add_executable(LabsOne-Surface-Test tests/control_surface_test.cpp)
target_include_directories(LabsOne-Surface-Test PRIVATE src)
if(MINGW)
    target_link_options(LabsOne-Surface-Test PRIVATE -static)
endif()
add_test(NAME ControlSurface COMMAND LabsOne-Surface-Test)
add_test(NAME AudioEngine COMMAND LabsOne-Test "${CMAKE_CURRENT_BINARY_DIR}/test-output"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../upstream/0700-AAM/Kick")
if(TARGET LabsOne-Linux)
    add_test(NAME LinuxInteraction COMMAND LabsOne-Linux --smoke-test)
    set_tests_properties(LinuxInteraction PROPERTIES ENVIRONMENT "LABS_AUDIO=none")
    find_package(Python3 COMPONENTS Interpreter)
    if(Python3_FOUND)
        add_test(NAME MaschinePanel COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/linux/tests/panel.py"
            $<TARGET_FILE:LabsOne-Linux> "${CMAKE_CURRENT_SOURCE_DIR}/demo-kit" "${CMAKE_CURRENT_BINARY_DIR}/panel")
    endif()
    add_test(NAME LinuxControls COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/linux/tests/controls.sh"
        $<TARGET_FILE:LabsOne-Linux> "${CMAKE_CURRENT_SOURCE_DIR}/demo-kit" "${CMAKE_CURRENT_BINARY_DIR}/linux-controls")
endif()

add_executable(LabsOne-Rack-Test tests/rack_test.cpp)
target_link_libraries(LabsOne-Rack-Test PRIVATE kicklab_engine)
if(MSVC)
    target_compile_options(LabsOne-Rack-Test PRIVATE /utf-8)
    target_link_options(LabsOne-Rack-Test PRIVATE /STACK:67108864)
endif()
add_test(NAME Rack COMMAND LabsOne-Rack-Test "${CMAKE_CURRENT_BINARY_DIR}/rack-output"
    "${CMAKE_CURRENT_SOURCE_DIR}/demo-kit" "${CMAKE_CURRENT_SOURCE_DIR}/../../../demo/ancien-format/LABS-ONE-0.9.kicklab")
add_executable(LabsOne-Device-Test EXCLUDE_FROM_ALL tests/device_test.cpp) # needs the cartridges
target_link_libraries(LabsOne-Device-Test PRIVATE kicklab_engine)
if(MSVC)
    target_compile_options(LabsOne-Device-Test PRIVATE /utf-8)
    target_link_options(LabsOne-Device-Test PRIVATE /STACK:67108864)
endif()
add_executable(LabsOne-Song-Test tests/rack_song_test.cpp)
target_link_libraries(LabsOne-Song-Test PRIVATE kicklab_engine)
if(MSVC)
    target_compile_options(LabsOne-Song-Test PRIVATE /utf-8)
    target_link_options(LabsOne-Song-Test PRIVATE /STACK:67108864)
endif()
add_test(NAME Song COMMAND LabsOne-Song-Test "${CMAKE_CURRENT_SOURCE_DIR}/demo-kit" "${CMAKE_CURRENT_BINARY_DIR}/song-output")
add_executable(LabsOne-Facade-Test tests/facade_test.cpp)
target_link_libraries(LabsOne-Facade-Test PRIVATE kicklab_engine)
if(MSVC)
    target_compile_options(LabsOne-Facade-Test PRIVATE /utf-8)
    target_link_options(LabsOne-Facade-Test PRIVATE /STACK:67108864)
endif()
add_test(NAME Facade COMMAND LabsOne-Facade-Test - "${CMAKE_CURRENT_SOURCE_DIR}/demo-kit" "${CMAKE_CURRENT_BINARY_DIR}/facade-output")
add_executable(LabsOne-Make-Demo EXCLUDE_FROM_ALL tests/make_demo.cpp)
target_link_libraries(LabsOne-Make-Demo PRIVATE kicklab_engine)
