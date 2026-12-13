#pragma once
// A tiny sound synthesiser: every sound in the game is generated from code
// (oscillators, noise and filters), so no audio files are needed.
#include "raylib.h"

#include <functional>
#include <vector>

namespace synth {

constexpr int SampleRate = 22050;

// A buffer of samples in -1..1 that can be turned into a raylib Wave.
class Buffer {
public:
    explicit Buffer(float seconds) : data_(static_cast<size_t>(seconds * SampleRate), 0.0f) {}

    size_t Size() const { return data_.size(); }
    float& operator[](size_t i) { return data_[i]; }
    float Time(size_t i) const { return static_cast<float>(i) / SampleRate; }

    // Adds generator(t) * envelope to every sample.
    void Add(const std::function<float(float)>& generator, float gain = 1.0f);
    void Envelope(float attack, float release);          // fade in / fade out (seconds)
    void LowPass(float cutoffHz);
    void HighPass(float cutoffHz);
    void BandPass(float centreHz, float q, float gain);  // mix a resonant band back in
    void Normalize(float peak = 0.9f);
    Wave ToWave() const;                                 // 16-bit mono

private:
    std::vector<float> data_;
};

float Noise();                                            // white noise -1..1
float Saw(float phase);                                   // phase in cycles
float Square(float phase);

} // namespace synth
