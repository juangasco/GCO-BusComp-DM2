# GCO BusComp DM

A free bus compressor plugin (VST3, AU and CLAP), modelled on my own hardware Gyraf G-SSL bus compressor.

**[⬇ Download the latest version (Windows / macOS)](https://github.com/juangasco/GCO-BusComp-DM2/releases/latest)**

---

## The story

In 2026 I built my first piece of studio hardware: a Gyraf G-SSL, the DIY version of the classic SSL "Type 4000" stereo bus compressor, built around a THAT 2180B VCA. I ended up loving how it sounds on mixes. It glues things together, and it has a colour of its own that I couldn't find in the plugins I was using.

So I decided to clone it. The goal wasn't a generic "SSL-style" compressor but *my* unit, with its tone, its harmonics and even its noise.

### How the values were taken

Everything in the model comes from measuring the real unit. I ran test tones through the compressor, recorded them back through an Audient interface at 48 kHz, and analysed the results:

- **Threshold and ratio curves:** I measured threshold positions 0, 2, 4, 6 and 8 at all three ratios (2:1, 4:1, 10:1) to get where compression starts, the real ratio and the knee width. The positions in between are interpolated.
- **Attack:** all 6 attack positions at all 3 ratios, using a 1 kHz tone at -6 dBFS. Besides the time constants, the plugin also reproduces how a slow attack makes the detector "see" less level.
- **Release:** the 4 fixed release positions plus the two-stage Auto release.
- **Makeup gain:** measured at every other position on the knob.
- **Harmonics:** measured at 50, 100, 200 Hz and 1 kHz while compressing. This is a big part of the hardware's character: the distortion grows with gain reduction, and a "ripple" in the gain adds harmonics on low frequencies. I also measured the circuit's own distortion in bypass.
- **Noise and hum:** recorded with silence at the input. The plugin reproduces the hardware's noise floor (about -101 dBFS) and the 50 Hz mains hum with its harmonics, both at their measured levels.

The non-linear parts of the detector run 4× oversampled, so the model doesn't create aliasing on top of the real harmonics.

---

## What's new compared to the hardware

The hardware is a straightforward stereo compressor. In the plugin I added a few things I always wanted on the real one:

### Dual Mono
With **DUAL MONO** off, the plugin works like the hardware: both channels share one linked sidechain, so the stereo image stays stable.

With **DUAL MONO** on, it becomes **two independent compressors**, A for the left channel and B for the right. A second panel slides open for channel B. With **LINK** on, B follows A's knobs. With **LINK** off, B starts from A's settings and you can adjust it on its own. This is useful for stereo pairs that aren't balanced, or for two different sources on the left and right channels.

### Colour
The **COLOUR** knob controls how much of the hardware's character you get:
- **ORIGINAL** (fully right, the default) sounds like my unit, with its harmonics, ripple and noise.
- **CLEAN** (fully left) removes the harmonic distortion and noise and leaves only the compression.

The compression itself doesn't change. Only the colour does.

### Dry / Wet
Built-in **parallel compression**. 100% is only the compressed signal, and 0% is only the uncompressed signal. Mixing in some dry signal keeps the transients while the compressed signal adds density, with no need for an extra bus.

### Input
An **INPUT** gain control (-12 to +12 dB) before the compressor. It lets you hit the compressor harder or softer without touching the rest of your mix, which is handy because the threshold knob moves in fixed steps like the hardware. The dry signal of the Dry/Wet control is taken after the Input, so the levels match when you blend.

---

## Controls

| Control | What it does |
|---|---|
| **Input** | Gain into the compressor (-12 to +12 dB) |
| **Threshold** | 1 to 11, as on the hardware |
| **Ratio** | 2:1, 4:1, 10:1 |
| **Attack** | F, 2, 3, 4, 5, S |
| **Release** | F, 2, 3, S, Auto |
| **Output** | -15 to +15 dB (0 dB in the centre; the right side behaves like the hardware's makeup gain) |
| **Colour** | Clean → Original |
| **Dry / Wet** | Parallel compression blend |
| **Dual Mono / Link** | Stereo-linked or two independent channels |
| **Power** | Hardware-style bypass |

The window can be resized by dragging the bottom-right corner.

---

## Installation

Download the `.zip` for your system from [Releases](https://github.com/juangasco/GCO-BusComp-DM2/releases/latest) and unzip it. Inside there's one folder per plugin format. You only need the format your DAW uses, but installing all of them is fine too.

| Format | Windows | macOS | Used by |
|---|---|---|---|
| **VST3** `GCO BusComp DM.vst3` | `C:\Program Files\Common Files\VST3` | `/Library/Audio/Plug-Ins/VST3` | Most DAWs (Ableton Live, Cubase, Reaper, Studio One, FL Studio…) |
| **AU** `GCO BusComp DM.component` | — | `/Library/Audio/Plug-Ins/Components` | Logic Pro, GarageBand, and other Mac DAWs |
| **CLAP** `GCO BusComp DM.clap` | `C:\Program Files\Common Files\CLAP` | `/Library/Audio/Plug-Ins/CLAP` | Bitwig, Reaper, Studio One… |

If the `CLAP` folder doesn't exist yet, just create it. Then rescan plugins in your DAW.

### macOS notes

The plugin isn't signed, so macOS may block it the first time. If your DAW won't load it, open **Terminal** and run this for the formats you installed:

```
sudo xattr -dr com.apple.quarantine "/Library/Audio/Plug-Ins/VST3/GCO BusComp DM.vst3"
sudo xattr -dr com.apple.quarantine "/Library/Audio/Plug-Ins/Components/GCO BusComp DM.component"
sudo xattr -dr com.apple.quarantine "/Library/Audio/Plug-Ins/CLAP/GCO BusComp DM.clap"
```

You can also go to *System Settings → Privacy & Security* and allow it there.

**Logic Pro (AU):** after copying the `.component`, restart Logic. If the plugin still doesn't show up, open *Logic Pro → Settings → Plug-in Manager*, select **GCO BusComp DM** and click **Reset & Rescan Selection**.

---

## Building from source

The plugin is built with [JUCE](https://juce.com) and CMake:

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

GitHub Actions builds Windows and macOS versions automatically on every push and attaches them to each Release.

---

Made by Juan Manuel Gasco · GCO Studios
