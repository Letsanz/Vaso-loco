#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

namespace VL
{
    struct KnobDef { const char* id; const char* name; float def; };

    // Orden fijo de las perillas (0..10)
    static constexpr int kNumKnobs = 10;
    static const KnobDef kKnobs[kNumKnobs] = {
        { "input",    "Input",    5.0f },
        { "gate",     "Gate",     0.0f },
        { "gain",     "Gain",     5.0f },
        { "bass",     "Bass",     5.0f },
        { "mid",      "Mids",     5.0f },
        { "treble",   "Treble",   5.0f },
        { "presence", "Presence", 3.0f },
        { "blend",    "Blend",   10.0f },
        { "level",    "Level",    5.0f },
        { "output",   "Output",   5.0f }
    };

    struct Preset { const char* name; float v[kNumKnobs]; bool cab; };
    static constexpr int kNumPresets = 8;
    extern const Preset kPresets[kNumPresets];
}

class VasoLocoProcessor : public juce::AudioProcessor
{
public:
    VasoLocoProcessor();
    ~VasoLocoProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Vaso Loco"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return VL::kNumPresets; }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    using Filter = juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>,
                                                  juce::dsp::IIR::Coefficients<float>>;

    void updateToneFilters();

    double sr = 44100.0;
    int maxBlock = 512;
    int currentProgram = 0;

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> dryDelay { 2048 };
    juce::AudioBuffer<float> dryBuffer;

    juce::dsp::Gain<float> inGain, lvGain, outGain;
    Filter preHP, prePeak, dcHP, lowShelf, midPeak, highShelf, presShelf, cabHP, cabLP, cabPeak;

    float lastBass = -1, lastMid = -1, lastTreble = -1, lastPres = -1;
    float gateEnv = 0.0f, gateGain = 1.0f;
    juce::SmoothedValue<float> driveSmoothed, blendSmoothed;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VasoLocoProcessor)
};
