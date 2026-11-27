#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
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

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AcidTB303AudioProcessorEditor)
};
