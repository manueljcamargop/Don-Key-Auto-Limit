#include "PluginEditor.h"
#include <BinaryData.h>

namespace donkey {

DonKeyAutoLimitEditor::DonKeyAutoLimitEditor(DonKeyAutoLimitProcessor& p)
    : AudioProcessorEditor(&p),
      processor(p),
      waveformView(p) {
    setSize(960, 560);

    logoImg = juce::ImageCache::getFromMemory(
        BinaryData::donkeyaudiologo_png, BinaryData::donkeyaudiologo_pngSize);
    chassisBg = juce::ImageCache::getFromMemory(
        BinaryData::studio_chassis_bg_jpg, BinaryData::studio_chassis_bg_jpgSize);

    // Presets
    for (int i = 0; i < processor.getNumPrograms(); ++i)
        presetBox.addItem(processor.getProgramName(i), i + 1);
    presetBox.setSelectedId(1, juce::dontSendNotification);
    presetBox.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xFF12141A));
    presetBox.setColour(juce::ComboBox::textColourId, juce::Colours::white);
    presetBox.setColour(juce::ComboBox::outlineColourId, juce::Colour(0x3338BDF8));
    presetBox.onChange = [this]() {
        int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0) processor.applyPreset(idx);
    };
    addAndMakeVisible(presetBox);

    addAndMakeVisible(waveformView);

    auto& apvts = processor.getAPVTS();
    auto setupToggle = [&](juce::ToggleButton& btn, const char* id,
                           std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>& att,
                           juce::Colour tickCol) {
        btn.setColour(juce::ToggleButton::textColourId, juce::Colours::white);
        btn.setColour(juce::ToggleButton::tickColourId, tickCol);
        btn.setColour(juce::ToggleButton::tickDisabledColourId, juce::Colour(0x44FFFFFF));
        addAndMakeVisible(btn);
        att = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, id, btn);
    };

    setupToggle(btnAutoRel,  ParamIDs::autoRelease, attAutoRel,  juce::Colour(0xFFF97316));
    setupToggle(btnTruePeak, ParamIDs::truePeak,    attTruePeak, juce::Colour(0xFF38BDF8));
    setupToggle(btnUnity,    ParamIDs::unityMatch,  attUnity,    juce::Colour(0xFF38BDF8));

    auto initKnob = [&](KnobUnit& k, const char* id, const juce::String& title,
                        const juce::String& suffix, juce::Colour accent) {
        k.slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        k.slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 72, 18);
        k.slider.setTextValueSuffix(suffix);
        k.slider.setColour(juce::Slider::rotarySliderFillColourId, accent);
        k.slider.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0x28FFFFFF));
        k.slider.setColour(juce::Slider::thumbColourId, juce::Colours::white);
        k.slider.setColour(juce::Slider::textBoxTextColourId, juce::Colours::white);
        k.slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        addAndMakeVisible(k.slider);

        k.label.setText(title, juce::dontSendNotification);
        k.label.setJustificationType(juce::Justification::centred);
        k.label.setFont(juce::FontOptions(11.0f, juce::Font::bold));
        k.label.setColour(juce::Label::textColourId, juce::Colour(0xAAFFFFFF));
        addAndMakeVisible(k.label);

        k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            apvts, id, k.slider);
    };

    initKnob(knobDrive,     ParamIDs::inputDrive, "INPUT DRIVE",  " dB",   juce::Colour(0xFFF97316));
    initKnob(knobCeiling,   ParamIDs::ceiling,    "CEILING",      " dBFS", juce::Colour(0xFFF97316));
    initKnob(knobRelease,   ParamIDs::releaseMs,  "RELEASE",      " ms",   juce::Colour(0xFF38BDF8));
    initKnob(knobCharacter, ParamIDs::character,  "CHARACTER",    "",      juce::Colour(0xFF38BDF8));
    initKnob(knobTrim,      ParamIDs::outputTrim, "OUTPUT TRIM",  " dB",   juce::Colours::white);

    startTimerHz(30);
}

void DonKeyAutoLimitEditor::timerCallback() {
    waveformView.repaint();
    repaint();
}

void DonKeyAutoLimitEditor::paint(juce::Graphics& g) {
    // Base #12141A Studio Charcoal with subtle photorealistic anodized texture
    g.fillAll(juce::Colour(0xFF12141A));
    if (chassisBg.isValid()) {
        g.setOpacity(0.18f);
        g.drawImage(chassisBg, getLocalBounds().toFloat(), juce::RectanglePlacement::stretchToFit);
        g.setOpacity(1.0f);
    }

    // Header area with generous negative space
    auto header = getLocalBounds().removeFromTop(68).toFloat();
    g.setColour(juce::Colour(0xCC12141A));
    g.fillRect(header);
    g.setColour(juce::Colour(0x18FFFFFF));
    g.drawLine(0.0f, 68.0f, static_cast<float>(getWidth()), 68.0f, 1.0f);

    // Official Don - Key Audio flat 2D logo (untouched proportions & colors)
    if (logoImg.isValid()) {
        g.drawImage(logoImg, juce::Rectangle<float>(20.0f, 10.0f, 48.0f, 48.0f),
                    juce::RectanglePlacement::centred);
    }

    g.setFont(juce::FontOptions(19.0f, juce::Font::bold));
    g.setColour(juce::Colours::white);
    g.drawText("DON - KEY AUTO LIMIT", 80, 14, 300, 24, juce::Justification::centredLeft);

    g.setFont(juce::FontOptions(10.5f));
    g.setColour(juce::Colour(0xFF38BDF8));
    g.drawText("D O N  -  K E Y   A U D I O   •   M A S T E R I N G   L I M I T E R",
               80, 38, 420, 16, juce::Justification::centredLeft);

    // Right Telemetry Readout Panel (Input / Output / GR / LUFS / Crest)
    auto tel = processor.getTelemetry();
    auto rightCol = getLocalBounds().withTrimmedTop(82).withTrimmedBottom(146).removeFromRight(230).reduced(10, 4).toFloat();
    g.setColour(juce::Colour(0xE612141A));
    g.fillRoundedRectangle(rightCol, 8.0f);
    g.setColour(juce::Colour(0x22FFFFFF));
    g.drawRoundedRectangle(rightCol, 8.0f, 1.0f);

    auto tArea = rightCol.reduced(14.0f, 12.0f);
    auto drawStat = [&](const juce::String& label, const juce::String& val, juce::Colour col) {
        auto row = tArea.removeFromTop(24.0f).toNearestInt();
        g.setFont(juce::FontOptions(11.0f));
        g.setColour(juce::Colour(0x99FFFFFF));
        g.drawText(label, row, juce::Justification::centredLeft);
        g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
        g.setColour(col);
        g.drawText(val, row, juce::Justification::centredRight);
    };

    drawStat("GAIN REDUCTION", juce::String::formatted("%.1f dB", tel.gainReductionDb), juce::Colour(0xFFF97316));
    drawStat("INPUT PEAK",     juce::String::formatted("%.1f dB", tel.inputPeakDb),     juce::Colours::white);
    drawStat("OUTPUT PEAK",    juce::String::formatted("%.1f dB", tel.outputPeakDb),    juce::Colour(0xFF38BDF8));
    drawStat("SHORT LUFS",     juce::String::formatted("%.1f LUFS", tel.approxLufs),    juce::Colour(0xFF38BDF8));
    drawStat("CREST FACTOR",   juce::String::formatted("%.1f dB", tel.crestFactorDb),   juce::Colours::white);

    // Bottom Strip
    auto bottom = getLocalBounds().removeFromBottom(136).toFloat();
    g.setColour(juce::Colour(0xCC12141A));
    g.fillRect(bottom);
    g.setColour(juce::Colour(0x18FFFFFF));
    g.drawLine(0.0f, bottom.getY(), static_cast<float>(getWidth()), bottom.getY(), 1.0f);
}

void DonKeyAutoLimitEditor::resized() {
    auto area = getLocalBounds();

    // Header
    auto header = area.removeFromTop(68).reduced(20, 18);
    presetBox.setBounds(header.removeFromRight(240));

    // Bottom knobs
    auto bottom = area.removeFromBottom(136).reduced(24, 12);
    int kw = bottom.getWidth() / 5;
    auto placeKnob = [&](KnobUnit& k) {
        auto cell = bottom.removeFromLeft(kw);
        k.label.setBounds(cell.removeFromTop(18));
        k.slider.setBounds(cell.reduced(6, 2));
    };
    placeKnob(knobDrive);
    placeKnob(knobCeiling);
    placeKnob(knobRelease);
    placeKnob(knobCharacter);
    placeKnob(knobTrim);

    // Main stage
    auto stage = area.reduced(16, 10);
    auto rightCol = stage.removeFromRight(230).reduced(10, 4);
    rightCol.removeFromTop(140); // Telemetry stats drawn in paint()
    btnAutoRel.setBounds(rightCol.removeFromTop(26));
    btnTruePeak.setBounds(rightCol.removeFromTop(26));
    btnUnity.setBounds(rightCol.removeFromTop(26));

    waveformView.setBounds(stage);
}

} // namespace donkey
