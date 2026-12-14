#include "AutoLimiterEngine.h"

#include <algorithm>
#include <cmath>

namespace donkey {

namespace {
inline float dbToGain(float db) {
    return std::pow(10.0f, db * 0.05f);
}

inline float gainToDb(float g) {
    return 20.0f * std::log10(std::max(1e-6f, g));
}

inline float clampf(float v, float lo, float hi) {
    return std::max(lo, std::min(hi, v));
}

// 4-point inter-sample peak estimation at half-sample offset
inline float estimateTruePeak(float x0, float x1, float x2) {
    float mid = 0.5f * (x0 + x2) * 0.25f + x1 * 0.75f;
    float m2 = -0.125f * x0 + 0.75f * x1 + 0.375f * x2;
    return std::max({std::abs(x1), std::abs(mid), std::abs(m2)});
}
} // namespace

void AutoLimiterEngine::prepare(double sampleRate, int /*maxBlockSize*/) {
    sr = std::max(8000.0, sampleRate);
    // 2.5 ms lookahead
    lookSize = std::max(16, static_cast<int>(std::round(0.0025 * sr)));
    lookL.assign(static_cast<size_t>(lookSize), 0.0f);
    lookR.assign(static_cast<size_t>(lookSize), 0.0f);
    traceDecimFactor = std::max(64, static_cast<int>(sr / 60.0)); // ~60 Hz trace updates
    reset();
}

void AutoLimiterEngine::reset() {
    std::fill(lookL.begin(), lookL.end(), 0.0f);
    std::fill(lookR.begin(), lookR.end(), 0.0f);
    lookWriteIdx = 0;
    fastEnv = 0.0f;
    slowEnv = 0.0f;
    currentGain = 1.0f;
    prevL1 = prevL2 = prevR1 = prevR2 = 0.0f;
    rmsAccum = 0.0f;
    peakHoldIn = 0.0f;
    peakHoldOut = 0.0f;
    peakHoldGrDb = 0.0f;
    trace.fill({});
    traceIdx = 0;
    traceDecimCounter = 0;
    blockMaxIn = 0.0f;
    blockMaxOut = 0.0f;
    blockMinGrDb = 0.0f;
    telemetry = {};
}

std::array<TraceSample, AutoLimiterEngine::kTraceSize> AutoLimiterEngine::getTraceHistory() const {
    std::array<TraceSample, kTraceSize> ordered{};
    for (int i = 0; i < kTraceSize; ++i) {
        ordered[static_cast<size_t>(i)] = trace[static_cast<size_t>((traceIdx + i) % kTraceSize)];
    }
    return ordered;
}

void AutoLimiterEngine::processBlock(float* left, float* right, int numSamples, const LimiterParams& params) {
    if (!left || !right || numSamples <= 0) return;

    const float driveGain = dbToGain(clampf(params.inputDriveDb, 0.0f, 24.0f));
    const float ceilingLin = dbToGain(clampf(params.ceilingDb, -12.0f, 0.0f));
    const float trimGain = dbToGain(clampf(params.outputTrimDb, -12.0f, 6.0f));
    const float unityComp = params.unityMatch ? (1.0f / driveGain) : 1.0f;
    const float satAmt = clampf(params.character, 0.0f, 1.0f);

    // Attack ~0.4 ms into lookahead, release adaptive or manual
    const float attackCoeff = std::exp(-1.0f / (0.0004f * static_cast<float>(sr)));
    const float fastRelCoeff = std::exp(-1.0f / (0.018f * static_cast<float>(sr)));
    const float slowRelCoeff = std::exp(-1.0f / (0.280f * static_cast<float>(sr)));
    const float manualRelCoeff = std::exp(-1.0f / (clampf(params.releaseMs, 10.0f, 800.0f) * 0.001f * static_cast<float>(sr)));
    const float meterDecay = std::exp(-1.0f / (0.150f * static_cast<float>(sr)));
    const float rmsAlpha = 1.0f - std::exp(-1.0f / (0.300f * static_cast<float>(sr)));

    for (int i = 0; i < numSamples; ++i) {
        float inL = left[i] * driveGain;
        float inR = right[i] * driveGain;

        // Optional harmonic soft saturation before brickwall
        if (satAmt > 0.001f) {
            float k = 1.0f + satAmt * 2.2f;
            float norm = 1.0f / std::tanh(k);
            inL = inL * (1.0f - satAmt * 0.45f) + (std::tanh(inL * k) * norm) * (satAmt * 0.45f);
            inR = inR * (1.0f - satAmt * 0.45f) + (std::tanh(inR * k) * norm) * (satAmt * 0.45f);
        }

        // Write to lookahead buffer and read delayed audio
        int readIdx = lookWriteIdx;
        float delL = lookL[static_cast<size_t>(readIdx)];
        float delR = lookR[static_cast<size_t>(readIdx)];
        lookL[static_cast<size_t>(lookWriteIdx)] = inL;
        lookR[static_cast<size_t>(lookWriteIdx)] = inR;
        lookWriteIdx = (lookWriteIdx + 1) % lookSize;

        // Detect peak (with optional True-Peak inter-sample estimation)
        float detL = params.truePeak ? estimateTruePeak(prevL2, prevL1, inL) : std::abs(inL);
        float detR = params.truePeak ? estimateTruePeak(prevR2, prevR1, inR) : std::abs(inR);
        prevL2 = prevL1; prevL1 = inL;
        prevR2 = prevR1; prevR1 = inR;

        float peakDet = std::max(detL, detR);

        // Compute required target gain
        float targetGain = (peakDet > ceilingLin) ? (ceilingLin / peakDet) : 1.0f;

        if (params.autoRelease) {
            // Dual-stage program-dependent release
            if (targetGain < fastEnv)
                fastEnv = targetGain + attackCoeff * (fastEnv - targetGain);
            else
                fastEnv = targetGain + fastRelCoeff * (fastEnv - targetGain);

            if (targetGain < slowEnv)
                slowEnv = targetGain + attackCoeff * (slowEnv - targetGain);
            else
                slowEnv = targetGain + slowRelCoeff * (slowEnv - targetGain);

            currentGain = std::min(fastEnv, slowEnv);
        } else {
            if (targetGain < currentGain)
                currentGain = targetGain + attackCoeff * (currentGain - targetGain);
            else
                currentGain = targetGain + manualRelCoeff * (currentGain - targetGain);
        }

        float outL = delL * currentGain;
        float outR = delR * currentGain;

        // Safety brickwall clamp at ceiling
        outL = clampf(outL, -ceilingLin, ceilingLin);
        outR = clampf(outR, -ceilingLin, ceilingLin);

        // Apply unity match & output trim
        float finalL = outL * unityComp * trimGain;
        float finalR = outR * unityComp * trimGain;

        left[i] = finalL;
        right[i] = finalR;

        // Telemetry & trace accumulation
        float absIn = std::max(std::abs(inL), std::abs(inR));
        float absOut = std::max(std::abs(finalL), std::abs(finalR));
        float grDb = gainToDb(currentGain);

        peakHoldIn = std::max(absIn, peakHoldIn * meterDecay);
        peakHoldOut = std::max(absOut, peakHoldOut * meterDecay);
        peakHoldGrDb = std::min(grDb, peakHoldGrDb * meterDecay);

        float sq = 0.5f * (finalL * finalL + finalR * finalR);
        rmsAccum += rmsAlpha * (sq - rmsAccum);

        blockMaxIn = std::max(blockMaxIn, absIn);
        blockMaxOut = std::max(blockMaxOut, absOut);
        blockMinGrDb = std::min(blockMinGrDb, grDb);

        if (++traceDecimCounter >= traceDecimFactor) {
            trace[static_cast<size_t>(traceIdx)] = {
                clampf(blockMaxIn, 0.0f, 2.0f),
                clampf(blockMaxOut, 0.0f, 1.5f),
                clampf(blockMinGrDb, -24.0f, 0.0f)
            };
            traceIdx = (traceIdx + 1) % kTraceSize;
            traceDecimCounter = 0;
            blockMaxIn = 0.0f;
            blockMaxOut = 0.0f;
            blockMinGrDb = 0.0f;
        }
    }

    float rmsDb = gainToDb(std::sqrt(std::max(1e-12f, rmsAccum)));
    telemetry.inputPeakDb = gainToDb(peakHoldIn);
    telemetry.outputPeakDb = gainToDb(peakHoldOut);
    telemetry.gainReductionDb = peakHoldGrDb;
    telemetry.approxLufs = clampf(rmsDb - 0.691f, -60.0f, 0.0f);
    telemetry.crestFactorDb = std::max(0.0f, telemetry.outputPeakDb - rmsDb);
}

} // namespace donkey
