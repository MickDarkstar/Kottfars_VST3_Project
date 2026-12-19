cmake_minimum_required(VERSION 3.22)
project(Kottfars VERSION 1.4.0)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(Kottfars
    VERSION "1.4.0"
    COMPANY_NAME "Fehrm Audio"
    BUNDLE_ID "com.fehrmaudio.kottfars"
    PLUGIN_MANUFACTURER_CODE FhAu
    PLUGIN_CODE Kt14
    FORMATS VST3 Standalone
    PRODUCT_NAME "Kottfars 1.4.0"
    DESCRIPTION "One-knob meaty metal amplifier"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
    VST3_CATEGORIES Guitar)

juce_generate_juce_header(Kottfars)

juce_add_binary_data(KottfarsData SOURCES
    Source/Assets/Megabite-IR.wav)

target_sources(Kottfars PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_features(Kottfars PRIVATE cxx_std_17)
target_compile_definitions(Kottfars PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_compile_options(Kottfars PRIVATE
    "$<$<CXX_COMPILER_ID:MSVC>:/utf-8>")

target_link_libraries(Kottfars PRIVATE
    KottfarsData
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)
