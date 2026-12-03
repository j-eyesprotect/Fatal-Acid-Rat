[README.es.md](https://github.com/user-attachments/files/35834964/README.es.md)

# Fatal-Acid-Rat

**Fatal-Acid-Rat** es un plugin de audio VST3 / Standalone para **Ableton Live 11** (y cualquier host compatible con VST3), construido desde cero en **C++** con el framework **JUCE**. Es una voz de sintetizador inspirada en el sonido acid de la Roland TB-303 — no una réplica fiel, sino una máquina pensada para conseguir ese tono acid deslizante y "squelchy" (al estilo de lo que se podía lograr con el Operator de Ableton), con su propio secuenciador de 16 pasos, glide/legato y un acento al estilo 303.

![platform](https://img.shields.io/badge/platform-Windows-informational)
![format](https://img.shields.io/badge/format-VST3%20%7C%20Standalone-blue)

## Funciones

- **Oscilador** con forma de onda seleccionable: Saw (diente de sierra) o Square (cuadrada)
- **Filtro resonante** (tipo diode-ladder) con controles de Cutoff y Resonance
- **Envolvente** con control de Decay
- **Acento** al estilo 303: refuerza el cutoff/volumen y acorta el decay en las notas acentuadas
- **Glide / legato**: tiempo de glide ajustable, se redispara correctamente nota a nota
- **Secuenciador interno de 16 pasos**, sincronizado con el tempo y el transporte del host (play/stop + BPM) — cuando está activo, se ignora el teclado virtual/la entrada MIDI
- **Teclado virtual** para probar rápidamente sin secuenciador ni MIDI externo
- **Botón de ayuda "?"** con un recordatorio de los controles del secuenciador
- Tema visual negro/verde estilo Matrix, con un logo de fondo en toda la ventana

## Instalación

### Opción A — Descargar una build ya compilada

1. Descarga la última versión desde la página de [Releases](../../releases), si hay alguna publicada, o compílalo tú mismo con la Opción B.
2. Copia la carpeta/archivo `Fatal-Acid-Rat.vst3` en tu directorio VST3:
   - Windows: `C:\Program Files\Common Files\VST3\`
3. En Ableton Live 11: **Preferencias → Archivo/Carpeta → Fuentes de plug-ins**, comprueba que tu carpeta VST3 esté habilitada y haz clic en **Rescanear**.
4. El plugin aparecerá como **Fatal-Acid-Rat** en tu lista de instrumentos, bajo el fabricante **FatalRat**.

### Opción B — Compilar desde el código fuente

Requisitos:
- Windows
- CMake 3.22+
- Un compilador compatible con C++17 (se recomienda Visual Studio 2022)
- El framework [JUCE](https://juce.com/get-juce), versión 9.0.6

Pasos:

1. Clona este repositorio.
2. Descarga/extrae el SDK de JUCE 9.0.6 en una **carpeta hermana** de este repositorio, llamada `juce-9.0.6-windows`, de modo que quede así:
   ```
   una-carpeta/
   ├── AcidTB303inspiration/   (este repositorio)
   └── juce-9.0.6-windows/
       └── JUCE/
   ```
   (`CMakeLists.txt` hace referencia a JUCE mediante `../juce-9.0.6-windows/JUCE` — ajusta esa ruta si colocas el SDK en otro lugar.)
3. Desde la raíz del repositorio, configura y compila:
   ```bash
   cmake -B build
   cmake --build build --config Release
   ```
4. La compilación genera, en `build/FatalAcidRat_artefacts/Release/`:
   - `VST3/Fatal-Acid-Rat.vst3`
   - `Standalone/Fatal-Acid-Rat.exe`
5. Copia el `.vst3` en tu carpeta VST3 como en la Opción A, paso 2, y vuelve a rescanear en Ableton.

## Uso

### Controles y perillas

| Control | Qué hace |
|---|---|
| Waveform | Saw (diente de sierra) o Square (cuadrada) |
| Cutoff | Frecuencia de corte del filtro (Hz) |
| Resonance | Resonancia del filtro |
| Decay | Tiempo de decay de la envolvente (s) |
| Accent | Cantidad de acento aplicada a las notas/pasos acentuados |
| Glide | Tiempo de portamento/glide entre notas en legato (s) |
| Seq | Activa/desactiva el secuenciador interno de 16 pasos |

### Tocar en vivo

Con **Seq** desactivado, toca el plugin con tu teclado MIDI o el teclado virtual de Ableton. Las notas superpuestas (legato) deslizan según la perilla Glide.

### Usar el secuenciador de 16 pasos

Activa **Seq**; el secuenciador funcionará entonces sincronizado con el tempo y el transporte de Ableton (pulsa Play en Ableton para escucharlo — no avanzará en una ventana Standalone sin transporte). En la cuadrícula de pasos:

- **Clic simple** en un paso: lo activa/desactiva (desactivado = paso silencioso)
- **Mayús + clic** en un paso: alterna el acento de ese paso
- **Alt + clic** en un paso: alterna el slide/glide desde el paso anterior
- **Rueda del ratón** sobre un paso: sube/baja su tono un semitono

Haz clic en cualquier momento en el botón **"?"** para ver un recordatorio de estos controles dentro del propio plugin.

## Créditos

Proyecto impulsado por Fatal_Rat, programado con Claude (Anthropic). Código de fabricante `Frat`, código de plugin `Acd1`.

## Licencia

Todavía no se ha declarado ninguna licencia para este proyecto. Hasta que se añada una, todos los derechos quedan reservados al autor.

---

Lee este documento en otros idiomas: [English](README.md) · [Français](README.fr.md) · [Русский](README.ru.md)
