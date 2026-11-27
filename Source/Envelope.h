#pragma once

#include <cmath>
#include <algorithm>

namespace acid
{

// Enveloppe mono "a la 303" : attaque tres courte et fixe (quasi
// instantanee), puis decroissance exponentielle dont la duree est
// pilotee par le parametre "decay".
//
// Difference importante avec une ADSR classique : cette enveloppe n'est
// PAS coupee par le relachement de la note (note off). Une fois
// declenchee, elle joue sa decroissance jusqu'au bout — exactement comme
// sur le vrai TB-303, dont l'enveloppe de filtre tourne independamment
// de la duree pendant laquelle la touche est maintenue.
class DecayEnvelope
{
public:
    void setSampleRate (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        attackSamples = std::max (1, (int) std::round (0.0015 * sampleRate)); // ~1.5 ms
        attackStep = 1.0 / (double) attackSamples;
        updateDecayCoefficient();
    }

    // decaySeconds : temps approximatif pour redescendre a environ -60 dB
    // (le "decay" du 303 va typiquement de tres court/percussif a plusieurs
    // secondes de traine).
    void setDecayTime (double decaySeconds) noexcept
    {
        decayTime = std::max (0.001, decaySeconds);
        updateDecayCoefficient();
    }

    // A appeler a chaque nouvelle note (note on) pour redeclencher
    // l'enveloppe depuis zero.
    void trigger() noexcept
    {
        attackCounter = attackSamples;
        value = 0.0;
    }

    float getNextValue() noexcept
    {
        if (attackCounter > 0)
        {
            value += attackStep;
            --attackCounter;
        }
        else
        {
            value *= decayCoefficient;
        }

        return (float) value;
    }

private:
    void updateDecayCoefficient() noexcept
    {
        const double samples = decayTime * sampleRate;
        decayCoefficient = std::pow (0.001, 1.0 / std::max (1.0, samples));
    }

    double sampleRate       = 44100.0;
    double decayTime        = 0.3;
    double decayCoefficient = 0.999;
    double value            = 0.0;

    int    attackSamples = 64;
    double attackStep    = 1.0 / 64.0;
    int    attackCounter = 0;
};

} // namespace acid
