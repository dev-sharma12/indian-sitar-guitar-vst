#pragma once

#include <cmath>

namespace sitar
{

// RBJ cookbook biquad, transposed direct form II.
class Biquad
{
public:
    void setPeak (double sr, double f, double q, double gainDb)
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w0 = twoPi * f / sr, alpha = std::sin (w0) / (2.0 * q), c = std::cos (w0);
        set (1.0 + alpha * A, -2.0 * c, 1.0 - alpha * A, 1.0 + alpha / A, -2.0 * c, 1.0 - alpha / A);
    }

    void setHighpass (double sr, double f, double q)
    {
        const double w0 = twoPi * f / sr, alpha = std::sin (w0) / (2.0 * q), c = std::cos (w0);
        set ((1.0 + c) / 2.0, -(1.0 + c), (1.0 + c) / 2.0, 1.0 + alpha, -2.0 * c, 1.0 - alpha);
    }

    void setLowpass (double sr, double f, double q)
    {
        const double w0 = twoPi * f / sr, alpha = std::sin (w0) / (2.0 * q), c = std::cos (w0);
        set ((1.0 - c) / 2.0, 1.0 - c, (1.0 - c) / 2.0, 1.0 + alpha, -2.0 * c, 1.0 - alpha);
    }

    // Band-pass with 0 dB peak gain.
    void setBandpass (double sr, double f, double q)
    {
        const double w0 = twoPi * f / sr, alpha = std::sin (w0) / (2.0 * q), c = std::cos (w0);
        set (alpha, 0.0, -alpha, 1.0 + alpha, -2.0 * c, 1.0 - alpha);
    }

    void reset() { z1 = z2 = 0.0f; }

    float process (float x)
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }

private:
    static constexpr double twoPi = 6.283185307179586;

    void set (double b0_, double b1_, double b2_, double a0_, double a1_, double a2_)
    {
        b0 = (float) (b0_ / a0_); b1 = (float) (b1_ / a0_); b2 = (float) (b2_ / a0_);
        a1 = (float) (a1_ / a0_); a2 = (float) (a2_ / a0_);
    }

    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    float z1 = 0, z2 = 0;
};

// Topology-preserving state-variable band-pass (Zavalishin / Simper).
class SweepFilter
{
public:
    void reset() { ic1 = ic2 = 0.0f; }

    float processBandpass (float x, float g, float k)
    {
        const float a1 = 1.0f / (1.0f + g * (g + k));
        const float a2 = g * a1;
        const float a3 = g * a2;
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        return v1;
    }

private:
    float ic1 = 0, ic2 = 0;
};

} // namespace sitar
