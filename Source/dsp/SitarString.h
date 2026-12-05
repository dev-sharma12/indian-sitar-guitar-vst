#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace sitar
{

// Plucked sitar string: a Karplus-Strong waveguide whose loop length shrinks
// whenever the string swings into the curved bridge (one-sided contact).
// That amplitude-dependent length is what makes the jawari buzz: loud = rich
// and bright, and as the note decays the buzz sweeps down and fades.
// Technique after Välimäki et al., "Discrete-time modelling of musical
// instruments" (2006), and Siddiq, "A physical model of the nonlinear sitar
// string" (2012).
class SitarString
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        buffer.assign ((size_t) (sr / 40.0) + 8, 0.0f);
        glideCoeff = (float) (1.0 - std::exp (-1.0 / (0.012 * sr)));
        reset();
    }

    void reset()
    {
        std::fill (buffer.begin(), buffer.end(), 0.0f);
        writePos = 0;
        lp = lastOut = 0.0f;
        damping = false;
        gHz = gT60 = -1.0f;
    }

    // jawari 0..1, brightness 0..1, sustain = T60 in seconds.
    void setCharacter (float jawari, float brightness, float sustainSec)
    {
        contactDepth = 0.09f * jawari;
        damp = 0.45f + 0.5f * brightness;
        sustain = sustainSec;
    }

    void setFrequency (float hz, bool immediate)
    {
        hz = std::clamp (hz, 40.0f, 2500.0f);
        targetHz = hz;
        if (immediate) currentHz = hz;
    }

    void pluck (float amplitude, float brightness, uint32_t& seed)
    {
        damping = false;

        // Re-plucking: the plectrum stops most of the old vibration.
        for (auto& s : buffer) s *= 0.25f;

        const int period = std::max (2, (int) (sr / currentHz));
        const int pick = std::max (1, (int) (0.13f * (float) period)); // mizrab near the bridge
        const float smooth = 0.25f + 0.7f * brightness;

        // Filtered noise burst, then a pick-position comb.
        float state = 0.0f;
        float burst[4096];
        const int n = std::min (period, 4096);
        for (int i = 0; i < n; ++i)
        {
            seed = seed * 1664525u + 1013904223u;
            const float white = (float) (seed >> 8) / 8388608.0f - 1.0f;
            state += smooth * (white - state);
            burst[i] = state;
        }
        // Walk backwards so burst[i - pick] is still the unfiltered value.
        float rms = 0.0f;
        for (int i = n - 1; i >= 0; --i)
        {
            const float v = burst[i] - (i >= pick ? burst[i - pick] * 0.9f : 0.0f);
            burst[i] = v;
            rms += v * v;
        }
        rms = std::sqrt (rms / (float) n) + 1.0e-6f;

        // Write the burst into the part of the loop that will be read next.
        const int size = (int) buffer.size();
        for (int i = 0; i < n; ++i)
        {
            int idx = writePos - n + i;
            if (idx < 0) idx += size;
            buffer[(size_t) idx] += amplitude * 0.5f * burst[i] / rms;
        }
    }

    void release() { damping = true; }

    // Glide time for pitch changes (meend), in seconds.
    void setGlideTime (float seconds)
    {
        glideCoeff = (float) (1.0 - std::exp (-1.0 / (std::max (seconds, 0.001f) * sr)));
    }

    // excite: optional signal fed into the string (sympathetic vibration).
    float process (float excite = 0.0f)
    {
        currentHz += glideCoeff * (targetHz - currentHz);

        // Bridge contact shortens the vibrating length on one side only.
        const float contact = std::min (std::max (lastOut, 0.0f), 1.5f);
        const float lpDelay = (1.0f - damp) / damp;
        const int size = (int) buffer.size();
        float delay = (float) sr / currentHz * (1.0f - contactDepth * contact) - lpDelay;
        delay = std::clamp (delay, 2.0f, (float) size - 3.0f);

        float readPos = (float) writePos - delay;
        if (readPos < 0.0f) readPos += (float) size;
        const int i0 = (int) readPos;
        const int i1 = (i0 + 1) % size;
        const float frac = readPos - (float) i0;
        const float s = buffer[(size_t) i0] + frac * (buffer[(size_t) i1] - buffer[(size_t) i0]);

        lp += damp * (s - lp);

        // Loop gain for the wanted ring time; recomputed only when it changes.
        const float t60 = damping ? 0.12f : sustain;
        if (std::abs (currentHz - gHz) > 0.05f || t60 != gT60)
        {
            gHz = currentHz;
            gT60 = t60;
            g = std::pow (10.0f, -3.0f / (t60 * currentHz));
        }
        buffer[(size_t) writePos] = lp * g + excite * (1.0f - g) * 2.0f;
        if (++writePos >= size) writePos = 0;

        lastOut = s;
        return s;
    }

private:
    std::vector<float> buffer;
    double sr = 44100.0;
    int writePos = 0;
    float currentHz = 220.0f, targetHz = 220.0f, glideCoeff = 0.001f;
    float lp = 0.0f, lastOut = 0.0f;
    float damp = 0.7f, contactDepth = 0.05f, sustain = 5.0f;
    float g = 0.99f, gHz = -1.0f, gT60 = -1.0f;
    bool damping = false;
};

} // namespace sitar
