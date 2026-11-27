#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    void setupSlider (juce::Slider& slider, juce::Component& parent)
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 18);
        parent.addAndMakeVisible (slider);
    }

    void setupLabel (juce::Label& label, const juce::String& text, juce::Component& parent)
    {
        label.setText (text, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        parent.addAndMakeVisible (label);
    }
}

AcidTB303AudioProcessorEditor::AcidTB303AudioProcessorEditor (AcidTB303AudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p),
      keyboard (p.keyboardState, juce::KeyboardComponentBase::Orientation::horizontalKeyboard)
{
    setupSlider (cutoffSlider, *this);
    setupSlider (resonanceSlider, *this);
    setupSlider (decaySlider, *this);
    setupSlider (accentSlider, *this);

    setupLabel (cutoffLabel, "Cutoff", *this);
    setupLabel (resonanceLabel, "Resonance", *this);
    setupLabel (decayLabel, "Decay", *this);
    setupLabel (accentLabel, "Accent", *this);
    setupLabel (waveformLabel, "Waveform", *this);

    waveformBox.addItem ("Saw", 1);
    waveformBox.addItem ("Square", 2);
    addAndMakeVisible (waveformBox);

    auto& apvts = processorRef.apvts;
    cutoffAttachment    = std::make_unique<SliderAttachment>   (apvts, AcidTB303AudioProcessor::cutoffParamId,    cutoffSlider);
    resonanceAttachment = std::make_unique<SliderAttachment>   (apvts, AcidTB303AudioProcessor::resonanceParamId, resonanceSlider);
    decayAttachment     = std::make_unique<SliderAttachment>   (apvts, AcidTB303AudioProcessor::decayParamId,     decaySlider);
    accentAttachment    = std::make_unique<SliderAttachment>   (apvts, AcidTB303AudioProcessor::accentParamId,    accentSlider);
    waveformAttachment  = std::make_unique<ComboBoxAttachment> (apvts, AcidTB303AudioProcessor::waveformParamId,  waveformBox);

    addAndMakeVisible (keyboard);
    keyboard.setAvailableRange (24, 96); // C1 a C7 : largement assez pour tester le registre basse du 303
    keyboard.setLowestVisibleKey (36);
    keyboard.grabKeyboardFocus();

    setSize (480, 360);
}

AcidTB303AudioProcessorEditor::~AcidTB303AudioProcessorEditor() = default;

void AcidTB303AudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));

    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (14.0f));
    g.drawFittedText ("AcidTB303 - Phase 2 : oscillateur + filtre + enveloppe",
                       getLocalBounds().removeFromTop (24),
                       juce::Justification::centred, 1);
}

void AcidTB303AudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (10);
    area.removeFromTop (26); // place pour le titre dessine dans paint()

    auto keyboardArea = area.removeFromBottom (90);
    keyboard.setBounds (keyboardArea);

    const int numColumns  = 5; // 4 knobs + le selecteur de waveform
    const int columnWidth = area.getWidth() / numColumns;

    auto layoutColumn = [&] (juce::Label& label, juce::Component& control)
    {
        auto column = area.removeFromLeft (columnWidth);
        label.setBounds (column.removeFromTop (18));
        control.setBounds (column.reduced (5));
    };

    layoutColumn (cutoffLabel, cutoffSlider);
    layoutColumn (resonanceLabel, resonanceSlider);
    layoutColumn (decayLabel, decaySlider);
    layoutColumn (accentLabel, accentSlider);
    layoutColumn (waveformLabel, waveformBox);
}
