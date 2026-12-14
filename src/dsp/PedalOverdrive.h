#pragma once
#include <juce_dsp/juce_dsp.h>
#include <cmath>

namespace mctonelab
{

/**
 * Green Screamer — Emulates Ibanez TS808 Tube Screamer (1979)
 * Symmetrical diode soft-clipping in an op-amp feedback loop with a 720 Hz mid-hump
 * that tightens low-end mud and pushes midrange presence.
 */
class PedalOverdrive
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sr = spec.sampleRate;
        for (int ch = 0; ch < 2; ++ch)
        {
            preHpf[ch].prepare (spec);
            midHump[ch].prepare (spec);
            toneLpf[ch].prepare (spec);
        }
        updateFilters (0.5f);
    }

    void setParameters (bool bypassed, float drive, float tone, float level)
    {
        isBypassed = bypassed;
        driveAmt = juce::jlimit (0.0f, 1.0f, drive);
        levelAmt = juce::jlimit (0.0f, 1.0f, level);
        if (std::abs (tone - lastTone) > 0.002f)
        {
            updateFilters (tone);
            lastTone = tone;
        }
    }

    void process (juce::AudioBuffer<float>& buffer)
    {
        if (isBypassed)
            return;

        const int numSamples  = buffer.getNumSamples();
        const int numChannels = std::min (2, buffer.getNumChannels());

        // Gain from 2.5x to 28x into soft diode clipper
        const float preGain  = 2.5f + driveAmt * driveAmt * 25.5f;
        const float outLevel = levelAmt * 1.4f;

        for (int ch = 0; ch < numChannels; ++ch)
        {
            float* data = buffer.getWritePointer (ch);
            for (int i = 0; i < numSamples; ++i)
            {
                float x = data[i];
                // 720 Hz bass-tightening highpass + mid-hump
                x = preHpf[ch].processSample (x);
                x = midHump[ch].processSample (x);

                // Symmetrical diode soft clipping (4558 op-amp + 1N914 diodes character)
                const float driven = x * preGain;
                const float clipped = std::tanh (driven * 0.85f) * 0.72f + (x * 0.15f);

                // Passive tone roll-off
                float y = toneLpf[ch].processSample (clipped);
                data[i] = y * outLevel;
            }
        }
    }

private:
    void updateFilters (float tone)
    {
        const float toneFreq = 850.0f + tone * tone * 3800.0f;
        for (int ch = 0; ch < 2; ++ch)
        {
            *preHpf[ch].coefficients  = *juce::dsp::IIR::Coefficients<float>::makeHighPass (sr, 240.0f, 0.707f);
            *midHump[ch].coefficients = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (sr, 720.0f, 1.1f, 2.2f);
            *toneLpf[ch].coefficients = *juce::dsp::IIR::Coefficients<float>::makeLowPass (sr, toneFreq, 0.707f);
        }
    }

    double sr = 48000.0;
    bool isBypassed = true;
    float driveAmt = 0.45f;
    float levelAmt = 0.65f;
    float lastTone = -1.0f;

    juce::dsp::IIR::Filter<float> preHpf[2];
    juce::dsp::IIR::Filter<float> midHump[2];
    juce::dsp::IIR::Filter<float> toneLpf[2];
};

} // namespace mctonelab
