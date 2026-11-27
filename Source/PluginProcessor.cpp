#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <algorithm>
#include <cmath>

AcidTB303AudioProcessor::AcidTB303AudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
    , apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
    cutoffParam    = apvts.getRawParameterValue (cutoffParamId);
    resonanceParam = apvts.getRawParameterValue (resonanceParamId);
    decayParam     = apvts.getRawParameterValue (decayParamId);
    accentParam    = apvts.getRawParameterValue (accentParamId);
    waveformParam  = apvts.getRawParameterValue (waveformParamId);
}

AcidTB303AudioProcessor::~AcidTB303AudioProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout AcidTB303AudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Cutoff : plage et "skew" (courbe de reponse du slider) pensees pour
    // un ressenti musical -- la majorite du mouvement du slider se passe
    // dans le bas/medium du spectre, la ou se joue l'essentiel du son acid.
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { cutoffParamId, 1 },
        "Cutoff",
        juce::NormalisableRange<float> (20.0f, 5000.0f, 0.01f, 0.3f),
        800.0f,
        juce::AudioParameterFloatAttributes().withLabel ("Hz")));

    // Resonance : 0 a 1 = plage "normale", jusqu'a 1.3 pour pousser dans
    // l'auto-oscillation franche (cf. DiodeLadderFilter::setResonance).
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { resonanceParamId, 1 },
        "Resonance",
        juce::NormalisableRange<float> (0.0f, 1.3f, 0.001f),
        0.5f));

    // Decay : de tres court/percussif a plusieurs secondes de traine.
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { decayParamId, 1 },
        "Decay",
        juce::NormalisableRange<float> (0.02f, 3.0f, 0.001f, 0.4f),
        0.3f,
        juce::AudioParameterFloatAttributes().withLabel ("s")));

    // Accent : amplifie l'effet de la velocite MIDI sur l'enveloppe de
    // filtre et le volume. Le sequenceur interne avec accent par pas
    // viendra en Phase 3 ; pour l'instant, c'est la velocite de la note
    // MIDI jouee qui determine l'intensite de l'accent applique.
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { accentParamId, 1 },
        "Accent",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f),
        0.0f));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { waveformParamId, 1 },
        "Waveform",
        juce::StringArray { "Saw", "Square" },
        0));

    return { params.begin(), params.end() };
}

void AcidTB303AudioProcessor::prepareToPlay (double sampleRate, int /*samplesPerBlock*/)
{
    currentSampleRate = sampleRate;

    oscillator.setSampleRate (sampleRate);
    filter.setSampleRate (sampleRate);
    filter.reset();
    envelope.setSampleRate (sampleRate);

    heldNotes.clear();
    currentNote = -1;
    currentVelocity01 = 0.0f;
    voiceActive = false;
}

void AcidTB303AudioProcessor::releaseResources()
{
}

bool AcidTB303AudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        || layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono();
}

void AcidTB303AudioProcessor::handleNoteOn (int midiNote, float velocity01)
{
    // Retire la note de la pile si elle y etait deja (cas d'un re-appui
    // rapide de la meme touche), puis la remet en tete : priorite
    // "derniere note jouee", classique sur un synthe mono.
    heldNotes.erase (std::remove (heldNotes.begin(), heldNotes.end(), midiNote), heldNotes.end());
    heldNotes.push_back (midiNote);

    currentNote       = midiNote;
    currentVelocity01 = velocity01;
    voiceActive       = true;

    oscillator.setFrequency (juce::MidiMessage::getMidiNoteInHertz (midiNote));
    oscillator.resetPhase();
    envelope.trigger();
}

void AcidTB303AudioProcessor::handleNoteOff (int midiNote)
{
    heldNotes.erase (std::remove (heldNotes.begin(), heldNotes.end(), midiNote), heldNotes.end());

    if (midiNote != currentNote)
        return; // une autre note est deja la note active au premier plan

    if (! heldNotes.empty())
    {
        // Reprend la note precedente encore maintenue, SANS redeclencher
        // l'enveloppe (comportement mono classique). Le vrai glide/legato
        // (portamento de hauteur progressif) viendra en Phase 3.
        currentNote = heldNotes.back();
        oscillator.setFrequency (juce::MidiMessage::getMidiNoteInHertz (currentNote));
    }
    else
    {
        // Plus aucune touche maintenue : on NE coupe PAS le son. Comme sur
        // le vrai TB-303, l'enveloppe de decay continue jusqu'au bout,
        // independamment du relachement de la touche.
        voiceActive = false;
    }
}

void AcidTB303AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    const auto totalNumInputChannels  = getTotalNumInputChannels();
    const auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    // Injecte les notes jouees depuis le clavier virtuel a l'ecran dans le
    // meme buffer MIDI que les eventuelles notes venant d'Ableton / d'un
    // controleur physique, pour qu'elles passent par exactement le meme
    // chemin de traitement ci-dessous.
    keyboardState.processNextMidiBuffer (midiMessages, 0, buffer.getNumSamples(), true);

    // Traitement des messages MIDI. Simplification actuelle : tous les
    // evenements du buffer sont appliques "en bloc" avant de generer
    // l'audio, donc le declenchement n'est pas rigoureusement cale a
    // l'echantillon pres a l'interieur d'un buffer. Suffisant pour les
    // premiers tests au clavier MIDI ; a affiner plus tard si besoin
    // (traitement evenement par evenement avec sous-blocs).
    for (const auto metadata : midiMessages)
    {
        const auto message = metadata.getMessage();

        if (message.isNoteOn())
            handleNoteOn (message.getNoteNumber(), message.getFloatVelocity());
        else if (message.isNoteOff())
            handleNoteOff (message.getNoteNumber());
    }

    oscillator.setWaveform (waveformParam->load() < 0.5f ? acid::Waveform::saw : acid::Waveform::square);

    const float baseCutoffHz = cutoffParam->load();
    const float resonance01  = resonanceParam->load();
    const float accentAmount = accentParam->load();

    envelope.setDecayTime (decayParam->load());

    const int numSamples = buffer.getNumSamples();
    auto* left  = buffer.getNumChannels() > 0 ? buffer.getWritePointer (0) : nullptr;
    auto* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;

    // L'accent n'a d'effet que sur la note en cours, proportionnellement a
    // sa velocite MIDI : accentAmount (parametre, 0-1) fixe l'intensite
    // maximale de ce boost, currentVelocity01 determine a quel point il
    // s'applique note par note.
    const float accentFactor = voiceActive ? (accentAmount * currentVelocity01) : 0.0f;

    for (int n = 0; n < numSamples; ++n)
    {
        const float envValue = envelope.getNextValue();

        // L'enveloppe module le cutoff vers le haut (balayage de filtre
        // caracteristique du 303) : +filterEnvDepthOctaves octaves au pic
        // de l'enveloppe, davantage si un accent est actif sur cette note.
        const float cutoffMod = baseCutoffHz
            * std::pow (2.0f, filterEnvDepthOctaves * envValue * (1.0f + accentFactor));

        filter.setCutoff ((double) cutoffMod);
        filter.setResonance ((double) resonance01);

        const float oscSample = oscillator.getNextSample();
        const float filtered  = filter.processSample (oscSample);

        // Amplitude pilotee directement par l'enveloppe (+ accent), avec
        // une legere marge de gain pour eviter l'ecretage sur les pics de
        // resonance/accent.
        const float amplitude  = envValue * (1.0f + accentFactor);
        const float outSample  = filtered * amplitude * 0.8f;

        if (left)  left[n]  = outSample;
        if (right) right[n] = outSample;
    }
}

juce::AudioProcessorEditor* AcidTB303AudioProcessor::createEditor()
{
    return new AcidTB303AudioProcessorEditor (*this);
}

void AcidTB303AudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void AcidTB303AudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));

    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AcidTB303AudioProcessor();
}
