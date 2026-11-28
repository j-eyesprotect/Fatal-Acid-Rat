#include "PluginProcessor.h"
#include "EditorComponent.h"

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
      keyboard (p.keyboardState, juce::KeyboardComponentBase::Orientation::horizontalKeyboard),
      sequencerView (p)
{
    setupSlider (cutoffSlider, *this);
    setupSlider (resonanceSlider, *this);
    setupSlider (decaySlider, *this);
    setupSlider (accentSlider, *this);
    setupSlider (glideSlider, *this);

    setupLabel (cutoffLabel, "Cutoff", *this);
    setupLabel (resonanceLabel, "Resonance", *this);
    setupLabel (decayLabel, "Decay", *this);
    setupLabel (accentLabel, "Accent", *this);
    setupLabel (waveformLabel, "Waveform", *this);
    setupLabel (glideLabel, "Glide", *this);

    waveformBox.addItem ("Saw", 1);
    waveformBox.addItem ("Square", 2);
    addAndMakeVisible (waveformBox);

    auto& apvts = processorRef.apvts;
    cutoffAttachment    = std::make_unique<SliderAttachment>   (apvts, AcidTB303AudioProcessor::cutoffParamId,    cutoffSlider);
    resonanceAttachment = std::make_unique<SliderAttachment>   (apvts, AcidTB303AudioProcessor::resonanceParamId, resonanceSlider);
    decayAttachment     = std::make_unique<SliderAttachment>   (apvts, AcidTB303AudioProcessor::decayParamId,     decaySlider);
    accentAttachment    = std::make_unique<SliderAttachment>   (apvts, AcidTB303AudioProcessor::accentParamId,    accentSlider);
    glideAttachment     = std::make_unique<SliderAttachment>   (apvts, AcidTB303AudioProcessor::glideTimeParamId, glideSlider);
    waveformAttachment  = std::make_unique<ComboBoxAttachment> (apvts, AcidTB303AudioProcessor::waveformParamId,  waveformBox);
    seqOnAttachment     = std::make_unique<ButtonAttachment>   (apvts, AcidTB303AudioProcessor::seqOnParamId,     seqOnButton);

    addAndMakeVisible (keyboard);
    keyboard.setAvailableRange (24, 96); // C1 a C7 : largement assez pour tester le registre basse du 303
    keyboard.setLowestVisibleKey (36);
    keyboard.grabKeyboardFocus();

    addAndMakeVisible (seqOnButton);
    addAndMakeVisible (sequencerView);

    addAndMakeVisible (helpButton);
    helpButton.onClick = [this] { showHelp(); };

    setSize (560, 360);

    startTimerHz (15);
    timerCallback(); // etat initial correct des visibilites des le premier affichage
}

AcidTB303AudioProcessorEditor::~AcidTB303AudioProcessorEditor() = default;

void AcidTB303AudioProcessorEditor::timerCallback()
{
    const bool seqOn = seqOnButton.getToggleState();

    keyboard.setVisible (! seqOn);
    sequencerView.setVisible (seqOn);
}

void AcidTB303AudioProcessorEditor::showHelp()
{
    auto* content = new juce::Label ({},
        "Sequenceur - commandes :\n"
        "\n"
        "Clic : active / desactive le pas\n"
        "Maj + clic : accent\n"
        "Alt + clic : slide (legato)\n"
        "Molette : change la note (+/- 1 demi-ton)");
    content->setJustificationType (juce::Justification::topLeft);
    content->setColour (juce::Label::textColourId, juce::Colours::white);
    content->setSize (260, 110);

    auto& box = juce::CallOutBox::launchAsynchronously (
        std::unique_ptr<juce::Component> (content),
        helpButton.getScreenBounds(),
        nullptr);
    box.setDismissalMouseClicksAreAlwaysConsumed (true);
}

void AcidTB303AudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));

    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (14.0f));
    g.drawFittedText ("Fatal-Acid-Rat - Phase 3 : glide/legato + accent + sequenceur",
                       getLocalBounds().removeFromTop (24),
                       juce::Justification::centred, 1);
}

void AcidTB303AudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (10);
    area.removeFromTop (26); // place pour le titre dessine dans paint()

    // Bouton Seq + bouton d'aide ("?") : petits, colles en haut a droite.
    auto seqButtonArea = area.removeFromTop (20);
    helpButton.setBounds (seqButtonArea.removeFromRight (20));
    seqButtonArea.removeFromRight (6); // petit espace entre les deux boutons
    seqOnButton.setBounds (seqButtonArea.removeFromRight (70));

    // Clavier et vue du sequenceur partagent la meme zone en bas : un seul
    // des deux est visible a la fois (voir timerCallback()).
    auto bottomArea = area.removeFromBottom (90);
    keyboard.setBounds (bottomArea);
    sequencerView.setBounds (bottomArea);

    const int numColumns  = 6; // 5 knobs + le selecteur de waveform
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
    layoutColumn (glideLabel, glideSlider);
    layoutColumn (waveformLabel, waveformBox);
}
