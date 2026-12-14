#include "../src/dsp/AutoLimiterEngine.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>
#include <vector>

using namespace donkey;

int main() {
    AutoLimiterEngine engine;
    const double sr = 48000.0;
    const int n = 9600;
    engine.prepare(sr, 512);

    std::vector<float> left(n), right(n);
    for (int i = 0; i < n; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(sr);
        float s = 0.85f * std::sin(2.0f * 3.14159265f * 440.0f * t);
        left[i] = s;
        right[i] = s;
    }

    LimiterParams p;
    p.inputDriveDb = 12.0f; // +12 dB drive
    p.ceilingDb = -1.0f;    // -1.0 dBFS ceiling (~0.89125)
    p.autoRelease = true;
    p.truePeak = true;

    engine.processBlock(left.data(), right.data(), n, p);

    const float maxAllowed = std::pow(10.0f, -1.0f / 20.0f) + 1e-4f;
    float maxPeak = 0.0f;
    for (int i = 0; i < n; ++i) {
        assert(std::isfinite(left[i]) && std::isfinite(right[i]));
        maxPeak = std::max({maxPeak, std::abs(left[i]), std::abs(right[i])});
    }

    assert(maxPeak <= maxAllowed);
    auto tel = engine.getTelemetry();
    assert(tel.gainReductionDb < -6.0f);

    std::cout << "[PASS] Brickwall ceiling enforced: maxPeak=" << maxPeak
              << " <= " << maxAllowed << ", GR=" << tel.gainReductionDb << " dB\n";
    return 0;
}
