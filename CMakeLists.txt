cmake_minimum_required(VERSION 3.22)

project(FatalAcidRat VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Chemin vers le SDK JUCE extrait
add_subdirectory(../juce-9.0.6-windows/JUCE JUCE)

juce_add_plugin(FatalAcidRat
    COMPANY_NAME "FatalRat"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Frat
    PLUGIN_CODE Acd1
    FORMATS VST3 Standalone
    PRODUCT_NAME "Fatal-Acid-Rat")

juce_add_binary_data(FatalAcidRatAssets
    SOURCES
        Source/Assets/FatalAcidRatLogo.png)

target_sources(FatalAcidRat
    PRIVATE
        Source/PluginProcessor.cpp
        Source/EditorComponent.cpp
        Source/Oscillator.h
        Source/DiodeLadderFilter.h
        Source/Envelope.h
        Source/Sequencer.h
        Source/StepSequencerView.h
        Source/AcidLookAndFeel.h)

target_compile_definitions(FatalAcidRat
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(FatalAcidRat
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        FatalAcidRatAssets
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
