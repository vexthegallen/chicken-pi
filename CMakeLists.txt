cmake_minimum_required(VERSION 3.22)
project(ChickenPie VERSION 1.0.0)

option(COPY_AFTER_BUILD "Copy plugin into the system VST3 folder after building" ON)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(ChickenPie
    COMPANY_NAME "ChickenPieLabs"
    PLUGIN_MANUFACTURER_CODE Chkn
    PLUGIN_CODE Cpie
    FORMATS VST3 Standalone
    PRODUCT_NAME "Chicken Pie"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD ${COPY_AFTER_BUILD}
    VST3_CATEGORIES Fx)

# Embed the song into the plugin binary
juce_add_binary_data(ChickenPieAudio SOURCES Assets/song.flac Assets/bg.jpg)

target_sources(ChickenPie PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(ChickenPie PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(ChickenPie
    PRIVATE
        ChickenPieAudio
        juce::juce_audio_utils
        juce::juce_audio_formats
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
