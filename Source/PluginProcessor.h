#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Dsp.h"
#include "Presets.h"

class RibbonsProcessor final : public juce::AudioProcessor, private juce::AsyncUpdater
{
public:
    RibbonsProcessor();
    ~RibbonsProcessor() override;
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;
    using juce::AudioProcessor::processBlockBypassed;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "RIBBONS"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "RIBBONS"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    void loadPreset (int);
    void loadReverbPreset (int);
    void setParam (const juce::String& id, float realValue);
    float value (const char* id) const { return state.getRawParameterValue (id)->load(); }

    juce::AudioProcessorValueTreeState state;
    std::atomic<int> preset { 0 }, reverbPreset { -1 };
    std::atomic<float> inPeak[2] { 0, 0 }, outPeak[2] { 0, 0 }, limitDb { 0 };
    int uiWidth = 1120;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void handleAsyncUpdate() override;
    void readParams (double bpm);
    void snapAll();

    static constexpr int chunk = 16;
    ribbons::Tone tone; ribbons::ToneSettings lastTone; ribbons::AutoGain autoGain; ribbons::SoftTransient soft; ribbons::Limiter limiter; ribbons::Reverb reverb; ribbons::Echo echo;
    ribbons::Filter lowCut; ribbons::Smooth inGain, outGain, polarity, lowCutMix, autoMix, stage, comp, softAmt;
    double sampleRate = 48000; std::atomic<float> learnedStage { 1 }, restoredStage { -1 }; std::atomic<int> latency { 0 }; bool ready = false;
    struct Raw; std::unique_ptr<Raw> p;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RibbonsProcessor)
};
