#pragma once

#include <array>
#include <atomic>

namespace acid
{

// Donnees d'un pas du sequenceur interne a 16 pas (Phase 3.3).
//
// - enabled : false = pas "silencieux" (comme un vrai 303, ca ne coupe
//   rien : la note/l'enveloppe en cours continue simplement son cycle).
// - accent  : ce pas utilise une velocite "haute" pour le pipeline
//   d'accent deja en place (bouton Accent + boost cutoff/volume/decay).
// - slide   : la hauteur glisse depuis le pas precedent (portamento),
//   au lieu de sauter instantanement -- l'enveloppe se redeclenche quand
//   meme a chaque pas joue, meme en slide (coherent avec le choix fait
//   pour le legato clavier en Phase 3.1).
//
// Les champs sont atomiques car lus par le thread audio (processBlock)
// et ecrits par le thread message/UI (clics/molette sur la vue du
// sequenceur) sans verrou dedie -- suffisant ici : les valeurs changent
// rarement (edition manuelle du pattern) et une lecture legerement
// "en retard" d'un echantillon n'a aucune consequence audible.
struct SequencerStep
{
    std::atomic<int>  note    { 36 };    // C2 par defaut
    std::atomic<bool> enabled { false };
    std::atomic<bool> accent  { false };
    std::atomic<bool> slide   { false };
};

} // namespace acid
