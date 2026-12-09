cmake_minimum_required(VERSION 3.22)
project(ResonanzStrings VERSION 1.0.0 LANGUAGES CXX)
if(NOT WIN32)
    message(FATAL_ERROR "Resonanz Strings VST3 supports Windows only. Run the portable DSP tests directly with a C++17 compiler.")
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(ResonanzStrings
    COMPANY_NAME "Resonanz"
    BUNDLE_ID "audio.resonanz.strings"
    PLUGIN_MANUFACTURER_CODE Rsnz
    PLUGIN_CODE RsVn
    PRODUCT_NAME "Resonanz Strings"
    FORMATS VST3
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    VST3_CATEGORIES Instrument Synth
    COPY_PLUGIN_AFTER_BUILD FALSE)
juce_generate_juce_header(ResonanzStrings)
target_sources(ResonanzStrings PRIVATE
    Source/PluginProcessor.cpp Source/PluginProcessor.h
    Source/PluginEditor.cpp Source/PluginEditor.h
    Source/ViolinModel.h Source/OutputSafety.h)
target_compile_definitions(ResonanzStrings PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(ResonanzStrings PRIVATE
    juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
include(CTest)
if(BUILD_TESTING)
    add_executable(ResonanzDSPTests tests/DSPTests.cpp)
    target_include_directories(ResonanzDSPTests PRIVATE Source)
    add_test(NAME ResonanzDSPTests COMMAND ResonanzDSPTests)
    add_executable(ResonanzProcessorTests tests/ProcessorTests.cpp)

    # PluginProcessor.h includes the JuceHeader.h generated for ResonanzStrings.
    # That generated-header directory is private to the plugin target, so expose
    # the same include directories to the standalone processor-test executable.
    get_target_property(RESONANZ_JUCE_INCLUDE_DIRS ResonanzStrings INCLUDE_DIRECTORIES)
    target_include_directories(ResonanzProcessorTests PRIVATE
        Source
        ${RESONANZ_JUCE_INCLUDE_DIRS}
    )
    target_link_libraries(ResonanzProcessorTests PRIVATE
        ResonanzStrings
        juce::juce_audio_utils
    )
    add_test(NAME ResonanzProcessorTests COMMAND ResonanzProcessorTests)
endif()
