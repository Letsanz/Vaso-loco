cmake_minimum_required(VERSION 3.22)

# Runtime estático: el .vst3 no necesita Visual C++ Redistributable
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project(VasoLoco VERSION 2.0.0)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(VasoLoco
    COMPANY_NAME "Vaso Loco Audio"
    PRODUCT_NAME "Vaso Loco"
    PLUGIN_MANUFACTURER_CODE Vslc
    PLUGIN_CODE Vlc2
    FORMATS VST3 Standalone
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    VST3_CATEGORIES Fx Distortion
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(VasoLoco PRIVATE
    Source/PluginProcessor.cpp
    Source/Presets.cpp
    Source/PluginEditor.cpp)

target_compile_features(VasoLoco PRIVATE cxx_std_17)

target_compile_definitions(VasoLoco PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(VasoLoco
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
