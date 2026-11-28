#include "PluginProcessor.h"
#include "EditorComponent.h"
#include <BinaryData.h>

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
    logoImage = juce::ImageFileFormat::loadFrom (BinaryData::FatalAcidRatLogo_png, (size_t) BinaryData::FatalAcidRatLogo_pngSize);

    setLookAndFeel (&lookAndFeel);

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

    // Habillage "Matrix" du clavier (Phase 4e) : touches blanches en noir,
    // dieses/bemols en vert acide, pour rester dans la palette du plugin
    // plutot que le noir/blanc par defaut de JUCE.
    keyboard.setColour (juce::MidiKeyboardComponent::whiteNoteColourId,          acid::colours::panel);
    keyboard.setColour (juce::MidiKeyboardComponent::blackNoteColourId,         acid::colours::green);
    keyboard.setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId,  acid::colours::greenDim);
    keyboard.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, acid::colours::green.withAlpha (0.3f));
    keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId,    acid::colours::green.withAlpha (0.5f));
    keyboard.setColour (juce::MidiKeyboardComponent::textLabelColourId,         acid::colours::green);
    keyboard.setColour (juce::MidiKeyboardComponent::shadowColourId,            juce::Colours::transparentBlack);

    // Pas de defilement : la largeur des touches est recalculee dans
    // resized() pour que la plage entiere (24-96) occupe exactement toute
    // la largeur de la fenetre, sans zone vide a droite.
    keyboard.setScrollButtonsVisible (false);

    addAndMakeVisible (seqOnButton);
    addAndMakeVisible (sequencerView);

    addAndMakeVisible (helpButton);
    helpButton.onClick = [this] { showHelp(); };

    // Fenetre agrandie (Phase 4b), puis re-agrandie en 4d pour laisser
    // respirer le logo complet en fond d'ecran (image fournie par
    // l'utilisateur, non recadree -- voir paint()).
    setSize (860, 560);

    startTimerHz (15);
    timerCallback(); // etat initial correct des visibilites des le premier affichage
}

AcidTB303AudioProcessorEditor::~AcidTB303AudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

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
    content->setColour (juce::Label::textColourId, acid::colours::green);
    content->setSize (260, 110);

    auto& box = juce::CallOutBox::launchAsynchronously (
        std::unique_ptr<juce::Component> (content),
        helpButton.getScreenBounds(),
        nullptr);
    box.setDismissalMouseClicksAreAlwaysConsumed (true);
}

void AcidTB303AudioProcessorEditor::drawCornerBrackets (juce::Graphics& g, juce::Rectangle<int> area)
{
    // Petits "cadres" en coin façon HUD : casse le rectangle plat sans
    // dessiner une bordure complete autour de toute la fenetre.
    const float len = 20.0f;
    const auto b = area.toFloat();

    g.setColour (acid::colours::greenDim);

    auto corner = [&] (juce::Point<float> p, float dx, float dy)
    {
        g.drawLine (p.x, p.y, p.x + dx * len, p.y, 1.5f);
        g.drawLine (p.x, p.y, p.x, p.y + dy * len, 1.5f);
    };

    corner (b.getTopLeft(),      1.0f,  1.0f);
    corner (b.getTopRight(),    -1.0f,  1.0f);
    corner (b.getBottomLeft(),   1.0f, -1.0f);
    corner (b.getBottomRight(), -1.0f, -1.0f);
}

void AcidTB303AudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));

    // Logo fourni par l'utilisateur (Phase 4d) : image entiere, non
    // recadree, utilisee en fond de toute la fenetre -- y compris derriere
    // le panneau des knobs, comme demande explicitement. Calcul manuel du
    // rectangle "contain" (image entiere toujours visible, jamais rognee,
    // proportions conservees, lettrboxing eventuel sur un seul axe) plutot
    // que de se fier a un flag RectanglePlacement, pour etre certain qu'il
    // n'y ait jamais de recadrage.
    if (! logoImage.isNull())
    {
        const auto bounds      = getLocalBounds().toFloat();
        const float imgAspect  = (float) logoImage.getWidth() / (float) logoImage.getHeight();
        const float boundsAspect = bounds.getWidth() / bounds.getHeight();

        juce::Rectangle<float> dest;
        if (imgAspect > boundsAspect)
        {
            // Image relativement plus large que la fenetre : on cale sur la largeur.
            const float h = bounds.getWidth() / imgAspect;
            dest = { 0.0f, (bounds.getHeight() - h) * 0.5f, bounds.getWidth(), h };
        }
        else
        {
            // Image relativement plus haute que la fenetre : on cale sur la hauteur.
            const float w = bounds.getHeight() * imgAspect;
            dest = { (bounds.getWidth() - w) * 0.5f, 0.0f, w, bounds.getHeight() };
        }

        g.setOpacity (1.0f);
        g.drawImage (logoImage, dest, juce::RectanglePlacement::stretchToFit);
    }

    drawCornerBrackets (g, getLocalBounds().reduced (6));

    // Panneaux regroupant visuellement les knobs et le bas de l'UI
    // (clavier/sequenceur), calcules dans resized(). Dessines par-dessus le
    // logo pour garder les commandes lisibles.
    g.setColour (acid::colours::panel.withAlpha (0.55f));
    g.fillRoundedRectangle (knobsPanelBounds.toFloat(), 6.0f);
    g.fillRoundedRectangle (bottomPanelBounds.toFloat(), 6.0f);

    g.setColour (acid::colours::greenDark);
    g.drawRoundedRectangle (knobsPanelBounds.toFloat(), 6.0f, 1.0f);
    g.drawRoundedRectangle (bottomPanelBounds.toFloat(), 6.0f, 1.0f);
}

void AcidTB303AudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (14);

    // Bouton Seq + bouton d'aide ("?") : petits, colles en haut a droite.
    auto seqButtonArea = area.removeFromTop (24);
    helpButton.setBounds (seqButtonArea.removeFromRight (24));
    seqButtonArea.removeFromRight (8); // petit espace entre les deux boutons
    seqOnButton.setBounds (seqButtonArea.removeFromRight (80));

    area.removeFromTop (10);

    // Clavier et vue du sequenceur partagent la meme zone en bas : un seul
    // des deux est visible a la fois (voir timerCallback()). Zone agrandie
    // par rapport a la Phase 4 pour que le nom des notes reste lisible.
    auto bottomArea = area.removeFromBottom (120);
    keyboard.setBounds (bottomArea);
    sequencerView.setBounds (bottomArea);
    bottomPanelBounds = bottomArea.expanded (6);

    // Largeur de touche recalculee pour que la plage entiere (24-96, soit
    // 43 touches blanches) occupe exactement toute la largeur disponible,
    // sans zone vide a droite (Phase 4e, retour utilisateur).
    {
        static const bool isWhiteKey[12] = { true, false, true, false, true, true,
                                             false, true, false, true, false, true };
        int whiteKeyCount = 0;
        for (int note = 24; note <= 96; ++note)
            if (isWhiteKey[note % 12])
                ++whiteKeyCount;

        if (whiteKeyCount > 0)
            keyboard.setKeyWidth ((float) bottomArea.getWidth() / (float) whiteKeyCount);
    }

    area.removeFromBottom (10);
    knobsPanelBounds = area.expanded (6);

    const int numColumns  = 6; // 5 knobs + le selecteur de waveform

    // Potards agrandis de 25% (Phase 4g, retour utilisateur) par rapport a
    // la taille compacte de la Phase 4e. La colonne du selecteur de
    // waveform reste plus etroite : son contenu (case + fleche) n'a pas
    // besoin de la meme largeur qu'un cadran.
    constexpr int knobColumnWidth      = 138; // 110 * 1.25
    constexpr int waveformColumnWidth  = 130; // Phase 4h : case agrandie, un peu plus de place
    constexpr int knobControlHeight    = 138; // 110 * 1.25
    constexpr int waveformControlHeight = 34; // Phase 4h (retour utilisateur) : case encore
                                               // trop petite a 26px, agrandie pour avoir le
                                               // meme poids visuel que les cadrans a cote

    const int rowWidth   = knobColumnWidth * (numColumns - 1) + waveformColumnWidth;
    const int sideMargin = juce::jmax (0, (area.getWidth() - rowWidth) / 2);
    area.removeFromLeft  (sideMargin);
    area.removeFromRight (sideMargin);

    // Bloc de potards redescendu vers le milieu vertical de la fenetre
    // (Phase 4g, retour utilisateur) : auparavant colle juste sous les
    // boutons Seq/aide, avec tout l'espace libre laisse en dessous. On
    // centre desormais le bloc (nom + cadran) dans la hauteur disponible.
    const int knobBlockHeight = 22 + knobControlHeight;
    const int verticalSlack   = juce::jmax (0, area.getHeight() - knobBlockHeight);
    area.removeFromTop (verticalSlack / 2);

    // Colonnes compactes (Phase 4e, retour utilisateur) : le nom juste
    // au-dessus du controle, la valeur juste en dessous -- plutot que
    // d'etirer le controle sur toute la hauteur de la colonne (ce qui
    // laissait un grand vide entre le cadran et sa valeur affichee tout en
    // bas). L'espace libere en dessous laisse voir le logo en fond.
    auto layoutColumn = [&] (juce::Label& label, juce::Component& control, int controlHeight, int columnWidth)
    {
        auto column = area.removeFromLeft (columnWidth);
        label.setBounds (column.removeFromTop (22));
        control.setBounds (column.removeFromTop (controlHeight).reduced (8));
    };

    layoutColumn (cutoffLabel, cutoffSlider, knobControlHeight, knobColumnWidth);
    layoutColumn (resonanceLabel, resonanceSlider, knobControlHeight, knobColumnWidth);
    layoutColumn (decayLabel, decaySlider, knobControlHeight, knobColumnWidth);
    layoutColumn (accentLabel, accentSlider, knobControlHeight, knobColumnWidth);
    layoutColumn (glideLabel, glideSlider, knobControlHeight, knobColumnWidth);
    layoutColumn (waveformLabel, waveformBox, waveformControlHeight, waveformColumnWidth);
}
