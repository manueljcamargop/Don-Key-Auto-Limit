#pragma once

#include <array>
#include <vector>

namespace donkey {

struct LimiterParams {
    float inputDriveDb = 0.0f;   // 0.0 .. +24.0 dB
    float ceilingDb = -1.0f;     // -12.0 .. 0.0 dBFS
    float releaseMs = 120.0f;    // 10.0 .. 800.0 ms (manual mode)
    float character = 0.15f;     // 0.0 .. 1.0 (soft saturation warmth)
    float outputTrimDb = 0.0f;   // -12.0 .. +6.0 dB
    bool autoRelease = true;     // Intelligent dual-stage program-dependent release
    bool truePeak = true;        // Inter-sample peak estimation
    bool unityMatch = false;     // Pedagogical equal-loudness A/B gain compensation
};

struct LimiterTelemetry {
    float inputPeakDb = -60.0f;
    float outputPeakDb = -60.0f;
    float gainReductionDb = 0.0f;    // <= 0.0 dB
    float crestFactorDb = 0.0f;      // Peak - RMS dynamic range
    float approxLufs = -60.0f;       // Short-term loudness estimate
};

struct TraceSample {
    float inEnv = 0.0f;
    float outEnv = 0.0f;
    float grDb = 0.0f;
};

class AutoLimiterEngine {
public:
    static constexpr int kTraceSize = 180;

    void prepare(double sampleRate, int maxBlockSize);
    void reset();

    void processBlock(float* left, float* right, int numSamples, const LimiterParams& params);
    LimiterTelemetry getTelemetry() const { return telemetry; }
    std::array<TraceSample, kTraceSize> getTraceHistory() const;

private:
    double sr = 48000.0;

    // 2.5 ms lookahead circular buffer
    std::vector<float> lookL, lookR;
    int lookSize = 128;
    int lookWriteIdx = 0;

    // Peak & Auto-Release envelopes
    float fastEnv = 0.0f;
    float slowEnv = 0.0f;
    float currentGain = 1.0f;

    // Inter-sample true-peak history
    float prevL1 = 0.0f, prevL2 = 0.0f;
    float prevR1 = 0.0f, prevR2 = 0.0f;

    // Metering & RMS
    float rmsAccum = 0.0f;
    float peakHoldIn = 0.0f;
    float peakHoldOut = 0.0f;
    float peakHoldGrDb = 0.0f;
    LimiterTelemetry telemetry;

    // Scrolling UI trace
    std::array<TraceSample, kTraceSize> trace{};
    int traceIdx = 0;
    int traceDecimCounter = 0;
    int traceDecimFactor = 256;
    float blockMaxIn = 0.0f;
    float blockMaxOut = 0.0f;
    float blockMinGrDb = 0.0f;
};

} // namespace donkey
