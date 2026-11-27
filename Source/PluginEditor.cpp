#include "PluginProcessor.h"
#include "PluginEditor.h"

AcidTB303AudioProcessorEditor::AcidTB303AudioProcessorEditor (AcidTB303AudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    setSize (400, 300);
}

AcidTB303AudioProcessorEditor::~AcidTB303AudioProcessorEditor() = default;

void AcidTB303AudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));

    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (20.0f));
    g.drawFittedText ("AcidTB303 - Phase 0 OK", getLocalBounds(), juce::Justification::centred, 1);
}

void AcidTB303AudioProcessorEditor::resized()
{
}
