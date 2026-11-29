// Molly Vox - pure C++17 DSP (no JUCE dependency, so it can be unit-tested anywhere).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace mv
{
constexpr float kPi = 3.14159265358979323846f;

inline float dbToGain (float db)              { return std::pow (10.0f, db * 0.05f); }
inline float clampf (float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline float coefMs (double sr, float ms)     { return 1.0f - std::exp (-1.0f / (std::max (ms, 0.01f) * 0.001f * (float) sr)); }

//==============================================================================
struct Settings
{
    float inGainDb = 0, outGainDb = 0;
    bool  tuneOn = false;   int tuneKey = 0, tuneScale = 0;  float tuneSpeedMs = 20, tuneAmount = 100;
    bool  gateOn = false;   float gateThreshDb = -55, gateRelMs = 120;
    bool  eqOn = false;     float eqHpf = 80, eqLow = 0, eqMid = 0, eqMidF = 1500, eqHigh = 0;
    bool  compOn = false;   float compThresh = -18, compRatio = 3, compAtkMs = 8, compRelMs = 120, compMakeup = 3;
    bool  deessOn = false;  float deessFreq = 7000, deessAmount = 40;
    bool  driveOn = false;  float driveDb = 6, driveMix = 50;
    bool  doubleOn = false; float doubleAmount = 50, doubleTimeMs = 22;
    bool  chorusOn = false; float chorusRate = 0.8f, chorusDepth = 40, chorusMix = 30;
    bool  delayOn = false;  int delayDiv = 1; float delayFb = 35, delayMix = 25;
    bool  verbOn = false;   float verbSize = 50, verbDamp = 50, verbMix = 20;
    bool  limitOn = true;   float limitCeilDb = -1;
};

//==============================================================================
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    float z1[2] { 0, 0 }, z2[2] { 0, 0 };

    void reset() { z1[0] = z1[1] = z2[0] = z2[1] = 0.f; }

    inline float process (int ch, float x)
    {
        const float y = b0 * x + z1[ch];
        z1[ch] = b1 * x - a1 * y + z2[ch];
        z2[ch] = b2 * x - a2 * y;
        return y;
    }

    void setNorm (double B0, double B1, double B2, double A0, double A1, double A2)
    {
        b0 = (float) (B0 / A0); b1 = (float) (B1 / A0); b2 = (float) (B2 / A0);
        a1 = (float) (A1 / A0); a2 = (float) (A2 / A0);
    }

    static double fc (double sr, double f) { return std::min (std::max (f, 10.0), sr * 0.45); }

    void highpass (double sr, double f, double q)
    {
        const double w = 2.0 * kPi * fc (sr, f) / sr, c = std::cos (w), al = std::sin (w) / (2.0 * q);
        setNorm ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void bandpass (double sr, double f, double q)
    {
        const double w = 2.0 * kPi * fc (sr, f) / sr, c = std::cos (w), al = std::sin (w) / (2.0 * q);
        setNorm (al, 0, -al, 1 + al, -2 * c, 1 - al);
    }
    void peaking (double sr, double f, double q, double gainDb)
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w = 2.0 * kPi * fc (sr, f) / sr, c = std::cos (w), al = std::sin (w) / (2.0 * q);
        setNorm (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
    }
    void lowShelf (double sr, double f, double gainDb)
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w = 2.0 * kPi * fc (sr, f) / sr, c = std::cos (w), s = std::sin (w);
        const double beta = 2.0 * std::sqrt (A) * (s / 2.0 * std::sqrt (2.0));
        setNorm (A * ((A + 1) - (A - 1) * c + beta), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - beta),
                 (A + 1) + (A - 1) * c + beta, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - beta);
    }
    void highShelf (double sr, double f, double gainDb)
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w = 2.0 * kPi * fc (sr, f) / sr, c = std::cos (w), s = std::sin (w);
        const double beta = 2.0 * std::sqrt (A) * (s / 2.0 * std::sqrt (2.0));
        setNorm (A * ((A + 1) + (A - 1) * c + beta), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - beta),
                 (A + 1) - (A - 1) * c + beta, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - beta);
    }
};

//==============================================================================
struct DelayLine
{
    std::vector<float> buf;
    int mask = 0, w = 0;

    void prepare (int maxSamples)
    {
        int n = 1;
        while (n < maxSamples + 8) n <<= 1;
        buf.assign ((size_t) n, 0.f);
        mask = n - 1;
        w = 0;
    }
    void reset() { std::fill (buf.begin(), buf.end(), 0.f); w = 0; }
    inline void push (float x) { buf[(size_t) w] = x; w = (w + 1) & mask; }
    // d = 0 -> newest pushed sample
    inline float read (float d) const
    {
        const float pos = (float) (w - 1) - d;
        int i0 = (int) std::floor (pos);
        const float fr = pos - (float) i0;
        i0 &= mask;
        const int i1 = (i0 + 1) & mask;
        return buf[(size_t) i0] + (buf[(size_t) i1] - buf[(size_t) i0]) * fr;
    }
};

//==============================================================================
// Smooth on/off crossfade for every module
struct Switch
{
    float v = 0.f, a = 0.01f;
    bool act = false, justOn = false, first = true;

    void prepare (double sr) { a = coefMs (sr, 8.f); v = 0.f; act = false; justOn = false; first = true; }
    bool step (bool on)
    {
        if (first) { first = false; if (on) v = 1.f; }   // modules that start enabled are fully on immediately
        v += a * ((on ? 1.f : 0.f) - v);
        justOn = false;
        if (on || v > 0.0005f)
        {
            if (! act) { act = true; justOn = true; }
            return true;
        }
        act = false;
        v = 0.f;
        return false;
    }
};

//==============================================================================
struct Gate
{
    double sr = 48000;
    float thr = 0.002f, det = 0.f, g = 1.f, atk = 0.05f, rel = 0.001f, detDecay = 0.999f;
    bool open = true;

    void prepare (double s) { sr = s; atk = coefMs (sr, 2.f); detDecay = std::exp (-1.f / (0.03f * (float) sr)); reset(); }
    void reset() { det = 0.f; g = 1.f; open = true; }
    void set (float threshDb, float relMs) { thr = dbToGain (threshDb); rel = coefMs (sr, relMs); }
    void process (float& l, float& r)
    {
        const float lvl = std::max (std::fabs (l), std::fabs (r));
        det = lvl > det ? lvl : det * detDecay;
        if (! open && det > thr) open = true;
        else if (open && det < thr * 0.7f) open = false;
        const float tgt = open ? 1.f : 0.f;
        g += (tgt > g ? atk : rel) * (tgt - g);
        l *= g; r *= g;
    }
};

//==============================================================================
struct EQ
{
    double sr = 48000;
    Biquad hp, low, mid, high;
    float lastHpf = -1, lastLow = 1e9f, lastMid = 1e9f, lastMidF = -1, lastHigh = 1e9f;

    void prepare (double s) { sr = s; lastHpf = -1; lastLow = lastMid = lastHigh = 1e9f; lastMidF = -1; reset(); }
    void reset() { hp.reset(); low.reset(); mid.reset(); high.reset(); }
    void set (float hpf, float lowDb, float midDb, float midF, float highDb)
    {
        if (hpf != lastHpf)     { hp.highpass (sr, hpf, 0.707);       lastHpf = hpf; }
        if (lowDb != lastLow)   { low.lowShelf (sr, 120.0, lowDb);    lastLow = lowDb; }
        if (midDb != lastMid || midF != lastMidF) { mid.peaking (sr, midF, 0.9, midDb); lastMid = midDb; lastMidF = midF; }
        if (highDb != lastHigh) { high.highShelf (sr, 9000.0, highDb); lastHigh = highDb; }
    }
    void process (float& l, float& r)
    {
        l = high.process (0, mid.process (0, low.process (0, hp.process (0, l))));
        r = high.process (1, mid.process (1, low.process (1, hp.process (1, r))));
    }
};

//==============================================================================
struct Comp
{
    double sr = 48000;
    float thr = -18, ratio = 3, atk = 0.01f, rel = 0.001f, makeup = 1.f, grDb = 0.f;

    void prepare (double s) { sr = s; reset(); }
    void reset() { grDb = 0.f; }
    void set (float threshDb, float r, float atkMs, float relMs, float makeupDb)
    {
        thr = threshDb; ratio = std::max (r, 1.f);
        atk = coefMs (sr, atkMs); rel = coefMs (sr, relMs); makeup = makeupDb;
    }
    void process (float& l, float& r)
    {
        const float lvl = std::max (std::fabs (l), std::fabs (r));
        const float lvlDb = 20.f * std::log10 (std::max (lvl, 1e-6f));
        const float over = lvlDb - thr;
        const float target = over > 0.f ? -over * (1.f - 1.f / ratio) : 0.f;
        grDb += (target < grDb ? atk : rel) * (target - grDb);
        const float gain = std::exp ((grDb + makeup) * 0.11512925f);
        l *= gain; r *= gain;
    }
};

//==============================================================================
struct DeEss
{
    double sr = 48000;
    Biquad bp;
    float env = 0.f, atk = 0.1f, rel = 0.002f, thrDb = -20.f, lastFreq = -1.f;

    void prepare (double s) { sr = s; atk = coefMs (sr, 0.3f); rel = coefMs (sr, 25.f); lastFreq = -1.f; reset(); }
    void reset() { env = 0.f; bp.reset(); }
    void set (float freq, float amountPct)
    {
        if (freq != lastFreq) { bp.bandpass (sr, freq, 1.2); lastFreq = freq; }
        thrDb = -6.f - 0.34f * amountPct;
    }
    void process (float& l, float& r)
    {
        const float sl = bp.process (0, l), sr_ = bp.process (1, r);
        const float det = std::max (std::fabs (sl), std::fabs (sr_));
        env += (det > env ? atk : rel) * (det - env);
        const float envDb = 20.f * std::log10 (env + 1e-9f);
        const float red = std::max (0.f, envDb - thrDb) * 0.7f;
        const float cut = 1.f - dbToGain (-red);
        l -= sl * cut; r -= sr_ * cut;
    }
};

//==============================================================================
struct Drive
{
    float x1[2] { 0, 0 }, gain = 2.f, comp = 0.7f, mix = 0.5f;

    void reset() { x1[0] = x1[1] = 0.f; }
    void set (float db, float mixPct) { gain = dbToGain (db); comp = 1.f / std::sqrt (gain); mix = mixPct * 0.01f; }

    static inline float F (float x)   // log(cosh(x)), numerically stable
    {
        const float ax = std::fabs (x);
        return ax + std::log1p (std::exp (-2.f * ax)) - 0.69314718f;
    }
    inline float shape (int ch, float x)
    {
        const float xd = x * gain, d = xd - x1[ch];
        const float y = std::fabs (d) > 1e-4f ? (F (xd) - F (x1[ch])) / d : std::tanh (0.5f * (xd + x1[ch]));
        x1[ch] = xd;
        return y * comp;
    }
    void process (float& l, float& r)
    {
        l += (shape (0, l) - l) * mix;
        r += (shape (1, r) - r) * mix;
    }
};

//==============================================================================
struct Doubler
{
    double sr = 48000;
    DelayLine dl[2];
    float amount = 0.5f, timeMs = 22.f, phA = 0.f, phB = 0.25f, inc = 0.0001f;

    void prepare (double s)
    {
        sr = s;
        for (auto& d : dl) d.prepare ((int) (0.08 * sr));
        inc = 0.7f / (float) sr;
    }
    void reset() { dl[0].reset(); dl[1].reset(); }
    void set (float amountPct, float ms) { amount = amountPct * 0.01f; timeMs = ms; }
    void process (float& l, float& r)
    {
        dl[0].push (l); dl[1].push (r);
        phA += inc; if (phA >= 1.f) phA -= 1.f;
        phB += inc * 1.3f; if (phB >= 1.f) phB -= 1.f;
        const float k = (float) sr * 0.001f;
        const float dA = (timeMs + 0.6f * std::sin (2.f * kPi * phA)) * k;
        const float dB = (timeMs * 1.45f + 0.6f * std::sin (2.f * kPi * phB + kPi)) * k;
        l += amount * dl[0].read (dA);
        r += amount * dl[1].read (dB);
    }
};

//==============================================================================
struct Chorus
{
    double sr = 48000;
    DelayLine dl[2];
    float rate = 0.8f, depth = 0.4f, mix = 0.3f, ph = 0.f;

    void prepare (double s) { sr = s; for (auto& d : dl) d.prepare ((int) (0.06 * sr)); }
    void reset() { dl[0].reset(); dl[1].reset(); }
    void set (float r, float depthPct, float mixPct) { rate = r; depth = depthPct * 0.01f; mix = mixPct * 0.01f; }
    void process (float& l, float& r)
    {
        dl[0].push (l); dl[1].push (r);
        ph += rate / (float) sr; if (ph >= 1.f) ph -= 1.f;
        const float k = (float) sr * 0.001f;
        const float dL = (14.f + depth * 6.f * std::sin (2.f * kPi * ph)) * k;
        const float dR = (14.f + depth * 6.f * std::sin (2.f * kPi * (ph + 0.25f))) * k;
        l += mix * 0.8f * dl[0].read (dL);
        r += mix * 0.8f * dl[1].read (dR);
    }
};

//==============================================================================
struct PingPongDelay
{
    double sr = 48000;
    DelayLine dl[2];
    float timeSamples = 12000.f, cur = 12000.f, fb = 0.35f, mix = 0.25f, lp[2] { 0, 0 }, damp = 0.3f, curCoef = 0.001f;

    void prepare (double s)
    {
        sr = s;
        for (auto& d : dl) d.prepare ((int) (2.1 * sr));
        damp = 1.f - std::exp (-2.f * kPi * 5000.f / (float) sr);
        curCoef = coefMs (sr, 80.f);
        cur = timeSamples;
    }
    void reset() { dl[0].reset(); dl[1].reset(); lp[0] = lp[1] = 0.f; cur = timeSamples; }
    void set (int div, double bpm, float fbPct, float mixPct)
    {
        static const float beats[4] { 1.0f, 0.5f, 0.75f, 0.25f };
        const double b = std::max (30.0, std::min (300.0, bpm));
        const double sec = beats[std::max (0, std::min (3, div))] * 60.0 / b;
        timeSamples = (float) std::max (0.01, std::min (1.95, sec)) * (float) sr;
        fb = fbPct * 0.01f; mix = mixPct * 0.01f;
    }
    void process (float& l, float& r)
    {
        cur += curCoef * (timeSamples - cur);
        const float dly = cur - 1.f;
        const float xl = dl[0].read (dly), xr = dl[1].read (dly);
        lp[0] += damp * (xl - lp[0]);
        lp[1] += damp * (xr - lp[1]);
        const float in = 0.5f * (l + r);
        dl[0].push (in + lp[1] * fb);
        dl[1].push (lp[0] * fb);
        l += mix * xl;
        r += mix * xr;
    }
};

//==============================================================================
class Reverb
{
public:
    void prepare (double sr)
    {
        static const int ct[8] { 1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617 };
        static const int at[4] { 556, 441, 341, 225 };
        const double k = sr / 44100.0;
        const int spread = (int) (23 * k);
        for (int c = 0; c < 2; ++c)
        {
            for (int i = 0; i < 8; ++i) comb[c][i].init ((int) (ct[i] * k) + c * spread);
            for (int i = 0; i < 4; ++i) ap[c][i].init ((int) (at[i] * k) + c * spread);
        }
    }
    void reset()
    {
        for (auto& c : comb) for (auto& x : c) x.clear();
        for (auto& c : ap) for (auto& x : c) x.clear();
    }
    void set (float sizePct, float dampPct, float mixPct)
    {
        fb = 0.70f + 0.28f * (sizePct * 0.01f);
        damp = 0.4f * (dampPct * 0.01f);
        mix = mixPct * 0.01f;
    }
    void process (float& l, float& r)
    {
        const float in = (l + r) * 0.015f;
        float oL = 0.f, oR = 0.f;
        for (int i = 0; i < 8; ++i) { oL += comb[0][i].process (in, fb, damp); oR += comb[1][i].process (in, fb, damp); }
        for (int i = 0; i < 4; ++i) { oL = ap[0][i].process (oL); oR = ap[1][i].process (oR); }
        l += mix * 2.0f * oL;
        r += mix * 2.0f * oR;
    }

private:
    struct Comb
    {
        std::vector<float> b; int i = 0; float f = 0.f;
        void init (int n) { b.assign ((size_t) std::max (n, 1), 0.f); i = 0; f = 0.f; }
        void clear() { std::fill (b.begin(), b.end(), 0.f); f = 0.f; }
        inline float process (float in, float fb, float damp)
        {
            const float o = b[(size_t) i];
            f = o * (1.f - damp) + f * damp;
            b[(size_t) i] = in + f * fb;
            if (++i >= (int) b.size()) i = 0;
            return o;
        }
    };
    struct Allpass
    {
        std::vector<float> b; int i = 0;
        void init (int n) { b.assign ((size_t) std::max (n, 1), 0.f); i = 0; }
        void clear() { std::fill (b.begin(), b.end(), 0.f); }
        inline float process (float in)
        {
            const float o = b[(size_t) i];
            b[(size_t) i] = in + o * 0.5f;
            if (++i >= (int) b.size()) i = 0;
            return -in + o;
        }
    };
    Comb comb[2][8];
    Allpass ap[2][4];
    float fb = 0.84f, damp = 0.2f, mix = 0.2f;
};

//==============================================================================
struct Limiter
{
    double sr = 48000;
    float ceil = 0.89f, g = 1.f, rel = 0.001f;

    void prepare (double s) { sr = s; rel = coefMs (sr, 60.f); g = 1.f; }
    void reset() { g = 1.f; }
    void set (float ceilDb) { ceil = dbToGain (ceilDb); }
    void process (float& l, float& r)
    {
        const float pk = std::max (std::fabs (l), std::fabs (r));
        const float tgt = pk > ceil ? ceil / pk : 1.f;
        if (tgt < g) g = tgt; else g += rel * (tgt - g);
        l = clampf (l * g, -ceil, ceil);
        r = clampf (r * g, -ceil, ceil);
    }
};

//==============================================================================
// Real-time pitch corrector: YIN detection + two-tap crossfading shifter.
// Always provides a fixed latency path so toggling Tune never shifts timing.
class Tune
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        winN = std::max (256, (int) std::lround (0.030 * sr));
        int n = 1;
        while (n < winN * 2 + 64) n <<= 1;
        for (auto& r : ring) r.assign ((size_t) n, 0.f);
        mask = n - 1;
        latencySamples = winN / 2 + 2;

        D = std::max (1, (int) std::lround (sr / 16000.0));
        fsd = sr / D;
        W = std::max (64, (int) (0.028 * fsd));
        minLag = std::max (2, (int) (fsd / 800.0));
        maxLag = std::max (minLag + 4, (int) (fsd / 70.0));
        histLen = W + maxLag + 2;
        decRing.assign ((size_t) histLen, 0.f);
        tmp.assign ((size_t) histLen, 0.f);
        cmnd.assign ((size_t) maxLag + 2, 1.f);
        hop = std::max (1, (int) (0.008 * sr));
        mixCoef = coefMs (sr, 15.f);
        ratioCoef = coefMs (sr, 4.f);
        reset();
    }

    void reset()
    {
        for (auto& r : ring) std::fill (r.begin(), r.end(), 0.f);
        std::fill (decRing.begin(), decRing.end(), 0.f);
        wpos = 0; decPos = 0; decCount = 0; decAcc = 0.f; hopCount = 0;
        phase = 0.f; corr = 0.f; ratio = 1.f; voiced = false; unvoicedHops = 0; shiftMix = 0.f;
    }

    int latency() const { return latencySamples; }

    void process (float& l, float& r, bool enabled, int key, int scale, float speedMs, float amountPct)
    {
        ring[0][(size_t) wpos] = l;
        ring[1][(size_t) wpos] = r;
        wpos = (wpos + 1) & mask;

        const float pl = ring[0][(size_t) ((wpos - 1 - latencySamples) & mask)];
        const float pr = ring[1][(size_t) ((wpos - 1 - latencySamples) & mask)];

        decAcc += 0.5f * (l + r);
        if (++decCount >= D)
        {
            decRing[(size_t) decPos] = decAcc / (float) D;
            decPos = (decPos + 1) % histLen;
            decAcc = 0.f; decCount = 0;
        }

        if (enabled)
        {
            if (++hopCount >= hop) { hopCount = 0; analyse (key, scale, speedMs, amountPct); }
        }
        else
        {
            hopCount = 0;
            if (shiftMix < 0.0005f) { corr = 0.f; ratio = 1.f; voiced = false; unvoicedHops = 0; }
        }

        const float wantShift = (enabled && voiced && std::fabs (corr) > 0.03f) ? 1.f : 0.f;
        shiftMix += mixCoef * (wantShift - shiftMix);
        ratio += ratioCoef * (std::exp2 (corr / 12.f) - ratio);

        if (shiftMix > 0.0005f)
        {
            phase += (1.f - ratio) / (float) winN;
            phase -= std::floor (phase);
            float p2 = phase + 0.5f;
            p2 -= std::floor (p2);
            const float w1 = 0.5f - 0.5f * std::cos (2.f * kPi * phase), w2 = 1.f - w1;
            const float d1 = 2.f + phase * (float) winN, d2 = 2.f + p2 * (float) winN;
            const float sl = w1 * readF (0, d1) + w2 * readF (0, d2);
            const float sr_ = w1 * readF (1, d1) + w2 * readF (1, d2);
            l = pl + (sl - pl) * shiftMix;
            r = pr + (sr_ - pr) * shiftMix;
        }
        else
        {
            l = pl; r = pr;
        }
    }

private:
    inline float readF (int ch, float d) const
    {
        const float pos = (float) (wpos - 1) - d;
        int i0 = (int) std::floor (pos);
        const float fr = pos - (float) i0;
        i0 &= mask;
        const int i1 = (i0 + 1) & mask;
        const auto& b = ring[ch];
        return b[(size_t) i0] + (b[(size_t) i1] - b[(size_t) i0]) * fr;
    }

    static float nearestNote (float midi, int key, int scale)
    {
        static const bool major[12] { 1,0,1,0,1,1,0,1,0,1,0,1 };
        static const bool minor[12] { 1,0,1,1,0,1,0,1,1,0,1,0 };
        if (scale == 0) return std::round (midi);
        const bool* m = scale == 1 ? major : minor;
        const int base = (int) std::floor (midi);
        float best = std::round (midi), bestD = 1e9f;
        for (int n = base - 3; n <= base + 4; ++n)
        {
            const int pc = ((n % 12) + 12) % 12;
            const int rel = (pc - key + 12) % 12;
            if (m[rel]) { const float d = std::fabs ((float) n - midi); if (d < bestD) { bestD = d; best = (float) n; } }
        }
        return best;
    }

    float yin()
    {
        const int s = histLen - W;
        float running = 0.f;
        cmnd[0] = 1.f;
        for (int tau = 1; tau <= maxLag; ++tau)
        {
            const float* a = tmp.data() + s;
            const float* b = tmp.data() + s - tau;
            float d = 0.f;
            for (int j = 0; j < W; ++j) { const float diff = a[j] - b[j]; d += diff * diff; }
            running += d;
            cmnd[(size_t) tau] = running > 1e-12f ? d * (float) tau / running : 1.f;
        }
        int best = -1;
        for (int tau = minLag; tau < maxLag; ++tau)
        {
            if (cmnd[(size_t) tau] < 0.18f)
            {
                while (tau + 1 < maxLag && cmnd[(size_t) tau + 1] < cmnd[(size_t) tau]) ++tau;
                best = tau;
                break;
            }
        }
        if (best < 0)
        {
            float m = 1e9f;
            for (int tau = minLag; tau < maxLag; ++tau)
                if (cmnd[(size_t) tau] < m) { m = cmnd[(size_t) tau]; best = tau; }
            if (m > 0.30f) return 0.f;
        }
        float t = (float) best;
        if (best > 1 && best < maxLag)
        {
            const float a = cmnd[(size_t) best - 1], b = cmnd[(size_t) best], c = cmnd[(size_t) best + 1];
            const float den = a - 2.f * b + c;
            if (std::fabs (den) > 1e-9f) t += 0.5f * (a - c) / den;
        }
        return t > 1.f ? (float) (fsd / t) : 0.f;
    }

    void analyse (int key, int scale, float speedMs, float amountPct)
    {
        for (int i = 0; i < histLen; ++i)
            tmp[(size_t) i] = decRing[(size_t) ((decPos + i) % histLen)];

        float e = 0.f;
        for (int i = histLen - W; i < histLen; ++i) e += tmp[(size_t) i] * tmp[(size_t) i];
        const float rms = std::sqrt (e / (float) W);

        const float f0 = rms > 0.003f ? yin() : 0.f;

        if (f0 > 60.f && f0 < 1000.f)
        {
            unvoicedHops = 0;
            voiced = true;
            const float midi = 69.f + 12.f * std::log2 (f0 / 440.f);
            const float ct = (nearestNote (midi, key, scale) - midi) * (amountPct * 0.01f);
            const float alpha = speedMs <= 0.5f ? 1.f : 1.f - std::exp (-(float) hop / ((float) sr * speedMs * 0.001f));
            corr += alpha * (ct - corr);
        }
        else if (++unvoicedHops > 5)
        {
            voiced = false;
            corr += 0.3f * (0.f - corr);
        }
    }

    double sr = 48000, fsd = 16000;
    int winN = 1440, mask = 0, latencySamples = 722, D = 3, W = 448, minLag = 20, maxLag = 228, histLen = 680, hop = 352;
    std::vector<float> ring[2], decRing, tmp, cmnd;
    int wpos = 0, decPos = 0, decCount = 0, hopCount = 0, unvoicedHops = 0;
    float decAcc = 0.f, phase = 0.f, corr = 0.f, ratio = 1.f, shiftMix = 0.f, mixCoef = 0.01f, ratioCoef = 0.05f;
    bool voiced = false;
};

//==============================================================================
class Chain
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        tune.prepare (sr);
        gate.prepare (sr); eq.prepare (sr); comp.prepare (sr); deess.prepare (sr);
        doubler.prepare (sr); chorus.prepare (sr); delay.prepare (sr); verb.prepare (sr); limiter.prepare (sr);
        for (auto* s : { &swGate, &swEq, &swComp, &swDeess, &swDrive, &swDouble, &swChorus, &swDelay, &swVerb, &swLimit }) s->prepare (sr);
        drive.reset();
        verb.reset(); delay.reset(); chorus.reset(); doubler.reset();
        smCoef = coefMs (sr, 10.f);
        inG = dbToGain (0.f); outG = dbToGain (0.f);
    }

    int latencySamples() const { return tune.latency(); }

    void process (float* L, float* R, int n, const Settings& s, double bpm)
    {
        gate.set (s.gateThreshDb, s.gateRelMs);
        eq.set (s.eqHpf, s.eqLow, s.eqMid, s.eqMidF, s.eqHigh);
        comp.set (s.compThresh, s.compRatio, s.compAtkMs, s.compRelMs, s.compMakeup);
        deess.set (s.deessFreq, s.deessAmount);
        drive.set (s.driveDb, s.driveMix);
        doubler.set (s.doubleAmount, s.doubleTimeMs);
        chorus.set (s.chorusRate, s.chorusDepth, s.chorusMix);
        delay.set (s.delayDiv, bpm, s.delayFb, s.delayMix);
        verb.set (s.verbSize, s.verbDamp, s.verbMix);
        limiter.set (s.limitCeilDb);

        const float inT = dbToGain (s.inGainDb), outT = dbToGain (s.outGainDb);

        for (int i = 0; i < n; ++i)
        {
            float l = L[i], r = R[i];
            inG += smCoef * (inT - inG);
            l *= inG; r *= inG;

            tune.process (l, r, s.tuneOn, s.tuneKey, s.tuneScale, s.tuneSpeedMs, s.tuneAmount);

            run (swGate,   gate,    l, r, s.gateOn);
            run (swEq,     eq,      l, r, s.eqOn);
            run (swComp,   comp,    l, r, s.compOn);
            run (swDeess,  deess,   l, r, s.deessOn);
            run (swDrive,  drive,   l, r, s.driveOn);
            run (swDouble, doubler, l, r, s.doubleOn);
            run (swChorus, chorus,  l, r, s.chorusOn);
            run (swDelay,  delay,   l, r, s.delayOn);
            run (swVerb,   verb,    l, r, s.verbOn);

            outG += smCoef * (outT - outG);
            l *= outG; r *= outG;

            run (swLimit, limiter, l, r, s.limitOn);

            L[i] = l; R[i] = r;
        }
    }

private:
    template <typename M, typename S>
    static inline void run (S& sw, M& m, float& l, float& r, bool on)
    {
        if (sw.step (on))
        {
            if (sw.justOn) m.reset();
            float wl = l, wr = r;
            m.process (wl, wr);
            l += (wl - l) * sw.v;
            r += (wr - r) * sw.v;
        }
    }

    double sr = 48000;
    Tune tune; Gate gate; EQ eq; Comp comp; DeEss deess; Drive drive; Doubler doubler; Chorus chorus;
    PingPongDelay delay; Reverb verb; Limiter limiter;
    Switch swGate, swEq, swComp, swDeess, swDrive, swDouble, swChorus, swDelay, swVerb, swLimit;
    float smCoef = 0.01f, inG = 1.f, outG = 1.f;
};

} // namespace mv
