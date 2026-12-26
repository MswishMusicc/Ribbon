#pragma once
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <vector>
#include <cmath>

/** RIBBONS audio engine. Everything in the tone path is linear, so it adds no harmonics, noise or clipping. */
namespace ribbons
{
inline double dbToGain (double d) { return std::pow (10.0, d / 20.0); }
inline double gainToDb (double g) { return 20.0 * std::log10 (juce::jmax (g, 1.0e-9)); }
inline double onePole (double sr, double seconds) { return std::exp (-1.0 / (sr * seconds)); }

struct Smooth
{
    double z = 0, target = 0, k = 0;
    void prepare (double sr, double seconds) { k = onePole (sr, seconds); }
    void snap (double v) { z = target = v; }
    double next() { z = target + k * (z - target); if (std::abs (z - target) < 1.0e-7) z = target; return z; }
};

/** Stereo state-variable filter. With 0 dB of gain a bell or shelf passes audio through untouched. */
struct Filter
{
    enum Type { bell, lowShelf, highShelf, highPass, lowPass };
    double a1 = 1, a2 = 0, a3 = 0, m0 = 1, m1 = 0, m2 = 0, s1[2] {}, s2[2] {};
    void reset() { s1[0] = s1[1] = s2[0] = s2[1] = 0; }
    void set (Type t, double sr, double f, double q, double db = 0)
    {
        const double A = std::pow (10.0, db / 40.0);
        double g = std::tan (juce::MathConstants<double>::pi * juce::jmin (f, sr * 0.45) / sr), k = 1.0 / q;
        switch (t)
        {
            case bell:      k = 1.0 / (q * A); m0 = 1; m1 = k * (A * A - 1); m2 = 0; break;
            case lowShelf:  g /= std::sqrt (A); m0 = 1; m1 = k * (A - 1); m2 = A * A - 1; break;
            case highShelf: g *= std::sqrt (A); m0 = A * A; m1 = k * (1 - A) * A; m2 = 1 - A * A; break;
            case highPass:  m0 = 1; m1 = -k; m2 = -1; break;
            case lowPass:   m0 = 0; m1 = 0; m2 = 1; break;
        }
        a1 = 1.0 / (1.0 + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    double operator() (double x, int c)
    {
        const double v3 = x - s2[c], v1 = a1 * s1[c] + a2 * v3, v2 = s2[c] + a2 * s1[c] + a3 * v3;
        s1[c] = 2 * v1 - s1[c]; s2[c] = 2 * v2 - s2[c];
        return m0 * x + m1 * v1 + m2 * v2;
    }
};

struct Band { Filter::Type type; double f, q, db; };

/** The five microphones: low shelf, low-mid, mid, presence, silk roll-off, top roll-off (full RIBBON amount). */
inline std::array<Band, 6> micModel (int m)
{
    using F = Filter;
    switch (m)
    {
        case 0:  return {{ { F::lowShelf, 115, .60,  3.2 }, { F::bell, 230, .7,  1.6 }, { F::bell,  900, .8, -0.6 }, { F::bell, 3200, .7, -1.0 }, { F::highShelf, 6800, .55, -4.6 }, { F::highShelf, 13500, .6, -5.5 } }};  // Vintage 44
        case 1:  return {{ { F::lowShelf,  95, .65,  1.8 }, { F::bell, 300, .8,  1.2 }, { F::bell, 1500, .7,  0.5 }, { F::bell, 4200, .9, -0.8 }, { F::highShelf, 8500, .55, -4.0 }, { F::highShelf, 14500, .6, -5.0 } }};  // Classic 77
        case 2:  return {{ { F::lowShelf, 100, .65,  1.4 }, { F::bell, 260, .8,  0.6 }, { F::bell, 1100, .8, -0.4 }, { F::bell, 4500, .7,  1.0 }, { F::highShelf, 10500, .6, -2.2 }, { F::highShelf, 16000, .6, -2.0 } }};  // Modern Active
        case 3:  return {{ { F::lowShelf, 120, .60,  2.4 }, { F::bell, 200, .8,  1.0 }, { F::bell, 1300, .7,  0.8 }, { F::bell, 5200, .8,  0.7 }, { F::highShelf, 9500, .55, -3.2 }, { F::highShelf, 15000, .6, -3.0 } }};  // Studio Gold
        default: return {{ { F::lowShelf, 125, .60,  2.8 }, { F::bell, 380, .9, -1.1 }, { F::bell, 1800, .7,  0.5 }, { F::bell, 3400, .7,  1.3 }, { F::highShelf, 8800, .55, -3.4 }, { F::highShelf, 16500, .6, -1.4 } }};  // W.I.S.H Signature
    }
}

struct ToneSettings { double ribbon = 1, body = 0, air = 0, presence = 0, proximity = .5; int model = 0; bool cardioid = false; };

/** All tone shaping: microphone model, polar pattern, BODY, PROXIMITY, PRESENCE and AIR. */
struct Tone
{
    static constexpr int count = 15;
    std::array<Band, count> now, want; std::array<Filter, count> filters; double sr = 48000, k = 0; bool settled = false;
    void prepare (double rate, int step) { sr = rate; k = std::exp (-step / (sr * 0.03)); for (auto& f : filters) f.reset(); }
    void set (const ToneSettings& s)
    {
        using F = Filter;
        const auto m = micModel (s.model); int i = 0;
        for (auto b : m) { b.db *= s.ribbon; want[(size_t) i++] = b; }
        // A figure-8 ribbon hears the full proximity effect; a cardioid roughly half of it, with a tighter low end.
        const double prox = (s.proximity - .5) * 2, reach = s.cardioid ? .55 : 1.0;
        want[6]  = { F::lowShelf, 130, .6, 6.0 * s.body };
        want[7]  = { F::bell, 210, .7, 1.8 * s.body };
        want[8]  = { F::bell, 3100, .65, 5.0 * s.presence };
        want[9]  = { F::highShelf, 11000, .5, 7.5 * s.air };
        want[10] = { F::bell, 6300, .9, -1.4 * s.air };                 // keeps sibilance down while the sheen comes up
        want[11] = { F::lowShelf, 150 + 90 * juce::jmax (0.0, prox), .55, (prox > 0 ? 7.5 : 4.0) * prox * reach };
        want[12] = { F::highShelf, 7500, .5, 1.6 * prox };
        want[13] = { F::bell, 170, .6, (s.cardioid ? -1.3 : .4) * s.ribbon };
        want[14] = { F::bell, 5000, .6, (s.cardioid ?  1.1 : -.4) * s.ribbon };
        settled = false;
    }
    void snap() { now = want; for (size_t i = 0; i < count; ++i) filters[i].set (now[i].type, sr, now[i].f, now[i].q, now[i].db); settled = true; }
    void step()
    {
        if (settled) return;
        settled = true;
        for (size_t i = 0; i < count; ++i)
        {
            auto& n = now[i]; const auto& w = want[i];
            const bool same = std::abs (n.db - w.db) < 1e-4 && std::abs (n.f - w.f) < .01 && std::abs (n.q - w.q) < 1e-4;
            if (same) { if (n.db != w.db || n.f != w.f || n.q != w.q) { n = w; filters[i].set (n.type, sr, n.f, n.q, n.db); } continue; }
            settled = false;
            n.db = w.db + k * (n.db - w.db); n.f = w.f + k * (n.f - w.f); n.q = w.q + k * (n.q - w.q);
            filters[i].set (n.type, sr, n.f, n.q, n.db);
        }
    }
    double operator() (double x, int c) { for (auto& f : filters) x = f (x, c); return x; }
};

/** Loudness weighting, so level matching follows what the ear hears rather than sub-bass. */
struct Weight
{
    Filter hp, sh;
    void prepare (double sr) { hp.set (Filter::highPass, sr, 90, .6); sh.set (Filter::highShelf, sr, 1700, .7, 3.5); hp.reset(); sh.reset(); }
    double operator() (double x, int c) { return sh (hp (x, c), c); }
};

/** Slowly sets a healthy working level, and level-matches the tone controls. It holds still during silence. */
struct AutoGain
{
    Weight raw, pre, post; double sr = 48000, stage = 1, comp = 1, avg = 0, seen = 0, fast = 0, ePre = 0, ePost = 0, kF = 0, kC = 0, kG = 0;
    static constexpr double targetDb = -16;
    void prepare (double rate)
    { sr = rate; raw.prepare (sr); pre.prepare (sr); post.prepare (sr); kF = onePole (sr, .05); kC = onePole (sr, .4); kG = onePole (sr, .35); fast = ePre = ePost = avg = seen = 0; comp = 1; }
    void measureRaw (double l, double r)
    {
        const double a = raw (l, 0), b = raw (r, 1), e = .5 * (a * a + b * b);
        fast = e + kF * (fast - e);
        if (fast > 4.0e-6) { seen = juce::jmin (seen + 1, sr * 4); const double alpha = 1 / juce::jmax (seen, sr * .1); avg += alpha * (e - avg); }
    }
    double stageTarget() const { return seen < sr * .15 ? stage : juce::jlimit (dbToGain (-12), dbToGain (18), dbToGain (targetDb) / std::sqrt (avg + 1e-12)); }
    void measureTone (double pl, double pr, double ql, double qr)
    {
        const double a = pre (pl, 0), b = pre (pr, 1), c = post (ql, 0), d = post (qr, 1);
        ePre = (a * a + b * b) + kC * (ePre - (a * a + b * b)); ePost = (c * c + d * d) + kC * (ePost - (c * c + d * d));
    }
    double compTarget() const { return ePre < 2.0e-7 || ePost < 1e-9 ? comp : juce::jlimit (dbToGain (-12), dbToGain (8), std::sqrt (ePre / ePost)); }
};

/** The gentle attack of a real ribbon: eases sharp onsets by up to 3 dB. Steady sound passes unchanged. */
struct SoftTransient
{
    double fast = 0, slow = 0, gr = 0, aF = 0, aS = 0, rel = 0, aG = 0, rG = 0;
    void prepare (double sr) { aF = onePole (sr, .0003); aS = onePole (sr, .02); rel = onePole (sr, .09); aG = onePole (sr, .0012); rG = onePole (sr, .02); fast = slow = gr = 0; }
    double operator() (double peak, double amount)
    {
        fast = peak + (peak > fast ? aF : rel) * (fast - peak); slow = peak + (peak > slow ? aS : rel) * (slow - peak);
        double want = 0;
        if (fast > 1.0e-3 && fast > slow * 1.7) want = juce::jmin (3.0, .4 * gainToDb (fast / (slow * 1.7 + 1e-9))) * amount;
        gr = want + (want > gr ? aG : rG) * (gr - want);
        return gr < 1.0e-6 ? 1.0 : dbToGain (-gr);
    }
};

/** Transparent peak limiter: 2 ms look-ahead, a hold long enough that bass is never wave-shaped, and a -1 dB ceiling. */
struct Limiter
{
    static constexpr double ceiling = 0.8912509;
    int look = 96, half = 48, window = 800, pos = 0, bp = 0; bool zero = false; juce::int64 t = 0;
    std::vector<double> dl[2], b1, b2, qv; std::vector<juce::int64> qi; int qh = 0, qn = 0;
    double sum1 = 0, sum2 = 0, env = 1, rel = 0, fade = 1, fadeInc = 0, hist[2][3] {}, lastGain = 1;
    void prepare (double sr)
    {
        half = juce::jmax (4, juce::roundToInt (sr * .001)); look = half * 2; window = look + 1 + (int) (sr * .017);
        for (auto& d : dl) d.assign ((size_t) look, 0.0);
        qv.assign ((size_t) window + 1, 1.0); qi.assign ((size_t) window + 1, 0); rel = onePole (sr, .12); fadeInc = 1 / (sr * .006); reset();
    }
    void reset()
    {
        for (auto& d : dl) std::fill (d.begin(), d.end(), 0.0);
        b1.assign ((size_t) half, 1.0); b2.assign ((size_t) half, 1.0);
        sum1 = sum2 = half; pos = bp = qh = qn = 0; t = 0; env = 1; fade = 0; for (auto& h : hist) for (auto& v : h) v = 0;
    }
    int latency() const { return zero ? 0 : look; }
    void setZero (bool z) { if (z != zero) { zero = z; reset(); } }
    double peakOf (double x, int c)                                     // sample peak plus the estimated peak between samples
    {
        auto* h = hist[c]; const double mid = .5625 * (h[1] + h[0]) - .0625 * (h[2] + x); h[2] = h[1]; h[1] = h[0]; h[0] = x;
        return juce::jmax (std::abs (x), zero ? 0.0 : std::abs (mid));
    }
    void process (double& l, double& r)
    {
        const double pk = juce::jmax (peakOf (l, 0), peakOf (r, 1)), need = pk > ceiling ? ceiling / pk : 1.0;
        const int cap = (int) qv.size();
        while (qn > 0 && qv[(size_t) ((qh + qn - 1) % cap)] >= need) --qn;
        qv[(size_t) ((qh + qn) % cap)] = need; qi[(size_t) ((qh + qn) % cap)] = t; ++qn;
        while (qi[(size_t) qh] <= t - window) { qh = (qh + 1) % cap; --qn; }
        ++t;
        const double m = qv[(size_t) qh]; env = juce::jmin (m, 1 + rel * (env - 1)); if (env > 1 - 1e-9) env = juce::jmin (m, 1.0);
        double g = env;
        if (! zero)
        {
            sum1 += env - b1[(size_t) bp]; b1[(size_t) bp] = env; const double y = sum1 / half;
            sum2 += y - b2[(size_t) bp]; b2[(size_t) bp] = y; g = juce::jmin (1.0, sum2 / half); if (++bp == half) bp = 0;
            std::swap (l, dl[0][(size_t) pos]); std::swap (r, dl[1][(size_t) pos]); if (++pos == look) pos = 0;
        }
        lastGain = g; if (g < 1 - 1e-10) { l *= g; r *= g; }
        if (fade < 1) { fade = juce::jmin (1.0, fade + fadeInc); l *= fade; r *= fade; }
    }
};

struct DelayLine
{
    std::vector<float> d; int mask = 0, w = 0;
    void prepare (int samples) { const int n = juce::nextPowerOfTwo (samples + 8); d.assign ((size_t) n, 0.0f); mask = n - 1; w = 0; }
    void clear() { std::fill (d.begin(), d.end(), 0.0f); }
    void push (double x) { w = (w + 1) & mask; d[(size_t) w] = (float) x; }
    double at (int back) const { return d[(size_t) ((w - back) & mask)]; }
    double read (double back) const
    {
        const int i = (int) back; const double f = back - i, a = at (i - 1), b = at (i), c = at (i + 1), e = at (i + 2);
        const double c1 = .5 * (c - a), c2 = a - 2.5 * b + 2 * c - .5 * e, c3 = .5 * (e - a) + 1.5 * (b - c);
        return ((c3 * f + c2) * f + c1) * f + b;
    }
};

/** Eight-line feedback delay network with input diffusion and slow modulation. The low end is kept out so it stays behind the vocal. */
struct Reverb
{
    struct Set { bool on = false; double mix = .2, size = .4, decay = 1.6, pre = 15, damp = .5, width = 1; } want;
    double sr = 48000, lp[8] {}, ph = 0, hf = 0, norm = 1, len[8] {}, fb[8] {}; DelayLine pre[2], ap[2][4], line[8]; Filter hp; Smooth on, mix, size, preT, width; bool active = false; int tick = 0;
    static double base (int i) { static const double b[] = { 29.7, 37.1, 41.1, 43.7, 53.3, 59.9, 67.7, 73.1 }; return b[i]; }
    static double diff (int c, int i) { static const double b[2][4] = { { 4.77, 7.13, 10.61, 13.97 }, { 5.03, 6.71, 11.23, 13.31 } }; return b[c][i]; }
    static double scaleOf (double s) { return .3 + 1.5 * s; }
    void prepare (double rate)
    {
        sr = rate; for (auto& p : pre) p.prepare ((int) (sr * .21)); for (auto& c : ap) for (auto& a : c) a.prepare ((int) (sr * .02)); for (auto& l : line) l.prepare ((int) (sr * .14));
        hp.set (Filter::highPass, sr, 170, .7); on.prepare (sr, .03); mix.prepare (sr, .02); width.prepare (sr, .02); size.prepare (sr, .25); preT.prepare (sr, .1); clear();
    }
    void clear() { for (auto& p : pre) p.clear(); for (auto& c : ap) for (auto& a : c) a.clear(); for (auto& l : line) l.clear(); for (auto& v : lp) v = 0; hp.reset(); }
    void set (const Set& s) { want = s; on.target = s.on ? 1 : 0; mix.target = s.mix; size.target = scaleOf (s.size); preT.target = s.pre; width.target = s.width; update(); }
    void snap() { for (auto* s : { &on, &mix, &size, &preT, &width }) s->snap (s->target); update(); }
    void update()
    {
        const double sc = juce::jmax (.3, size.z); double e = 0;
        for (int i = 0; i < 8; ++i) { len[i] = base (i) * sc * .001 * sr; fb[i] = std::pow (10.0, -3.0 * base (i) * sc * .001 / want.decay); e += fb[i] * fb[i]; }
        norm = 2.1 * std::pow (juce::jmax (.002, 1 - e / 8), .45) / std::sqrt (juce::jmax (.02, e / 8));
        hf = std::exp (-juce::MathConstants<double>::twoPi * juce::jmin (sr * .45, 17000 * std::pow (.1, want.damp)) / sr);
    }
    static double dry (double m) { return juce::jmin (1.0, 2 * (1 - m)); }
    static double wet (double m) { return juce::jmin (1.0, 2 * m); }
    /** Adds the reverb of (l, r) to outL/outR and returns how much of the dry sound to keep. */
    double process (double l, double r, double& outL, double& outR)
    {
        const double o = on.next(), m = mix.next();
        if (o < 1e-4 && ! want.on) { if (active) { clear(); active = false; } return 1; }
        active = true; size.next(); if (++tick >= 32) { tick = 0; update(); }
        const double pd = juce::jmax (2.0, preT.next() * .001 * sr); double in[2] = { l, r };
        for (int c = 0; c < 2; ++c)
        {
            pre[c].push (hp (in[c], c)); double x = pre[c].read (pd);
            for (int i = 0; i < 4; ++i) { const double d = ap[c][i].at ((int) (diff (c, i) * .001 * sr) - 1), v = x - .62 * d; ap[c][i].push (v); x = d + .62 * v; }
            in[c] = x;
        }
        ph += .37 / sr; if (ph >= 1) ph -= 1; double y[8];
        const double s1 = std::sin (ph * juce::MathConstants<double>::twoPi), c1 = std::cos (ph * juce::MathConstants<double>::twoPi), md = .00018 * sr; const double mods[4] = { s1, c1, -s1, -c1 };
        for (int i = 0; i < 8; ++i) { const double v = line[i].read (len[i] + md * mods[i & 3]) * fb[i]; lp[i] = v + hf * (lp[i] - v); y[i] = lp[i]; }
        double wl = .5 * (y[0] - y[2] + y[4] - y[6]), wr = .5 * (y[1] - y[3] + y[5] - y[7]);
        for (int s = 1; s < 8; s <<= 1) for (int i = 0; i < 8; ++i) if (! (i & s)) { const double a = y[i], b = y[i | s]; y[i] = a + b; y[i | s] = a - b; }
        for (int i = 0; i < 8; ++i) line[i].push (y[i] * .35355339 + in[i & 1] * ((i & 4) ? -.5 : .5) + 1e-18);
        const double mid = .5 * (wl + wr), sd = .5 * (wl - wr) * width.next(), g = o * wet (m) * norm * 1.5;
        outL += (mid + sd) * g; outR += (mid - sd) * g; return 1 + o * (dry (m) - 1);
    }
};

/** Stereo echo. Time changes crossfade instead of bending pitch, and every repeat is filtered so they never pile up into mud. */
struct Echo
{
    struct Set { bool on = false, ping = false; double mix = .2, ms = 350, fb = .3, filter = .4; } want;
    double sr = 48000, cur = 1, nxt = 1, xf = 1, xInc = 0, tgt = 1, lastF = -1; DelayLine line[2]; Filter hp, lp; Smooth on, mix, fb, ping, filt; bool active = false; int tick = 0;
    void prepare (double rate) { sr = rate; for (auto& l : line) l.prepare ((int) (sr * 4.1)); on.prepare (sr, .03); for (auto* s : { &mix, &fb, &ping, &filt }) s->prepare (sr, .03); xInc = 1 / (sr * .05); hp.reset(); lp.reset(); lastF = -1; }
    void set (const Set& s) { want = s; on.target = s.on; mix.target = s.mix; fb.target = s.fb; ping.target = s.ping; filt.target = s.filter; tgt = juce::jlimit (4.0, sr * 4.0, s.ms * .001 * sr); }
    void snap() { for (auto* s : { &on, &mix, &fb, &ping, &filt }) s->snap (s->target); cur = nxt = tgt; xf = 1; }
    void clear() { for (auto& l : line) l.clear(); hp.reset(); lp.reset(); }
    double process (double l, double r, double& outL, double& outR)
    {
        const double o = on.next(), m = mix.next();
        if (o < 1e-4 && ! want.on) { if (active) { clear(); active = false; } cur = nxt = tgt; xf = 1; return 1; }
        active = true; const double f = filt.next();
        if (++tick >= 32 || lastF < 0) { tick = 0; if (std::abs (f - lastF) > 1e-6) { lastF = f; lp.set (Filter::lowPass, sr, 16000 * std::pow (.075, f), .6); hp.set (Filter::highPass, sr, 90 * std::pow (6.0, f), .6); } }
        if (xf >= 1 && std::abs (tgt - cur) > .5) { nxt = tgt; xf = 0; }
        double y[2];
        if (xf < 1) { xf = juce::jmin (1.0, xf + xInc); for (int c = 0; c < 2; ++c) y[c] = line[c].read (cur) * (1 - xf) + line[c].read (nxt) * xf; if (xf >= 1) cur = nxt; }
        else for (int c = 0; c < 2; ++c) y[c] = line[c].read (cur);
        const double p = ping.next(), g = fb.next(), mono = .5 * (l + r);
        const double inL = l + p * (mono - l), inR = r * (1 - p), fL = y[0] + p * (y[1] - y[0]), fR = y[1] + p * (y[0] - y[1]);
        line[0].push (lp (hp (inL + g * fL, 0), 0) + 1e-18); line[1].push (lp (hp (inR + g * fR, 1), 1) + 1e-18);
        const double w = o * Reverb::wet (m); outL += y[0] * w; outR += y[1] * w; return 1 + o * (Reverb::dry (m) - 1);
    }
};
} // namespace ribbons
