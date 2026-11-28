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

    // Change la frequence immediatement (pas de glide) : utilise au
    // declenchement d'une note "fraiche" (aucune autre note tenue avant).
    void setFrequency (double newFrequencyHz) noexcept
    {
        frequencyHz       = newFrequencyHz;
        targetFrequencyHz = newFrequencyHz;
        logFrequency      = std::log2 (frequencyHz);
        gliding           = false;
        updatePhaseIncrement();
    }

    // Duree du glide (portamento), en secondes. 0 = pas de glide du tout
    // (glideToFrequency se comporte alors comme setFrequency).
    void setGlideTimeSeconds (double seconds) noexcept
    {
        glideTimeSeconds = seconds > 0.0 ? seconds : 0.0;
    }

    // Glisse progressivement de la frequence courante vers newFrequencyHz,
    // sur la duree fixee par setGlideTimeSeconds -- le "slide" caracteristique
    // du TB-303 en legato. Le glide se fait de maniere lineaire en hauteur
    // (log2 de la frequence), pas lineaire en Hz : ca correspond au
    // comportement 1V/octave du vrai circuit, et ca "sonne" constant quelle
    // que soit la distance entre les deux notes.
    void glideToFrequency (double newFrequencyHz) noexcept
    {
        targetFrequencyHz = newFrequencyHz;

        if (glideTimeSeconds <= 0.0 || sampleRate <= 0.0)
        {
            setFrequency (newFrequencyHz);
            return;
        }

        const double targetLog    = std::log2 (targetFrequencyHz);
        const double totalSamples = glideTimeSeconds * sampleRate;

        logFrequencyIncrement = totalSamples > 0.0
            ? (targetLog - logFrequency) / totalSamples
            : 0.0;

        gliding = true;
    }

    void setWaveform (Waveform newWaveform) noexcept
    {
        waveform = newWaveform;
    }

    // Repart de phase 0 : utile au declenchement d'une nouvelle note pour
    // un son d'attaque bien net (sinon on entend un petit "clic" de phase
    // aleatoire a chaque note). A ne PAS appeler en legato/glide : la
    // continuite de phase fait partie du "slide" du 303 (pas de clic entre
    // les deux notes glissees).
    void resetPhase() noexcept
    {
        phase = 0.0;
    }

    // Renvoie un echantillon dans [-1, 1] et avance la phase d'un pas.
    float getNextSample() noexcept
    {
        if (gliding)
            advanceGlide();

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

    void advanceGlide() noexcept
    {
        logFrequency += logFrequencyIncrement;

        const double targetLog = std::log2 (targetFrequencyHz);
        const bool reached = logFrequencyIncrement >= 0.0
            ? (logFrequency >= targetLog)
            : (logFrequency <= targetLog);

        if (reached)
        {
            logFrequency = targetLog;
            gliding      = false;
        }

        frequencyHz = std::exp2 (logFrequency);
        updatePhaseIncrement();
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

    // --- Glide / portamento ---
    double targetFrequencyHz     = 110.0;
    double glideTimeSeconds      = 0.0;
    double logFrequency          = std::log2 (110.0);
    double logFrequencyIncrement = 0.0;
    bool   gliding                = false;
};

} // namespace acid
