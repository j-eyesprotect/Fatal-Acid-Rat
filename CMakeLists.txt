cmake_minimum_required(VERSION 3.22)

project(AcidTB303 VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Chemin vers le SDK JUCE extrait
add_subdirectory(../juce-9.0.6-windows/JUCE JUCE)

juce_add_plugin(AcidTB303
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
    PRODUCT_NAME "AcidTB303")

target_sources(AcidTB303
    PRIVATE
        Source/PluginProcessor.cpp
        Source/EditorComponent.cpp
        Source/Oscillator.h
        Source/DiodeLadderFilter.h
        Source/Envelope.h
        Source/Sequencer.h
        Source/StepSequencerView.h)

target_compile_definitions(AcidTB303
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(AcidTB303
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# ATTENTION : renommage temporaire du binaire Standalone uniquement, le
# temps de contourner une ancienne instance d'AcidTB303.exe restee bloquee
# en memoire (verrouille le fichier a l'ecriture). Le nom de la fenetre/du
# plugin (PRODUCT_NAME) ne change pas, seul le nom de fichier .exe change.
# A RETIRER une fois l'ancien processus ferme manuellement.
if (TARGET AcidTB303_Standalone)
    set_target_properties(AcidTB303_Standalone PROPERTIES OUTPUT_NAME "AcidTB303_dev")
endif()
