# Jawari Pro

The version of Jawari that keeps growing. Builds the plugin called
**Jawari Pro**, which installs next to the classic **Jawari**.

![Jawari Pro](../docs/screenshots/jawari-pro.png)

## Status

- **Guitar effect** mode: the best sitar tone right now. Start with the one-tap
  sound **Sitar Best Tone**, then tweak.
- **Sitar string** mode: in progress. The guitar is used only to read what you
  play (about 2 ms from pick to sound), and a modelled sitar string plays it.
  It works, but the tone still needs work.

## One-tap sounds

Tap a button at the top of the plugin. Each one also appears in the host's
preset list.

| Group | Sounds |
|---|---|
| Start here | Default, **Sitar Best Tone** |
| Classical | Maestro Concert, Bhairavi Evening, Morning Bhairav, Jhala Fireworks, Deep Surbahar |
| Pop, rock, film | Swinging 60s Pop, Raga Rock Riff, Electric Sitar Soul, Psychedelic Haze, Bollywood Romance, Bollywood Lead, Film Score Drone |
| Practice | Tanpura Practice |

The names describe a style. All settings are our own.

## Controls

Everything in the classic version (see [classic/README.md](../classic/README.md)),
plus:

| Control | What it does |
|---|---|
| Pitch | **Free**, or **Snap to raga**: played notes lock to the raga scale |
| Meend | Glide time between notes (5-250 ms) |
| Chikari | Chikari strings struck with each stroke; they buzz and ring along |
| Gourd | Resonant modes of the sitar's gourd body |
| Space | Room reverb |
| Tanpura Level, Speed | Self-playing tanpura drone (Pa-Sa-Sa-Sa) in your key, 2-8 s per cycle |
| Note display | The note you're playing, as sargam (Sa re Re ga Ga Ma Ma' Pa dha Dha ni Ni) and as a note name |

## Code map

| File | What it is |
|---|---|
| `dsp/SitarEngine.*` | The whole signal chain |
| `dsp/SitarString.h` | Plucked sitar string with bridge contact (jawari) |
| `dsp/PitchTracker.*` | YIN pitch detection, with a fast mode for the pluck attack |
| `dsp/Filters.h` | Biquads and state-variable filter |
| `dsp/Space.h` | Room reverb (feedback delay network) |
| `PluginProcessor.*` | Parameters, presets, host I/O |
| `PluginEditor.*` | The window |
