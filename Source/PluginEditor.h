#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

class AcidTB303AudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit AcidTB303AudioProcessorEditor (AcidTB303AudioProcessor&);
    ~AcidTB303AudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    AcidTB303AudioProcessor& processorRef;

    // Interface de test "brute" (Phase 1/2) : juste de quoi piloter les
    // parametres pendant les tests sonores. Le design soigne (knobs
    // stylises façon 303, LEDs, etc.) vient en Phase 4.
    juce::Slider cutoffSlider, resonanceSlider, decaySlider, accentSlider;
    juce::Label  cutoffLabel, resonanceLabel, decayLabel, accentLabel, waveformLabel;
    juce::ComboBox waveformBox;

    // Clavier MIDI virtuel pour tester le son sans controleur physique :
    // relie a processorRef.keyboardState, lui-meme injecte dans le buffer
    // MIDI traite par processBlock.
    juce::MidiKeyboardComponent keyboard;

    using SliderAttachment   = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::unique_ptr<SliderAttachment>   cutoffAttachment;
    std::unique_ptr<SliderAttachment>   resonanceAttachment;
    std::unique_ptr<SliderAttachment>   decayAttachment;
    std::unique_ptr<SliderAttachment>   accentAttachment;
    std::unique_ptr<ComboBoxAttachment> waveformAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AcidTB303AudioProcessorEditor)
};
