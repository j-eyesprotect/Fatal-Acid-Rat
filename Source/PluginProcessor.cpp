#include "PluginProcessor.h"
#include "PluginEditor.h"

AcidTB303AudioProcessor::AcidTB303AudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
}

AcidTB303AudioProcessor::~AcidTB303AudioProcessor() = default;

void AcidTB303AudioProcessor::prepareToPlay (double /*sampleRate*/, int /*samplesPerBlock*/)
{
    // Rien a preparer pour l'instant : le plugin ne fait encore que du silence.
}

void AcidTB303AudioProcessor::releaseResources()
{
}

bool AcidTB303AudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        || layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono();
}

void AcidTB303AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    // Etape 0 : on ne genere aucun son, on se contente de laisser le buffer a zero
    // et de consommer les messages MIDI sans les traiter. Ca permet de verifier
    // que le plugin se charge et tourne correctement dans Ableton avant d'ecrire
    // le moindre DSP.
    buffer.clear();
    midiMessages.clear();
}

juce::AudioProcessorEditor* AcidTB303AudioProcessor::createEditor()
{
    return new AcidTB303AudioProcessorEditor (*this);
}

void AcidTB303AudioProcessor::getStateInformation (juce::MemoryBlock& /*destData*/)
{
}

void AcidTB303AudioProcessor::setStateInformation (const void* /*data*/, int /*sizeInBytes*/)
{
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AcidTB303AudioProcessor();
}
