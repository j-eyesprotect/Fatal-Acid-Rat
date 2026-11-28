#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include <array>
#include <vector>

#include "Oscillator.h"
#include "DiodeLadderFilter.h"
#include "Envelope.h"
#include "Sequencer.h"

class AcidTB303AudioProcessor : public juce::AudioProcessor
{
public:
    AcidTB303AudioProcessor();
    ~AcidTB303AudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }

    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Arbre de parametres JUCE : expose cutoff/resonance/decay/accent/waveform
    // pour l'interface ET pour l'automation dans Ableton.
    juce::AudioProcessorValueTreeState apvts;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // IDs des parametres, partages avec l'editeur pour les attachments.
    static constexpr const char* cutoffParamId    = "cutoff";
    static constexpr const char* resonanceParamId = "resonance";
    static constexpr const char* decayParamId     = "decay";
    static constexpr const char* accentParamId    = "accent";
    static constexpr const char* waveformParamId  = "waveform";
    static constexpr const char* glideTimeParamId = "glideTime";
    static constexpr const char* seqOnParamId     = "seqOn";

    // Etat de clavier MIDI virtuel : permet de tester le son directement
    // depuis l'interface (clavier a l'ecran), sans controleur MIDI
    // physique branche. Partage avec l'editeur, qui y attache un
    // juce::MidiKeyboardComponent.
    juce::MidiKeyboardState keyboardState;

    // --- Sequenceur interne 16 pas (Phase 3.3) ---
    // Quand le parametre "Seq" est actif, processBlock ignore le clavier
    // MIDI/virtuel et pilote l'oscillateur/l'enveloppe directement depuis
    // ce pattern, cale sur la position/tempo de l'hote (play/stop + BPM
    // d'Ableton). Les pas sont exposes publiquement (lus/ecrits depuis
    // l'editeur, thread message) ; sequencerCurrentStep permet a
    // l'interface de surligner le pas en cours de lecture.
    static constexpr int sequencerNumSteps = 16;
    std::array<acid::SequencerStep, sequencerNumSteps> sequencerSteps;
    std::atomic<int> sequencerCurrentStep { -1 };

private:
    // --- Gestion monophonique avec glide/legato (Phase 3) ---
    // Pile des notes MIDI actuellement maintenues, pour une priorite
    // "derniere note jouee" classique sur un synthe mono : si on relache
    // la note la plus recente alors qu'une autre est encore maintenue,
    // on reprend la precedente sans redeclencher l'enveloppe (et en
    // glissant vers elle si le glide est actif).
    std::vector<int> heldNotes;
    int currentNote          = -1;
    float currentVelocity01  = 0.0f;
    bool  voiceActive        = false;

    void handleNoteOn (int midiNote, float velocity01);
    void handleNoteOff (int midiNote);

    // --- Moteur du sequenceur interne (Phase 3.3) ---
    void processSequencer (int numSamples);
    void sequencerTriggerStep (int stepIndex);

    int lastTriggeredSequencerStep = -1;

    acid::Oscillator       oscillator;
    acid::DiodeLadderFilter filter;
    acid::DecayEnvelope     envelope;

    // Profondeur (en octaves) de la modulation de cutoff par l'enveloppe de
    // filtre : constante "a l'oreille" pour l'instant (pas encore un
    // parametre expose), caracteristique du balayage de filtre acid du 303.
    // A ajuster facilement ici si le balayage semble trop faible/fort une
    // fois teste.
    static constexpr float filterEnvDepthOctaves = 4.0f;

    double currentSampleRate = 44100.0;

    // Pointeurs bruts (atomiques) vers les valeurs courantes des parametres,
    // recuperes une seule fois a la construction : evite de refaire une
    // recherche par nom a chaque echantillon dans processBlock.
    std::atomic<float>* cutoffParam    = nullptr;
    std::atomic<float>* resonanceParam = nullptr;
    std::atomic<float>* decayParam     = nullptr;
    std::atomic<float>* accentParam    = nullptr;
    std::atomic<float>* waveformParam  = nullptr;
    std::atomic<float>* glideTimeParam = nullptr;
    std::atomic<float>* seqOnParam     = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AcidTB303AudioProcessor)
};
