# Jawari (classic)

The first version of Jawari that sounded right, kept as its own plugin. It is
frozen at tag `v0.3-classic`: no new features, only bug fixes. It builds the
plugin called **Jawari**, with the same plugin ID as before, so FL Studio
projects that already use it keep loading it.

New features go into **Jawari Pro** ([`../Source`](../Source/README.md)).

![Jawari classic](../docs/screenshots/jawari-classic.png)

## Controls

| Control | What it does |
|---|---|
| Mode | **Guitar effect** (best tone right now) or **Sitar string** (in progress) |
| Octave | Sitar string mode: play the sitar an octave down or up |
| Sa (key) | The tonic. Sympathetic and drone strings are tuned to it |
| Raga | Scale of the 13 sympathetic strings (10 thaats) |
| Input, Gate | Input level; noise gate (fully left = off) |
| Jawari, Tone | Bridge buzz amount and brightness |
| Sustain | How long the sitar string rings (Sitar string mode) |
| Body | Gourd and bridge EQ |
| Taraf, Ring | Sympathetic string level and ring time |
| Drone | Drone strings on Sa and Pa |
| Width, Mix, Output | Stereo width, dry/wet, output level |

## Fixes since the freeze

- Background noise and mains hum no longer trigger ghost notes in Sitar string mode.

## Build

Built from the top-level `CMakeLists.txt` with the target `Jawari`. See the
[main README](../README.md).
