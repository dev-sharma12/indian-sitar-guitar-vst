# Contributing to Jawari

Thanks for helping make the guitar sound more like a sitar.

## Ways to help

- **Tone presets.** Found settings that sound great? Open an issue or PR with
  your `.fst` file (put it in `presets/FL Studio/<plugin name>/`) and a few
  words about your guitar and pickup.
- **Bug reports.** Use the bug report template. Say which plugin (Jawari or
  Jawari Pro), which mode, your DAW, your audio interface and buffer size.
- **Code.** DSP improvements, especially to the Sitar string mode, which is
  still in progress.

## Ground rules

- **Classic is frozen.** `classic/` only takes bug fixes that don't change its
  sound. New features go in `Source/` (Jawari Pro).
- **Clean-room only.** Don't copy code, models, impulse responses or samples
  from commercial products, and don't submit anything made by decompiling
  them. Published papers and open-source code with compatible licences are
  fine. Cite them in comments.
- **Real-time safe.** No memory allocation, locks or file I/O in `process()`.
- **Tests must pass.** Run all four test programs (see README). If you fix a
  bug, add a check that would have caught it, like `tools/noise_test.cpp`
  does for ghost notes.
- Contributions are licensed under AGPL-3.0, like the rest of the project.

## Building

See the README. Visual Studio 2022 + CMake; JUCE is fetched automatically.
