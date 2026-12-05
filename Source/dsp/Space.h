#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace sitar
{

// Small stereo room: a 4-line feedback delay network (Jot) with a Householder
// mixing matrix, damping in each loop, and a short pre-delay.
class Space
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        static constexpr int base[4] = { 1427, 1637, 1871, 2053 };
        for (size_t i = 0; i < 4; ++i)
        {
            lines[i].assign ((size_t) (base[i] * sr / 44100.0) + 1, 0.0f);
            gains[i] = (float) std::pow (10.0, -3.0 * (double) lines[i].size() / (sr * decaySec));
        }
        pre.assign ((size_t) (0.018 * sr) + 1, 0.0f);
        reset();
    }

    void reset()
    {
        for (auto& l : lines) std::fill (l.begin(), l.end(), 0.0f);
        std::fill (pre.begin(), pre.end(), 0.0f);
        pos.fill (0);
        lp.fill (0.0f);
        prePos = 0;
    }

    void process (float inL, float inR, float& outL, float& outR)
    {
        // Pre-delay (mono).
        const float in = 0.5f * (inL + inR);
        const float delayed = pre[(size_t) prePos];
        pre[(size_t) prePos] = in;
        if (++prePos >= (int) pre.size()) prePos = 0;

        std::array<float, 4> v {};
        float sum = 0.0f;
        for (size_t i = 0; i < 4; ++i)
        {
            const float d = lines[i][(size_t) pos[i]];
            lp[i] += damping * (d - lp[i]);
            v[i] = lp[i] * gains[i];
            sum += v[i];
        }

        // Householder reflection: lossless, mixes every line into every other.
        const float half = 0.5f * sum;
        static constexpr float inSign[4] = { 1.0f, -1.0f, 1.0f, -1.0f };
        for (size_t i = 0; i < 4; ++i)
        {
            lines[i][(size_t) pos[i]] = v[i] - half + delayed * inSign[i] * 0.35f;
            if (++pos[i] >= (int) lines[i].size()) pos[i] = 0;
        }

        outL = 0.5f * (v[0] + v[2]);
        outR = 0.5f * (v[1] + v[3]);
    }

private:
    static constexpr double decaySec = 2.2;
    static constexpr float damping = 0.55f;

    double sr = 44100.0;
    std::array<std::vector<float>, 4> lines;
    std::array<float, 4> gains {};
    std::array<int, 4> pos {};
    std::array<float, 4> lp {};
    std::vector<float> pre;
    int prePos = 0;
};

} // namespace sitar
