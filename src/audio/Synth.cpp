#include "audio/Synth.h"

#include <algorithm>
#include <cmath>
#include <random>

namespace synth {

namespace {
std::mt19937& Rng()
{
    static std::mt19937 rng(1234);
    return rng;
}
constexpr float Pi = 3.14159265f;
} // namespace

float Noise() { return std::uniform_real_distribution<float>(-1.0f, 1.0f)(Rng()); }
float Saw(float phase) { return 2.0f * (phase - std::floor(phase + 0.5f)); }
float Square(float phase) { return (phase - std::floor(phase)) < 0.5f ? 1.0f : -1.0f; }

void Buffer::Add(const std::function<float(float)>& generator, float gain)
{
    for (size_t i = 0; i < data_.size(); ++i) data_[i] += generator(Time(i)) * gain;
}

void Buffer::Envelope(float attack, float release)
{
    const float total = Time(data_.size());
    for (size_t i = 0; i < data_.size(); ++i) {
        const float t = Time(i);
        float e = 1.0f;
        if (attack > 0.0f && t < attack) e = t / attack;
        if (release > 0.0f && t > total - release) e = std::min(e, (total - t) / release);
        data_[i] *= std::max(0.0f, e);
    }
}

void Buffer::LowPass(float cutoff)
{
    const float a = 1.0f - std::exp(-2.0f * Pi * cutoff / SampleRate);
    float y = 0.0f;
    for (float& s : data_) s = y += a * (s - y);
}

void Buffer::HighPass(float cutoff)
{
    const float a = 1.0f - std::exp(-2.0f * Pi * cutoff / SampleRate);
    float low = 0.0f;
    for (float& s : data_) {
        low += a * (s - low);
        s -= low;
    }
}

// Resonant band-pass (biquad). Used for vowel formants and metallic rings.
void Buffer::BandPass(float centre, float q, float gain)
{
    const float w = 2.0f * Pi * centre / SampleRate;
    const float alpha = std::sin(w) / (2.0f * q);
    const float b0 = alpha, b2 = -alpha;
    const float a0 = 1.0f + alpha, a1 = -2.0f * std::cos(w), a2 = 1.0f - alpha;
    float x1 = 0, x2 = 0, y1 = 0, y2 = 0;
    std::vector<float> out(data_.size());
    for (size_t i = 0; i < data_.size(); ++i) {
        const float x = data_[i];
        const float y = (b0 * x + b2 * x2 - a1 * y1 - a2 * y2) / a0;
        x2 = x1; x1 = x; y2 = y1; y1 = y;
        out[i] = y;
    }
    for (size_t i = 0; i < data_.size(); ++i) data_[i] = out[i] * gain;
}

void Buffer::Normalize(float peak)
{
    float m = 0.0001f;
    for (float s : data_) m = std::max(m, std::fabs(s));
    for (float& s : data_) s *= peak / m;
}

Wave Buffer::ToWave() const
{
    Wave w{};
    w.frameCount = static_cast<unsigned int>(data_.size());
    w.sampleRate = SampleRate;
    w.sampleSize = 16;
    w.channels = 1;
    auto* pcm = static_cast<short*>(MemAlloc(static_cast<unsigned int>(data_.size() * sizeof(short))));
    for (size_t i = 0; i < data_.size(); ++i)
        pcm[i] = static_cast<short>(std::clamp(data_[i], -1.0f, 1.0f) * 32000.0f);
    w.data = pcm;
    return w;
}

} // namespace synth
