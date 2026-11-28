#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "AcidLookAndFeel.h"

namespace acid
{

// Vue des 16 pas du sequenceur interne (Phase 3.3).
//
// Interactions :
//   - clic simple       : active/desactive le pas (silence si desactive)
//   - Maj + clic         : bascule l'accent du pas
//   - Alt + clic         : bascule le slide (glisse depuis le pas precedent)
//   - molette (sur un pas) : monte/descend la hauteur du pas d'un demi-ton
//
// Pas de clic droit utilise ici (reserve a d'eventuels menus contextuels
// plus tard). Un timer rafraichit l'affichage pour surligner le pas en
// cours de lecture (sequencerCurrentStep, mis a jour par le thread audio).
class StepSequencerView : public juce::Component,
                           private juce::Timer
{
public:
    explicit StepSequencerView (AcidTB303AudioProcessor& processorToUse)
        : processor (processorToUse)
    {
        startTimerHz (30);
    }

    void paint (juce::Graphics& g) override
    {
        const auto bounds     = getLocalBounds().toFloat();
        const int  numSteps   = AcidTB303AudioProcessor::sequencerNumSteps;
        const float cellWidth = bounds.getWidth() / (float) numSteps;
        const int  activeStep = processor.sequencerCurrentStep.load();

        for (int i = 0; i < numSteps; ++i)
        {
            auto& step = processor.sequencerSteps[(size_t) i];

            auto cell = bounds.withX (bounds.getX() + (float) i * cellWidth)
                              .withWidth (cellWidth - 2.0f);

            const bool enabled = step.enabled.load();
            const bool accent  = step.accent.load();
            const bool slide   = step.slide.load();

            juce::Colour fill         = colours::panel;
            juce::Colour border       = colours::greenDark;
            juce::Colour noteTextCol  = colours::greenDim;

            if (enabled)
            {
                if (accent)
                {
                    // Pas accentue : plein vert vif (le plus lumineux de la
                    // grille), texte sombre pour rester lisible dessus.
                    fill        = colours::green;
                    border      = colours::green;
                    noteTextCol = colours::background;
                }
                else
                {
                    fill        = colours::greenDark;
                    border      = colours::greenDim;
                    noteTextCol = colours::green;
                }
            }

            g.setColour (fill);
            g.fillRoundedRectangle (cell, 4.0f);

            g.setColour (border);
            g.drawRoundedRectangle (cell, 4.0f, 1.0f);

            // Pas en cours de lecture : lisere vert vif par-dessus, avec une
            // legere lueur, quel que soit l'etat du pas.
            if (i == activeStep)
            {
                g.setColour (colours::green.withAlpha (0.25f));
                g.fillRoundedRectangle (cell.expanded (1.5f), 5.0f);
                g.setColour (colours::green);
                g.drawRoundedRectangle (cell.reduced (0.5f), 4.0f, 2.2f);
            }

            // Glide depuis le pas precedent : petit repere sombre en coin,
            // visible aussi bien sur un pas sombre qu'accentue.
            if (slide)
            {
                juce::Path marker;
                marker.addTriangle (cell.getX(), cell.getBottom(),
                                     cell.getX() + 9.0f, cell.getBottom(),
                                     cell.getX(), cell.getBottom() - 9.0f);
                g.setColour (colours::background);
                g.fillPath (marker);
            }

            // Repere visuel toutes les 4 pas (temps), comme les groupes
            // de 4 du sequenceur du vrai 303.
            if (i % 4 == 0 && i != 0)
            {
                g.setColour (colours::background.withAlpha (0.8f));
                g.fillRect (juce::Rectangle<float> (bounds.getX() + (float) i * cellWidth - 1.0f,
                                                     bounds.getY(), 2.0f, bounds.getHeight()));
            }

            // Nom de la note, en bas de chaque pas actif -- agrandi en
            // Phase 4b pour rester lisible dans la fenetre elargie.
            if (enabled)
            {
                g.setColour (noteTextCol);
                g.setFont (juce::FontOptions (12.0f).withStyle ("Bold"));
                g.drawFittedText (juce::MidiMessage::getMidiNoteName (step.note.load(), true, true, 3),
                                   cell.reduced (1.0f, 2.0f).getSmallestIntegerContainer(),
                                   juce::Justification::centredBottom, 1);
            }
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        const int stepIndex = stepIndexForX (e.position.x);
        if (stepIndex < 0)
            return;

        auto& step = processor.sequencerSteps[(size_t) stepIndex];

        if (e.mods.isShiftDown())
            step.accent.store (! step.accent.load());
        else if (e.mods.isAltDown())
            step.slide.store (! step.slide.load());
        else
            step.enabled.store (! step.enabled.load());

        repaint();
    }

    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override
    {
        const int stepIndex = stepIndexForX (e.position.x);
        if (stepIndex < 0)
            return;

        auto& step = processor.sequencerSteps[(size_t) stepIndex];
        const int delta   = wheel.deltaY > 0.0f ? 1 : -1;
        const int newNote = juce::jlimit (0, 127, step.note.load() + delta);
        step.note.store (newNote);

        repaint();
    }

private:
    void timerCallback() override { repaint(); }

    int stepIndexForX (float x) const
    {
        const int   numSteps  = AcidTB303AudioProcessor::sequencerNumSteps;
        const float cellWidth = (float) getWidth() / (float) numSteps;
        const int   index     = (int) (x / cellWidth);
        return (index >= 0 && index < numSteps) ? index : -1;
    }

    AcidTB303AudioProcessor& processor;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StepSequencerView)
};

} // namespace acid
