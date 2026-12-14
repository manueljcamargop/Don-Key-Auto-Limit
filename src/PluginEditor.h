#pragma once

#include "PluginProcessor.h"
#include "ui/WaveformLimiterView.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace donkey {

class DonKeyAutoLimitEditor : public juce::AudioProcessorEditor,
                                private juce::Timer {
public:
    explicit DonKeyAutoLimitEditor(DonKeyAutoLimitProcessor&);
    ~DonKeyAutoLimitEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    DonKeyAutoLimitProcessor& processor;

    juce::Image logoImg;
    juce::Image chassisBg;

    WaveformLimiterView waveformView;
    juce::ComboBox presetBox;

    juce::ToggleButton btnAutoRel{"AUTO RELEASE"};
    juce::ToggleButton btnTruePeak{"TRUE PEAK"};
    juce::ToggleButton btnUnity{"UNITY A/B"};

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attAutoRel, attTruePeak, attUnity;

    struct KnobUnit {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    KnobUnit knobDrive, knobCeiling, knobRelease, knobCharacter, knobTrim;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DonKeyAutoLimitEditor)
};

} // namespace donkey
