cmake_minimum_required(VERSION 3.22)

# Garante que CMAKE_MSVC_RUNTIME_LIBRARY seja aplicado corretamente no Visual Studio / MSVC
if(POLICY CMP0091)
    cmake_policy(SET CMP0091 NEW)
endif()

project(ResonanzGuitar VERSION 1.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Linkagem estatica do runtime MSVC no Windows para evitar dependencia externa de vcruntime140.dll na DAW
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

option(RESONANZ_BUILD_PLUGIN "Build the JUCE VST3 plugin" ON)
option(RESONANZ_BUILD_TESTS "Build standalone C++17 DSP unit tests" ON)

if(RESONANZ_BUILD_PLUGIN)
    include(FetchContent)

    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(JUCE)

    juce_add_plugin(ResonanzGuitar
        COMPANY_NAME "Resonanz Audio"
        PLUGIN_MANUFACTURER_CODE Rsnz
        PLUGIN_CODE Rzgt
        IS_SYNTH TRUE
        NEEDS_MIDI_INPUT TRUE
        NEEDS_MIDI_OUTPUT FALSE
        IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS TRUE
        COPY_PLUGIN_AFTER_BUILD FALSE
        FORMATS VST3
        PRODUCT_NAME "Resonanz Guitar"
        VST3_CATEGORIES Instrument Synth
    )

    target_sources(ResonanzGuitar
        PRIVATE
            Source/PluginProcessor.cpp
            Source/PluginProcessor.h
            Source/PluginEditor.cpp
            Source/PluginEditor.h
            Source/ChordParser.h
            Source/UI/PlaySurface.cpp
            Source/UI/PlaySurface.h
            Source/DSP/SafetyOutputStage.h
            Source/DSP/PhysicalString.h
            Source/DSP/ElectricGuitarAmp.h
            Source/DSP/StrumArpEngine.h
            Source/DSP/GuitarSynthEngine.h
    )

    target_include_directories(ResonanzGuitar
        PRIVATE
            Source
    )

    target_compile_definitions(ResonanzGuitar
        PUBLIC
            JUCE_WEB_BROWSER=0
            JUCE_USE_CURL=0
            JUCE_VST3_CAN_REPLACE_VST2=0
    )

    if(MSVC)
        target_compile_options(ResonanzGuitar PRIVATE /utf-8)
    endif()

    target_link_libraries(ResonanzGuitar
        PRIVATE
            juce::juce_audio_utils
            juce::juce_dsp
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags
    )
endif()

if(RESONANZ_BUILD_TESTS)
    enable_testing()
    add_executable(ResonanzGuitar_DspTests
        Tests/DspSelfTest.cpp
    )
    target_include_directories(ResonanzGuitar_DspTests
        PRIVATE
            Source
    )
    if(MSVC)
        target_compile_options(ResonanzGuitar_DspTests PRIVATE /W4)
    else()
        target_compile_options(ResonanzGuitar_DspTests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME ResonanzGuitar_DspTests COMMAND ResonanzGuitar_DspTests)

    add_executable(ResonanzGuitar_ChordTests
        Tests/ChordParserTests.cpp
    )
    target_include_directories(ResonanzGuitar_ChordTests
        PRIVATE
            Source
    )
    if(MSVC)
        target_compile_options(ResonanzGuitar_ChordTests PRIVATE /W4 /utf-8)
    else()
        target_compile_options(ResonanzGuitar_ChordTests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME ResonanzGuitar_ChordTests COMMAND ResonanzGuitar_ChordTests)
endif()
