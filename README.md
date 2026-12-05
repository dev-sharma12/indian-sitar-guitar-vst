# Jawari

An open-source guitar plugin (VST3 + standalone) for FL Studio and other hosts.
v0.1 does one thing: **plug in your guitar and it sounds like a sitar.**

## How the sitar sound is made

**Mode: Sitar string** (default). Your guitar is only used to read what you play.
A pitch tracker (YIN) finds the note, a pick detector catches each stroke, and a
modelled sitar string is plucked at that pitch. Bends and slides glide the string
(meend); muting your guitar damps it. The string's length shrinks whenever it
swings into the curved bridge, which is what makes the real jawari buzz: bright
and rich on the attack, sweeping down as the note fades. Play **single notes**.

**Mode: Guitar effect.** Processes the guitar sound itself (works with chords,
sounds less like a real sitar).

| Stage | What it does | Knobs |
|---|---|---|
| Gate | Cuts hum and pickup noise between notes | Input, Gate |
| Jawari | Bridge buzz amount and brightness of the string / pluck | Jawari, Tone, Sustain, Octave |
| Body | EQ peaks for the gourd (tumba), the nasal mid and the bridge sparkle | Body |
| Taraf | 13 sympathetic strings, tuned to the notes of the raga you pick, ring along with what you play | Taraf, Ring, Sa (key), Raga scale |
| Chikari | Drone strings on Sa and Pa | Drone |
| Output | Stereo width, dry/wet mix, output level, safety limiter | Width, Mix, Output |

Tips: play single notes and bends (meend) on the neck pickup, set **Sa** to your
song's key, and pick the raga scale that matches the melody so the sympathetic
strings ring on the right notes.

## Build (Windows)

Needs Visual Studio 2022 (or Build Tools) with C++, CMake 3.22+ and Git.
JUCE is downloaded automatically.

```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

The plugin ends up in `build\Jawari_artefacts\Release\VST3\Jawari.vst3`.
Copy that folder to `C:\Program Files\Common Files\VST3\`, then in FL Studio open
**Options > Manage plugins > Find more plugins**.

Offline DSP check (writes `guitar_in.wav` and `sitar_out.wav`):

```powershell
.\build\Release\jawari_render.exe .
```

## Roadmap

See [docs/ROADMAP.md](docs/ROADMAP.md).

## Licence

AGPL-3.0 (required because JUCE is used under its AGPLv3 option). See [LICENSE](LICENSE).

All code is written from scratch from published DSP methods. Nothing is copied or
decompiled from any commercial product.
