# SonicCrypt Audio Suite

Open-source VST3 & Standalone audio plugin suite for Dark Electro, Aggrotech, Hellectro, Industrial, Dark Ambient, and Rhythmic Glitch production — built with C++20 and **JUCE 9**.

## Included Plugins

| Plugin | Type | Description |
| :--- | :--- | :--- |
| **Hellgate** | VST3i / Standalone | Hybrid `[VA]` PolyBLEP + `[WT]` Mipmapped Wavetable Aggrotech & Dark Electro Synthesizer with 14-voice Hypersaws, 8-mode ZDF filters (Analog Ladder, Crisp Silk, 4x OS TB-303 Diode, K35 Scream, Formant, Comb), 8x16 Aggrotech Drum Synthesizer, Trance Gate, Pitch/Arp Sequencer, Glitch Sequencer, 6-Stage Dark Phaser, Modulated Tape Ping-Pong Delay, Dattorro Cathedral Shimmer Reverb, and 3,000 Factory Presets. |
| **HellgateVox** | VST3 FX / Standalone | Aggrotech & Industrial Vocal FX Processor & 16-Band Vocoder with Pitch/Formant Shifting, 4x Oversampled Polyphase Distortion, Ring Modulation, Chorus, Ping-Pong Delay, Dattorro Cathedral Reverb, and Studio Safety Limiter. |
| **GlitchFX** | VST3 FX / Standalone | 12-Lane Sequenced Multi-FX & Granular Processor (Trance Gate, Stutter, Tape Stop, Reverse, Pitch Shift, Ring Mod, Bitcrush, Distortion, Filter Wobble, Comb/Delay, Granular, Frequency Shifter) with DAW Sync, Audio Retrigger, and Per-Lane Randomization. |
| **Noctilith** | VST3i / Standalone | Dark Ambient, Ritual Drone & Atmospheric Wavetable + Sample Synthesizer with Morphing Wavetables, Custom Sample Pool, ZDF Filters, Polyphase Oversampled Saturation, and Deep Spatial FX. |

---

## Prebuilt Downloads (Windows x64)

Ready-to-use **VST3** and **Standalone** builds for Windows (64-bit) are available on the [Releases](../../releases) page.

### VST3 Installation (Windows)
1. Download the desired `.zip` archive from [Releases](../../releases).
2. Extract the `.vst3` folder(s) into:
   ```text
   C:\Program Files\Common Files\VST3\
   ```
3. Rescan plugins in your DAW. All plugins appear under vendor **SonicCrypt**.

---

## Building from Source

### Requirements
- **CMake** 3.22+
- **C++20 Compiler** (Visual Studio 2022 on Windows, Xcode/Clang on macOS, GCC 11+/Clang on Linux)
- **Git** (CMake automatically fetches **JUCE 9.0.5** via `FetchContent` if no local `-DJUCE_DIR=...` is provided)

### Build All 4 Plugins (Suite)
```bash
git clone https://github.com/sebsuenkler/SonicCrypt-Audio-Suite.git
cd SonicCrypt-Audio-Suite
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

> **Tip:** If you already have JUCE 9.0.5 locally, pass `-DJUCE_DIR=/path/to/JUCE` to skip downloading JUCE.
>
> You can also build any single plugin on its own by running CMake inside `Hellgate/`, `HellgateVox/`, `GlitchFX/`, or `Noctilith/`.

### Build Output Locations
After building, the compiled binaries are located under:
- `build/<PluginName>/<PluginName>_artefacts/Release/VST3/<PluginName>.vst3`
- `build/<PluginName>/<PluginName>_artefacts/Release/Standalone/`

---

## License & Legal Compliance

This project is **free and open-source software** licensed under the **GNU Affero General Public License v3.0 (AGPLv3)** — see [LICENSE](LICENSE) for the full text.

- **JUCE 9 Framework:** Built with [JUCE 9](https://github.com/juce-framework/JUCE) under the open-source **AGPLv3** license terms.
- **VST3 SDK:** VST is a trademark of Steinberg Media Technologies GmbH, registered in Europe and other countries. The VST3 SDK bundled via JUCE is used under its GPLv3-compatible open-source license terms (compatible with AGPLv3 Section 13).
- **Third-Party DSP Inspiration:** Clean-room C++20 implementations inspired by standard public audio DSP literature (ZDF filters, PolyBLEP anti-aliasing, HIIR polyphase halfband decimation, Linkwitz-Riley LR4 crossovers, and Jon Dattorro's 1997 AES reverb topology).
