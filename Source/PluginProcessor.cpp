#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace VL
{
    // input gate gain bass mid treble pres blend level output
    const Preset kPresets[kNumPresets] = {
        { "Init",             { 5, 0, 5.0f, 5.0f, 5.0f, 5.0f, 3.0f, 10.0f, 5.0f, 5 }, true  },
        { "Clean Sub",        { 5, 1, 2.0f, 6.5f, 4.0f, 4.0f, 2.0f,  3.0f, 5.0f, 5 }, true  },
        { "Modern Metal",     { 5, 3, 7.5f, 6.5f, 3.5f, 6.5f, 5.0f, 10.0f, 5.0f, 5 }, true  },
        { "Grind Rock",       { 5, 2, 6.0f, 5.5f, 6.0f, 5.0f, 3.5f,  8.0f, 5.0f, 5 }, true  },
        { "Vintage Fuzz",     { 5, 2, 8.5f, 4.5f, 6.5f, 4.0f, 2.0f, 10.0f, 4.5f, 5 }, true  },
        { "Djent Clank",      { 5, 5, 8.0f, 4.0f, 7.5f, 7.5f, 6.0f, 10.0f, 5.0f, 5 }, true  },
        { "Slap Punch",       { 5, 2, 4.0f, 6.5f, 3.0f, 7.0f, 5.0f,  6.0f, 5.0f, 5 }, true  },
        { "DI Raw (sin cab)", { 5, 0, 6.0f, 5.0f, 5.0f, 6.0f, 5.0f,  8.0f, 5.0f, 5 }, false }
    };
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout VasoLocoProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    for (auto& k : VL::kKnobs)
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { k.id, 1 }, k.name,
            juce::NormalisableRange<float> (0.0f, 10.0f, 0.01f), k.def));

    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "cab", 1 }, "Cab", true));

    return layout;
}

VasoLocoProcessor::VasoLocoProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "VASOLOCO", createLayout())
{
}

bool VasoLocoProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in  = l.getMainInputChannelSet();
    const auto out = l.getMainOutputChannelSet();
    if (in != out) return false;
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

//==============================================================================
void VasoLocoProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    maxBlock = samplesPerBlock;
    const auto numCh = (juce::uint32) juce::jmax (1, getTotalNumOutputChannels());

    juce::dsp::ProcessSpec spec { sr, (juce::uint32) maxBlock, numCh };

    oversampling = std::make_unique<juce::dsp::Oversampling<float>> (
        numCh, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false);
    oversampling->initProcessing ((size_t) maxBlock);

    const int latency = juce::roundToInt (oversampling->getLatencyInSamples());
    setLatencySamples (latency);

    dryDelay.prepare (spec);
    dryDelay.setMaximumDelayInSamples (2048);
    dryDelay.setDelay ((float) latency);
    dryBuffer.setSize ((int) numCh, maxBlock);

    for (auto* g : { &inGain, &lvGain, &outGain })
    {
        g->prepare (spec);
        g->setRampDurationSeconds (0.03);
    }

    for (auto* f : { &preHP, &prePeak, &dcHP, &lowShelf, &midPeak, &highShelf, &presShelf, &cabHP, &cabLP, &cabPeak })
    {
        f->prepare (spec);
        f->reset();
    }

    using C = juce::dsp::IIR::Coefficients<float>;
    *preHP.state   = *C::makeHighPass (sr, 40.0f, 0.707f);
    *prePeak.state = *C::makePeakFilter (sr, 800.0f, 1.0f, juce::Decibels::decibelsToGain (5.0f));
    *dcHP.state    = *C::makeHighPass (sr, 25.0f, 0.707f);
    *cabHP.state   = *C::makeHighPass (sr, 55.0f, 0.8f);
    *cabLP.state   = *C::makeLowPass  (sr, juce::jmin (5200.0, sr * 0.45), 0.9f);
    *cabPeak.state = *C::makePeakFilter (sr, 2400.0f, 0.9f, juce::Decibels::decibelsToGain (3.0f));

    lastBass = lastMid = lastTreble = lastPres = -1.0f;
    gateEnv = 0.0f; gateGain = 1.0f;
    driveSmoothed.reset (sr, 0.03);
    blendSmoothed.reset (sr, 0.03);
    driveSmoothed.setCurrentAndTargetValue (1.0f);
    blendSmoothed.setCurrentAndTargetValue (1.0f);
}

void VasoLocoProcessor::updateToneFilters()
{
    using C = juce::dsp::IIR::Coefficients<float>;
    auto val = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };

    const float bass = val ("bass"), mid = val ("mid"), tre = val ("treble"), pres = val ("presence");
    auto dB = [] (float v) { return juce::Decibels::decibelsToGain ((v - 5.0f) * 2.4f); };

    if (bass != lastBass)  { *lowShelf.state  = *C::makeLowShelf  (sr, 100.0f,  0.7f, dB (bass)); lastBass = bass; }
    if (mid != lastMid)    { *midPeak.state   = *C::makePeakFilter(sr, 650.0f,  0.8f, dB (mid));  lastMid = mid; }
    if (tre != lastTreble) { *highShelf.state = *C::makeHighShelf (sr, 3500.0f, 0.7f, dB (tre));  lastTreble = tre; }
    if (pres != lastPres)
    {
        *presShelf.state = *C::makeHighShelf (sr, 6500.0f, 0.7f,
                                              juce::Decibels::decibelsToGain (pres * 0.9f));
        lastPres = pres;
    }
}

//==============================================================================
void VasoLocoProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numCh = buffer.getNumChannels();
    const int n = buffer.getNumSamples();
    for (int c = getTotalNumInputChannels(); c < getTotalNumOutputChannels(); ++c)
        buffer.clear (c, 0, n);

    if (n > dryBuffer.getNumSamples() || numCh > dryBuffer.getNumChannels())
        dryBuffer.setSize (juce::jmax (numCh, dryBuffer.getNumChannels()), n, false, false, true);

    auto val = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };

    // --- parámetros ---
    inGain.setGainDecibels  ((val ("input")  - 5.0f) * 4.8f);   // +-24 dB
    lvGain.setGainDecibels  ((val ("level")  - 5.0f) * 3.0f);   // +-15 dB
    outGain.setGainDecibels ((val ("output") - 5.0f) * 4.8f);   // +-24 dB
    const float g = val ("gain");
    driveSmoothed.setTargetValue (1.0f + g * g * 0.6f);          // 1 .. 61
    blendSmoothed.setTargetValue (val ("blend") / 10.0f);
    const bool cabOn = apvts.getRawParameterValue ("cab")->load() > 0.5f;
    const float gateKnob = val ("gate");
    const float gateThr = gateKnob < 0.01f ? 0.0f
                                           : juce::Decibels::decibelsToGain (-70.0f + gateKnob * 4.0f);
    updateToneFilters();

    juce::dsp::AudioBlock<float> block (buffer);

    // 1) Input
    inGain.process (juce::dsp::ProcessContextReplacing<float> (block));

    // 2) Gate (detector enlazado entre canales)
    const float atk = std::exp (-1.0f / (0.001f * (float) sr));
    const float rel = std::exp (-1.0f / (0.080f * (float) sr));
    const float gSm = std::exp (-1.0f / (0.005f * (float) sr));
    for (int i = 0; i < n; ++i)
    {
        float peak = 0.0f;
        for (int c = 0; c < numCh; ++c)
            peak = juce::jmax (peak, std::abs (buffer.getReadPointer (c)[i]));
        gateEnv = peak > gateEnv ? atk * gateEnv + (1.0f - atk) * peak
                                 : rel * gateEnv + (1.0f - rel) * peak;
        const float target = (gateThr <= 0.0f || gateEnv > gateThr) ? 1.0f : 0.0f;
        gateGain = gSm * gateGain + (1.0f - gSm) * target;
        for (int c = 0; c < numCh; ++c)
            buffer.getWritePointer (c)[i] *= gateGain;
    }

    // 3) Copia seca (compensada en latencia)
    for (int c = 0; c < numCh; ++c)
        dryBuffer.copyFrom (c, 0, buffer, c, 0, n);
    juce::dsp::AudioBlock<float> dryBlock (dryBuffer);
    auto dryView = dryBlock.getSubBlock (0, (size_t) n).getSubsetChannelBlock (0, (size_t) numCh);
    dryDelay.process (juce::dsp::ProcessContextReplacing<float> (dryView));

    // 4) Pre-filtros + distorsión sobremuestreada x4
    preHP.process   (juce::dsp::ProcessContextReplacing<float> (block));
    prePeak.process (juce::dsp::ProcessContextReplacing<float> (block));

    auto up = oversampling->processSamplesUp (block);
    const int upN = (int) up.getNumSamples();
    const float drive0 = driveSmoothed.getCurrentValue();
    const float drive1 = driveSmoothed.skip (n);
    const float bias = 0.18f;
    const float biasOffset = std::tanh (bias);
    for (size_t c = 0; c < up.getNumChannels(); ++c)
    {
        auto* d = up.getChannelPointer (c);
        for (int i = 0; i < upN; ++i)
        {
            const float dr = drive0 + (drive1 - drive0) * ((float) i / (float) juce::jmax (1, upN));
            const float x = d[i] * dr;
            const float soft = std::tanh (x + bias) - biasOffset;                 // asimétrico, armónicos pares
            const float hard = juce::jlimit (-1.0f, 1.0f, x * 1.4f);              // capa agresiva
            const float mix = juce::jlimit (0.0f, 1.0f, (dr - 1.0f) / 60.0f);     // más gain = más "hard"
            d[i] = 0.55f * ((1.0f - 0.45f * mix) * soft + 0.45f * mix * hard);
        }
    }
    oversampling->processSamplesDown (block);

    // 5) Tonos
    dcHP.process      (juce::dsp::ProcessContextReplacing<float> (block));
    lowShelf.process  (juce::dsp::ProcessContextReplacing<float> (block));
    midPeak.process   (juce::dsp::ProcessContextReplacing<float> (block));
    highShelf.process (juce::dsp::ProcessContextReplacing<float> (block));
    presShelf.process (juce::dsp::ProcessContextReplacing<float> (block));

    // 6) Cabinet
    if (cabOn)
    {
        cabHP.process   (juce::dsp::ProcessContextReplacing<float> (block));
        cabPeak.process (juce::dsp::ProcessContextReplacing<float> (block));
        cabLP.process   (juce::dsp::ProcessContextReplacing<float> (block));
    }

    // 7) Blend seco/procesado
    for (int i = 0; i < n; ++i)
    {
        const float b = blendSmoothed.getNextValue();
        for (int c = 0; c < numCh; ++c)
        {
            auto* w = buffer.getWritePointer (c);
            w[i] = w[i] * b + dryBuffer.getReadPointer (c)[i] * (1.0f - b);
        }
    }

    // 8) Level + Output
    lvGain.process  (juce::dsp::ProcessContextReplacing<float> (block));
    outGain.process (juce::dsp::ProcessContextReplacing<float> (block));
}

//==============================================================================
void VasoLocoProcessor::setCurrentProgram (int index)
{
    index = juce::jlimit (0, VL::kNumPresets - 1, index);
    if (index == currentProgram)
        return; // evita que un host pise el estado guardado re-enviando el mismo programa

    currentProgram = index;
    const auto& p = VL::kPresets[index];

    for (int i = 0; i < VL::kNumKnobs; ++i)
        if (auto* prm = apvts.getParameter (VL::kKnobs[i].id))
            prm->setValueNotifyingHost (prm->convertTo0to1 (p.v[i]));

    if (auto* cab = apvts.getParameter ("cab"))
        cab->setValueNotifyingHost (p.cab ? 1.0f : 0.0f);
}

const juce::String VasoLocoProcessor::getProgramName (int index)
{
    if (index < 0 || index >= VL::kNumPresets) return {};
    return VL::kPresets[index].name;
}

void VasoLocoProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void VasoLocoProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentProgram = juce::jlimit (0, VL::kNumPresets - 1, (int) tree.getProperty ("program", 0));
            apvts.replaceState (tree);
        }
}

juce::AudioProcessorEditor* VasoLocoProcessor::createEditor()
{
    return new VasoLocoEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VasoLocoProcessor();
}
