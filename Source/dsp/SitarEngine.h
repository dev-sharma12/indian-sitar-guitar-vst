#pragma once

#include <array>
#include <cmath>
#include <vector>

// Real-time "guitar in, sitar out" engine.
//
// Signal flow (per sample):
//   input gain -> noise gate -> jawari (bridge-contact buzz + swept formant)
//   -> gourd body EQ -> sympathetic string bank (taraf) + drone strings (chikari)
//   -> stereo spread -> dry/wet -> output gain -> soft limiter
//
// Everything here is written from published DSP techniques (RBJ biquads,
// TPT state-variable filter, damped feedback-comb string resonators).
// No allocation happens in process().
namespace sitar
{

struct Params
{
    float inputGainDb     = 0.0f;   // -24..+24
    float gateThresholdDb = -60.0f; // -90 (off)..-20
    float jawari          = 0.6f;   // 0..1 amount of bridge buzz
    float jawariTone      = 0.5f;   // 0..1 brightness / sweep range
    float body            = 0.5f;   // 0..1 gourd resonance amount
    float sympLevel       = 0.4f;   // 0..1 sympathetic strings level
    float sympDecaySec    = 3.0f;   // 0.5..8 ring time
    float droneLevel      = 0.0f;   // 0..1 chikari drone strings
    float width           = 0.7f;   // 0..1 stereo width
    float mix             = 1.0f;   // 0..1 dry/wet
    float outputGainDb    = 0.0f;   // -24..+12
    int   key             = 1;      // 0..11, C..B (default C#, a common sitar Sa)
    int   raga            = 0;      // index into ragaScales()
};

struct Raga
{
    const char* name;
    std::array<int, 7> semitones;
};

// The ten thaats (parent scales) of Hindustani music.
const std::array<Raga, 10>& ragaScales();

//==============================================================================
class Biquad
{
public:
    void setPeak (double sr, double f, double q, double gainDb);
    void setHighpass (double sr, double f, double q);
    void setLowpass (double sr, double f, double q);
    void reset() { z1 = z2 = 0.0f; }

    float process (float x)
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }

private:
    void set (double b0_, double b1_, double b2_, double a0_, double a1_, double a2_);
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    float z1 = 0, z2 = 0;
};

//==============================================================================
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

//==============================================================================
// One sympathetic string: a feedback comb with a one-pole low-pass in the loop.
class StringResonator
{
public:
    void prepare (double sampleRate, double lowestHz);
    void reset();
    void tune (float hz, float t60Sec, float brightness);
    float process (float excitation);

private:
    std::vector<float> buffer;
    int writePos = 0;
    double sr = 44100.0;
    float delaySamples = 100.0f;
    float feedback = 0.0f;
    float inputScale = 0.0f;
    float damp = 0.5f;
    float lp = 0.0f;
};

//==============================================================================
class SitarEngine
{
public:
    static constexpr int numTaraf = 13;
    static constexpr int numDrone = 3;

    void prepare (double sampleRate);
    void reset();
    void setParams (const Params& p);

    // in: mono guitar. outL/outR: stereo result. Safe for in == outL.
    void process (const float* in, float* outL, float* outR, int numSamples);

private:
    void retune();
    void updateBody();

    double sr = 44100.0;
    Params params;
    Params lastTuned;
    bool needsRetune = true;
    bool needsBody = true;

    // gate / envelopes
    float gateEnv = 0.0f, gateGain = 0.0f;
    float sweepEnv = 0.0f;
    float gateAtk = 0, gateRel = 0, gainOpen = 0, gainClose = 0, sweepAtk = 0, sweepRel = 0;

    // jawari
    Biquad preHighpass;
    float dcX = 0.0f, dcY = 0.0f, dcCoeff = 0.995f;
    SweepFilter sweep;

    // body
    std::array<Biquad, 4> bodyEq;

    // strings
    std::array<StringResonator, numTaraf> taraf;
    std::array<StringResonator, numDrone> drone;
    std::array<float, numTaraf> tarafL {}, tarafR {};
    std::array<float, numDrone> droneL {}, droneR {};

    // smoothed controls
    float smMix = 1.0f, smIn = 1.0f, smOut = 1.0f, smSymp = 0.0f, smDrone = 0.0f, smJaw = 0.0f;
    float smoothCoeff = 0.001f;
};

} // namespace sitar
