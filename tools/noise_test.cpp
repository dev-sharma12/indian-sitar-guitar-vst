// Ghost-note test: with no notes played, background noise must never pluck the
// sitar string. Real notes (soft ones and the low E string) must still play.
//
// Built twice: against Source/ (Jawari Pro) and classic/Source/ (Jawari).

#include "dsp/SitarEngine.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <random>
#include <vector>

namespace
{
constexpr int sr = 48000;
constexpr double twoPi = 6.283185307179586;

struct Result
{
    int plucks = 0;
    float lastHz = 0.0f;
    bool finite = true;
};

// Runs the engine in 32-sample blocks and counts plucks. onBlock is called
// after every block with the time in seconds.
Result run (const std::vector<float>& input, sitar::Params p,
            const std::function<void (double, sitar::SitarEngine&)>& onBlock = {})
{
    sitar::SitarEngine engine;
    engine.setParams (p);
    engine.prepare (sr);

    Result r;
    std::vector<float> l (input.size()), rr (input.size());
    int64_t seen = -1;
    for (size_t pos = 0; pos < input.size(); pos += 32)
    {
        const int n = (int) std::min<size_t> (32, input.size() - pos);
        engine.process (input.data() + pos, l.data() + pos, rr.data() + pos, n);
        if (engine.getLastPluckSample() != seen)
        {
            seen = engine.getLastPluckSample();
            ++r.plucks;
        }
        if (onBlock) onBlock ((double) (pos + (size_t) n) / sr, engine);
    }
    for (size_t i = 0; i < l.size(); ++i)
        if (! std::isfinite (l[i]) || ! std::isfinite (rr[i])) r.finite = false;
    r.lastHz = engine.getPlayedFrequency();
    return r;
}

std::vector<float> whiteNoise (float seconds, float rms, uint32_t seed)
{
    std::mt19937 rng (seed);
    std::normal_distribution<float> n (0.0f, rms);
    std::vector<float> v ((size_t) (seconds * sr));
    for (auto& s : v) s = n (rng);
    return v;
}

// Mains hum: 50 Hz plus harmonics, the classic single-coil buzz.
void addHum (std::vector<float>& v, float level)
{
    for (size_t i = 0; i < v.size(); ++i)
    {
        const double t = (double) i / sr;
        float h = 0.0f;
        for (int k = 1; k <= 20; ++k)
            h += (float) (std::sin (twoPi * 50.0 * k * t + k) / (k * 0.7));
        v[i] += level * 0.3f * h;
    }
}

// A noisy cable: noise whose level wobbles up and down, plus rare small clicks.
void addCrackle (std::vector<float>& v, float level, uint32_t seed)
{
    std::mt19937 rng (seed);
    std::uniform_real_distribution<float> u (0.0f, 1.0f);
    std::normal_distribution<float> n (0.0f, 1.0f);
    for (size_t i = 0; i < v.size(); ++i)
    {
        const double t = (double) i / sr;
        const float wobble = 0.5f + 0.5f * (float) std::sin (twoPi * 0.7 * t) * (float) std::sin (twoPi * 3.1 * t);
        v[i] += level * wobble * n (rng);
    }
}

// Plucked string (Karplus-Strong) like a guitar note.
void addNote (std::vector<float>& v, float hz, float start, float amp, uint32_t seed)
{
    std::mt19937 rng (seed);
    std::uniform_real_distribution<float> u (-1.0f, 1.0f);
    const int period = (int) (sr / hz);
    std::vector<float> line ((size_t) period);
    for (auto& s : line) s = u (rng) * amp;
    size_t idx = 0;
    for (size_t i = (size_t) (start * sr); i < v.size(); ++i, ++idx)
    {
        const size_t a = idx % (size_t) period, b = (idx + 1) % (size_t) period;
        line[a] = 0.4985f * (line[a] + line[b]);
        v[i] += line[a];
    }
}

float dbfs (float db) { return std::pow (10.0f, db / 20.0f); }
} // namespace

int main()
{
    int failures = 0;
    auto check = [&failures] (bool ok, const char* what)
    {
        std::printf ("%s  %s\n", ok ? "pass" : "FAIL", what);
        if (! ok) ++failures;
    };

    sitar::Params p;               // plugin defaults
    p.gateThresholdDb = -70.0f;    // the plugin's default gate setting

    // ---- nothing played: no plucks allowed ------------------------------------
    {
        auto v = whiteNoise (10.0f, dbfs (-60.0f), 1);
        const auto r = run (v, p);
        std::printf ("  hiss -60 dBFS: %d plucks\n", r.plucks);
        check (r.plucks == 0, "quiet hiss does not play notes");
    }
    {
        auto v = whiteNoise (10.0f, dbfs (-42.0f), 2);
        const auto r = run (v, p);
        std::printf ("  hiss -42 dBFS: %d plucks\n", r.plucks);
        check (r.plucks == 0, "loud hiss does not play notes");
    }
    {
        auto v = whiteNoise (10.0f, dbfs (-62.0f), 3);
        addHum (v, dbfs (-40.0f));
        const auto r = run (v, p);
        std::printf ("  hum -40 dBFS: %d plucks\n", r.plucks);
        check (r.plucks == 0, "mains hum does not play notes");
    }
    {
        auto v = whiteNoise (10.0f, dbfs (-70.0f), 4);
        addCrackle (v, dbfs (-45.0f), 5);
        const auto r = run (v, p);
        std::printf ("  wobbling noise: %d plucks\n", r.plucks);
        check (r.plucks == 0, "noise that swells and fades does not play notes");
    }
    {
        // Same, with the input knob turned up 18 dB.
        auto v = whiteNoise (10.0f, dbfs (-62.0f), 6);
        addHum (v, dbfs (-48.0f));
        auto q = p;
        q.inputGainDb = 18.0f;
        const auto r = run (v, q);
        std::printf ("  hum+hiss, input +18 dB: %d plucks\n", r.plucks);
        check (r.plucks == 0, "noise with input gain up does not play notes");
    }

    // ---- real notes still play ------------------------------------------------
    {
        // Six soft notes (-26 dBFS picks) over hum and hiss.
        auto v = whiteNoise (6.0f, dbfs (-62.0f), 7);
        addHum (v, dbfs (-46.0f));
        const float hz[] = { 196.0f, 246.9f, 293.7f, 329.6f, 392.0f, 440.0f };
        for (int i = 0; i < 6; ++i)
            addNote (v, hz[i], 0.5f + 0.9f * (float) i, 0.05f, 10u + (uint32_t) i);
        const auto r = run (v, p);
        std::printf ("  soft notes: %d plucks (6 played)\n", r.plucks);
        check (r.plucks == 6, "soft notes over noise all play, once each");
    }
    {
        // Low E string: must be found and keep ringing.
        std::vector<float> v ((size_t) (1.5f * sr), 0.0f);
        addNote (v, 82.41f, 0.4f, 0.3f, 20);
        float at400 = 0.0f;
        const auto r = run (v, p, [&at400] (double t, sitar::SitarEngine& e)
        {
            if (at400 == 0.0f && t >= 0.6) at400 = e.getPlayedFrequency();
        });
        const float expected = (float) sr / (float) (int) (sr / 82.41f);
        const float cents = 1200.0f * std::log2 (at400 / expected);
        std::printf ("  low E: string at %.1f Hz (%+.0f cents), %d plucks\n", at400, cents, r.plucks);
        check (std::fabs (cents) < 20.0f && r.plucks == 1, "low E is played in tune");
    }

    std::printf (failures == 0 ? "OK\n" : "%d FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
