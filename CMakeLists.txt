cmake_minimum_required(VERSION 3.22)
project(ResonanzStrings VERSION 1.0.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
option(RESONANZ_CORE_TESTS_ONLY "Build portable DSP tests without any plugin" OFF)
if(NOT WIN32 AND NOT RESONANZ_CORE_TESTS_ONLY)
    message(FATAL_ERROR "Resonanz Strings VST3 supports Windows x64 only. Portable core tests: -DRESONANZ_CORE_TESTS_ONLY=ON")
endif()
if(WIN32 AND NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "Use a 64-bit Windows toolchain (Visual Studio -A x64).")
endif()
add_library(ResonanzCore STATIC
    Source/StringEngine.cpp
    third_party/stk/src/Stk.cpp third_party/stk/src/Bowed.cpp
    third_party/stk/src/DelayL.cpp third_party/stk/src/OnePole.cpp
    third_party/stk/src/BiQuad.cpp third_party/stk/src/SineWave.cpp
    third_party/stk/src/ADSR.cpp)
target_include_directories(ResonanzCore PUBLIC Source third_party/stk/include)
if(WIN32)
    target_compile_definitions(ResonanzCore PRIVATE __OS_WINDOWS__ NOMINMAX)
    target_link_libraries(ResonanzCore PRIVATE winmm)
else()
    target_compile_definitions(ResonanzCore PRIVATE __OS_LINUX__)
endif()
if(MSVC)
    target_compile_options(ResonanzCore PRIVATE /fp:precise /utf-8)
else()
    target_compile_options(ResonanzCore PRIVATE -fno-fast-math)
endif()
include(CTest)
if(BUILD_TESTING)
    add_executable(ResonanzCoreTests Tests/CoreTests.cpp)
    target_link_libraries(ResonanzCoreTests PRIVATE ResonanzCore)
    add_test(NAME ResonanzCoreSafetyAndModel COMMAND ResonanzCoreTests)
endif()
if(RESONANZ_CORE_TESTS_ONLY)
    return()
endif()
include(FetchContent)
# Pin the release, no floating branch. JUCE includes the VST3 SDK.
FetchContent_Declare(JUCE URL https://github.com/juce-framework/JUCE/archive/refs/tags/8.0.6.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(ResonanzStrings
    COMPANY_NAME "Resonanz Audio"
    BUNDLE_ID "audio.resonanz.strings"
    PLUGIN_MANUFACTURER_CODE Rsnz PLUGIN_CODE Rsng
    IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    FORMATS VST3 PRODUCT_NAME "Resonanz Strings"
    VST3_CATEGORIES Instrument Synth)
target_sources(ResonanzStrings PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(ResonanzStrings PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)
target_compile_options(ResonanzStrings PRIVATE /fp:precise /utf-8)
target_link_libraries(ResonanzStrings PRIVATE ResonanzCore juce::juce_audio_processors juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags)

if(BUILD_TESTING)
    juce_add_console_app(ResonanzKeyboardTests PRODUCT_NAME "Resonanz Keyboard Tests")
    target_sources(ResonanzKeyboardTests PRIVATE Tests/KeyboardTests.cpp)
    target_include_directories(ResonanzKeyboardTests PRIVATE Source)
    target_compile_definitions(ResonanzKeyboardTests PRIVATE JUCE_USE_CURL=0 JUCE_WEB_BROWSER=0)
    target_link_libraries(ResonanzKeyboardTests PRIVATE ResonanzCore juce::juce_audio_basics
        PUBLIC juce::juce_recommended_config_flags)
    add_test(NAME ResonanzKeyboardMidi COMMAND ResonanzKeyboardTests)
endif()
