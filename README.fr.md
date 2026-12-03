[README.fr.md](https://github.com/user-attachments/files/35834977/README.fr.md)
# Fatal-Acid-Rat

**Fatal-Acid-Rat** est un plugin audio VST3 / Standalone pour **Ableton Live 11** (et tout hôte compatible VST3), codé de zéro en **C++** avec le framework **JUCE**. C'est une voix synthé inspirée du son acid de la Roland TB-303 — pas une reproduction fidèle, mais une machine pensée pour retrouver ce son acid glissant et "squelchy" (dans l'esprit de ce qu'on pouvait tirer de l'Operator d'Ableton), avec son propre séquenceur 16 pas, du glide/legato, et un accent façon 303.

![platform](https://img.shields.io/badge/platform-Windows-informational)
![format](https://img.shields.io/badge/format-VST3%20%7C%20Standalone-blue)

## Fonctionnalités

- **Oscillateur** avec forme d'onde sélectionnable : Saw (dent de scie) ou Square (carré)
- **Filtre résonant** (type diode-ladder) avec contrôles Cutoff et Resonance
- **Enveloppe** avec contrôle Decay
- **Accent** façon 303 : renforce le cutoff/volume et raccourcit le decay sur les notes accentuées
- **Glide / legato** : temps de glide réglable, se redéclenche correctement note après note
- **Séquenceur interne 16 pas**, synchronisé sur le tempo et le transport de l'hôte (play/stop + BPM) — quand il est actif, le clavier virtuel/l'entrée MIDI est ignoré
- **Clavier virtuel** pour tester rapidement sans séquenceur ni MIDI externe
- **Bouton d'aide "?"** rappelant les commandes du séquenceur
- Thème visuel noir/vert façon Matrix, avec un logo en fond de fenêtre

## Installation

### Option A — Télécharger un build prêt à l'emploi

1. Récupérez la dernière version depuis la page [Releases](../../releases) si une est publiée, ou buildez-le vous-même avec l'option B ci-dessous.
2. Copiez le dossier/fichier `Fatal-Acid-Rat.vst3` dans votre répertoire VST3 :
   - Windows : `C:\Program Files\Common Files\VST3\`
3. Dans Ableton Live 11 : **Préférences → Fichier/Dossier → Sources des plug-ins**, vérifiez que votre dossier VST3 est activé, puis cliquez sur **Rescanner**.
4. Le plugin apparaît sous le nom **Fatal-Acid-Rat** dans votre liste d'instruments, sous le fabricant **FatalRat**.

### Option B — Compiler depuis les sources

Prérequis :
- Windows
- CMake 3.22+
- Un compilateur compatible C++17 (Visual Studio 2022 recommandé)
- Le framework [JUCE](https://juce.com/get-juce), version 9.0.6

Étapes :

1. Clonez ce dépôt.
2. Téléchargez/extrayez le SDK JUCE 9.0.6 dans un **dossier voisin** de ce dépôt, nommé `juce-9.0.6-windows`, pour obtenir :
   ```
   un-dossier/
   ├── AcidTB303inspiration/   (ce dépôt)
   └── juce-9.0.6-windows/
       └── JUCE/
   ```
   (`CMakeLists.txt` référence JUCE via `../juce-9.0.6-windows/JUCE` — ajustez ce chemin si vous placez le SDK ailleurs.)
3. Depuis la racine du dépôt, configurez et compilez :
   ```bash
   cmake -B build
   cmake --build build --config Release
   ```
4. Le build produit, dans `build/FatalAcidRat_artefacts/Release/` :
   - `VST3/Fatal-Acid-Rat.vst3`
   - `Standalone/Fatal-Acid-Rat.exe`
5. Copiez le `.vst3` dans votre dossier VST3 comme à l'option A, étape 2, puis rescannez dans Ableton.

## Utilisation

### Potards et contrôles

| Contrôle | Ce qu'il fait |
|---|---|
| Waveform | Saw (dent de scie) ou Square (carré) |
| Cutoff | Fréquence de coupure du filtre (Hz) |
| Resonance | Résonance du filtre |
| Decay | Temps de decay de l'enveloppe (s) |
| Accent | Intensité de l'accent appliqué aux notes/pas accentués |
| Glide | Temps de portamento/glide entre notes jouées en legato (s) |
| Seq | Active/désactive le séquenceur interne 16 pas |

### Jouer en live

Avec **Seq** désactivé, jouez le plugin avec votre clavier MIDI ou le clavier virtuel d'Ableton. Les notes jouées en chevauchement (legato) glissent selon le potard Glide.

### Utiliser le séquenceur 16 pas

Activez **Seq** ; le séquenceur tourne alors calé sur le tempo et le transport d'Ableton (appuyez sur Play dans Ableton pour l'entendre — il n'avance pas en fenêtre Standalone sans transport). Sur la grille des pas :

- **Clic simple** sur un pas : l'active/le désactive (désactivé = pas silencieux)
- **Maj + clic** sur un pas : bascule l'accent de ce pas
- **Alt + clic** sur un pas : bascule le slide/glide depuis le pas précédent
- **Molette** sur un pas : monte/descend sa hauteur d'un demi-ton

Cliquez à tout moment sur le bouton **"?"** pour un rappel de ces commandes directement dans le plugin.

## Crédits

Projet mené par Fatal_Rat, codé avec Claude (Anthropic). Code fabricant `Frat`, code plugin `Acd1`.

## Licence

Aucune licence n'a encore été déclarée pour ce projet. En l'absence de licence, tous les droits sont réservés à l'auteur.

---

Lire ce document dans une autre langue : [English](README.md) · [Español](README.es.md) · [Русский](README.ru.md)
