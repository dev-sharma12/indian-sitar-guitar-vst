#pragma once

#include "Filters.h"
#include "PitchTracker.h"
#include "SitarString.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

// Real-time "guitar in, sitar out" engine.
//
// Synth mode (default): the guitar is only used to read what you play.
//   input -> gate -> pitch tracker + pick detector
//   each pick plucks a modelled sitar string at the detected pitch; bends and
//   slides glide the string (meend); muting the guitar damps it.
//
// Effect mode: the guitar sound itself is processed (bridge-contact clipper +
//   swept formant). Works with chords but sounds less like a real sitar.
//
// Both modes then go through the gourd body EQ and modal gourd resonances, the
// sympathetic strings (taraf), the drone resonators, the struck chikari strings,
// an optional self-playing tanpura, a room reverb, stereo width, dry/wet and
// output. No allocation happens in process().
#include "Space.h"

namespace sitar
{

enum class Mode { synth = 0, effect = 1 };

struct Params
{
    int   mode            = 0;      // Mode
    int   octave          = 0;      // -1, 0, +1
    float inputGainDb     = 0.0f;   // -24..+24
    float gateThresholdDb = -60.0f; // -90 (off)..-20
    float jawari          = 0.6f;   // 0..1 amount of bridge buzz
    float jawariTone      = 0.5f;   // 0..1 brightness
    float sustainSec      = 5.0f;   // 1..12 main string ring time (synth mode)
    float body            = 0.5f;   // 0..1 gourd resonance amount
    float sympLevel       = 0.4f;   // 0..1 sympathetic strings level
    float sympDecaySec    = 3.0f;   // 0.5..8 ring time
    float droneLevel      = 0.0f;   // 0..1 chikari drone strings
    float width           = 0.7f;   // 0..1 stereo width
    float mix             = 1.0f;   // 0..1 dry/wet
    float outputGainDb    = 0.0f;   // -24..+12
    int   key             = 1;      // 0..11, C..B (default C#, a common sitar Sa)
    int   raga            = 0;      // index into ragaScales()

    // Pro features
    bool  snapToRaga      = false;  // quantise the played pitch to the raga scale
    float meendSec        = 0.012f; // 0.005..0.25 glide time between pitches
    float gourd           = 0.35f;  // 0..1 modal gourd resonance
    float chikari         = 0.2f;   // 0..1 chikari strings struck with each pluck
    float tanpura         = 0.0f;   // 0..1 self-playing tanpura level
    float tanpuraCycleSec = 4.5f;   // 2..8 seconds per tanpura cycle
    float space           = 0.2f;   // 0..1 room reverb amount
};

struct Raga
{
    const char* name;
    std::array<int, 7> semitones;
};

// The ten thaats (parent scales) of Hindustani music.
const std::array<Raga, 10>& ragaScales();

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

    // in: mono guitar. outL/outR: stereo result. Safe for in == outL or in == outR.
    void process (const float* in, float* outL, float* outR, int numSamples);

    // For tests / UI: last pitch the string was set to (Hz), 0 if none yet.
    float getPlayedFrequency() const { return playedHz; }

    // For tests: sample index (since prepare) of the most recent pluck.
    int64_t getLastPluckSample() const { return lastPluckAt; }

    // Pitch to show in the UI (Hz), 0 when nothing is playing.
    float getDisplayFrequency() const { return noteOn ? playedHz : 0.0f; }

private:
    void retune();
    void updateBody();
    float effectVoice (float x);
    float synthVoice (float x, float raw);
    float snapPitch (float hz) const;
    void tickTanpura (float& left, float& right);

    double sr = 44100.0;
    Params params;
    Params lastTuned;
    bool needsRetune = true;
    bool needsBody = true;

    // gate
    float gateEnv = 0.0f, gateGain = 0.0f;
    float gateAtk = 0, gateRel = 0, gainOpen = 0, gainClose = 0;
    float gateThr = 0.0f;
    bool gateOff = false;
    bool gateOpen = false;

    // effect mode
    Biquad preHighpass;
    float dcX = 0.0f, dcY = 0.0f, dcCoeff = 0.995f;
    SweepFilter sweep;
    float sweepEnv = 0.0f, sweepAtk = 0, sweepRel = 0;

    // synth mode
    PitchTracker tracker;
    SitarString string;
    Biquad onsetHighpass;
    // Pick detector: short- vs long-term energy of the high-passed input,
    // plus a learned background-noise level. Steady noise and hum give a
    // short/long ratio near 1, so they can never look like a pick.
    float shortE = 0.0f, longE = 0.0f, floorE = 1.0e-10f;
    float kShort = 0, kLong = 0, kFloorDown = 0, kFloorUp = 0;
    bool armed = true;
    // A pluck is 'verified' once a real pitch shows up; if none does, the
    // trigger was not a note and the string is stopped.
    bool verified = false;
    int verifyAge = 0, verifyLen = 0;
    int64_t warmupLen = 0;
    bool pending = false, noteOn = false, attacking = false;
    int pendingAge = 0, sinceOnset = 1 << 30, attackAge = 0;
    int pluckDelay = 0, maxWait = 0, minGap = 0, attackLen = 0, snapStart = 0;
    float onsetPeak = 0.0f, noteLevel = 0.0f;
    float playedHz = 0.0f;
    uint32_t seed = 12345u;
    int64_t sampleCount = 0, lastPluckAt = -1;

    // body
    std::array<Biquad, 4> bodyEq;
    static constexpr int numModes = 8;
    std::array<Biquad, numModes> gourdModes;
    std::array<float, numModes> gourdGains {};

    // chikari: real struck strings with their own jawari buzz
    static constexpr int numChikari = 2;
    std::array<SitarString, numChikari> chikari;

    // tanpura: four self-plucked strings on a cycle
    static constexpr int numTanpura = 4;
    std::array<SitarString, numTanpura> tanpura;
    std::array<float, numTanpura> tanpuraL {}, tanpuraR {};
    double tanpuraPhase = 0.0;
    int tanpuraNext = 0;
    float smTanpura = 0.0f;

    // room
    Space space;
    float smSpace = 0.0f;

    // sympathetic strings
    std::array<StringResonator, numTaraf> taraf;
    std::array<StringResonator, numDrone> drone;
    std::array<float, numTaraf> tarafL {}, tarafR {};
    std::array<float, numDrone> droneL {}, droneR {};

    // smoothed controls
    float smMix = 1.0f, smIn = 1.0f, smOut = 1.0f, smSymp = 0.0f, smDrone = 0.0f, smJaw = 0.0f;
    float smoothCoeff = 0.001f;
};

} // namespace sitar
