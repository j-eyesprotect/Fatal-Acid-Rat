#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace acid
{

// Palette "Matrix" : noir profond + vert acide, avec un rouge d'accent
// reserve a l'animation du titre (lettres qui s'allument en synchro avec
// le sequenceur). Volontairement sans reference visuelle a la TB-303.
// Partagee par le LookAndFeel et par les composants qui dessinent eux-memes
// leur contenu (StepSequencerView, titre anime) pour rester coherents.
namespace colours
{
    static const juce::Colour background = juce::Colour (0xff060a06);
    static const juce::Colour panel      = juce::Colour (0xff0d140d);
    static const juce::Colour panelLight = juce::Colour (0xff17231a);
    static const juce::Colour green      = juce::Colour (0xff39ff14);
    static const juce::Colour greenDim   = juce::Colour (0xff1f8a2a);
    static const juce::Colour greenDark  = juce::Colour (0xff123a16);
    static const juce::Colour accentRed  = juce::Colour (0xffff2d3c);
}

class AcidLookAndFeel : public juce::LookAndFeel_V4
{
public:
    AcidLookAndFeel()
    {
        setDefaultSansSerifTypefaceName ("Consolas");

        setColour (juce::ResizableWindow::backgroundColourId, colours::background);

        setColour (juce::Slider::rotarySliderFillColourId,    colours::green);
        setColour (juce::Slider::rotarySliderOutlineColourId, colours::greenDark);
        setColour (juce::Slider::textBoxTextColourId,         colours::green);
        setColour (juce::Slider::textBoxBackgroundColourId,   colours::panel);
        setColour (juce::Slider::textBoxOutlineColourId,      colours::greenDim);

        setColour (juce::Label::textColourId, colours::green);

        setColour (juce::ComboBox::backgroundColourId, colours::panel);
        setColour (juce::ComboBox::outlineColourId,    colours::greenDim);
        setColour (juce::ComboBox::textColourId,       colours::green);
        setColour (juce::ComboBox::arrowColourId,      colours::green);

        setColour (juce::PopupMenu::backgroundColourId,            colours::panel);
        setColour (juce::PopupMenu::textColourId,                  colours::green);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, colours::greenDark);
        setColour (juce::PopupMenu::highlightedTextColourId,       colours::green);

        setColour (juce::ToggleButton::textColourId, colours::green);

        setColour (juce::TextButton::buttonColourId,   colours::panel);
        setColour (juce::TextButton::buttonOnColourId, colours::greenDark);
        setColour (juce::TextButton::textColourOffId,  colours::green);
        setColour (juce::TextButton::textColourOnId,   colours::green);
    }

    // --- Typo des labels (Cutoff, Resonance, ...) : lecture "console",
    // en gras et legerement plus grande que la police par defaut, pour
    // casser l'effet "terminal plat". ------------------------------------
    juce::Font getLabelFont (juce::Label&) override
    {
        return juce::Font (juce::FontOptions (13.0f).withStyle ("Bold"));
    }

    // --- Police du selecteur (ComboBox) et de son menu deroulant ----------
    // Taille fixe et modeste, coherente avec le reste de l'UI : evite que
    // le texte (et donc la case et le menu deroulant) ne gonfle si la
    // ComboBox se retrouve avec des bounds hauts pour une raison ou une
    // autre (cf. LookAndFeel_V4::getComboBoxFont qui scale sinon avec la
    // hauteur du composant).
    juce::Font getComboBoxFont (juce::ComboBox&) override
    {
        // Agrandie (Phase 4h, retour utilisateur) pour que la case du
        // selecteur ait le meme poids visuel que les cadrans a cote.
        return juce::Font (juce::FontOptions (18.0f));
    }

    juce::Font getPopupMenuFont() override
    {
        // Un peu plus grande que la ComboBox elle-meme : la case reste
        // compacte mais le menu deroulant doit rester lisible (retour
        // utilisateur : la taille fixe precedente etait devenue trop petite).
        return juce::Font (juce::FontOptions (17.0f));
    }

    // --- Knobs -----------------------------------------------------------
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                            float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                            juce::Slider&) override
    {
        auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (4.0f);
        const auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto centre = bounds.getCentre();
        const auto angle  = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        // Halo diffus derriere tout le cadran : casse le plat du fond noir.
        g.setColour (colours::green.withAlpha (0.05f));
        g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

        // Piste de fond (arc complet)
        juce::Path backgroundArc;
        backgroundArc.addCentredArc (centre.x, centre.y, radius - 4.0f, radius - 4.0f,
                                      0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (colours::greenDark);
        g.strokePath (backgroundArc, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Arc de valeur, avec une legere lueur en dessous
        juce::Path valueArc;
        valueArc.addCentredArc (centre.x, centre.y, radius - 4.0f, radius - 4.0f,
                                 0.0f, rotaryStartAngle, angle, true);
        g.setColour (colours::green.withAlpha (0.35f));
        g.strokePath (valueArc, juce::PathStrokeType (7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (colours::green);
        g.strokePath (valueArc, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Petits "crans" de graduation autour du cadran (10 graduations),
        // pour un look plus instrument de mesure que simple potard plat.
        g.setColour (colours::greenDark);
        for (int i = 0; i <= 10; ++i)
        {
            const float t = (float) i / 10.0f;
            const float a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
            const auto p1 = centre.getPointOnCircumference (radius + 1.0f, a);
            const auto p2 = centre.getPointOnCircumference (radius + 4.0f, a);
            g.drawLine ({ p1, p2 }, 1.0f);
        }

        // Corps du bouton
        const auto knobRadius = radius - 10.0f;
        g.setColour (colours::panel);
        g.fillEllipse (centre.x - knobRadius, centre.y - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f);
        g.setColour (colours::greenDim);
        g.drawEllipse (centre.x - knobRadius, centre.y - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f, 1.2f);

        // Pointeur
        juce::Path pointer;
        const float pointerLength    = knobRadius * 0.82f;
        const float pointerThickness = 2.4f;
        pointer.addRectangle (-pointerThickness * 0.5f, -pointerLength, pointerThickness, pointerLength);
        pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (centre));
        g.setColour (colours::green);
        g.fillPath (pointer);
        g.fillEllipse (centre.x - 2.5f, centre.y - 2.5f, 5.0f, 5.0f);
    }

    // --- Case a cocher (bouton Seq) ---------------------------------------
    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                            bool /*highlighted*/, bool /*down*/) override
    {
        auto bounds = button.getLocalBounds().toFloat();
        const float boxSize = juce::jmin (18.0f, bounds.getHeight());
        auto box = bounds.removeFromLeft (boxSize).reduced (2.0f);

        g.setColour (colours::panel);
        g.fillRoundedRectangle (box, 2.0f);
        g.setColour (colours::greenDim);
        g.drawRoundedRectangle (box, 2.0f, 1.2f);

        if (button.getToggleState())
        {
            auto inner = box.reduced (3.5f);
            g.setColour (colours::green);
            g.fillRoundedRectangle (inner, 1.0f);
        }

        g.setColour (colours::green);
        g.setFont (juce::FontOptions (14.0f));
        g.drawFittedText (button.getButtonText(),
                           bounds.reduced (4.0f, 0.0f).getSmallestIntegerContainer(),
                           juce::Justification::centredLeft, 1);
    }

    // --- Boutons texte (ex : bouton d'aide "?") ---------------------------
    void drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                const juce::Colour&, bool isMouseOverButton, bool isButtonDown) override
    {
        auto bounds = button.getLocalBounds().toFloat().reduced (1.0f);

        auto fill = colours::panel;
        if (isButtonDown)
            fill = colours::greenDark;
        else if (isMouseOverButton)
            fill = colours::panelLight;

        g.setColour (fill);
        g.fillRoundedRectangle (bounds, 3.0f);
        g.setColour (colours::greenDim);
        g.drawRoundedRectangle (bounds, 3.0f, 1.0f);
    }

    // --- ComboBox (selecteur de waveform) ---------------------------------
    void drawComboBox (juce::Graphics& g, int width, int height, bool,
                        int, int, int, int, juce::ComboBox& box) override
    {
        auto bounds = juce::Rectangle<int> (0, 0, width, height).toFloat().reduced (1.0f);
        g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
        g.fillRoundedRectangle (bounds, 3.0f);
        g.setColour (box.findColour (juce::ComboBox::outlineColourId));
        g.drawRoundedRectangle (bounds, 3.0f, 1.0f);

        juce::Path arrow;
        const float arrowX = bounds.getRight() - 18.0f;
        const float arrowY = bounds.getCentreY();
        arrow.addTriangle (arrowX - 5.0f, arrowY - 3.0f, arrowX + 5.0f, arrowY - 3.0f, arrowX, arrowY + 4.5f);
        g.setColour (box.findColour (juce::ComboBox::arrowColourId));
        g.fillPath (arrow);
    }

    // --- Bulle d'aide (CallOutBox) -----------------------------------------
    void drawCallOutBoxBackground (juce::CallOutBox&, juce::Graphics& g,
                                    const juce::Path& path, juce::Image&) override
    {
        g.setColour (colours::panel.withAlpha (0.97f));
        g.fillPath (path);
        g.setColour (colours::greenDim);
        g.strokePath (path, juce::PathStrokeType (1.2f));
    }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AcidLookAndFeel)
};

} // namespace acid
