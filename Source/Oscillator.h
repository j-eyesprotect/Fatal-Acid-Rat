#pragma once

#include <cmath>

namespace acid
{

enum class Waveform
{
    saw = 0,
    square
};

// Oscillateur bande-limitee (technique PolyBLEP) : dent-de-scie et carre.
//
// Une dent-de-scie ou un carre generes "brutalement" (juste avec un test
// phase < 0.5, etc.) ont des discontinuites (sauts brusques) a chaque
// periode. Numeriquement, ces sauts contiennent des harmoniques au-dela
// de la frequence de Nyquist, qui se "replient" dans le spectre audible
// sous forme de bruit dissonant (aliasing), surtout genant sur les notes
// aigues.
//
// PolyBLEP ("Polynomial Band-Limited Step") corrige chaque discontinuite
// en lui superposant un petit polynome correctif sur un intervalle de
// +/- une periode d'echantillonnage autour du saut, ce qui "arrondit"
// le coin juste assez pour supprimer l'essentiel de l'aliasing, sans
// avoir besoin d'une table d'ondes ni de suréchantillonner.
class Oscillator
{
public:
    void setSampleRate (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        updatePhaseIncrement();
    }

    void setFrequency (double newFrequencyHz) noexcept
    {
        frequencyHz = newFrequencyHz;
        updatePhaseIncrement();
    }

    void setWaveform (Waveform newWaveform) noexcept
    {
        waveform = newWaveform;
    }

    // Repart de phase 0 : utile au declenchement d'une nouvelle note pour
    // un son d'attaque bien net (sinon on entend un petit "clic" de phase
    // aleatoire a chaque note).
    void resetPhase() noexcept
    {
        phase = 0.0;
    }

    // Renvoie un echantillon dans [-1, 1] et avance la phase d'un pas.
    float getNextSample() noexcept
    {
        float sample = 0.0f;

        switch (waveform)
        {
            case Waveform::saw:    sample = renderSaw();    break;
            case Waveform::square: sample = renderSquare(); break;
        }

        phase += phaseIncrement;
        if (phase >= 1.0)
            phase -= 1.0;

        return sample;
    }

private:
    void updatePhaseIncrement() noexcept
    {
        phaseIncrement = frequencyHz / sampleRate;
    }

    // Correction PolyBLEP : polynome du 2nd degre applique sur un
    // intervalle de +/- une periode d'echantillonnage (dt) autour d'une
    // discontinuite situee a t = 0 (mod 1).
    static double polyBlep (double t, double dt) noexcept
    {
        if (dt <= 0.0)
            return 0.0;

        if (t < dt)
        {
            t /= dt;
            return t + t - t * t - 1.0;
        }
        else if (t > 1.0 - dt)
        {
            t = (t - 1.0) / dt;
            return t * t + t + t + 1.0;
        }

        return 0.0;
    }

    float renderSaw() noexcept
    {
        // Dent-de-scie brute : rampe lineaire de -1 a 1, un seul "coin"
        // par periode (au wrap de phase, c'est-a-dire a phase = 0).
        double value = 2.0 * phase - 1.0;
        value -= polyBlep (phase, phaseIncrement);
        return (float) value;
    }

    float renderSquare() noexcept
    {
        // Carre brut : deux "coins" par periode, un au front montant
        // (phase = 0) et un au front descendant (phase = 0.5).
        double value = phase < 0.5 ? 1.0 : -1.0;

        value += polyBlep (phase, phaseIncrement);

        double shiftedPhase = phase + 0.5;
        if (shiftedPhase >= 1.0)
            shiftedPhase -= 1.0;

        value -= polyBlep (shiftedPhase, phaseIncrement);

        return (float) value;
    }

    double sampleRate     = 44100.0;
    double frequencyHz    = 110.0;
    double phase          = 0.0;
    double phaseIncrement = 0.0;
    Waveform waveform     = Waveform::saw;
};

} // namespace acid
