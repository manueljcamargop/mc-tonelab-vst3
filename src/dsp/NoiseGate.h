#pragma once
#include <juce_dsp/juce_dsp.h>
#include <cmath>

namespace mctonelab
{

class NoiseGate
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        attackCoeff  = std::exp (-1.0f / static_cast<float> (0.0015 * sr));
        releaseCoeff = std::exp (-1.0f / static_cast<float> (0.080 * sr));
        envelope = 0.0f;
        gain = 1.0f;
    }

    void setThresholdDb (float db) { thresholdDb = db; }

    void process (juce::AudioBuffer<float>& buffer)
    {
        if (thresholdDb <= -69.5f)
        {
            isOpen = true;
            return;
        }

        const float threshLin = juce::Decibels::decibelsToGain (thresholdDb);
        const int numSamples  = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();

        for (int i = 0; i < numSamples; ++i)
        {
            float peak = 0.0f;
            for (int ch = 0; ch < numChannels; ++ch)
                peak = std::max (peak, std::abs (buffer.getSample (ch, i)));

            if (peak > envelope)
                envelope = attackCoeff * envelope + (1.0f - attackCoeff) * peak;
            else
                envelope = releaseCoeff * envelope + (1.0f - releaseCoeff) * peak;

            const float targetGain = (envelope >= threshLin) ? 1.0f : 0.02f;
            const float coeff = (targetGain > gain) ? attackCoeff : releaseCoeff;
            gain = coeff * gain + (1.0f - coeff) * targetGain;

            for (int ch = 0; ch < numChannels; ++ch)
                buffer.setSample (ch, i, buffer.getSample (ch, i) * gain);
        }

        isOpen = (gain > 0.5f);
    }

    bool getIsOpen() const noexcept { return isOpen; }

private:
    double sr = 48000.0;
    float thresholdDb = -55.0f;
    float attackCoeff = 0.9f;
    float releaseCoeff = 0.999f;
    float envelope = 0.0f;
    float gain = 1.0f;
    bool isOpen = true;
};

} // namespace mctonelab
