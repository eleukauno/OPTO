cmake_minimum_required(VERSION 3.22)

project(OPTO VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "macOS minimo")

# JUCE se descarga solo (para usar una copia local: -DFETCHCONTENT_SOURCE_DIR_JUCE=/ruta/a/JUCE)
include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

set(OPTO_FORMATS VST3)
if(APPLE)
    list(APPEND OPTO_FORMATS AU)
endif()

juce_add_plugin(Opto
    PRODUCT_NAME "OPTO"
    COMPANY_NAME "eleukauno"
    BUNDLE_ID "com.eleukauno.opto"
    PLUGIN_MANUFACTURER_CODE Eleu
    PLUGIN_CODE Opt1
    FORMATS ${OPTO_FORMATS}
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx Dynamics
    AU_MAIN_TYPE kAudioUnitType_Effect)

target_sources(Opto PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(Opto PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(Opto
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Test interno (no hace falta para usar el plugin)
option(OPTO_BUILD_TESTS "Compilar test del plugin" OFF)
if(OPTO_BUILD_TESTS)
    juce_add_console_app(OptoTest PRODUCT_NAME "OptoTest")
    target_sources(OptoTest PRIVATE tests/plugin_test.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_compile_definitions(OptoTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="OPTO" JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(OptoTest PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_gui_basics)
endif()
