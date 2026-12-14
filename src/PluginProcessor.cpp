#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace donkey {

namespace {
struct PresetDef {
    const char* name;
    float drive, ceiling, releaseMs, character;
    bool autoRel, truePeak;
};

constexpr PresetDef kPresets[] = {
    {"Streaming Master (-1.0 dBTP)",   4.5f, -1.0f, 120.0f, 0.12f, true,  true},
    {"Club / Electronic Loud",         8.5f, -0.3f,  65.0f, 0.35f, true,  true},
    {"Broadcast Safe (-2.0 dBTP)",     3.0f, -2.0f, 180.0f, 0.05f, true,  true},
    {"Transparent Acoustic",           2.5f, -1.0f, 240.0f, 0.00f, true,  true},
    {"Drum Bus Punch",                 6.0f, -0.5f,  45.0f, 0.45f, false, true},
};
constexpr int kNumPresets = static_cast<int>(sizeof(kPresets) / sizeof(kPresets[0]));
} // namespace

DonKeyAutoLimitProcessor::DonKeyAutoLimitProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout()) {
}

juce::AudioProcessorValueTreeState::ParameterLayout DonKeyAutoLimitProcessor::createParameterLayout() {
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        ParamIDs::inputDrive, "Input Drive",
        juce::NormalisableRange<float>(0.0f, 24.0f, 0.1f), 4.5f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        ParamIDs::ceiling, "Ceiling",
        juce::NormalisableRange<float>(-12.0f, 0.0f, 0.1f), -1.0f,
        juce::AudioParameterFloatAttributes().withLabel("dBFS")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        ParamIDs::releaseMs, "Release",
        juce::NormalisableRange<float>(10.0f, 800.0f, 1.0f, 0.5f), 120.0f,
        juce::AudioParameterFloatAttributes().withLabel("ms")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        ParamIDs::character, "Character",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.12f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        ParamIDs::outputTrim, "Output Trim",
        juce::NormalisableRange<float>(-12.0f, 6.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterBool>(ParamIDs::autoRelease, "Auto Release", true));
    params.push_back(std::make_unique<juce::AudioParameterBool>(ParamIDs::truePeak, "True Peak", true));
    params.push_back(std::make_unique<juce::AudioParameterBool>(ParamIDs::unityMatch, "Unity Match", false));

    return {params.begin(), params.end()};
}

void DonKeyAutoLimitProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
    engine.prepare(sampleRate, samplesPerBlock);
}

void DonKeyAutoLimitProcessor::releaseResources() {
    engine.reset();
}

bool DonKeyAutoLimitProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    const auto& out = layouts.getMainOutputChannelSet();
    const auto& in = layouts.getMainInputChannelSet();
    if (out != juce::AudioChannelSet::stereo())
        return false;
    return in == juce::AudioChannelSet::stereo() || in == juce::AudioChannelSet::mono();
}

LimiterParams DonKeyAutoLimitProcessor::readParams() const {
    LimiterParams p;
    p.inputDriveDb = apvts.getRawParameterValue(ParamIDs::inputDrive)->load();
    p.ceilingDb    = apvts.getRawParameterValue(ParamIDs::ceiling)->load();
    p.releaseMs    = apvts.getRawParameterValue(ParamIDs::releaseMs)->load();
    p.character    = apvts.getRawParameterValue(ParamIDs::character)->load();
    p.outputTrimDb = apvts.getRawParameterValue(ParamIDs::outputTrim)->load();
    p.autoRelease  = apvts.getRawParameterValue(ParamIDs::autoRelease)->load() > 0.5f;
    p.truePeak     = apvts.getRawParameterValue(ParamIDs::truePeak)->load() > 0.5f;
    p.unityMatch   = apvts.getRawParameterValue(ParamIDs::unityMatch)->load() > 0.5f;
    return p;
}

void DonKeyAutoLimitProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    if (numSamples == 0) return;

    if (getTotalNumInputChannels() == 1 && buffer.getNumChannels() >= 2)
        buffer.copyFrom(1, 0, buffer, 0, 0, numSamples);

    if (buffer.getNumChannels() >= 2) {
        engine.processBlock(buffer.getWritePointer(0), buffer.getWritePointer(1), numSamples, readParams());
    }
}

int DonKeyAutoLimitProcessor::getNumPrograms() { return kNumPresets; }
int DonKeyAutoLimitProcessor::getCurrentProgram() { return currentProgram; }

void DonKeyAutoLimitProcessor::setCurrentProgram(int index) {
    applyPreset(index);
}

const juce::String DonKeyAutoLimitProcessor::getProgramName(int index) {
    return (index >= 0 && index < kNumPresets) ? kPresets[index].name : juce::String();
}

void DonKeyAutoLimitProcessor::applyPreset(int index) {
    if (index < 0 || index >= kNumPresets) return;
    currentProgram = index;
    const auto& pr = kPresets[index];

    auto setParam = [this](const char* id, float val) {
        if (auto* p = apvts.getParameter(id))
            p->setValueNotifyingHost(p->convertTo0to1(val));
    };
    setParam(ParamIDs::inputDrive, pr.drive);
    setParam(ParamIDs::ceiling, pr.ceiling);
    setParam(ParamIDs::releaseMs, pr.releaseMs);
    setParam(ParamIDs::character, pr.character);
    setParam(ParamIDs::autoRelease, pr.autoRel ? 1.0f : 0.0f);
    setParam(ParamIDs::truePeak, pr.truePeak ? 1.0f : 0.0f);
}

void DonKeyAutoLimitProcessor::getStateInformation(juce::MemoryBlock& destData) {
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void DonKeyAutoLimitProcessor::setStateInformation(const void* data, int sizeInBytes) {
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml && xml->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessorEditor* DonKeyAutoLimitProcessor::createEditor() {
    return new DonKeyAutoLimitEditor(*this);
}

} // namespace donkey

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new donkey::DonKeyAutoLimitProcessor();
}
