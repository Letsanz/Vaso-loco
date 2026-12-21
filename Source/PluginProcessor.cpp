#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

namespace
{
    constexpr float kTwoPi = MathConstants<float>::twoPi;
    const float kLoMidHz[3] = { 500.f, 1000.f, 250.f };    // orden de la palanca: arriba, centro, abajo
    const float kHiMidHz[3] = { 1500.f, 3000.f, 750.f };
    const float kEqHz[9]    = { 40.f, 80.f, 160.f, 315.f, 630.f, 1250.f, 2500.f, 5000.f, 10000.f };
    inline float dbToGain (float d) { return Decibels::decibelsToGain (d); }
}

//==============================================================================
AudioProcessorValueTreeState::ParameterLayout VasoLocoProcessor::createLayout()
{
    using PID = ParameterID;
    AudioProcessorValueTreeState::ParameterLayout L;

    auto k10 = [&L] (const char* id, const char* name, float def)
    {
        L.add (std::make_unique<AudioParameterFloat> (PID { id, 1 }, name,
            NormalisableRange<float> (0.f, 10.f, 0.01f), def,
            AudioParameterFloatAttributes()
                .withStringFromValueFunction ([] (float v, int) { return String (v, 1); })
                .withValueFromStringFunction ([] (const String& s) { return s.getFloatValue(); })));
    };
    auto dbP = [&L] (const char* id, const char* name, float lo, float hi, float def)
    {
        L.add (std::make_unique<AudioParameterFloat> (PID { id, 1 }, name,
            NormalisableRange<float> (lo, hi, 0.1f), def,
            AudioParameterFloatAttributes()
                .withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " dB"; })
                .withValueFromStringFunction ([] (const String& s) { return s.getFloatValue(); })));
    };
    auto hzP = [&L] (const char* id, const char* name, float lo, float hi, float def)
    {
        NormalisableRange<float> r (lo, hi, 1.f);
        r.setSkewForCentre (std::sqrt (lo * hi));
        L.add (std::make_unique<AudioParameterFloat> (PID { id, 1 }, name, r, def,
            AudioParameterFloatAttributes()
                .withStringFromValueFunction ([] (float v, int)
                    { return v >= 1000.f ? String (v / 1000.f, 1) + " kHz" : String ((int) v) + " Hz"; })
                .withValueFromStringFunction ([] (const String& s)
                    { auto f = s.getFloatValue(); return s.containsIgnoreCase ("k") ? f * 1000.f : f; })));
    };
    auto boolP = [&L] (const char* id, const char* name, bool def)
    {
        L.add (std::make_unique<AudioParameterBool> (PID { id, 1 }, name, def));
    };
    auto choiceP = [&L] (const char* id, const char* name, StringArray items, int def)
    {
        L.add (std::make_unique<AudioParameterChoice> (PID { id, 1 }, name, items, def));
    };

    // --- globales ---
    dbP ("input", "Input", -24.f, 24.f, 0.f);
    L.add (std::make_unique<AudioParameterFloat> (PID { "gate", 1 }, "Gate",
        NormalisableRange<float> (-90.f, -30.f, 0.1f), -90.f,
        AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float v, int) { return v <= -89.f ? String ("Off") : String (v, 1) + " dB"; })
            .withValueFromStringFunction ([] (const String& s) { return s.containsIgnoreCase ("off") ? -90.f : s.getFloatValue(); })));
    dbP ("output", "Output", -24.f, 12.f, 0.f);
    L.add (std::make_unique<AudioParameterInt> (PID { "transpose", 1 }, "Transpose", -12, 12, 0,
        AudioParameterIntAttributes()
            .withStringFromValueFunction ([] (int v, int) { return (v > 0 ? "+" : "") + String (v) + " st"; })
            .withValueFromStringFunction ([] (const String& s) { return s.getIntValue(); })));
    boolP ("glock", "Global Lock", false);
    boolP ("bypass", "Bypass", false);

    // --- preamp ---
    choiceP ("mode", "Preamp", { "B7K Ultra", "Vintage Ultra" }, 0);
    boolP ("dist", "Distortion", true);
    k10 ("drive",  "Drive",  5.f);
    k10 ("level",  "Level",  5.f);
    k10 ("blend",  "Blend",  7.f);
    k10 ("master", "Master", 5.f);
    choiceP ("attack", "Attack", { "Low", "Mid", "High" }, 1);
    choiceP ("grunt",  "Grunt",  { "Low", "Mid", "High" }, 1);
    k10 ("bass",   "Bass",     5.f);
    k10 ("lomid",  "Lo Mids",  5.f);
    k10 ("himid",  "Hi Mids",  5.f);
    k10 ("treble", "Treble",   5.f);
    choiceP ("lomidf", "Lo Mids Freq", { "500 Hz", "1 kHz", "250 Hz" }, 1);
    choiceP ("himidf", "Hi Mids Freq", { "1.5 kHz", "3 kHz", "750 Hz" }, 1);

    // --- pre efectos ---
    boolP ("comp_on", "Compressor", false);
    k10 ("comp_sus", "Comp Sustain", 5.f);
    k10 ("comp_lvl", "Comp Level", 5.f);
    k10 ("comp_blend", "Comp Blend", 10.f);
    boolP ("wah_on", "Auto-Wah", false);
    k10 ("wah_sens", "Wah Sens", 5.f);
    k10 ("wah_atk", "Wah Attack", 3.f);
    k10 ("wah_rel", "Wah Release", 5.f);
    k10 ("wah_mix", "Wah Mix", 10.f);
    boolP ("oct_on", "Octaver", false);
    k10 ("oct_1", "Oct 1", 5.f);
    k10 ("oct_2", "Oct 2", 0.f);
    k10 ("oct_dry", "Oct Dry", 8.f);
    boolP ("fuzz_on", "Fuzz", false);
    k10 ("fuzz_sus", "Fuzz Sustain", 5.f);
    k10 ("fuzz_tone", "Fuzz Tone", 5.f);
    k10 ("fuzz_lvl", "Fuzz Level", 5.f);
    k10 ("fuzz_blend", "Fuzz Blend", 10.f);

    // --- cabina ---
    boolP ("cab_on", "Cab", true);
    choiceP ("cab_model", "Cab Model", { "DG 2x10", "DG 8x10" }, 0);
    k10 ("cab_mic", "Mic Position", 5.f);
    k10 ("cab_tweeter", "Tweeter", 0.f);
    k10 ("cab_sub", "Sub Kick", 0.f);
    boolP ("cab_reflex", "Bass Reflex", false);

    // --- EQ gráfico ---
    boolP ("eq_on", "EQ", true);
    for (int i = 0; i < 9; ++i)
    {
        static String ids[9], names[9];
        ids[i] = "eq" + String (i + 1);
        names[i] = "EQ " + String ((int) kEqHz[i]) + " Hz";
        dbP (ids[i].toRawUTF8(), names[i].toRawUTF8(), -12.f, 12.f, 0.f);
    }
    hzP ("eq_hpf", "High Pass", 20.f, 500.f, 20.f);
    hzP ("eq_lpf", "Low Pass", 1000.f, 20000.f, 20000.f);

    // --- post efectos ---
    boolP ("ch_on", "Chorus", false);
    k10 ("ch_rate", "Chorus Rate", 3.f);
    k10 ("ch_depth", "Chorus Depth", 4.f);
    k10 ("ch_mix", "Chorus Mix", 5.f);
    boolP ("dl_on", "Delay", false);
    L.add (std::make_unique<AudioParameterFloat> (PID { "dl_time", 1 }, "Delay Time",
        [] { NormalisableRange<float> r (20.f, 1000.f, 1.f); r.setSkewForCentre (250.f); return r; }(), 350.f,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String ((int) v) + " ms"; })));
    k10 ("dl_fb", "Delay Feedback", 3.f);
    k10 ("dl_mix", "Delay Mix", 3.f);
    k10 ("dl_tone", "Delay Tone", 6.f);
    boolP ("dl_pp", "Ping-Pong", false);

    return L;
}

VasoLocoProcessor::VasoLocoProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  AudioChannelSet::stereo(), true)
                        .withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "VASOLOCO", createLayout())
{
    cache.fill (1.0e9f);
}

bool VasoLocoProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    if (in != out) return false;
    return out == AudioChannelSet::mono() || out == AudioChannelSet::stereo();
}

bool VasoLocoProcessor::chg (int slot, float v)
{
    if (std::abs (cache[(size_t) slot] - v) > 1.0e-6f) { cache[(size_t) slot] = v; return true; }
    return false;
}

//==============================================================================
void VasoLocoProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    maxBlock = samplesPerBlock;
    const auto numCh = (uint32) jmax (1, getTotalNumOutputChannels());
    dsp::ProcessSpec spec { sr, (uint32) maxBlock, numCh };

    os = std::make_unique<dsp::Oversampling<float>> (
        numCh, 2, dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
    os->initProcessing ((size_t) maxBlock);
    const int latency = roundToInt (os->getLatencyInSamples());
    setLatencySamples (latency);

    for (auto* d : { &dryDelay, &cleanDelay })
    {
        d->prepare (spec);
        d->setMaximumDelayInSamples (4096);
        d->setDelay ((float) latency);
    }
    for (auto* b : { &bypassBuf, &cleanBuf, &chorusBuf })
        b->setSize ((int) numCh, maxBlock);

    for (auto* g : { &inGain, &lvGain, &masterGain, &outGain })
    {
        g->prepare (spec);
        g->setRampDurationSeconds (0.03);
    }

    for (auto* f : { &preHP, &gruntShelf, &attackShelf, &prePeak, &dcHP, &vintLP, &bassSh, &loMidPk, &hiMidPk,
                     &trebleSh, &eqHP, &eqLP })
    { f->prepare (spec); f->reset(); }
    for (auto& f : cab)    { f.prepare (spec); f.reset(); }
    for (auto& f : eqBand) { f.prepare (spec); f.reset(); }

    *dcHP.state = *dsp::IIR::Coefficients<float>::makeHighPass (sr, 25.0f, 0.707f);

    wahFilter.prepare (spec);
    wahFilter.setType (dsp::StateVariableTPTFilterType::bandpass);
    wahFilter.setResonance (3.0f);
    wahFilter.reset();

    chorus.prepare (spec);
    chorus.setCentreDelay (8.0f);
    chorus.setFeedback (0.0f);
    chorus.reset();

    const int dsize = (int) (sr * 1.2) + 8;
    for (auto& b : delayBuf) b.assign ((size_t) dsize, 0.f);
    delayWrite = 0;
    delayDamp[0] = delayDamp[1] = 0.f;
    const int pitchSize = 2 * (int) (sr * 0.08) + 8;
    for (auto& b : pitchBuf) b.assign ((size_t) pitchSize, 0.f);
    pitchWrite = 0; pitchPhase = 0.f;
    delayTimeSm.reset (sr, 0.05);
    delayTimeSm.setCurrentAndTargetValue ((float) (0.35 * sr));

    driveSm.reset (sr, 0.03);   driveSm.setCurrentAndTargetValue (1.f);
    blendSm.reset (sr, 0.03);   blendSm.setCurrentAndTargetValue (1.f);
    bypassSm.reset (sr, 0.03);  bypassSm.setCurrentAndTargetValue (On ("bypass") ? 1.f : 0.f);

    gateEnv = 0.f; gateGain = 1.f; compGainDb = 0.f; wahEnv = 0.f;
    octLP = octEnv = 0.f; octF1 = octF2 = 1.f; octState = 0;
    oct1a = oct1b = oct2a = oct2b = 0.f;
    fuzzLP[0] = fuzzLP[1] = 0.f; lowLP[0] = lowLP[1] = 0.f;
    cache.fill (1.0e9f);
}

//==============================================================================
void VasoLocoProcessor::updateFilters()
{
    using C = dsp::IIR::Coefficients<float>;
    const float nyq = 0.45f * (float) sr;
    auto lim = [nyq] (float f) { return jmin (f, nyq); };

    // --- entrada del preamp ---
    const int grunt = (int) P ("grunt"), attack = (int) P ("attack"), mode = (int) P ("mode");
    if (chg (0, (float) grunt))
    {
        const float hp[3] = { 160.f, 70.f, 30.f }, sh[3] = { 0.f, 0.f, 4.f };
        *preHP.state      = *C::makeHighPass (sr, hp[grunt], 0.707f);
        *gruntShelf.state = *C::makeLowShelf (sr, 110.f, 0.7f, dbToGain (sh[grunt]));
    }
    if (chg (1, (float) attack))
    {
        const float g[3] = { -8.f, 0.f, 6.f };
        *attackShelf.state = *C::makeHighShelf (sr, lim (1800.f), 0.7f, dbToGain (g[attack]));
    }
    if (chg (2, (float) mode))
    {
        *prePeak.state = *C::makePeakFilter (sr, 800.f, 1.0f, dbToGain (mode == 0 ? 4.f : 0.f));
        *vintLP.state  = mode == 0 ? *C::makeLowPass (sr, lim (14000.f), 0.7f)
                                   : *C::makeLowPass (sr, lim (5200.f), 0.6f);
    }

    // --- 4 bandas ---
    const float bass = P ("bass"), tre = P ("treble"), lm = P ("lomid"), hm = P ("himid");
    const int lmf = jlimit (0, 2, (int) P ("lomidf")), hmf = jlimit (0, 2, (int) P ("himidf"));
    auto dB = [] (float v) { return dbToGain ((v - 5.f) * 2.4f); };
    if (chg (3, bass)) *bassSh.state   = *C::makeLowShelf  (sr, 90.f, 0.7f, dB (bass));
    if (chg (8, tre))  *trebleSh.state = *C::makeHighShelf (sr, lim (4500.f), 0.7f, dB (tre));
    { const bool a = chg (4, lm), b = chg (5, (float) lmf);
      if (a || b) *loMidPk.state = *C::makePeakFilter (sr, kLoMidHz[lmf], 0.9f, dB (lm)); }
    { const bool a = chg (6, hm), b = chg (7, (float) hmf);
      if (a || b) *hiMidPk.state = *C::makePeakFilter (sr, lim (kHiMidHz[hmf]), 0.9f, dB (hm)); }

    // --- cabina ---
    const int model = (int) P ("cab_model");
    const float mic = P ("cab_mic"), tw = P ("cab_tweeter"), sub = P ("cab_sub");
    const bool refl = On ("cab_reflex");
    bool cabChanged = chg (9, (float) model);
    cabChanged |= chg (10, mic); cabChanged |= chg (11, tw); cabChanged |= chg (12, sub);
    cabChanged |= chg (13, refl ? 1.f : 0.f);
    if (cabChanged)
    {
        const float m = mic / 10.f, t = tw / 10.f, s = sub / 10.f;
        float hp, bodyF, bodyG, scoopF, scoopG, presF, presG, lpBase;
        if (model == 0) { hp = 55.f; bodyF = 100.f; bodyG = 2.0f; scoopF = 450.f; scoopG = -3.0f; presF = 2400.f; presG = 2.5f; lpBase = 5600.f; }
        else            { hp = 38.f; bodyF = 110.f; bodyG = 3.5f; scoopF = 600.f; scoopG = -3.5f; presF = 1800.f; presG = 1.5f; lpBase = 4200.f; }
        const float lp = lpBase * (1.3f - 0.65f * m) * (1.f + t * 1.2f);

        *cab[0].state = *C::makeHighPass  (sr, hp, 0.8f);
        *cab[1].state = (model == 0) ? *C::makePeakFilter (sr, bodyF, 1.0f, dbToGain (bodyG))
                                     : *C::makeLowShelf   (sr, bodyF, 0.7f, dbToGain (bodyG));
        *cab[2].state = *C::makePeakFilter (sr, scoopF, 0.9f, dbToGain (scoopG));
        *cab[3].state = *C::makePeakFilter (sr, presF, 1.0f, dbToGain (presG));
        *cab[4].state = *C::makeLowPass   (sr, lim (lp), 0.75f);
        *cab[5].state = *C::makePeakFilter (sr, 3500.f, 0.9f, dbToGain (t * 6.f));
        *cab[6].state = *C::makeHighShelf (sr, lim (7000.f), 0.7f, dbToGain (t * 9.f));
        *cab[7].state = *C::makeLowShelf  (sr, 65.f, 0.7f, dbToGain (s * 9.f));
        *cab[8].state = *C::makePeakFilter (sr, 48.f, 2.5f, dbToGain ((refl && model == 1) ? 5.f : 0.f));
    }

    // --- EQ gráfico ---
    for (int i = 0; i < 9; ++i)
    {
        const float g = P (("eq" + String (i + 1)).toRawUTF8());
        if (chg (20 + i, g))
            *eqBand[i].state = *C::makePeakFilter (sr, lim (kEqHz[(size_t) i]), 1.4f, dbToGain (g));
    }
    const float hpf = P ("eq_hpf"), lpf = P ("eq_lpf");
    if (chg (30, hpf)) *eqHP.state = *C::makeHighPass (sr, hpf, 0.707f);
    if (chg (31, lpf)) *eqLP.state = *C::makeLowPass  (sr, lim (lpf), 0.707f);
}

//==============================================================================
void VasoLocoProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer&)
{
    ScopedNoDenormals noDenormals;

    const int numCh = buffer.getNumChannels();
    const int n = buffer.getNumSamples();
    for (int c = getTotalNumInputChannels(); c < getTotalNumOutputChannels(); ++c)
        buffer.clear (c, 0, n);
    if (n == 0) return;

    if (n > bypassBuf.getNumSamples() || numCh > bypassBuf.getNumChannels())
        for (auto* b : { &bypassBuf, &cleanBuf, &chorusBuf })
            b->setSize (jmax (numCh, b->getNumChannels()), n, false, false, true);

    auto ctx = [] (dsp::AudioBlock<float>& b) { return dsp::ProcessContextReplacing<float> (b); };
    auto run = [&] (Filter& f, dsp::AudioBlock<float>& b) { f.process (ctx (b)); };

    dsp::AudioBlock<float> block (buffer);

    // 0) copia para bypass (compensada en latencia)
    for (int c = 0; c < numCh; ++c) bypassBuf.copyFrom (c, 0, buffer, c, 0, n);
    {
        dsp::AudioBlock<float> bb (bypassBuf);
        auto v = bb.getSubBlock (0, (size_t) n).getSubsetChannelBlock (0, (size_t) numCh);
        dryDelay.process (ctx (v));
    }

    updateFilters();

    // 1) entrada + gate
    inGain.setGainDecibels (P ("input"));
    inGain.process (ctx (block));

    const float gateDb = P ("gate");
    const float gateThr = gateDb <= -89.f ? 0.f : dbToGain (gateDb);
    {
        const float atk = std::exp (-1.f / (0.001f * (float) sr));
        const float rel = std::exp (-1.f / (0.080f * (float) sr));
        const float gSm = std::exp (-1.f / (0.005f * (float) sr));
        for (int i = 0; i < n; ++i)
        {
            float peak = 0.f;
            for (int c = 0; c < numCh; ++c) peak = jmax (peak, std::abs (buffer.getReadPointer (c)[i]));
            gateEnv = peak > gateEnv ? atk * gateEnv + (1.f - atk) * peak : rel * gateEnv + (1.f - rel) * peak;
            const float target = (gateThr <= 0.f || gateEnv > gateThr) ? 1.f : 0.f;
            gateGain = gSm * gateGain + (1.f - gSm) * target;
            if (gateThr > 0.f)
                for (int c = 0; c < numCh; ++c) buffer.getWritePointer (c)[i] *= gateGain;
        }
    }

    // 1b) TRANSPOSE (+-12 semitonos): pitch shifter de dos taps con ventana de 80 ms
    {
        const int semi = (int) std::round (P ("transpose"));
        const int psize = (int) pitchBuf[0].size();
        const float W = (float) (sr * 0.08);
        const float ratio = std::pow (2.f, (float) semi / 12.f);
        const float inc = (1.f - ratio) / W;
        for (int i = 0; i < n; ++i)
        {
            for (int c = 0; c < numCh; ++c)
                pitchBuf[c][(size_t) pitchWrite] = buffer.getReadPointer (c)[i];

            if (semi != 0)
            {
                const float p1 = pitchPhase;
                float p2 = pitchPhase + 0.5f; if (p2 >= 1.f) p2 -= 1.f;
                const float w1 = 0.5f - 0.5f * std::cos (kTwoPi * p1);
                const float w2 = 0.5f - 0.5f * std::cos (kTwoPi * p2);
                const float d1 = p1 * W, d2 = p2 * W;
                auto tap = [&] (int c, float d)
                {
                    float rp = (float) pitchWrite - d - 1.f;
                    while (rp < 0.f) rp += (float) psize;
                    const int i0 = (int) rp; const float fr = rp - (float) i0; const int i1 = (i0 + 1) % psize;
                    return pitchBuf[c][(size_t) i0] + (pitchBuf[c][(size_t) i1] - pitchBuf[c][(size_t) i0]) * fr;
                };
                for (int c = 0; c < numCh; ++c)
                    buffer.getWritePointer (c)[i] = tap (c, d1) * w1 + tap (c, d2) * w2;
            }
            pitchPhase += inc;
            pitchPhase -= std::floor (pitchPhase);
            if (++pitchWrite >= psize) pitchWrite = 0;
        }
    }

    // 2) PRE: compresor
    if (On ("comp_on"))
    {
        const float thr = -6.f - P ("comp_sus") * 3.4f;
        const float ratio = 6.f;
        const float makeup = (P ("comp_lvl") - 5.f) * 2.4f + (-thr) * 0.35f;
        const float bl = P ("comp_blend") / 10.f;
        const float atk = std::exp (-1.f / (0.003f * (float) sr)), rel = std::exp (-1.f / (0.12f * (float) sr));
        for (int i = 0; i < n; ++i)
        {
            float peak = 1.0e-6f;
            for (int c = 0; c < numCh; ++c) peak = jmax (peak, std::abs (buffer.getReadPointer (c)[i]));
            const float over = Decibels::gainToDecibels (peak) - thr;
            const float target = over > 0.f ? -over * (1.f - 1.f / ratio) : 0.f;
            const float k = target < compGainDb ? atk : rel;
            compGainDb = k * compGainDb + (1.f - k) * target;
            const float g = dbToGain (compGainDb + makeup);
            for (int c = 0; c < numCh; ++c)
            {
                auto* d = buffer.getWritePointer (c);
                d[i] = d[i] * g * bl + d[i] * (1.f - bl);
            }
        }
    }
    else compGainDb = 0.f;

    // 3) PRE: auto-wah
    if (On ("wah_on"))
    {
        const float sens = P ("wah_sens") / 10.f, mix = P ("wah_mix") / 10.f;
        const float atkT = 0.001f + (P ("wah_atk") / 10.f) * 0.05f;
        const float relT = 0.02f + (P ("wah_rel") / 10.f) * 0.5f;
        const float ea = std::exp (-1.f / (atkT * (float) sr)), er = std::exp (-1.f / (relT * (float) sr));
        for (int i = 0; i < n; ++i)
        {
            float peak = 0.f;
            for (int c = 0; c < numCh; ++c) peak = jmax (peak, std::abs (buffer.getReadPointer (c)[i]));
            wahEnv = peak > wahEnv ? ea * wahEnv + (1.f - ea) * peak : er * wahEnv + (1.f - er) * peak;
            const float e = jlimit (0.f, 1.f, wahEnv * 6.f * (0.3f + sens * 1.7f));
            wahFilter.setCutoffFrequency (jmin (180.f * std::pow (2.f, e * 3.6f), 0.45f * (float) sr));
            for (int c = 0; c < numCh; ++c)
            {
                auto* d = buffer.getWritePointer (c);
                const float x = d[i];
                d[i] = x * (1.f - mix) + wahFilter.processSample (c, x) * mix * 3.f;
            }
        }
    }

    // 4) PRE: octaver (divisor de frecuencia estilo analógico)
    if (On ("oct_on"))
    {
        const float o1 = P ("oct_1") / 10.f, o2 = P ("oct_2") / 10.f, dry = P ("oct_dry") / 10.f;
        const float lpC = 1.f - std::exp (-kTwoPi * 450.f / (float) sr);
        const float s1C = 1.f - std::exp (-kTwoPi * 260.f / (float) sr);
        const float s2C = 1.f - std::exp (-kTwoPi * 140.f / (float) sr);
        const float eA = 1.f - std::exp (-1.f / (0.003f * (float) sr)), eR = 1.f - std::exp (-1.f / (0.08f * (float) sr));
        const float hy = 0.004f;
        for (int i = 0; i < n; ++i)
        {
            float mono = 0.f;
            for (int c = 0; c < numCh; ++c) mono += buffer.getReadPointer (c)[i];
            mono /= (float) numCh;
            octLP += lpC * (mono - octLP);
            if (octState == 0 && octLP > hy)       { octState = 1; octF1 = -octF1; if (octF1 > 0.f) octF2 = -octF2; }
            else if (octState == 1 && octLP < -hy)   octState = 0;
            const float rect = std::abs (octLP);
            octEnv += (rect > octEnv ? eA : eR) * (rect - octEnv);
            const float s1 = octF1 * octEnv * 1.6f, s2 = octF2 * octEnv * 1.6f;
            oct1a += s1C * (s1 - oct1a);  oct1b += s1C * (oct1a - oct1b);
            oct2a += s2C * (s2 - oct2a);  oct2b += s2C * (oct2a - oct2b);
            const float oct = oct1b * o1 * 1.5f + oct2b * o2 * 1.8f;
            for (int c = 0; c < numCh; ++c)
            {
                auto* d = buffer.getWritePointer (c);
                d[i] = d[i] * dry + oct;
            }
        }
    }

    // 5) PREAMP: copia limpia (compensada), filtros de entrada, distorsión x4
    for (int c = 0; c < numCh; ++c) cleanBuf.copyFrom (c, 0, buffer, c, 0, n);
    {
        dsp::AudioBlock<float> cb (cleanBuf);
        auto v = cb.getSubBlock (0, (size_t) n).getSubsetChannelBlock (0, (size_t) numCh);
        cleanDelay.process (ctx (v));
    }

    const bool vintage = (int) P ("mode") == 1;
    const bool fuzzOn = On ("fuzz_on");
    const float drv = P ("drive");
    driveSm.setTargetValue (vintage ? 1.f + drv * drv * 0.22f : 1.f + drv * drv * 0.6f);
    blendSm.setTargetValue (On ("dist") ? P ("blend") / 10.f : 0.f);

    run (preHP, block); run (gruntShelf, block); run (attackShelf, block); run (prePeak, block);

    {
        auto up = os->processSamplesUp (block);
        const int upN = (int) up.getNumSamples();
        const float d0 = driveSm.getCurrentValue();
        const float d1 = driveSm.skip (n);
        const float fsUp = (float) sr * (float) os->getOversamplingFactor();
        const float fzC = 1.f - std::exp (-kTwoPi * 1200.f / fsUp);
        const float fg1 = 1.f + P ("fuzz_sus") * P ("fuzz_sus") * 0.5f;
        const float fTone = P ("fuzz_tone") / 10.f, fBl = P ("fuzz_blend") / 10.f;
        const float fLv = dbToGain ((P ("fuzz_lvl") - 5.f) * 2.4f - 4.f);
        const float bias = 0.18f, biasOff = std::tanh (bias);

        for (size_t c = 0; c < up.getNumChannels(); ++c)
        {
            auto* d = up.getChannelPointer (c);
            const size_t fc = jmin<size_t> (c, 1);
            for (int i = 0; i < upN; ++i)
            {
                float x = d[i];
                if (fuzzOn)
                {
                    float y = std::tanh (x * fg1);
                    y = std::tanh (y * 3.f);
                    fuzzLP[fc] += fzC * (y - fuzzLP[fc]);
                    const float fz = fuzzLP[fc] * (1.f - fTone) + (y - fuzzLP[fc]) * fTone;
                    x = x * (1.f - fBl) + fz * fLv * fBl;
                }
                const float dr = d0 + (d1 - d0) * ((float) i / (float) jmax (1, upN));
                const float xd = x * dr;
                if (! vintage)
                {
                    const float soft = std::tanh (xd + bias) - biasOff;
                    const float hard = jlimit (-1.f, 1.f, xd * 1.4f);
                    const float mx = jlimit (0.f, 1.f, (dr - 1.f) / 60.f);
                    d[i] = 0.55f * ((1.f - 0.45f * mx) * soft + 0.45f * mx * hard);
                }
                else
                {
                    const float soft = std::tanh (xd * 0.8f + 0.25f) - std::tanh (0.25f);
                    const float comp = xd / (1.f + std::abs (xd));
                    d[i] = 0.6f * (0.8f * soft + 0.2f * comp);
                }
            }
        }
        os->processSamplesDown (block);
    }

    run (dcHP, block);
    run (vintLP, block);
    lvGain.setGainDecibels ((P ("level") - 5.f) * 3.f);
    lvGain.process (ctx (block));

    // mezcla limpio/distorsionado
    for (int i = 0; i < n; ++i)
    {
        const float b = blendSm.getNextValue();
        for (int c = 0; c < numCh; ++c)
        {
            auto* w = buffer.getWritePointer (c);
            w[i] = w[i] * b + cleanBuf.getReadPointer (c)[i] * (1.f - b);
        }
    }

    // 6) EQ de 4 bandas + master
    run (bassSh, block); run (loMidPk, block); run (hiMidPk, block); run (trebleSh, block);
    masterGain.setGainDecibels ((P ("master") - 5.f) * 3.f);
    masterGain.process (ctx (block));

    // 7) cabina
    if (On ("cab_on"))
        for (auto& f : cab) run (f, block);

    // 8) EQ gráfico + filtros
    if (On ("eq_on"))
    {
        for (auto& f : eqBand) run (f, block);
        if (P ("eq_hpf") > 21.f)    run (eqHP, block);
        if (P ("eq_lpf") < 19900.f) run (eqLP, block);
    }

    // 9) POST: chorus (solo agudos, graves centrados)
    if (On ("ch_on"))
    {
        const float lpc = 1.f - std::exp (-kTwoPi * 200.f / (float) sr);
        for (int c = 0; c < numCh; ++c)
        {
            auto* d = buffer.getWritePointer (c);
            auto* h = chorusBuf.getWritePointer (c);
            const size_t k = jmin<size_t> ((size_t) c, 1);
            for (int i = 0; i < n; ++i)
            {
                lowLP[k] += lpc * (d[i] - lowLP[k]);
                h[i] = d[i] - lowLP[k];
                d[i] = lowLP[k];
            }
        }
        chorus.setRate (0.1f + P ("ch_rate") / 10.f * 4.f);
        chorus.setDepth (P ("ch_depth") / 10.f);
        chorus.setMix (P ("ch_mix") / 10.f);
        dsp::AudioBlock<float> cbk (chorusBuf);
        auto v = cbk.getSubBlock (0, (size_t) n).getSubsetChannelBlock (0, (size_t) numCh);
        chorus.process (ctx (v));
        for (int c = 0; c < numCh; ++c)
            FloatVectorOperations::add (buffer.getWritePointer (c), chorusBuf.getReadPointer (c), n);
    }

    // 10) POST: delay
    if (On ("dl_on"))
    {
        const int size = (int) delayBuf[0].size();
        delayTimeSm.setTargetValue (P ("dl_time") * 0.001f * (float) sr);
        const float fb = P ("dl_fb") / 10.f * 0.85f, mix = P ("dl_mix") / 10.f;
        const float damp = 1.f - std::exp (-kTwoPi * (800.f + P ("dl_tone") / 10.f * 7200.f) / (float) sr);
        const bool pp = On ("dl_pp") && numCh == 2;
        for (int i = 0; i < n; ++i)
        {
            const float dTime = jlimit (1.f, (float) (size - 2), delayTimeSm.getNextValue());
            float rp = (float) delayWrite - dTime;
            if (rp < 0.f) rp += (float) size;
            const int i0 = (int) rp; const float fr = rp - (float) i0; const int i1 = (i0 + 1) % size;
            float dl[2] { 0.f, 0.f };
            for (int c = 0; c < numCh; ++c)
            {
                const float v = delayBuf[c][(size_t) i0] + (delayBuf[c][(size_t) i1] - delayBuf[c][(size_t) i0]) * fr;
                delayDamp[c] += damp * (v - delayDamp[c]);
                dl[c] = delayDamp[c];
            }
            float in[2] { 0.f, 0.f };
            for (int c = 0; c < numCh; ++c) in[c] = buffer.getReadPointer (c)[i];
            if (pp)
            {
                delayBuf[0][(size_t) delayWrite] = (in[0] + in[1]) * 0.5f + dl[1] * fb;
                delayBuf[1][(size_t) delayWrite] = dl[0] * fb;
            }
            else
                for (int c = 0; c < numCh; ++c) delayBuf[c][(size_t) delayWrite] = in[c] + dl[c] * fb;
            for (int c = 0; c < numCh; ++c) buffer.getWritePointer (c)[i] = in[c] + dl[c] * mix;
            if (++delayWrite >= size) delayWrite = 0;
        }
    }
    else
        for (auto& b : delayBuf) std::fill (b.begin(), b.end(), 0.f);

    // 11) salida + bypass
    outGain.setGainDecibels (P ("output"));
    outGain.process (ctx (block));

    bypassSm.setTargetValue (On ("bypass") ? 1.f : 0.f);
    for (int i = 0; i < n; ++i)
    {
        const float b = bypassSm.getNextValue();
        for (int c = 0; c < numCh; ++c)
        {
            auto* w = buffer.getWritePointer (c);
            w[i] = w[i] * (1.f - b) + bypassBuf.getReadPointer (c)[i] * b;
        }
    }
}

//==============================================================================
void VasoLocoProcessor::applyPreset (int index)
{
    const auto& presets = VL::getPresets();
    index = jlimit (0, (int) presets.size() - 1, index);
    currentProgram = index;
    const bool lock = On ("glock");

    auto isGlobal = [] (const String& id) { return id == "input" || id == "gate" || id == "output" || id == "transpose"; };

    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<RangedAudioParameter*> (p))
        {
            const String id = rp->paramID;
            if (id == "bypass" || id == "glock" || (lock && isGlobal (id))) continue;
            rp->setValueNotifyingHost (rp->getDefaultValue());
        }

    for (auto& kv : presets[(size_t) index].values)
        if (auto* rp = apvts.getParameter (kv.first))
        {
            if (lock && isGlobal (kv.first)) continue;
            rp->setValueNotifyingHost (rp->convertTo0to1 (kv.second));
        }
}

void VasoLocoProcessor::setCurrentProgram (int index)
{
    index = jlimit (0, getNumPrograms() - 1, index);
    if (index == currentProgram) return;   // evita que el host pise el estado guardado
    applyPreset (index);
}

const String VasoLocoProcessor::getProgramName (int index)
{
    const auto& p = VL::getPresets();
    return (index >= 0 && index < (int) p.size()) ? p[(size_t) index].name : String();
}

void VasoLocoProcessor::getStateInformation (MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void VasoLocoProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = ValueTree::fromXml (*xml);
            currentProgram = jlimit (0, getNumPrograms() - 1, (int) tree.getProperty ("program", 0));
            apvts.replaceState (tree);
        }
}

AudioProcessorEditor* VasoLocoProcessor::createEditor() { return new VasoLocoEditor (*this); }

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VasoLocoProcessor(); }
