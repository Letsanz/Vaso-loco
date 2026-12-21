#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <utility>
#include <vector>

namespace VL
{
    struct PresetDef
    {
        juce::String name;
        std::vector<std::pair<juce::String, float>> values; // lo no listado vuelve al valor por defecto
    };
    const std::vector<PresetDef>& getPresets();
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
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Vaso Loco"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return (int) VL::getPresets().size(); }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;             // llamado por el host
    void applyPreset (int index);                            // llamado por la interfaz (siempre aplica)
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    using Filter = juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>,
                                                  juce::dsp::IIR::Coefficients<float>>;
    using Delay  = juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None>;

    void updateFilters();
    bool chg (int slot, float v);
    float P (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    bool  On (const char* id) const { return P (id) > 0.5f; }

    double sr = 44100.0;
    int maxBlock = 512;
    int currentProgram = 0;

    std::unique_ptr<juce::dsp::Oversampling<float>> os;
    Delay dryDelay { 4096 }, cleanDelay { 4096 };
    juce::AudioBuffer<float> bypassBuf, cleanBuf, chorusBuf;

    juce::dsp::Gain<float> inGain, lvGain, masterGain, outGain;

    Filter preHP, gruntShelf, attackShelf, prePeak, dcHP, vintLP;
    Filter bassSh, loMidPk, hiMidPk, trebleSh;
    Filter cab[9];
    Filter eqBand[9], eqHP, eqLP;

    juce::dsp::StateVariableTPTFilter<float> wahFilter;
    juce::dsp::Chorus<float> chorus;

    std::array<float, 64> cache {};

    // estados
    float gateEnv = 0.f, gateGain = 1.f;
    float compGainDb = 0.f;
    float wahEnv = 0.f;
    float octLP = 0.f, octEnv = 0.f, octF1 = 1.f, octF2 = 1.f;
    int   octState = 0;
    float oct1a = 0.f, oct1b = 0.f, oct2a = 0.f, oct2b = 0.f;
    float fuzzLP[2] { 0.f, 0.f };
    float lowLP[2] { 0.f, 0.f };
    std::vector<float> pitchBuf[2];
    int pitchWrite = 0;
    float pitchPhase = 0.f;
    std::vector<float> delayBuf[2];
    int delayWrite = 0;
    float delayDamp[2] { 0.f, 0.f };
    juce::SmoothedValue<float> driveSm, blendSm, delayTimeSm, bypassSm;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VasoLocoProcessor)
};
