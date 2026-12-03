[README.md](https://github.com/user-attachments/files/35834982/README.md)
# Fatal-Acid-Rat

**Fatal-Acid-Rat** is a VST3 / Standalone audio plugin for **Ableton Live 11** (and any VST3-compatible host), built from scratch in **C++** with the **JUCE** framework. It's a synth voice inspired by the acid sound of the Roland TB-303 — not a faithful clone, but a machine built to get that glidy, squelchy acid tone (in the spirit of what you could coax out of Ableton's Operator), with its own 16-step sequencer, glide/legato, and 303-style accent.

![platform](https://img.shields.io/badge/platform-Windows-informational)
![format](https://img.shields.io/badge/format-VST3%20%7C%20Standalone-blue)

## Features

- **Oscillator** with selectable waveform: Saw or Square
- **Resonant filter** (diode-ladder style) with Cutoff and Resonance controls
- **Envelope** with Decay control
- **Accent** control, 303-style: boosts cutoff/volume and shortens decay on accented notes
- **Glide / legato**: adjustable glide time, retriggers correctly note-to-note
- **Built-in 16-step sequencer**, synced to the host's tempo and transport (play/stop + BPM) — when it's on, the virtual keyboard/MIDI input is ignored
- **Virtual keyboard** for quick auditioning without the sequencer or external MIDI
- **"?" help button** showing a reminder of the sequencer's controls
- Matrix-style black/green visual theme with a full-window background logo

## Installation

### Option A — Download a prebuilt plugin

1. Grab the latest build from the [Releases](../../releases) page, if one is published, or build it yourself with Option B below.
2. Copy the `Fatal-Acid-Rat.vst3` folder/file into your VST3 directory:
   - Windows: `C:\Program Files\Common Files\VST3\`
3. In Ableton Live 11: **Preferences → File/Folder → Plug-In Sources**, make sure your VST3 folder is enabled, then click **Rescan**.
4. The plugin will show up as **Fatal-Acid-Rat** in your instrument list, under the manufacturer **FatalRat**.

### Option B — Build from source

Requirements:
- Windows
- CMake 3.22+
- A C++17-capable compiler (Visual Studio 2022 recommended)
- The [JUCE](https://juce.com/get-juce) framework, version 9.0.6

Steps:

1. Clone this repository.
2. Download/extract the JUCE 9.0.6 SDK as a **sibling folder** to this repo, named `juce-9.0.6-windows`, so you end up with:
   ```
   some-folder/
   ├── AcidTB303inspiration/   (this repo)
   └── juce-9.0.6-windows/
       └── JUCE/
   ```
   (`CMakeLists.txt` references JUCE via `../juce-9.0.6-windows/JUCE` — adjust that path if you place the SDK elsewhere.)
3. From the repo root, configure and build:
   ```bash
   cmake -B build
   cmake --build build --config Release
   ```
4. The build produces, under `build/FatalAcidRat_artefacts/Release/`:
   - `VST3/Fatal-Acid-Rat.vst3`
   - `Standalone/Fatal-Acid-Rat.exe`
5. Copy the `.vst3` into your VST3 folder as in Option A, step 2, then rescan in Ableton.

## Usage

### Knobs and controls

| Control | What it does |
|---|---|
| Waveform | Saw or Square |
| Cutoff | Filter cutoff frequency (Hz) |
| Resonance | Filter resonance |
| Decay | Envelope decay time (s) |
| Accent | Accent amount applied to accented notes/steps |
| Glide | Portamento/glide time (s) between legato notes |
| Seq | Turns the internal 16-step sequencer on/off |

### Playing live

With **Seq** off, play the plugin with your MIDI keyboard or Ableton's virtual keyboard. Overlapping (legato) notes glide according to the Glide knob.

### Using the 16-step sequencer

Turn **Seq** on; the sequencer then runs locked to Ableton's tempo and transport (press Play in Ableton to hear it — it won't advance in a Standalone window with no transport). On the step grid:

- **Click** a step: turn it on/off (off = silent step)
- **Shift + click** a step: toggle accent on that step
- **Alt + click** a step: toggle slide/glide from the previous step
- **Mouse wheel** over a step: move its pitch up/down by a semitone

Click the **"?"** button at any time for an in-plugin reminder of these controls.

## Credits

Built by Fatal_Rat's request, coded with Claude (Anthropic). Manufacturer code `Frat`, plugin code `Acd1`.

## License

No license has been declared yet for this project. Until one is added, all rights are reserved by the author.

---

Read this in other languages: [Français](README.fr.md) · [Español](README.es.md) · [Русский](README.ru.md)
