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

    void follow (float& env, float x, float atk, float rel)
    {
        env += (x > env ? atk : rel) * (x - env);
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

    for (auto& t : taraf) t.prepare (sr, 60.0);
    for (auto& d : drone) d.prepare (sr, 60.0);
    tracker.prepare (sr);
    string.prepare (sr);
    for (auto& c : chikari) c.prepare (sr);
    for (auto& t : tanpura) t.prepare (sr);
    space.prepare (sr);

    // Gourd (tumba) and top-plate modes: frequencies, Qs and levels picked to
    // give the hollow, nasal resonance of a sitar body.
    static constexpr float modeHz[numModes]   = { 110, 215, 380, 620, 960, 1450, 2300, 3600 };
    static constexpr float modeQ[numModes]    = { 6, 8, 9, 10, 10, 10, 8, 6 };
    static constexpr float modeGain[numModes] = { 0.9f, 1.0f, 0.7f, 0.6f, 0.5f, 0.45f, 0.4f, 0.3f };
    for (int m = 0; m < numModes; ++m)
    {
        gourdModes[(size_t) m].setBandpass (sr, modeHz[m], modeQ[m]);
        gourdGains[(size_t) m] = modeGain[m];
    }

    // Tanpura strings sit across the stereo field.
    const float tanpuraPos[numTanpura] = { 0.2f, 0.4f, 0.6f, 0.8f };
    for (int i = 0; i < numTanpura; ++i)
    {
        const float angle = tanpuraPos[i] * (float) pi * 0.5f;
        tanpuraL[(size_t) i] = std::cos (angle);
        tanpuraR[(size_t) i] = std::sin (angle);
    }

    gateAtk   = envCoeff (1.0, sr);
    gateRel   = envCoeff (100.0, sr);
    gainOpen  = envCoeff (2.0, sr);
    gainClose = envCoeff (80.0, sr);
    sweepAtk  = envCoeff (2.0, sr);
    sweepRel  = envCoeff (350.0, sr);
    kShort     = envCoeff (4.0, sr);
    kLong      = envCoeff (150.0, sr);
    kFloorDown = envCoeff (50.0, sr);
    kFloorUp   = envCoeff (4000.0, sr);
    verifyLen  = (int) (0.150 * sr);
    warmupLen  = (int64_t) (0.250 * sr);
    smoothCoeff = envCoeff (20.0, sr);
    dcCoeff = (float) std::exp (-2.0 * pi * 20.0 / sr);

    pluckDelay = (int) (0.002 * sr);  // time to catch the pick's peak level
    maxWait    = (int) (0.050 * sr);  // first note ever: wait for a pitch
    minGap     = (int) (0.060 * sr);
    attackLen  = (int) (0.060 * sr);  // pitch snaps freely during this time
    snapStart  = (int) (0.003 * sr);

    preHighpass.setHighpass (sr, 80.0, 0.707);
    onsetHighpass.setHighpass (sr, 400.0, 0.707);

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
    gateEnv = gateGain = sweepEnv = shortE = longE = 0.0f;
    floorE = 1.0e-10f;
    armed = true;
    gateOpen = verified = false;
    verifyAge = 0;
    dcX = dcY = 0.0f;
    pending = noteOn = attacking = false;
    pendingAge = attackAge = 0;
    sinceOnset = 1 << 30;
    onsetPeak = noteLevel = playedHz = 0.0f;
    sampleCount = 0;
    lastPluckAt = -1;

    preHighpass.reset();
    onsetHighpass.reset();
    sweep.reset();
    tracker.reset();
    string.reset();
    for (auto& b : bodyEq) b.reset();
    for (auto& t : taraf) t.reset();
    for (auto& d : drone) d.reset();
    for (auto& m : gourdModes) m.reset();
    for (auto& c : chikari) c.reset();
    for (auto& t : tanpura) t.reset();
    space.reset();
    tanpuraPhase = 0.0;
    tanpuraNext = 0;

    smTanpura = params.tanpura;
    smSpace = params.space;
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

    // Struck chikari strings: Sa5 and Sa6, bright, strong jawari.
    chikari[0].setFrequency ((float) (sa4 * 2.0), true);
    chikari[1].setFrequency ((float) (sa4 * 4.0), true);
    for (auto& c : chikari)
        c.setCharacter (0.8f, 0.7f, 2.5f);

    // Tanpura: Pa3, Sa4, Sa4, Sa3 - the usual tuning - with a heavy jawari.
    const float tanpuraHz[numTanpura] = { (float) (sa4 * std::pow (2.0, -5.0 / 12.0)), (float) sa4,
                                          (float) sa4 * 1.0015f, (float) (sa4 * 0.5) };
    for (int i = 0; i < numTanpura; ++i)
    {
        tanpura[(size_t) i].setFrequency (tanpuraHz[i], true);
        tanpura[(size_t) i].setCharacter (1.0f, 0.35f, 8.0f);
    }

    lastTuned = params;
    needsRetune = false;
}

void SitarEngine::updateBody()
{
    const float b = params.body;
    bodyEq[0].setHighpass (sr, 90.0, 0.707);           // thin out the low end
    bodyEq[1].setPeak (sr, 230.0, 1.2, 5.0 * b);       // gourd (tumba) resonance
    bodyEq[2].setPeak (sr, 1100.0, 1.5, 4.0 * b);      // nasal mid
    bodyEq[3].setPeak (sr, 3300.0, 2.0, 6.0 * b);      // bridge sparkle
    needsBody = false;
}

//==============================================================================
float SitarEngine::effectVoice (float x)
{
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

    // Formant sweeps down as the note decays.
    follow (sweepEnv, std::abs (h) * drive, sweepAtk, sweepRel);
    const float e = std::min (sweepEnv, 1.0f);
    const float baseHz = 500.0f + 2000.0f * params.jawariTone;
    const float fc = std::min (baseHz * (1.0f + 3.0f * e), (float) sr * 0.45f);
    const float g = std::tan ((float) pi * fc / (float) sr);
    const float bp = sweep.processBandpass (buzz, g, 1.0f / 3.0f);

    const float jawOut = 0.35f * (0.45f * buzz + 0.9f * bp);
    return x + smJaw * (jawOut - x);
}

float SitarEngine::synthVoice (float x, float raw)
{
    // ---- pick detection ---------------------------------------------------
    // Works on the input before the gate, so the gate opening and closing
    // can't look like picks. A pick is a sudden energy jump (short-term
    // energy 6x the long-term average) that also stands well above the
    // learned noise floor and above the gate threshold.
    const float hp = onsetHighpass.process (raw);
    const float e = hp * hp;
    shortE += kShort * (e - shortE);
    longE  += kLong  * (e - longE);
    // Noise floor: drops quickly to any quieter level, rises slowly, and only
    // learns while no note is sounding (so your own notes never raise it).
    // For the first 250 ms after the plugin starts it only listens: the
    // noise floor learns quickly and no picks are accepted, so the sound
    // appearing out of silence is not mistaken for a pick.
    const bool warmingUp = sampleCount < warmupLen;
    if (longE < floorE)              floorE += kFloorDown * (longE - floorE);
    else if (warmingUp)              floorE += kFloorDown * (longE - floorE);
    else if (! noteOn)               floorE += kFloorUp * (longE - floorE);

    constexpr float minPickE = 1.0e-6f; // -60 dBFS after the high-pass
    const float gateE = gateOff ? 0.0f : gateThr * gateThr;
    const bool jump = shortE > 6.0f * longE;
    if (! armed && shortE < 2.5f * longE)
        armed = true; // the last pick has settled

    ++sinceOnset;
    if (! warmingUp && armed && jump && sinceOnset > minGap
        && shortE > 25.0f * floorE && shortE > minPickE && shortE > gateE)
    {
        armed = false;
        pending = true;
        pendingAge = 0;
        onsetPeak = 0.0f;
        sinceOnset = 0;
    }

    // ---- pitch -----------------------------------------------------------------
    const bool fresh = tracker.push (raw);
    const float octaveMul = std::pow (2.0f, (float) std::clamp (params.octave, -1, 1));
    const float detected = tracker.getFrequency();
    const bool inRange = detected > 60.0f && detected < 1400.0f;
    const bool confident = fresh && inRange && tracker.getConfidence() > 0.8f;
    const bool roughlyKnown = fresh && inRange && tracker.getConfidence() > 0.7f;
    const float target = params.snapToRaga ? snapPitch (detected * octaveMul) : detected * octaveMul;

    string.setCharacter (smJaw, params.jawariTone, params.sustainSec);

    if (pending)
    {
        // Pluck almost at once with the best guess we have (the last note),
        // then correct the pitch during the attack, where the pluck noise
        // hides the change. This removes the wait for the pitch detector.
        onsetPeak = std::max (onsetPeak, std::abs (x));
        ++pendingAge;

        // Very first note: no previous pitch to guess from, so start on Sa.
        if (playedHz <= 0.0f)
            playedHz = (float) (130.8128 * std::pow (2.0, params.key / 12.0)) * octaveMul;

        if (pendingAge >= pluckDelay)
        {
            pending = false;
            if (playedHz > 0.0f)
            {
                string.setFrequency (playedHz, true);
                const float amp = std::clamp (onsetPeak * 4.0f, 0.25f, 1.0f);
                string.pluck (amp, params.jawariTone, seed);

                // Sitar players brush the chikari strings with the stroke.
                if (params.chikari > 0.01f)
                    for (auto& c : chikari)
                        c.pluck (amp * params.chikari * 0.6f, 0.7f, seed);

                lastPluckAt = sampleCount;
                noteOn = true;
                attacking = true;
                attackAge = 0;
                tracker.setFastMode (true);
                verified = false;
                verifyAge = 0;
                noteLevel = std::max (gateEnv, 1.0e-4f);
            }
        }
    }
    else if (attacking)
    {
        if (++attackAge >= attackLen)
        {
            attacking = false;
            tracker.setFastMode (false);
        }
        else if (attackAge >= snapStart && roughlyKnown)
        {
            playedHz = target;
            string.setFrequency (playedHz, true);
        }
    }
    else if (noteOn && confident && longE > 10.0f * floorE)
    {
        // Bends and slides glide the string (meend). Ignore octave errors.
        const float ratio = target / std::max (playedHz, 1.0f);
        if (ratio > 0.55f && ratio < 1.8f)
        {
            playedHz = target;
            string.setFrequency (target, false);
        }
    }

    if (noteOn && ! verified)
    {
        ++verifyAge;
        if (confident || (attacking && roughlyKnown && attackAge >= snapStart))
            verified = true;
    }

    // ---- muting the guitar damps the sitar string -----------------------------
    // Also stopped when the guitar has sunk back into the background noise,
    // or when a trigger never produced a real pitch (not a note).
    const bool sunkIntoNoise = longE < 3.0f * floorE;
    const bool notANote = ! verified && verifyAge > verifyLen;
    if (noteOn && ! pending && ! attacking
        && (gateEnv < noteLevel * 0.03f || gateGain < 0.05f || sunkIntoNoise || notANote))
    {
        string.release();
        noteOn = false;
    }

    return 0.6f * string.process();
}

float SitarEngine::snapPitch (float hz) const
{
    if (hz <= 0.0f)
        return hz;

    // Semitones above Sa (any octave), then the nearest note of the raga.
    const auto& scale = ragaScales()[(size_t) std::clamp (params.raga, 0, 9)].semitones;
    const float sa = 261.6256f * std::pow (2.0f, (float) params.key / 12.0f);
    const float semis = 12.0f * std::log2 (hz / sa);
    const float octave = std::floor (semis / 12.0f);
    const float within = semis - 12.0f * octave;

    float best = 0.0f, bestDist = 1.0e9f;
    for (int i = 0; i <= 7; ++i)
    {
        const float s = i < 7 ? (float) scale[(size_t) i] : 12.0f; // 12 = Sa above
        const float d = std::abs (within - s);
        if (d < bestDist) { bestDist = d; best = s; }
    }
    return sa * std::pow (2.0f, (octave * 12.0f + best) / 12.0f);
}

void SitarEngine::tickTanpura (float& left, float& right)
{
    left = right = 0.0f;
    if (params.tanpura <= 0.0f && smTanpura < 1.0e-4f)
    {
        tanpuraPhase = 0.0;
        tanpuraNext = 0;
        return;
    }

    // One cycle: Pa, Sa, Sa, low Sa, then a breath before the next cycle.
    static constexpr double pluckAt[numTanpura] = { 0.0, 0.22, 0.44, 0.66 };
    static constexpr float pluckAmp[numTanpura] = { 0.55f, 0.45f, 0.45f, 0.65f };
    if (tanpuraNext < numTanpura && tanpuraPhase >= pluckAt[tanpuraNext])
    {
        tanpura[(size_t) tanpuraNext].pluck (pluckAmp[tanpuraNext], 0.2f, seed);
        ++tanpuraNext;
    }
    tanpuraPhase += 1.0 / (std::max (params.tanpuraCycleSec, 1.0f) * sr);
    if (tanpuraPhase >= 1.0)
    {
        tanpuraPhase -= 1.0;
        tanpuraNext = 0;
    }

    for (int i = 0; i < numTanpura; ++i)
    {
        const float s = tanpura[(size_t) i].process();
        left  += s * tanpuraL[(size_t) i];
        right += s * tanpuraR[(size_t) i];
    }
    left  *= 0.5f * smTanpura;
    right *= 0.5f * smTanpura;
}

//==============================================================================
void SitarEngine::process (const float* in, float* outL, float* outR, int numSamples)
{
    if (needsRetune) retune();
    if (needsBody)   updateBody();

    const float inTarget  = dbToGain (params.inputGainDb);
    const float outTarget = dbToGain (params.outputGainDb);
    gateThr = dbToGain (params.gateThresholdDb);
    gateOff = params.gateThresholdDb <= -89.0f;
    const float tarafNorm = 1.0f / std::sqrt ((float) numTaraf);
    const float width = params.width;
    const bool synth = params.mode == (int) Mode::synth;
    const float gourd = params.gourd;
    string.setGlideTime (params.meendSec);

    for (int i = 0; i < numSamples; ++i)
    {
        smTanpura += smoothCoeff * (params.tanpura - smTanpura);
        smSpace   += smoothCoeff * (params.space - smSpace);
        smIn    += smoothCoeff * (inTarget - smIn);
        smOut   += smoothCoeff * (outTarget - smOut);
        smMix   += smoothCoeff * (params.mix - smMix);
        smSymp  += smoothCoeff * (params.sympLevel - smSymp);
        smDrone += smoothCoeff * (params.droneLevel - smDrone);
        smJaw   += smoothCoeff * (params.jawari - smJaw);

        float x = in[i] * smIn;
        ++sampleCount;

        // ---- noise gate -----------------------------------------------------
        follow (gateEnv, std::abs (x), gateAtk, gateRel);
        const float raw = x;
        // Hysteresis: opens above the threshold, closes 6 dB below it, so it
        // can't flicker on noise sitting right at the threshold.
        if (gateEnv > gateThr) gateOpen = true;
        else if (gateEnv < 0.5f * gateThr) gateOpen = false;
        const float gateTarget = (gateOff || gateOpen) ? 1.0f : 0.0f;
        gateGain += (gateTarget > gateGain ? gainOpen : gainClose) * (gateTarget - gateGain);
        x *= gateGain;

        const float dry = x;

        float core = synth ? synthVoice (x, raw) : effectVoice (x);

        // ---- gourd body ----------------------------------------------------
        for (auto& eq : bodyEq)
            core = eq.process (core);

        // ---- gourd modes: the hollow resonance of the tumba -------------------
        if (gourd > 0.0f)
        {
            float modes = 0.0f;
            for (int m = 0; m < numModes; ++m)
                modes += gourdModes[(size_t) m].process (core) * gourdGains[(size_t) m];
            core += gourd * 1.2f * modes;
        }

        // ---- sympathetic and drone strings -----------------------------------
        float sl = 0.0f, srr = 0.0f;
        for (int t = 0; t < numTaraf; ++t)
        {
            const float s = taraf[(size_t) t].process (core);
            sl  += s * tarafL[(size_t) t];
            srr += s * tarafR[(size_t) t];
        }
        sl  *= tarafNorm * smSymp;
        srr *= tarafNorm * smSymp;

        float dl = 0.0f, dr = 0.0f;
        for (int d = 0; d < numDrone; ++d)
        {
            const float s = drone[(size_t) d].process (core);
            dl += s * droneL[(size_t) d];
            dr += s * droneR[(size_t) d];
        }
        dl *= smDrone;
        dr *= smDrone;

        // ---- chikari strings: struck with each stroke, also ring along -------
        const float chikariExcite = core * 0.3f * params.chikari;
        const float c0 = chikari[0].process (chikariExcite);
        const float c1 = chikari[1].process (chikariExcite);
        const float cl = 0.45f * (0.75f * c0 + 0.35f * c1);
        const float cr = 0.45f * (0.35f * c0 + 0.75f * c1);

        // ---- tanpura -----------------------------------------------------------
        float tl, tr;
        tickTanpura (tl, tr);

        float wetL = core + sl + dl + cl + tl;
        float wetR = core + srr + dr + cr + tr;

        // ---- stereo width (mid/side) -----------------------------------------
        const float mid  = 0.5f * (wetL + wetR);
        const float side = 0.5f * (wetL - wetR) * width;
        wetL = mid + side;
        wetR = mid - side;

        // ---- room ------------------------------------------------------------
        if (smSpace > 1.0e-4f)
        {
            float rl, rr;
            space.process (wetL, wetR, rl, rr);
            wetL += smSpace * rl;
            wetR += smSpace * rr;
        }

        // ---- mix, output, safety limiter ------------------------------------
        const float yl = (dry + smMix * (wetL - dry)) * smOut;
        const float yr = (dry + smMix * (wetR - dry)) * smOut;
        outL[i] = std::tanh (yl);
        outR[i] = std::tanh (yr);
    }
}

} // namespace sitar
