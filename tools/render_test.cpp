// Offline check for the sitar engine: plucks a synthetic guitar string
// (Karplus-Strong) through the engine, checks the output is finite and
// bounded, and writes before/after WAV files you can listen to.
//
//   jawari_render <out_dir>

#include "dsp/SitarEngine.h"
#include "dsp/PitchTracker.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <random>
#include <string>
#include <vector>

static void writeWav (const std::string& path, const std::vector<float>& l, const std::vector<float>& r, int sr)
{
    FILE* f = std::fopen (path.c_str(), "wb");
    if (! f) { std::printf ("cannot write %s\n", path.c_str()); return; }

    const uint32_t frames = (uint32_t) l.size();
    const uint32_t dataBytes = frames * 2 * 2;
    auto u32 = [f] (uint32_t v) { std::fwrite (&v, 4, 1, f); };
    auto u16 = [f] (uint16_t v) { std::fwrite (&v, 2, 1, f); };

    std::fwrite ("RIFF", 1, 4, f); u32 (36 + dataBytes);
    std::fwrite ("WAVEfmt ", 1, 8, f); u32 (16); u16 (1); u16 (2);
    u32 ((uint32_t) sr); u32 ((uint32_t) sr * 4); u16 (4); u16 (16);
    std::fwrite ("data", 1, 4, f); u32 (dataBytes);

    for (uint32_t i = 0; i < frames; ++i)
    {
        const int16_t a = (int16_t) std::lround (std::fmax (-1.0f, std::fmin (1.0f, l[i])) * 32767.0f);
        const int16_t b = (int16_t) std::lround (std::fmax (-1.0f, std::fmin (1.0f, r[i])) * 32767.0f);
        std::fwrite (&a, 2, 1, f);
        std::fwrite (&b, 2, 1, f);
    }
    std::fclose (f);
}

// A plucked "guitar" phrase: a few notes of a C# major-ish line.
static std::vector<float> makeGuitar (int sr, float seconds,
    std::vector<float> notes = { 138.6f, 207.7f, 277.2f, 311.1f, 349.2f, 277.2f })
{
    std::vector<float> out ((size_t) (sr * seconds), 0.0f);
    std::mt19937 rng (1);
    std::uniform_real_distribution<float> noise (-1.0f, 1.0f);

    const float spacing = 0.8f;

    for (int n = 0; n < (int) notes.size(); ++n)
    {
        const int period = (int) (sr / notes[n]);
        std::vector<float> line ((size_t) period);
        for (auto& s : line) s = noise (rng) * 0.3f;

        const size_t start = (size_t) (n * spacing * sr);
        size_t idx = 0;
        for (size_t i = start; i < out.size(); ++i)
        {
            const size_t a = idx % (size_t) period;
            const size_t b = (idx + 1) % (size_t) period;
            const float v = 0.4985f * (line[a] + line[b]);
            line[a] = v;
            out[i] += v;
            ++idx;
        }
    }
    return out;
}

int main (int argc, char** argv)
{
    const std::string dir = argc > 1 ? argv[1] : ".";
    const int sr = 48000;

    auto guitar = makeGuitar (sr, 8.0f);

    sitar::Params p;
    p.droneLevel = 0.3f;
    sitar::SitarEngine engine;
    engine.setParams (p);
    engine.prepare (sr);

    // Let the engine listen to 0.3 s of silence first, like a plugin that has
    // just been loaded (picks are ignored during its warm-up).
    const int64_t warm = (int64_t) (0.3 * sr);
    {
        std::vector<float> z ((size_t) warm, 0.0f), zl (z.size()), zr (z.size());
        engine.process (z.data(), zl.data(), zr.data(), (int) z.size());
    }

    std::vector<float> l (guitar.size()), r (guitar.size());
    const float notes[] = { 138.6f, 207.7f, 277.2f, 311.1f, 349.2f, 277.2f };
    // Small blocks so the pluck time is measured precisely.
    const int block = 32;
    int checked = 0, pitchFails = 0, latencyFails = 0;
    int64_t lastSeenPluck = -1;
    for (size_t pos = 0; pos < guitar.size(); pos += block)
    {
        const int n = (int) std::min<size_t> (block, guitar.size() - pos);
        engine.process (guitar.data() + pos, l.data() + pos, r.data() + pos, n);

        // Pick-to-pluck delay for each note.
        if (engine.getLastPluckSample() != lastSeenPluck)
        {
            lastSeenPluck = engine.getLastPluckSample();
            const int64_t rel = lastSeenPluck - warm;
            const double noteStart = std::round (rel / (0.8 * sr)) * 0.8 * sr;
            const double ms = (rel - noteStart) * 1000.0 / sr;
            std::printf ("pluck at %.3f s, %.1f ms after the pick\n", rel / (double) sr, ms);
            if (ms > 6.0) ++latencyFails;
        }

        // 40 ms and 150 ms after each note starts, the string should be at its pitch.
        const int noteIdx = checked / 2;
        const float offset = (checked % 2 == 0) ? 0.04f : 0.15f;
        const size_t checkAt = (size_t) ((noteIdx * 0.8f + offset) * sr);
        if (noteIdx < 6 && pos + (size_t) n > checkAt)
        {
            const float expected = (float) sr / (float) (int) (sr / notes[noteIdx]);
            const float got = engine.getPlayedFrequency();
            const float cents = 1200.0f * std::log2 (got / expected);
            std::printf ("note %d @%3.0f ms: expected %.1f Hz, string at %.1f Hz (%+.1f cents)\n",
                         noteIdx, offset * 1000.0f, expected, got, cents);
            if (! (std::fabs (cents) < 15.0f)) ++pitchFails;
            ++checked;
        }
    }

    // Jawari should be brighter right after the pluck than half a second later.
    auto brightness = [&l] (size_t from, size_t to)
    {
        double e = 0.0, d = 0.0;
        for (size_t i = from + 1; i < to; ++i)
        {
            e += (double) l[i] * l[i];
            const double diffv = l[i] - l[i - 1];
            d += diffv * diffv;
        }
        return e > 0.0 ? std::sqrt (d / e) : 0.0;
    };
    // Measure the pitch the sitar string really sounds at (0.3-0.6 s into note 0).
    {
        sitar::PitchTracker probe;
        probe.prepare (sr);
        float heard = 0.0f;
        for (size_t i = 0; i < (size_t) (0.6 * sr); ++i)
            if (probe.push (l[i]) && i > (size_t) (0.3 * sr) && probe.getConfidence() > 0.7f)
                heard = probe.getFrequency();
        const float cents = 1200.0f * std::log2 (heard / ((float) sr / (float) (int) (sr / notes[0])));
        std::printf ("string sounds at %.1f Hz (%+.1f cents vs guitar)\n", heard, cents);
        if (! (std::fabs (cents) < 20.0f)) ++pitchFails;
    }

    const double early = brightness ((size_t) (0.03 * sr), (size_t) (0.08 * sr));
    const double late  = brightness ((size_t) (0.60 * sr), (size_t) (0.70 * sr));
    std::printf ("brightness early=%.3f late=%.3f\n", early, late);

    float peak = 0.0f;
    double energy = 0.0;
    for (size_t i = 0; i < l.size(); ++i)
    {
        if (! std::isfinite (l[i]) || ! std::isfinite (r[i]))
        {
            std::printf ("FAIL: non-finite sample at %zu\n", i);
            return 1;
        }
        peak = std::fmax (peak, std::fmax (std::fabs (l[i]), std::fabs (r[i])));
        energy += (double) l[i] * l[i] + (double) r[i] * r[i];
    }

    writeWav (dir + "/guitar_in.wav", guitar, guitar, sr);
    writeWav (dir + "/sitar_out.wav", l, r, sr);

    const double rms = std::sqrt (energy / (2.0 * (double) l.size()));
    std::printf ("peak=%.3f rms=%.4f\n", peak, rms);

    if (rms < 1e-4)
    {
        std::printf ("FAIL: output is silent\n");
        return 1;
    }
    if (latencyFails > 0)
    {
        std::printf ("FAIL: %d plucks later than 6 ms\n", latencyFails);
        return 1;
    }
    if (pitchFails > 0)
    {
        std::printf ("FAIL: %d notes off pitch\n", pitchFails);
        return 1;
    }
    if (! (early > late))
    {
        std::printf ("FAIL: buzz does not decay\n");
        return 1;
    }
    // ---- Pro features -------------------------------------------------------
    {
        // Snap to raga: 300 Hz played, Bilawal on C# -> nearest scale note D#4.
        sitar::Params sp;
        sp.snapToRaga = true;
        sp.key = 1;
        sp.raga = 0;
        sitar::SitarEngine snapEngine;
        snapEngine.setParams (sp);
        snapEngine.prepare (sr);
        {
            std::vector<float> z ((size_t) (0.3 * sr), 0.0f), zl (z.size()), zr (z.size());
            snapEngine.process (z.data(), zl.data(), zr.data(), (int) z.size());
        }
        auto oneNote = makeGuitar (sr, 0.5f, { 300.0f });
        std::vector<float> a (oneNote.size()), b (oneNote.size());
        snapEngine.process (oneNote.data(), a.data(), b.data(), (int) oneNote.size());
        const float got = snapEngine.getPlayedFrequency();
        std::printf ("snap: played 300 Hz, string at %.1f Hz (expected 311.1)\n", got);
        if (std::fabs (1200.0f * std::log2 (got / 311.13f)) > 5.0f)
        {
            std::printf ("FAIL: raga snap\n");
            return 1;
        }
    }
    {
        // Everything on, including tanpura and room; check output and CPU.
        sitar::Params fp;
        fp.tanpura = 0.6f;
        fp.space = 0.4f;
        fp.chikari = 0.5f;
        fp.droneLevel = 0.3f;
        sitar::SitarEngine full;
        full.setParams (fp);
        full.prepare (sr);
        std::vector<float> a (guitar.size()), b (guitar.size());
        const auto t0 = std::chrono::steady_clock::now();
        for (size_t pos = 0; pos < guitar.size(); pos += 256)
        {
            const int n = (int) std::min<size_t> (256, guitar.size() - pos);
            full.process (guitar.data() + pos, a.data() + pos, b.data() + pos, n);
        }
        const double secs = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
        const double audio = (double) guitar.size() / sr;
        std::printf ("full features: %.1f%% of one CPU core\n", 100.0 * secs / audio);

        float fpeak = 0.0f;
        for (size_t i = 0; i < a.size(); ++i)
        {
            if (! std::isfinite (a[i]) || ! std::isfinite (b[i]))
            {
                std::printf ("FAIL: non-finite sample with all features\n");
                return 1;
            }
            fpeak = std::fmax (fpeak, std::fabs (a[i]));
        }
        writeWav (dir + "/sitar_pro_full.wav", a, b, sr);

        // Tanpura alone, with no guitar input, must still play.
        sitar::Params tp;
        tp.tanpura = 0.7f;
        sitar::SitarEngine tanpuraOnly;
        tanpuraOnly.setParams (tp);
        tanpuraOnly.prepare (sr);
        std::vector<float> silence ((size_t) (sr * 6), 0.0f), ta (silence.size()), tb (silence.size());
        tanpuraOnly.process (silence.data(), ta.data(), tb.data(), (int) silence.size());
        double te = 0.0;
        for (float v : ta) te += (double) v * v;
        std::printf ("tanpura alone rms=%.4f, full peak=%.3f\n", std::sqrt (te / ta.size()), fpeak);
        writeWav (dir + "/tanpura.wav", ta, tb, sr);
        if (te / ta.size() < 1e-6)
        {
            std::printf ("FAIL: tanpura silent\n");
            return 1;
        }
    }

    std::printf ("OK\n");
    return 0;
}
