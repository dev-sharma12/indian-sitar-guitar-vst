# Indian Sitar Guitar VST Plugin: Jawari (free and open source)

**Jawari is a free sitar VST plugin for guitar.** Plug in your electric guitar
and play an Indian sitar sound in real time, with the sitar's buzzing bridge
(jawari), sympathetic strings (taraf), drone, tanpura and raga scales.

- **Free and open source** (AGPL-3.0) VST3 plugin, plus standalone apps
- Made and tested in **FL Studio**. As a standard VST3 it should also work in
  Ableton Live, Reaper, Cubase, Studio One and Bitwig (reports welcome)
- Windows 64-bit
- A guitar-to-sitar effect: no MIDI and no samples, just your guitar going in
- Good for Indian classical, Bollywood, raga rock, 60s psychedelic and film music

![Jawari Pro](docs/screenshots/jawari-pro.png)

The repo has **two plugins**. You can install both side by side:

| | **Jawari** (classic) | **Jawari Pro** |
|---|---|---|
| What it is | The first version that sounded right, frozen | Everything new goes here |
| Folder | [`classic/`](classic/README.md) | [`Source/`](Source/README.md) |
| Sitar sound | Jawari buzz, body, 13 sympathetic strings, drone | All of that, plus struck chikari strings, gourd resonances, room reverb |
| Extras | | Self-playing tanpura, raga snap, meend glide, live sargam note display, 15 one-tap sounds |
| Changes | Bug fixes only | Keeps growing |

<details>
<summary>Screenshot of Jawari (classic)</summary>

![Jawari classic](docs/screenshots/jawari-classic.png)

</details>

## Status: read this first

Each plugin has two modes (the **Mode** menu):

- **Guitar effect**: shapes the sound of your guitar itself. **This gives the best
  sitar tone right now.** Select it, tweak a few knobs, and you get a pretty good
  sitar. It also works with chords.
- **Sitar string**: reads the notes you play and plucks a modelled sitar string.
  **Still in progress.** It works (low latency, no ghost notes), but the tone
  isn't as convincing as Guitar effect yet.

### The preset we use

In Jawari Pro, tap **Sitar Best Tone**. It's tuned by ear on a real guitar.

The same settings are also an FL Studio preset file:
[`presets/FL Studio/Jawari Pro/Sitar Best Tone.fst`](presets/FL%20Studio/Jawari%20Pro/Sitar%20Best%20Tone.fst).
To use it, copy the file to
`Documents\Image-Line\FL Studio\Presets\Plugin presets\Effects\Fruity Wrapper - Jawari Pro\`.
It then appears in the plugin's preset menu in FL.

| Knob | Setting | Knob | Setting |
|---|---|---|---|
| Mode | Guitar effect | Body | 100 % |
| Sa (key) | C# | Gourd | 0 % |
| Raga | Bilawal | Taraf | 59 % |
| Pitch | Snap to raga | Ring | 6.2 s |
| Jawari | 58 % | Chikari | 83 % |
| Tone | 37 % | Drone | 13 % |
| Width | 100 % | Space | 0 % |

## Install (no building needed)

Ready-built plugins are in [`bin/windows-x64/`](bin/windows-x64):

1. Copy `bin\windows-x64\VST3\Jawari.vst3` and/or `Jawari Pro.vst3` (the whole
   folder) to `C:\Program Files\Common Files\VST3\`.
2. In FL Studio: **Options > Manage plugins > Find more plugins**.
3. Put **Jawari** or **Jawari Pro** on the mixer track your guitar comes in on.

There are also standalone apps in `bin\windows-x64\Standalone\` that run without
a DAW. Choose your audio interface in their settings.

These builds aren't code-signed, so Windows may warn the first time. Or build
them yourself (below).

## How the sitar sound is made

| Stage | What it does |
|---|---|
| Gate | Cuts hum and pickup noise between notes |
| Jawari | The sitar's curved bridge makes the string buzz against it. In Guitar effect mode this is an asymmetric clipper plus a swept formant. In Sitar string mode, the modelled string's length shrinks whenever it hits the bridge. |
| Body / Gourd | EQ peaks and resonant modes of the gourd (tumba) |
| Taraf | 13 sympathetic strings tuned to the raga you pick, ringing along with what you play |
| Drone / Chikari | Drone strings on Sa and Pa; in Pro, chikari strings struck with each stroke |
| Tanpura (Pro) | Self-playing Pa-Sa-Sa-Sa drone in your key |
| Space (Pro) | Room reverb |

Tips: set **Sa** to your song's key and pick the raga scale that fits the melody,
so the sympathetic strings ring on the right notes. Single notes and bends on the
neck pickup sound most sitar-like.

## Build from source (Windows)

You need Visual Studio 2022 (or Build Tools) with C++, CMake 3.22+ and Git. JUCE
is downloaded automatically.

```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

Output:
- `build\Jawari_artefacts\Release\VST3\Jawari.vst3` (classic)
- `build\JawariPro_artefacts\Release\VST3\Jawari Pro.vst3`

### Tests

```powershell
.\build\Release\jawari_render.exe test-output          # Pro: latency, pitch, buzz, snap, tanpura, CPU
.\build\Release\jawari_noise_test.exe                  # Pro: hiss/hum must never play notes
.\build\Release\jawari_classic_render.exe test-output  # classic
.\build\Release\jawari_classic_noise_test.exe          # classic
```

The render tests write WAV files (synthetic guitar in, sitar out) that you can
listen to.

## Contributing

Issues and pull requests are welcome. See [CONTRIBUTING.md](CONTRIBUTING.md) and
[docs/ROADMAP.md](docs/ROADMAP.md). Tone presets are especially welcome. Share
your `.fst` file and settings.

## Licence

AGPL-3.0. JUCE is used under its AGPLv3 option, so the whole project is AGPLv3.
See [LICENSE](LICENSE).

All code is written from scratch using published DSP methods: YIN pitch
detection, Karplus-Strong and waveguide strings, RBJ filters, and feedback delay
network reverb. Nothing is copied or decompiled from any commercial product.
