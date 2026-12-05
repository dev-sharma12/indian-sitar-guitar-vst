#include "PitchTracker.h"

#include <algorithm>
#include <cmath>

namespace sitar
{

void PitchTracker::prepare (double sampleRate)
{
    factor = std::max (1, (int) (sampleRate / 22050.0));
    dsr = sampleRate / factor;
    tauMin = std::max (2, (int) (dsr / 1400.0));

    // Two cascaded low-passes as an anti-alias filter before decimating.
    aa1.setLowpass (sampleRate, dsr * 0.4, 0.54);
    aa2.setLowpass (sampleRate, dsr * 0.4, 1.31);
    reset();
}

void PitchTracker::reset()
{
    aa1.reset();
    aa2.reset();
    ring.fill (0.0f);
    history.fill (0.0f);
    ringPos = sinceHop = filled = decimCounter = historyPos = 0;
    frequency = confidence = 0.0f;
}

bool PitchTracker::push (float x)
{
    const float y = aa2.process (aa1.process (x));
    if (++decimCounter < factor)
        return false;
    decimCounter = 0;

    ring[(size_t) ringPos] = y;
    if (++ringPos >= bufLen) ringPos = 0;
    if (filled < bufLen) ++filled;

    if (++sinceHop < (fastMode ? fastHop : hop) || filled < bufLen)
        return false;

    sinceHop = 0;
    analyse();
    return true;
}

void PitchTracker::analyse()
{
    // Unroll the ring buffer so lin[bufLen - 1] is the newest sample.
    for (int i = 0; i < bufLen; ++i)
        lin[(size_t) i] = ring[(size_t) ((ringPos + i) % bufLen)];

    const int w = fastMode ? fastWindow : window;

    // Skip near-silence.
    float energy = 0.0f;
    for (int j = bufLen - w; j < bufLen; ++j)
        energy += lin[(size_t) j] * lin[(size_t) j];
    if (energy / (float) w < 1.0e-8f)
    {
        confidence = 0.0f;
        return;
    }

    // Difference function, aligned to the newest samples for lowest latency.
    const int last = bufLen - 1;
    for (int tau = 1; tau <= tauMax; ++tau)
    {
        float sum = 0.0f;
        for (int j = 0; j < w; ++j)
        {
            const float delta = lin[(size_t) (last - j)] - lin[(size_t) (last - j - tau)];
            sum += delta * delta;
        }
        diff[(size_t) tau] = sum;
    }

    // Cumulative mean normalised difference.
    diff[0] = 1.0f;
    float running = 0.0f;
    for (int tau = 1; tau <= tauMax; ++tau)
    {
        running += diff[(size_t) tau];
        diff[(size_t) tau] = running > 0.0f ? diff[(size_t) tau] * (float) tau / running : 1.0f;
    }

    // First dip below threshold, then walk down to its local minimum.
    constexpr float threshold = 0.15f;
    int best = -1;
    for (int tau = tauMin; tau < tauMax; ++tau)
    {
        if (diff[(size_t) tau] < threshold)
        {
            while (tau + 1 < tauMax && diff[(size_t) (tau + 1)] < diff[(size_t) tau])
                ++tau;
            best = tau;
            break;
        }
    }
    if (best < 0)
    {
        best = tauMin;
        for (int tau = tauMin + 1; tau < tauMax; ++tau)
            if (diff[(size_t) tau] < diff[(size_t) best])
                best = tau;
    }

    // Parabolic interpolation for sub-sample accuracy.
    float refined = (float) best;
    if (best > 1 && best < tauMax)
    {
        const float a = diff[(size_t) (best - 1)], b = diff[(size_t) best], c = diff[(size_t) (best + 1)];
        const float denom = a - 2.0f * b + c;
        if (std::abs (denom) > 1.0e-9f)
            refined += 0.5f * (a - c) / denom;
    }

    confidence = std::clamp (1.0f - diff[(size_t) best], 0.0f, 1.0f);

    // Fast mode: no median (it would lag and mix in the previous note).
    if (fastMode)
    {
        frequency = (float) dsr / refined;
        return;
    }

    // Median of the last three estimates removes single-frame octave jumps.
    history[(size_t) historyPos] = (float) dsr / refined;
    historyPos = (historyPos + 1) % 3;
    auto h = history;
    std::sort (h.begin(), h.end());
    frequency = h[0] > 0.0f ? h[1] : (float) dsr / refined;
}

} // namespace sitar
