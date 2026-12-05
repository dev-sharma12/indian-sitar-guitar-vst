#pragma once

#include "Filters.h"

#include <array>

namespace sitar
{

// Monophonic YIN pitch detector (de Cheveigné & Kawahara, 2002).
// Runs on a decimated copy of the input (about 22-24 kHz) to keep CPU low.
// No allocation; analysis happens every `hop` decimated samples.
class PitchTracker
{
public:
    void prepare (double sampleRate);
    void reset();

    // Push one input sample. Returns true when a new estimate is ready.
    bool push (float x);

    float getFrequency() const  { return frequency; }   // Hz, 0 if none
    float getConfidence() const { return confidence; }  // 0..1

private:
    void analyse();

    static constexpr int window = 400;
    static constexpr int tauMax = 350;
    static constexpr int bufLen = window + tauMax + 1;
    static constexpr int hop    = 96;

    double dsr = 24000.0;
    int factor = 2, decimCounter = 0;
    int tauMin = 18;
    Biquad aa1, aa2;

    std::array<float, bufLen> ring {};
    std::array<float, bufLen> lin {};
    std::array<float, tauMax + 2> diff {};
    int ringPos = 0, sinceHop = 0, filled = 0;

    std::array<float, 3> history {};
    int historyPos = 0;

    float frequency = 0.0f, confidence = 0.0f;
};

} // namespace sitar
