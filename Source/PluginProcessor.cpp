#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace juce;
using AP = std::atomic<float>*;

struct RibbonsProcessor::Raw
{
    AP ribbon, body, air, presence, proximity, input, output, model, pattern, lowCut, pad, phase, autoGain, zeroLat,
       rvOn, rvMix, rvSize, rvDecay, rvPre, rvDamp, rvWidth, dlOn, dlMix, dlTime, dlNote, dlSync, dlFb, dlFilter, dlPing;
    explicit Raw (AudioProcessorValueTreeState& s)
    {
        #define G(x) x = s.getRawParameterValue (#x); jassert (x != nullptr);
        G(ribbon) G(body) G(air) G(presence) G(proximity) G(input) G(output) G(model) G(pattern) G(lowCut) G(pad) G(phase) G(autoGain) G(zeroLat)
        G(rvOn) G(rvMix) G(rvSize) G(rvDecay) G(rvPre) G(rvDamp) G(rvWidth) G(dlOn) G(dlMix) G(dlTime) G(dlNote) G(dlSync) G(dlFb) G(dlFilter) G(dlPing)
        #undef G
    }
};

AudioProcessorValueTreeState::ParameterLayout RibbonsProcessor::layout()
{
    AudioProcessorValueTreeState::ParameterLayout l;
    auto knob = [&] (const char* id, const char* name, float lo, float hi, float def, const char* unit, int dec, float centre = 0)
    {
        NormalisableRange<float> r (lo, hi, dec == 2 ? .01f : .1f); if (centre > 0) r.setSkewForCentre (centre);
        const String u (unit); const bool off = String (id) == "output";
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, def, AudioParameterFloatAttributes().withLabel (u)
            .withStringFromValueFunction ([=] (float v, int) { if (off && v <= lo + .05f) return String ("OFF"); return (lo < 0 && v > .05f ? "+" : "") + String (std::abs (v) < .05f ? 0.0f : v, dec) + (u == "%" ? "" : " ") + u; })));
    };
    auto sw = [&] (const char* id, const char* name, bool d) { l.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, d)); };
    auto choice = [&] (const char* id, const char* name, StringArray a, int d) { l.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, a, d)); };
    choice ("model", "Mic Model", StringArray (ribbons::modelNames, 5), 4);
    knob ("ribbon", "Ribbon", 0, 100, 85, "%", 0); knob ("body", "Body", 0, 100, 25, "%", 0); knob ("air", "Air / Silk", 0, 100, 45, "%", 0); knob ("presence", "Presence", 0, 100, 38, "%", 0);
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "proximity", 1 }, "Proximity", NormalisableRange<float> (0, 100, .1f), 50.0f, AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int) { return String (24.0 * std::pow (16.0, -v / 100.0), 1) + " in"; })          // 24 in away ... 1.5 in away, 6 in = neutral
        .withValueFromStringFunction ([] (const String& t) { const double d = jlimit (1.5, 24.0, t.getDoubleValue()); return (float) (100.0 * std::log (24.0 / d) / std::log (16.0)); })));
    knob ("input", "Input Gain", -24, 24, 0, "dB", 1); knob ("output", "Output Volume", -40, 12, 0, "dB", 1, -8);
    choice ("pattern", "Pattern", { "Figure-8", "Cardioid" }, 0);
    sw ("lowCut", "Low Cut", false); sw ("pad", "-10 dB Pad", false); sw ("phase", "Phase Invert", false); sw ("autoGain", "Auto Gain", true); sw ("zeroLat", "Zero Latency", false);
    sw ("rvOn", "Reverb On", false); knob ("rvMix", "Reverb Mix", 0, 100, 14, "%", 0); knob ("rvSize", "Reverb Size", 0, 100, 45, "%", 0); knob ("rvDecay", "Reverb Decay", .2f, 10, 1.6f, "s", 2, 1.8f);
    knob ("rvPre", "Reverb Pre-Delay", 0, 200, 20, "ms", 0, 45); knob ("rvDamp", "Reverb Damping", 0, 100, 50, "%", 0); knob ("rvWidth", "Reverb Width", 0, 100, 100, "%", 0);
    sw ("dlOn", "Echo On", false); knob ("dlMix", "Echo Mix", 0, 100, 12, "%", 0); knob ("dlTime", "Echo Time", 20, 2000, 350, "ms", 0, 400); choice ("dlNote", "Echo Note", StringArray (ribbons::noteNames, 14), 8);
    sw ("dlSync", "Echo Sync", true); knob ("dlFb", "Echo Feedback", 0, 92, 25, "%", 0); knob ("dlFilter", "Echo Filter", 0, 100, 45, "%", 0); sw ("dlPing", "Echo Ping-Pong", false);
    return l;
}

RibbonsProcessor::RibbonsProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", AudioChannelSet::stereo(), true).withOutput ("Output", AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "RIBBONS", layout()), p (std::make_unique<Raw> (state)) { loadPreset (0); }
RibbonsProcessor::~RibbonsProcessor() { cancelPendingUpdate(); }

bool RibbonsProcessor::isBusesLayoutSupported (const BusesLayout& b) const
{
    const auto in = b.getMainInputChannelSet(), out = b.getMainOutputChannelSet();
    if (out != AudioChannelSet::mono() && out != AudioChannelSet::stereo()) return false;
    return in == AudioChannelSet::mono() || (in == AudioChannelSet::stereo() && out == in);
}

void RibbonsProcessor::prepareToPlay (double sr, int)
{
    sampleRate = sr; ready = false;
    tone.prepare (sr, chunk); autoGain.prepare (sr); soft.prepare (sr); limiter.prepare (sr); reverb.prepare (sr); echo.prepare (sr);
    lowCut.set (ribbons::Filter::highPass, sr, 80, .7071); lowCut.reset();
    for (auto* s : { &inGain, &outGain, &lowCutMix, &autoMix, &softAmt }) s->prepare (sr, .02);
    polarity.prepare (sr, .004); stage.prepare (sr, .5); comp.prepare (sr, .3);
    autoGain.stage = learnedStage; stage.snap (learnedStage); comp.snap (1);
    limiter.zero = p->zeroLat->load() > .5f; limiter.reset(); limiter.fade = 1; latency = limiter.latency(); setLatencySamples (latency);
    readParams (120); snapAll(); ready = true;
}
void RibbonsProcessor::snapAll()
{ tone.snap(); reverb.snap(); echo.snap(); for (auto* s : { &inGain, &outGain, &polarity, &lowCutMix, &autoMix, &softAmt }) s->snap (s->target); }
void RibbonsProcessor::reset() { if (ready) { reverb.clear(); echo.clear(); limiter.reset(); limiter.fade = 1; for (auto& f : tone.filters) f.reset(); lowCut.reset(); } }
void RibbonsProcessor::handleAsyncUpdate() { setLatencySamples (latency); }

void RibbonsProcessor::readParams (double bpm)
{
    auto on = [] (AP a) { return a->load() > .5f; }; auto pc = [] (AP a) { return a->load() * .01; };
    ribbons::ToneSettings t { pc (p->ribbon), pc (p->body), pc (p->air), pc (p->presence), pc (p->proximity), (int) p->model->load(), on (p->pattern) };
    if (! ready || std::memcmp (&t.ribbon, &lastTone.ribbon, sizeof (double) * 5) != 0 || t.model != lastTone.model || t.cardioid != lastTone.cardioid) { tone.set (t); lastTone = t; }
    inGain.target = ribbons::dbToGain (p->input->load() - (on (p->pad) ? 10.0 : 0.0)); outGain.target = p->output->load() <= -39.95f ? 0.0 : ribbons::dbToGain (p->output->load());
    polarity.target = on (p->phase) ? -1 : 1; lowCutMix.target = on (p->lowCut); autoMix.target = on (p->autoGain); softAmt.target = t.ribbon;
    reverb.set ({ on (p->rvOn), pc (p->rvMix), pc (p->rvSize), p->rvDecay->load(), p->rvPre->load(), pc (p->rvDamp), pc (p->rvWidth) });
    const double ms = on (p->dlSync) ? ribbons::noteBeats[jlimit (0, 13, (int) p->dlNote->load())] * 60000.0 / bpm : (double) p->dlTime->load();
    echo.set ({ on (p->dlOn), on (p->dlPing), pc (p->dlMix), ms, pc (p->dlFb), pc (p->dlFilter) });
    if (const bool z = on (p->zeroLat); z != limiter.zero) { limiter.setZero (z); latency = limiter.latency(); triggerAsyncUpdate(); }
}

void RibbonsProcessor::processBlock (AudioBuffer<float>& b, MidiBuffer&)
{
    ScopedNoDenormals nd; const int n = b.getNumSamples(); if (n == 0 || ! ready) return;
    double bpm = 120; if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) if (auto t = pos->getBpm()) if (*t > 20) bpm = *t;
    readParams (bpm);
    if (const float rs = restoredStage.exchange (-1.0f); rs > 0) { autoGain.stage = rs; stage.snap (rs); }
    const bool stIn = getMainBusNumInputChannels() > 1 && b.getNumChannels() > 1, stOut = getMainBusNumOutputChannels() > 1 && b.getNumChannels() > 1;
    float *L = b.getWritePointer (0), *R = b.getNumChannels() > 1 ? b.getWritePointer (1) : nullptr;
    double ip[2] {}, op[2] {}, minGain = 1; bool bad = false; const bool autoOn = p->autoGain->load() > .5f;

    for (int s = 0; s < n; s += chunk)
    {
        tone.step(); if (autoOn) { stage.target = autoGain.stage = autoGain.stageTarget(); comp.target = autoGain.comp = autoGain.compTarget(); }
        for (int i = s, e = jmin (n, s + chunk); i < e; ++i)
        {
            double l = L[i], r = stIn ? R[i] : l;
            if (! (std::isfinite (l) && std::isfinite (r))) l = r = 0;
            if (autoOn) autoGain.measureRaw (l, r);
            // Gain staging, input gain, pad and polarity
            const double am = autoMix.next(), g = inGain.next() * (1 + am * (stage.next() - 1)); const double pol = polarity.next();
            l *= g; r *= g; ip[0] = jmax (ip[0], std::abs (l)); ip[1] = jmax (ip[1], std::abs (r)); l *= pol; r *= pol;
            // Microphone
            double x = tone (l, 0), y = tone (r, 1);
            const double hl = lowCut (x, 0), hr = lowCut (y, 1), lm = lowCutMix.next(); x += lm * (hl - x); y += lm * (hr - y);
            if (autoOn) autoGain.measureTone (l, r, x, y);
            const double c = (1 + am * (comp.next() - 1)) * soft (jmax (std::abs (x), std::abs (y)), softAmt.next()); x *= c; y *= c;
            // Reverb and echo run side by side, both fed by the finished mic sound
            double wl = 0, wr = 0; const double k = reverb.process (x, y, wl, wr) * echo.process (x, y, wl, wr), o = outGain.next();
            x = (x * k + wl) * o; y = (y * k + wr) * o;
            if (! stOut) x = y = .5 * (x + y);
            if (! (std::isfinite (x) && std::isfinite (y))) { x = y = 0; bad = true; }
            limiter.process (x, y); minGain = jmin (minGain, limiter.lastGain);
            L[i] = (float) x; if (R) R[i] = (float) (stOut ? y : 0.0); op[0] = jmax (op[0], std::abs (x)); op[1] = jmax (op[1], std::abs (y));
        }
    }
    learnedStage = (float) autoGain.stage;
    for (int c = 0; c < 2; ++c) { if (ip[c] > inPeak[c].load()) inPeak[c] = (float) ip[c]; if (op[c] > outPeak[c].load()) outPeak[c] = (float) op[c]; }
    const float lim = (float) -ribbons::gainToDb (minGain); if (lim > limitDb.load()) limitDb = lim;
    if (bad) { reset(); soft.prepare (sampleRate); }
}

void RibbonsProcessor::processBlockBypassed (AudioBuffer<float>& b, MidiBuffer&)
{
    // Keeps the same delay as the active plugin, so bypassing never shifts the track in time.
    const bool stIn = getMainBusNumInputChannels() > 1 && b.getNumChannels() > 1; auto* L = b.getWritePointer (0); auto* R = b.getNumChannels() > 1 ? b.getWritePointer (1) : nullptr;
    if (! ready) return;
    for (int i = 0; i < b.getNumSamples(); ++i)
    {
        double l = L[i], r = stIn ? R[i] : l;
        if (! limiter.zero) { std::swap (l, limiter.dl[0][(size_t) limiter.pos]); std::swap (r, limiter.dl[1][(size_t) limiter.pos]); if (++limiter.pos == limiter.look) limiter.pos = 0; }
        L[i] = (float) l; if (R) R[i] = (float) r;
    }
}

void RibbonsProcessor::setParam (const String& id, float v)
{
    if (auto* q = state.getParameter (id)) { q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 (v)); q->endChangeGesture(); } else jassertfalse;
}
void RibbonsProcessor::loadPreset (int i)
{
    const auto& all = ribbons::presets(); i = jlimit (0, (int) all.size() - 1, i);
    for (auto& base : ribbons::neutral()) { float v = base.second; for (auto& o : all[(size_t) i].values) if (String (o.first) == base.first) v = o.second; setParam (base.first, v); }
    preset = i; reverbPreset = -1;
}
void RibbonsProcessor::loadReverbPreset (int i)
{
    const auto& all = ribbons::reverbPresets(); i = jlimit (0, (int) all.size() - 1, i);
    for (auto& v : all[(size_t) i].values) setParam (v.first, v.second);
    setParam ("rvOn", 1); reverbPreset = i;
}
void RibbonsProcessor::getStateInformation (MemoryBlock& mb)
{
    auto s = state.copyState(); s.setProperty ("preset", preset.load(), nullptr); s.setProperty ("reverbPreset", reverbPreset.load(), nullptr);
    s.setProperty ("stage", learnedStage.load(), nullptr); s.setProperty ("uiWidth", uiWidth, nullptr);
    if (auto xml = s.createXml()) copyXmlToBinary (*xml, mb);
}
void RibbonsProcessor::setStateInformation (const void* d, int n)
{
    auto xml = getXmlFromBinary (d, n); if (xml == nullptr || ! xml->hasTagName (state.state.getType())) return;
    auto s = ValueTree::fromXml (*xml);
    preset = jlimit (0, (int) ribbons::presets().size() - 1, (int) s.getProperty ("preset", 0)); reverbPreset = jlimit (-1, (int) ribbons::reverbPresets().size() - 1, (int) s.getProperty ("reverbPreset", -1));
    const float st = (float) s.getProperty ("stage", 1.0f); learnedStage = std::isfinite (st) ? jlimit (.2f, 8.0f, st) : 1.0f; restoredStage = learnedStage.load(); uiWidth = jlimit (760, 2560, (int) s.getProperty ("uiWidth", 1120));
    state.replaceState (s);
}
AudioProcessorEditor* RibbonsProcessor::createEditor() { return new RibbonsEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RibbonsProcessor(); }
