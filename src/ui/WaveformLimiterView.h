#pragma once

#include "../PluginProcessor.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>

namespace donkey {

class WaveformLimiterView : public juce::Component {
public:
    explicit WaveformLimiterView(DonKeyAutoLimitProcessor& proc) : processor(proc) {}

    void paint(juce::Graphics& g) override {
        auto bounds = getLocalBounds().toFloat().reduced(4.0f);

        // Minimalist matte dark surface (#12141A)
        g.setColour(juce::Colour(0xE612141A));
        g.fillRoundedRectangle(bounds, 8.0f);
        g.setColour(juce::Colour(0x22FFFFFF));
        g.drawRoundedRectangle(bounds, 8.0f, 1.0f);

        auto area = bounds.reduced(12.0f, 10.0f);
        const float w = area.getWidth();
        const float h = area.getHeight();
        const float x0 = area.getX();
        const float y0 = area.getY();
        const float yBottom = area.getBottom();

        // Subtle technical dB grid (-3, -6, -12, -18 dB)
        g.setFont(juce::FontOptions(10.5f));
        const float dbLines[] = {-3.0f, -6.0f, -12.0f, -18.0f};
        for (float db : dbLines) {
            float norm = juce::jlimit(0.0f, 1.0f, -db / 24.0f);
            float y = y0 + norm * h;
            g.setColour(juce::Colour(0x16FFFFFF));
            g.drawLine(x0, y, x0 + w, y, 1.0f);
            g.setColour(juce::Colour(0x66FFFFFF));
            g.drawText(juce::String(static_cast<int>(db)) + " dB",
                       static_cast<int>(x0 + 4), static_cast<int>(y - 13), 42, 12,
                       juce::Justification::centredLeft);
        }

        auto params = processor.readParams();
        auto trace = processor.getTraceHistory();
        const int n = AutoLimiterEngine::kTraceSize;

        // 1. Output Waveform Trace (#38BDF8 Electric Blue)
        juce::Path outPath;
        outPath.startNewSubPath(x0, yBottom);
        for (int i = 0; i < n; ++i) {
            float px = x0 + (static_cast<float>(i) / (n - 1)) * w;
            float env = juce::jlimit(0.0f, 1.0f, trace[static_cast<size_t>(i)].outEnv);
            float py = yBottom - env * h * 0.92f;
            outPath.lineTo(px, py);
        }
        outPath.lineTo(x0 + w, yBottom);
        outPath.closeSubPath();

        juce::ColourGradient waveGrad(juce::Colour(0x5538BDF8), x0, y0,
                                      juce::Colour(0x0A38BDF8), x0, yBottom, false);
        g.setGradientFill(waveGrad);
        g.fillPath(outPath);

        // 2. Ceiling Line (#F97316 Signal Orange dashed/clean line)
        float ceilLin = std::pow(10.0f, params.ceilingDb * 0.05f);
        float yCeil = yBottom - ceilLin * h * 0.92f;
        g.setColour(juce::Colour(0xCCF97316));
        g.drawLine(x0, yCeil, x0 + w, yCeil, 1.4f);
        g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
        g.drawText(juce::String::formatted("CEILING %.1f dB", params.ceilingDb),
                   static_cast<int>(x0 + w - 115), static_cast<int>(yCeil - 15), 112, 13,
                   juce::Justification::centredRight);

        // 3. Gain Reduction Curve from top down (#F97316 Signal Orange)
        juce::Path grPath;
        grPath.startNewSubPath(x0, y0);
        for (int i = 0; i < n; ++i) {
            float px = x0 + (static_cast<float>(i) / (n - 1)) * w;
            float grNorm = juce::jlimit(0.0f, 1.0f, -trace[static_cast<size_t>(i)].grDb / 24.0f);
            float py = y0 + grNorm * h;
            grPath.lineTo(px, py);
        }
        grPath.lineTo(x0 + w, y0);
        grPath.closeSubPath();

        juce::ColourGradient grGrad(juce::Colour(0x66F97316), x0, y0,
                                    juce::Colour(0x18F97316), x0, yBottom, false);
        g.setGradientFill(grGrad);
        g.fillPath(grPath);

        g.setColour(juce::Colour(0xFFF97316));
        juce::Path grStroke;
        for (int i = 0; i < n; ++i) {
            float px = x0 + (static_cast<float>(i) / (n - 1)) * w;
            float grNorm = juce::jlimit(0.0f, 1.0f, -trace[static_cast<size_t>(i)].grDb / 24.0f);
            float py = y0 + grNorm * h;
            if (i == 0) grStroke.startNewSubPath(px, py);
            else grStroke.lineTo(px, py);
        }
        g.strokePath(grStroke, juce::PathStrokeType(1.8f));
    }

private:
    DonKeyAutoLimitProcessor& processor;
};

} // namespace donkey
