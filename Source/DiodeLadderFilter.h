#pragma once

#include <array>
#include <cmath>
#include <algorithm>

namespace acid
{

// Filtre passe-bas resonant 4 poles (24 dB/octave), non-lineaire, avec
// retroaction "zero-delay" (methode dite du pivot fixe / fixed-pivot,
// publiee par Teemu Voipio en 2010 sur les forums KVR/music-dsp, dans la
// lignee des travaux de Vadim Zavalishin sur les filtres ZDF). C'est
// aujourd'hui l'un des modeles numeriques non-lineaires de filtre en
// echelle les plus utilises dans les synthes logiciels pour imiter le
// comportement analogique : chaque etage sature en douceur (comme un
// vrai transistor/diode), et le filtre peut entrer en auto-oscillation
// stable a forte resonance, exactement comme sur le hardware.
//
// Note honnete sur la fidelite au TB-303 : ceci est un filtre en echelle
// de type "transistor ladder" (topologie proche du Moog), pas une
// simulation exacte du circuit "diode ladder" du TB-303/EMS VCS3. Le
// vrai circuit diode ladder a un couplage entre etages nettement plus
// complexe (sujet encore discute dans la litterature DSP specialisee).
// Le reglage ci-dessous (gain de resonance, saturation) est pense pour
// se rapprocher a l'oreille du caractere acid du 303 : squelchy,
// capable d'auto-osciller franchement. Un modele diode ladder plus
// pointu pourra etre explore en Phase 3 (calibrage a l'oreille) si tu
// trouves que le caractere n'est pas assez proche une fois en place.
class DiodeLadderFilter
{
public:
    void setSampleRate (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
    }

    // cutoffHz : frequence de coupure en Hz (20 Hz a ~ Nyquist/2.2, avec
    // une marge de securite pour rester stable pres du haut du spectre).
    void setCutoff (double cutoffHz) noexcept
    {
        const double maxCutoff = sampleRate * 0.45;
        cutoffHz = std::clamp (cutoffHz, 20.0, maxCutoff);
        f = std::tan (pi * cutoffHz / sampleRate);
    }

    // resonance01 : 0 = pas de resonance, ~1.0 = bord de l'auto-oscillation,
    // jusqu'a 1.3 pousse plus loin dans l'auto-oscillation franche.
    void setResonance (double resonance01) noexcept
    {
        r = (40.0 / 9.0) * std::clamp (resonance01, 0.0, 1.3);
    }

    void reset() noexcept
    {
        for (auto& v : s)
            v = 0.0;
        inputDelay = 0.0;
    }

    float processSample (float input) noexcept
    {
        const double x = (double) input;

        // Entree avec un demi-echantillon de retard, utilisee uniquement
        // pour evaluer les gains non-lineaires (astuce de Voipio : stabilise
        // le calcul sans necessiter d'iteration de Newton a chaque echantillon).
        const double inputHalf = 0.5 * (x + inputDelay);
        inputDelay = x;

        const double t0 = tanhXdX (inputHalf - r * s[3]);
        const double t1 = tanhXdX (s[0]);
        const double t2 = tanhXdX (s[1]);
        const double t3 = tanhXdX (s[2]);
        const double t4 = tanhXdX (s[3]);

        const double g0 = 1.0 / (1.0 + f * t1);
        const double g1 = 1.0 / (1.0 + f * t2);
        const double g2 = 1.0 / (1.0 + f * t3);
        const double g3 = 1.0 / (1.0 + f * t4);

        const double f3 = f * t3 * g3;
        const double f2 = f * t2 * g2 * f3;
        const double f1 = f * t1 * g1 * f2;
        const double f0 = f * t0 * g0 * f1;

        // Resolution de la boucle de retroaction "sans retard" : on calcule
        // directement la sortie du 4e etage (y3) en resolvant l'equation
        // algebrique plutot qu'en introduisant un echantillon de retard
        // dans la boucle (ce qui desaccorderait la frequence de coupure
        // et degraderait la stabilite a forte resonance).
        const double y3 = (g3 * s[3] + f3 * g2 * s[2] + f2 * g1 * s[1]
                            + f1 * g0 * s[0] + f0 * x) / (1.0 + r * f0);

        const double xx = t0 * (x - r * y3);
        const double y0 = t1 * g0 * (s[0] + f * xx);
        const double y1 = t2 * g1 * (s[1] + f * y0);
        const double y2 = t3 * g2 * (s[2] + f * y1);

        s[0] += 2.0 * f * (xx - y0);
        s[1] += 2.0 * f * (y0 - y1);
        s[2] += 2.0 * f * (y1 - y2);
        s[3] += 2.0 * f * (y2 - t4 * y3);

        return (float) y3;
    }

private:
    // Approximation rationnelle (Pade) de tanh(x)/x, numeriquement stable
    // meme pres de x = 0 (un calcul direct tanh(x)/x diviserait par ~0).
    // C'est cette fonction qui introduit la saturation douce etage par
    // etage caracteristique du comportement analogique non-lineaire.
    static double tanhXdX (double x) noexcept
    {
        const double a = x * x;
        return ((a + 105.0) * a + 945.0) / ((15.0 * a + 420.0) * a + 945.0);
    }

    static constexpr double pi = 3.14159265358979323846;

    double sampleRate = 44100.0;
    double f          = 0.1;   // coefficient de frequence (tan(pi*fc/fs))
    double r          = 0.0;   // gain de resonance (0 a ~5.2)
    double inputDelay = 0.0;

    std::array<double, 4> s { 0.0, 0.0, 0.0, 0.0 }; // etats des 4 etages
};

} // namespace acid
