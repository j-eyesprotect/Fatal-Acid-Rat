#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "StepSequencerView.h"

class AcidTB303AudioProcessorEditor : public juce::AudioProcessorEditor,
                                      private juce::Timer
{
public:
    explicit AcidTB303AudioProcessorEditor (AcidTB303AudioProcessor&);
    ~AcidTB303AudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    // Bascule l'affichage clavier <-> vue du sequenceur selon l'etat du
    // bouton Seq (qui peut aussi changer via l'automation Ableton, d'ou
    // le polling par timer plutot qu'un simple callback de bouton).
    void timerCallback() override;

    AcidTB303AudioProcessor& processorRef;

    // Interface de test "brute" (Phase 1/2) : juste de quoi piloter les
    // parametres pendant les tests sonores. Le design soigne (knobs
    // stylises façon 303, LEDs, etc.) vient en Phase 4.
    juce::Slider cutoffSlider, resonanceSlider, decaySlider, accentSlider, glideSlider;
    juce::Label  cutoffLabel, resonanceLabel, decayLabel, accentLabel, waveformLabel, glideLabel;
    juce::ComboBox waveformBox;

    // Clavier MIDI virtuel pour tester le son sans controleur physique :
    // relie a processorRef.keyboardState, lui-meme injecte dans le buffer
    // MIDI traite par processBlock. Masque quand le sequenceur est actif
    // (les deux modes ne jouent pas en meme temps).
    juce::MidiKeyboardComponent keyboard;

    // --- Sequenceur interne 16 pas (Phase 3.3) ---
    juce::ToggleButton    seqOnButton { "Seq" };
    acid::StepSequencerView sequencerView;

    // Petit bouton d'aide : affiche un rappel des commandes du sequenceur
    // (clic / Maj+clic / Alt+clic / molette) dans une bulle (CallOutBox).
    juce::TextButton helpButton { "?" };
    void showHelp();

    using SliderAttachment   = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment   = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAttachment>   cutoffAttachment;
    std::unique_ptr<SliderAttachment>   resonanceAttachment;
    std::unique_ptr<SliderAttachment>   decayAttachment;
    std::unique_ptr<SliderAttachment>   accentAttachment;
    std::unique_ptr<SliderAttachment>   glideAttachment;
    std::unique_ptr<ComboBoxAttachment> waveformAttachment;
    std::unique_ptr<ButtonAttachment>   seqOnAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AcidTB303AudioProcessorEditor)
};
