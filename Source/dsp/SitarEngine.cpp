#include "SitarEngine.h"

#include <algorithm>

namespace sitar
{

namespace
{
    constexpr double pi = 3.14159265358979323846;

    float dbToGain (float db) { return std::pow (10.0f, db / 20.0f); }

    float envCoeff (double ms, double sr)
    {
        return (float) (1.0 - std::exp (-1.0 / (ms * 0.001 * sr)));
    }
}

const std::array<Raga, 10>& ragaScales()
{
    static const std::array<Raga, 10> scales {{
        { "Bilawal",  { 0, 2, 4, 5, 7, 9, 11 } },
        { "Yaman",    { 0, 2, 4, 6, 7, 9, 11 } },
        { "Khamaj",   { 0, 2, 4, 5, 7, 9, 10 } },
        { "Kafi",     { 0, 2, 3, 5, 7, 9, 10 } },
        { "Asavari",  { 0, 2, 3, 5, 7, 8, 10 } },
        { "Bhairavi", { 0, 1, 3, 5, 7, 8, 10 } },
        { "Bhairav",  { 0, 1, 4, 5, 7, 8, 11 } },
        { "Marwa",    { 0, 1, 4, 6, 7, 9, 11 } },
        { "Purvi",    { 0, 1, 4, 6, 7, 8, 11 } },
        { "Todi",     { 0, 1, 3, 6, 7, 8, 11 } },
    }};
    return scales;
}

//==============================================================================
void Biquad::set (double b0_, double b1_, double b2_, double a0_, double a1_, double a2_)
{
    b0 = (float) (b0_ / a0_);
    b1 = (float) (b1_ / a0_);
    b2 = (float) (b2_ / a0_);
    a1 = (float) (a1_ / a0_);
    a2 = (float) (a2_ / a0_);
}

void Biquad::setPeak (double sr, double f, double q, double gainDb)
{
    const double A = std::pow (10.0, gainDb / 40.0);
    const double w0 = 2.0 * pi * f / sr;
    const double alpha = std::sin (w0) / (2.0 * q);
    const double c = std::cos (w0);
    set (1.0 + alpha * A, -2.0 * c, 1.0 - alpha * A,
         1.0 + alpha / A, -2.0 * c, 1.0 - alpha / A);
}

void Biquad::setHighpass (double sr, double f, double q)
{
    const double w0 = 2.0 * pi * f / sr;
    const double alpha = std::sin (w0) / (2.0 * q);
    const double c = std::cos (w0);
    set ((1.0 + c) / 2.0, -(1.0 + c), (1.0 + c) / 2.0,
         1.0 + alpha, -2.0 * c, 1.0 - alpha);
}

void Biquad::setLowpass (double sr, double f, double q)
{
    const double w0 = 2.0 * pi * f / sr;
    const double alpha = std::sin (w0) / (2.0 * q);
    const double c = std::cos (w0);
    set ((1.0 - c) / 2.0, 1.0 - c, (1.0 - c) / 2.0,
         1.0 + alpha, -2.0 * c, 1.0 - alpha);
}

//==============================================================================
void StringResonator::prepare (double sampleRate, double lowestHz)
{
    sr = sampleRate;
    buffer.assign ((size_t) (sr / lowestHz) + 8, 0.0f);
    reset();
}

void StringResonator::reset()
{
    std::fill (buffer.begin(), buffer.end(), 0.0f);
    writePos = 0;
    lp = 0.0f;
}

void StringResonator::tune (float hz, float t60Sec, float brightness)
{
    damp = std::clamp (brightness, 0.05f, 1.0f);

    // The one-pole low-pass in the loop adds about (1 - damp) / damp samples
    // of delay at low frequencies; take it off so the string stays in tune.
    const float lpDelay = (1.0f - damp) / damp;
    const float maxDelay = (float) buffer.size() - 3.0f;
    delaySamples = std::clamp ((float) (sr / hz) - lpDelay, 2.0f, maxDelay);

    feedback = std::min (std::pow (10.0f, -3.0f / (t60Sec * hz)), 0.9995f);
    inputScale = (1.0f - feedback) * 2.0f;
}

float StringResonator::process (float excitation)
{
    const int size = (int) buffer.size();
    float readPos = (float) writePos - delaySamples;
    if (readPos < 0.0f)
        readPos += (float) size;

    const int i0 = (int) readPos;
    const int i1 = (i0 + 1) % size;
    const float frac = readPos - (float) i0;
    const float s = buffer[(size_t) i0] + frac * (buffer[(size_t) i1] - buffer[(size_t) i0]);

    lp += damp * (s - lp);
    buffer[(size_t) writePos] = excitation * inputScale + feedback * lp;

    if (++writePos >= size)
        writePos = 0;

    return s;
}

//==============================================================================
void SitarEngine::prepare (double sampleRate)
{
    sr = sampleRate;

    // Lowest possible string: Pa an octave below Sa4 with key = C -> ~130 Hz.
    for (auto& t : taraf) t.prepare (sr, 60.0);
    for (auto& d : drone) d.prepare (sr, 60.0);

    gateAtk   = envCoeff (1.0, sr);
    gateRel   = envCoeff (100.0, sr);
    gainOpen  = envCoeff (2.0, sr);
    gainClose = envCoeff (80.0, sr);
    sweepAtk  = envCoeff (2.0, sr);
    sweepRel  = envCoeff (350.0, sr);
    smoothCoeff = envCoeff (20.0, sr);
    dcCoeff = (float) std::exp (-2.0 * pi * 20.0 / sr);

    preHighpass.setHighpass (sr, 80.0, 0.707);

    // Equal-power stereo spread for the strings, interleaved left/right.
    for (int i = 0; i < numTaraf; ++i)
    {
        const float pos = (float) ((i * 5) % numTaraf) / (float) (numTaraf - 1); // 0..1
        const float angle = pos * (float) pi * 0.5f;
        tarafL[(size_t) i] = std::cos (angle);
        tarafR[(size_t) i] = std::sin (angle);
    }
    const float dronePos[numDrone] = { 0.3f, 0.7f, 0.5f };
    for (int i = 0; i < numDrone; ++i)
    {
        const float angle = dronePos[i] * (float) pi * 0.5f;
        droneL[(size_t) i] = std::cos (angle);
        droneR[(size_t) i] = std::sin (angle);
    }

    needsRetune = needsBody = true;
    reset();
}

void SitarEngine::reset()
{
    gateEnv = gateGain = sweepEnv = 0.0f;
    dcX = dcY = 0.0f;
    preHighpass.reset();
    sweep.reset();
    for (auto& b : bodyEq) b.reset();
    for (auto& t : taraf) t.reset();
    for (auto& d : drone) d.reset();

    smMix   = params.mix;
    smIn    = dbToGain (params.inputGainDb);
    smOut   = dbToGain (params.outputGainDb);
    smSymp  = params.sympLevel;
    smDrone = params.droneLevel;
    smJaw   = params.jawari;
}

void SitarEngine::setParams (const Params& p)
{
    if (p.key != lastTuned.key || p.raga != lastTuned.raga
        || p.sympDecaySec != lastTuned.sympDecaySec || p.jawariTone != lastTuned.jawariTone)
        needsRetune = true;

    if (p.body != params.body)
        needsBody = true;

    params = p;
}

void SitarEngine::retune()
{
    const auto& scale = ragaScales()[(size_t) std::clamp (params.raga, 0, 9)].semitones;
    const double sa4 = 261.6256 * std::pow (2.0, params.key / 12.0);
    const float brightness = 0.35f + 0.5f * params.jawariTone;

    // Taraf: 13 strings climbing the raga scale, starting at Pa below Sa4.
    for (int i = 0; i < numTaraf; ++i)
    {
        const int idx = 4 + i;
        const int octave = idx / 7 - 1;
        const int semis = scale[(size_t) (idx % 7)] + 12 * octave;
        const float hz = (float) (sa4 * std::pow (2.0, semis / 12.0));
        taraf[(size_t) i].tune (hz, params.sympDecaySec, brightness);
    }

    // Chikari drone strings: Sa5, Sa6 and Pa4.
    const float droneHz[numDrone] = { (float) (sa4 * 2.0), (float) (sa4 * 4.0),
                                      (float) (sa4 * std::pow (2.0, 7.0 / 12.0)) };
    for (int i = 0; i < numDrone; ++i)
        drone[(size_t) i].tune (droneHz[i], params.sympDecaySec * 1.5f, brightness + 0.1f);

    lastTuned = params;
    needsRetune = false;
}

void SitarEngine::updateBody()
{
    const float b = params.body;
    bodyEq[0].setHighpass (sr, 90.0, 0.707);           // thin out the guitar low end
    bodyEq[1].setPeak (sr, 230.0, 1.2, 5.0 * b);       // gourd (tumba) resonance
    bodyEq[2].setPeak (sr, 1100.0, 1.5, 4.0 * b);      // nasal mid
    bodyEq[3].setPeak (sr, 3300.0, 2.0, 6.0 * b);      // bridge sparkle
    needsBody = false;
}

void SitarEngine::process (const float* in, float* outL, float* outR, int numSamples)
{
    if (needsRetune) retune();
    if (needsBody)   updateBody();

    const float inTarget    = dbToGain (params.inputGainDb);
    const float outTarget   = dbToGain (params.outputGainDb);
    const float gateThr     = dbToGain (params.gateThresholdDb);
    const bool  gateOff     = params.gateThresholdDb <= -89.0f;
    const float baseHz      = 500.0f + 2000.0f * params.jawariTone;
    const float maxHz       = (float) sr * 0.45f;
    const float tarafNorm   = 1.0f / std::sqrt ((float) numTaraf);
    const float width       = params.width;
    const float k           = 1.0f / 3.0f; // sweep filter Q = 3

    for (int i = 0; i < numSamples; ++i)
    {
        smIn    += smoothCoeff * (inTarget - smIn);
        smOut   += smoothCoeff * (outTarget - smOut);
        smMix   += smoothCoeff * (params.mix - smMix);
        smSymp  += smoothCoeff * (params.sympLevel - smSymp);
        smDrone += smoothCoeff * (params.droneLevel - smDrone);
        smJaw   += smoothCoeff * (params.jawari - smJaw);

        float x = in[i] * smIn;

        // ---- noise gate -----------------------------------------------------
        const float ax = std::abs (x);
        gateEnv += (ax > gateEnv ? gateAtk : gateRel) * (ax - gateEnv);
        const float gateTarget = (gateOff || gateEnv > gateThr) ? 1.0f : 0.0f;
        gateGain += (gateTarget > gateGain ? gainOpen : gainClose) * (gateTarget - gateGain);
        x *= gateGain;

        const float dry = x;

        // ---- jawari: string grazing the curved bridge -----------------------
        const float h = preHighpass.process (x);
        const float drive = 1.0f + 24.0f * smJaw;
        const float v = h * drive;

        // Asymmetric contact: the string flattens against the bridge on one side.
        constexpr float b = 0.25f;
        float contact = v;
        if (v > b)              contact = b + (v - b) * 0.12f;
        else if (v < -2.0f * b) contact = -2.0f * b + (v + 2.0f * b) * 0.35f;

        // Full-wave rectified part adds the even-harmonic "buzz"; DC-blocked.
        const float r = std::abs (v);
        const float rd = r - dcX + dcCoeff * dcY;
        dcX = r;
        dcY = rd;

        const float buzz = std::tanh (contact + 0.6f * smJaw * rd);

        // Formant sweeps down as the note decays - the signature sitar "wow".
        const float ah = std::abs (h) * drive;
        sweepEnv += (ah > sweepEnv ? sweepAtk : sweepRel) * (ah - sweepEnv);
        const float e = std::min (sweepEnv, 1.0f);
        const float fc = std::min (baseHz * (1.0f + 3.0f * e), maxHz);
        const float g = std::tan ((float) pi * fc / (float) sr);
        const float bp = sweep.processBandpass (buzz, g, k);

        const float jawOut = 0.35f * (0.45f * buzz + 0.9f * bp);
        float core = x + smJaw * (jawOut - x);

        // ---- gourd body ----------------------------------------------------
        for (auto& eq : bodyEq)
            core = eq.process (core);

        // ---- sympathetic and drone strings -----------------------------------
        float sl = 0.0f, sr_ = 0.0f;
        for (int t = 0; t < numTaraf; ++t)
        {
            const float s = taraf[(size_t) t].process (core);
            sl += s * tarafL[(size_t) t];
            sr_ += s * tarafR[(size_t) t];
        }
        sl *= tarafNorm * smSymp;
        sr_ *= tarafNorm * smSymp;

        float dl = 0.0f, dr = 0.0f;
        for (int d = 0; d < numDrone; ++d)
        {
            const float s = drone[(size_t) d].process (core);
            dl += s * droneL[(size_t) d];
            dr += s * droneR[(size_t) d];
        }
        dl *= smDrone;
        dr *= smDrone;

        float wetL = core + sl + dl;
        float wetR = core + sr_ + dr;

        // ---- stereo width (mid/side) -----------------------------------------
        const float mid  = 0.5f * (wetL + wetR);
        const float side = 0.5f * (wetL - wetR) * width;
        wetL = mid + side;
        wetR = mid - side;

        // ---- mix, output, safety limiter ------------------------------------
        const float yl = (dry + smMix * (wetL - dry)) * smOut;
        const float yr = (dry + smMix * (wetR - dry)) * smOut;
        outL[i] = std::tanh (yl);
        outR[i] = std::tanh (yr);
    }
}

} // namespace sitar
