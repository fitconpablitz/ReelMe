cmake_minimum_required(VERSION 3.22)
project(HBNReelMe VERSION 0.3.0)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "15.0" CACHE STRING "Minimum macOS version")

include(FetchContent)
FetchContent_Declare(
    JUCE
    URL https://github.com/juce-framework/JUCE/archive/refs/tags/8.0.14.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(HBNReelMe
    COMPANY_NAME "HBN Audio"
    COMPANY_WEBSITE "https://behance.net/pablorojas92"
    COMPANY_EMAIL "fitconpablitz@gmail.com"
    PLUGIN_MANUFACTURER_CODE Prbl
    PLUGIN_CODE RLME
    FORMATS VST3 Standalone
    PRODUCT_NAME "HBN Reel Me"
    BUNDLE_ID "com.pablorojas.hbnreelme"
    PLUGIN_NAME "HBN Reel Me"
    DESCRIPTION "Hybrid realistic/creative tape machine: reel, cassette, VHS, rewind, pitch and tape echo"
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES "Fx;Delay;Distortion"
)

target_sources(HBNReelMe PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_compile_definitions(HBNReelMe PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(HBNReelMe PRIVATE
    juce::juce_core
    juce::juce_data_structures
    juce::juce_events
    juce::juce_graphics
    juce::juce_gui_basics
    juce::juce_audio_basics
    juce::juce_audio_devices
    juce::juce_audio_formats
    juce::juce_audio_processors
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)

option(HBN_REELME_TESTS "Build the local test/screenshot harness" OFF)
if(HBN_REELME_TESTS)
    juce_add_console_app(HBNReelMeTests PRODUCT_NAME "HBNReelMeTests")
    target_sources(HBNReelMeTests PRIVATE
        Tests/TestMain.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp)
    target_compile_definitions(HBNReelMeTests PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0)
    target_link_libraries(HBNReelMeTests PRIVATE
        juce::juce_core
        juce::juce_data_structures
        juce::juce_events
        juce::juce_graphics
        juce::juce_gui_basics
        juce::juce_audio_basics
        juce::juce_audio_devices
        juce::juce_audio_formats
        juce::juce_audio_processors
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
endif()
