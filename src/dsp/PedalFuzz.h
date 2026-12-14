#pragma once
#include <juce_dsp/juce_dsp.h>
#include <cmath>

namespace mctonelab
{

/**
 * Big Fuzz — Emulates Electro-Harmonix Big Muff Pi
 * Cascaded transistor clipping stages with a passive mid-scooping tone stack
 * for violin-like sustain and thick harmonic saturation.
 */
class PedalFuzz
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sr = spec.sampleRate;
        for (int ch = 0; ch < 2; ++ch)
        {
            stageFilter[ch].prepare (spec);
            toneLow[ch].prepare (spec);
            toneHigh[ch].prepare (spec);
            *stageFilter[ch].coefficients = *juce::dsp::IIR::Coefficients<float>::makeLowPass (sr, 4200.0f, 0.707f);
            *toneLow[ch].coefficients     = *juce::dsp::IIR::Coefficients<float>::makeLowPass (sr, 450.0f, 0.707f);
            *toneHigh[ch].coefficients    = *juce::dsp::IIR::Coefficients<float>::makeHighPass (sr, 1350.0f, 0.707f);
        }
    }

    void setParameters (bool bypassed, float sustain, float tone, float volume)
    {
        isBypassed = bypassed;
        sustainAmt = juce::jlimit (0.0f, 1.0f, sustain);
        toneAmt    = juce::jlimit (0.0f, 1.0f, tone);
        volAmt     = juce::jlimit (0.0f, 1.0f, volume);
    }

    void process (juce::AudioBuffer<float>& buffer)
    {
        if (isBypassed)
            return;

        const int numSamples  = buffer.getNumSamples();
        const int numChannels = std::min (2, buffer.getNumChannels());

        const float gain1 = 4.0f + sustainAmt * 32.0f;
        const float gain2 = 3.5f + sustainAmt * 6.5f;
        const float outGain = volAmt * 0.95f;

        for (int ch = 0; ch < numChannels; ++ch)
        {
            float* data = buffer.getWritePointer (ch);
            for (int i = 0; i < numSamples; ++i)
            {
                float x = data[i];

                // Stage 1: Transistor clipping
                float s1 = std::tanh (x * gain1 + 0.04f) - 0.03f;
                s1 = stageFilter[ch].processSample (s1);

                // Stage 2: Cascaded diode/transistor saturation
                float s2 = std::tanh (s1 * gain2);

                // Big Muff passive crossfade tone stack (creates signature 1 kHz mid scoop)
                float lo = toneLow[ch].processSample (s2);
                float hi = toneHigh[ch].processSample (s2);
                float toned = lo * (1.0f - toneAmt) * 1.45f + hi * toneAmt * 1.35f;

                data[i] = toned * outGain;
            }
        }
    }

private:
    double sr = 48000.0;
    bool isBypassed = true;
    float sustainAmt = 0.6f;
    float toneAmt = 0.5f;
    float volAmt = 0.55f;

    juce::dsp::IIR::Filter<float> stageFilter[2];
    juce::dsp::IIR::Filter<float> toneLow[2];
    juce::dsp::IIR::Filter<float> toneHigh[2];
};

} // namespace mctonelab
