#pragma once
#include <juce_dsp/juce_dsp.h>
#include <cmath>

namespace mctonelab
{

/**
 * Tape Echo — Emulates Roland RE-201 Space Echo
 * Magnetic tape delay with warm high-frequency saturation in the feedback loop
 * and subtle wow/flutter tape speed modulation.
 */
class PedalDelay
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sr = spec.sampleRate;
        const int maxSamples = static_cast<int> (sr * 1.2); // 1.2s max
        delayLine.setMaximumDelayInSamples (maxSamples);
        delayLine.prepare (spec);

        for (int ch = 0; ch < 2; ++ch)
        {
            tapeLpf[ch].prepare (spec);
            tapeHpf[ch].prepare (spec);
            *tapeLpf[ch].coefficients = *juce::dsp::IIR::Coefficients<float>::makeLowPass (sr, 3100.0f, 0.707f);
            *tapeHpf[ch].coefficients = *juce::dsp::IIR::Coefficients<float>::makeHighPass (sr, 110.0f, 0.707f);
            feedbackState[ch] = 0.0f;
        }
        smoothedTimeSamples.reset (sr, 0.08);
        wowPhase = 0.0;
    }

    void setParameters (bool bypassed, float timeNorm, float feedback, float mix)
    {
        isBypassed = bypassed;
        const float timeMs = 65.0f + juce::jlimit (0.0f, 1.0f, timeNorm) * 785.0f; // 65..850 ms
        smoothedTimeSamples.setTargetValue ((timeMs * 0.001f) * static_cast<float> (sr));
        feedbackAmt = juce::jlimit (0.0f, 0.88f, feedback * 0.88f);
        mixAmt      = juce::jlimit (0.0f, 1.0f, mix);
    }

    void process (juce::AudioBuffer<float>& buffer)
    {
        if (isBypassed)
            return;

        const int numSamples  = buffer.getNumSamples();
        const int numChannels = std::min (2, buffer.getNumChannels());
        const double wowInc   = (2.0 * juce::MathConstants<double>::pi * 0.55) / sr;

        for (int i = 0; i < numSamples; ++i)
        {
            const float baseDelay = smoothedTimeSamples.getNextValue();
            const float wowOffset = static_cast<float> (std::sin (wowPhase)) * (0.0012f * static_cast<float> (sr));
            const float delaySamples = juce::jmax (16.0f, baseDelay + wowOffset);

            for (int ch = 0; ch < numChannels; ++ch)
            {
                const float dry = buffer.getSample (ch, i);
                const float fbIn = std::tanh ((dry + feedbackState[ch] * feedbackAmt) * 0.9f);
                delayLine.pushSample (ch, fbIn);

                float tap = delayLine.popSample (ch, delaySamples);
                tap = tapeHpf[ch].processSample (tapeLpf[ch].processSample (tap));
                feedbackState[ch] = tap;

                buffer.setSample (ch, i, dry + tap * mixAmt * 0.85f);
            }

            wowPhase += wowInc;
            if (wowPhase >= 2.0 * juce::MathConstants<double>::pi)
                wowPhase -= 2.0 * juce::MathConstants<double>::pi;
        }
    }

private:
    double sr = 48000.0;
    double wowPhase = 0.0;
    bool isBypassed = true;
    float feedbackAmt = 0.35f;
    float mixAmt = 0.35f;
    float feedbackState[2] = { 0.0f, 0.0f };

    juce::SmoothedValue<float> smoothedTimeSamples { 16000.0f };
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> delayLine { 65536 };
    juce::dsp::IIR::Filter<float> tapeLpf[2];
    juce::dsp::IIR::Filter<float> tapeHpf[2];
};

} // namespace mctonelab
