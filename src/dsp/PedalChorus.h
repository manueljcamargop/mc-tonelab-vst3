#pragma once
#include <juce_dsp/juce_dsp.h>
#include <cmath>

namespace mctonelab
{

/**
 * Analog Chorus — Emulates Boss CE-2
 * Bucket-Brigade Device (BBD) analog delay line modulated by a smooth LFO
 * with warm high-frequency roll-off and stereo phase spread.
 */
class PedalChorus
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sr = spec.sampleRate;
        delayLine.prepare (spec);
        delayLine.setMaximumDelayInSamples (static_cast<int> (sr * 0.05)); // 50 ms max

        for (int ch = 0; ch < 2; ++ch)
        {
            bbdLpf[ch].prepare (spec);
            *bbdLpf[ch].coefficients = *juce::dsp::IIR::Coefficients<float>::makeLowPass (sr, 5500.0f, 0.707f);
        }
        lfoPhase = 0.0;
    }

    void setParameters (bool bypassed, float rate, float depth, float mix)
    {
        isBypassed = bypassed;
        rateHz     = 0.25f + juce::jlimit (0.0f, 1.0f, rate) * 4.5f;
        depthAmt   = juce::jlimit (0.0f, 1.0f, depth);
        mixAmt     = juce::jlimit (0.0f, 1.0f, mix);
    }

    void process (juce::AudioBuffer<float>& buffer)
    {
        if (isBypassed)
            return;

        const int numSamples  = buffer.getNumSamples();
        const int numChannels = std::min (2, buffer.getNumChannels());
        const double phaseInc = (2.0 * juce::MathConstants<double>::pi * rateHz) / sr;

        const float baseDelayMs = 6.5f;
        const float modWidthMs  = 1.0f + depthAmt * 5.5f;

        for (int i = 0; i < numSamples; ++i)
        {
            const float lfoL = 0.5f * (1.0f + static_cast<float> (std::sin (lfoPhase)));
            const float lfoR = 0.5f * (1.0f + static_cast<float> (std::sin (lfoPhase + juce::MathConstants<double>::halfPi)));

            for (int ch = 0; ch < numChannels; ++ch)
            {
                const float dry = buffer.getSample (ch, i);
                delayLine.pushSample (ch, dry);

                const float lfo = (ch == 0) ? lfoL : lfoR;
                const float delaySamples = ((baseDelayMs + lfo * modWidthMs) * 0.001f) * static_cast<float> (sr);
                float wet = delayLine.popSample (ch, delaySamples);
                wet = bbdLpf[ch].processSample (wet);

                buffer.setSample (ch, i, dry * (1.0f - mixAmt * 0.5f) + wet * mixAmt);
            }

            lfoPhase += phaseInc;
            if (lfoPhase >= 2.0 * juce::MathConstants<double>::pi)
                lfoPhase -= 2.0 * juce::MathConstants<double>::pi;
        }
    }

private:
    double sr = 48000.0;
    double lfoPhase = 0.0;
    bool isBypassed = true;
    float rateHz = 1.2f;
    float depthAmt = 0.5f;
    float mixAmt = 0.5f;

    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> delayLine { 4096 };
    juce::dsp::IIR::Filter<float> bbdLpf[2];
};

} // namespace mctonelab
