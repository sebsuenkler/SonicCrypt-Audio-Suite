# SonicCrypt Audio Suite *(Experimental / Alpha-Beta)*

> [!WARNING]
> **Experimental / Alpha-Beta Software:** All plugins in this repository are currently in active **alpha/beta development**. DSP behavior, parameter ranges, plugin IDs, and preset compatibility may still change between builds. Please test in non-critical projects first, keep your monitoring level safe, and report bugs via GitHub Issues. Provided **as-is** without warranty under the GNU AGPLv3 license.

Open-source VST3, AU & Standalone audio plugin suite for Dark Electro, Aggrotech, Hellectro, Industrial, Dark Ambient, and Rhythmic Glitch production — built with C++20 and **JUCE 9**.

All ten plugins share one look, and every window is freely scalable: drag the bottom-right corner. The size is stored with your project. Click the logo for version and license.

## Included Plugins

| Plugin | Type | Description |
| :--- | :--- | :--- |
| **Hellgate** | VST3i / Standalone | Hybrid `[VA]` PolyBLEP + `[WT]` Mipmapped Wavetable Aggrotech & Dark Electro Synthesizer with 14-voice Hypersaws, 8-mode ZDF filters (Analog Ladder, Crisp Silk, 4x OS TB-303 Diode, K35 Scream, Formant, Comb), 8x16 Aggrotech Drum Synthesizer, Trance Gate, Pitch/Arp Sequencer, Glitch Sequencer, 6-Stage Dark Phaser, Modulated Tape Ping-Pong Delay, Dattorro Cathedral Shimmer Reverb, and 3,000 Factory Presets. |
| **HellgateVox** | VST3 FX / Standalone | Aggrotech & Industrial Vocal FX Processor & 16-Band Vocoder with Pitch/Formant Shifting, 4x Oversampled Polyphase Distortion, Ring Modulation, Chorus, Ping-Pong Delay, Dattorro Cathedral Reverb, and Studio Safety Limiter. |
| **GlitchFX** | VST3 / AU / Standalone | 12-Lane Sequenced Multi-FX & Granular Processor (Trance Gate, Stutter, Tape Stop, Reverse, Pitch Shift, Ring Mod, Bitcrush, Distortion, Filter Wobble, Comb/Delay, Granular, Frequency Shifter) with DAW Sync, Audio Retrigger, and Per-Lane Randomization. |
| **Noctilith** | VST3i / AU / Standalone | Dark Ambient, Ritual Drone & Atmospheric Wavetable + Sample Synthesizer with Morphing Wavetables, Custom Sample Pool, ZDF Filters, Polyphase Oversampled Saturation, and Deep Spatial FX. |
| **SC Chaos Engine** | VST3i / AU / Standalone | Experimental Industrial Noise Synthesizer featuring smart chaos generation for harsh, unpredictable, and textural soundscapes. |
| **SC Flux Gate** | VST3 / AU / Standalone | Audio-Triggered Euclidean Sequencer that analyzes incoming audio signals to trigger reactive rhythmic Euclidean patterns in real time. |
| **SC Seq** | VST3i / AU / Standalone | Poly-Rhythmic Multi-Layer Sequencer for complex, evolving rhythmic patterns across multiple independent layers. |
| **Overpressure** | VST3 / AU / Standalone | 4-Band Phase-Coherent LR4 Parallel Multiband Distortion & Drum Pressure Processor featuring 20 independent per-band distortion algorithms, fixed 4x Polyphase IIR Oversampling (+ 8x HQ mode), latency-aligned parallel dry/wet per band, two-stage silence-gated Auto-Gain, 5-module Drum Finish Rack (Exciter, 6-Band EQ, Transient Shaper, Glue Compressor, Soft/Hard Clipper + True-Peak Safety Limiter), and interactive live FFT crossover editor. |
| **KickForge** | VST3i / AU / Standalone | Modular 4-Layer Kick Synthesizer (Sub/Body Core with 3-point pitch envelope, MIDI Keytrack & Phase Lock; Mid-Punch; 6-mode Click/Transient; BPM-synced auto-ducked Industrial Rumble + 4x OS Drive/Clipper) with real-time lock-free Frequency-Link Telemetry transmitter (`CH 1–8`) and optional Inline Bass Ducking. |
| **KickForge Ducker** | VST3 / AU / Standalone | Zero-Latency Surgical Frequency-Tracking Bass Ducker that links directly to **KickForge** (`CH 1–8`, zero DAW routing needed) or tracks any external kick via DAW Sidechain — dynamically carving only the active kick sweep, sub root, and click frequencies out of your bassline with live FFT + EQ notch visualizer and `LISTEN DELTA` auditioning. |

### Using KickForge and KickForge Ducker together

- **KickForge** works on its own.
- **KickForge Ducker** is made to be used with KickForge: put KickForge on your kick track and the Ducker on your bass track, both on `CH 1`.
- Without KickForge the Ducker does nothing in its default mode (`KickForge Link`). To use another kick, switch the source to `Ext Sidechain` and route that kick to the Ducker's sidechain input in your DAW.

---

## Prebuilt Downloads (Windows x64, macOS Universal & Linux x64)

Ready-to-use **VST3**, **AU** (macOS), and **Standalone** builds are available on the [Releases](../../releases) page (built automatically via GitHub Actions).

### Installation (Windows x64)
1. Download the Windows `.zip` archive from [Releases](../../releases).
2. Extract the `.vst3` folder(s) into:
   ```text
   C:\Program Files\Common Files\VST3\
   ```
3. Rescan plugins in your DAW. All plugins appear under vendor **SonicCrypt**.

### Installation (macOS Universal — Apple Silicon & Intel)
1. Download the macOS Universal `.zip` archive from [Releases](../../releases).
2. Copy the plugin bundles into your system plugin folders:
   - **VST3:** `/Library/Audio/Plug-Ins/VST3/`
   - **AU (Logic / GarageBand):** `/Library/Audio/Plug-Ins/Components/`
   - **Standalone:** `/Applications/`
3. **Gatekeeper / Unsigned Open-Source Build Notice:**
   Because this free open-source project is ad-hoc signed (not Apple-notarized), macOS may show *"cannot be verified"* or *"is damaged"* on first launch. To allow the plugins, run this command once in **Terminal**:
   ```bash
   xattr -cr /Library/Audio/Plug-Ins/VST3/Hellgate.vst3 \
             /Library/Audio/Plug-Ins/VST3/HellgateVox.vst3 \
             /Library/Audio/Plug-Ins/VST3/GlitchFX.vst3 \
             /Library/Audio/Plug-Ins/VST3/Noctilith.vst3 \
             "/Library/Audio/Plug-Ins/VST3/SC Chaos Engine.vst3" \
             "/Library/Audio/Plug-Ins/VST3/SC Flux Gate.vst3" \
             "/Library/Audio/Plug-Ins/VST3/SC Seq.vst3" \
             /Library/Audio/Plug-Ins/VST3/Overpressure.vst3 \
             /Library/Audio/Plug-Ins/VST3/KickForge.vst3 \
             "/Library/Audio/Plug-Ins/VST3/KickForge Ducker.vst3"
   ```
   *(For AU `.component` or Standalone `.app` files, run `xattr -cr` on those paths as well — or open **System Settings → Privacy & Security** and click **Open Anyway**.)*

### Installation (Linux x64)
1. Download `SonicCrypt-Audio-Suite-Linux-x64.tar.gz` (or an individual plugin archive) from [Releases](../../releases).
2. Extract the `.vst3` bundle(s) into `~/.vst3/` (or `/usr/lib/vst3/`).
3. Rescan plugins in your DAW (REAPER, Bitwig, Ardour, Renoise, etc.).

---

## Building from Source

### Requirements
- **CMake** 3.22+
- **C++20 Compiler** (Visual Studio 2022 on Windows, Xcode/Clang on macOS, GCC 11+/Clang on Linux)
- **Git** (CMake automatically fetches **JUCE 9.0.5** via `FetchContent` if no local `-DJUCE_DIR=...` is provided)

### Build All 10 Plugins (Suite)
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
