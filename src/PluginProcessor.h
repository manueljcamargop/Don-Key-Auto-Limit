#pragma once

#include "dsp/AutoLimiterEngine.h"
#include <juce_audio_processors/juce_audio_processors.h>

namespace donkey {

namespace ParamIDs {
inline constexpr const char* inputDrive  = "inputDrive";
inline constexpr const char* ceiling     = "ceiling";
inline constexpr const char* releaseMs   = "releaseMs";
inline constexpr const char* character   = "character";
inline constexpr const char* outputTrim  = "outputTrim";
inline constexpr const char* autoRelease = "autoRelease";
inline constexpr const char* truePeak    = "truePeak";
inline constexpr const char* unityMatch  = "unityMatch";
} // namespace ParamIDs

class DonKeyAutoLimitProcessor : public juce::AudioProcessor {
public:
    DonKeyAutoLimitProcessor();
    ~DonKeyAutoLimitProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Don - Key Auto Limit"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.01; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() { return apvts; }
    LimiterParams readParams() const;
    LimiterTelemetry getTelemetry() const { return engine.getTelemetry(); }
    std::array<TraceSample, AutoLimiterEngine::kTraceSize> getTraceHistory() const {
        return engine.getTraceHistory();
    }

    void applyPreset(int index);

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    juce::AudioProcessorValueTreeState apvts;
    AutoLimiterEngine engine;
    int currentProgram = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DonKeyAutoLimitProcessor)
};

} // namespace donkey
