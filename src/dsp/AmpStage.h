#pragma once
#include <juce_dsp/juce_dsp.h>
#include <cmath>

namespace mctonelab
{

/**
 * Tube Preamp / Power Amp Stage
 * 3 Voicings: Clean (American), Crunch (British Plexi), Lead (High-Gain)
 * Includes 3-band interactive EQ (Bass, Mid, Treble) and asymmetric tube saturation.
 */
class AmpStage
{
public:
    enum Voicing { Clean = 0, Crunch = 1, Lead = 2 };

    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sr = spec.sampleRate;
        for (int ch = 0; ch < 2; ++ch)
        {
            bassFilter[ch].prepare (spec);
            midFilter[ch].prepare (spec);
            trebleFilter[ch].prepare (spec);
            dcBlock[ch].prepare (spec);
            *dcBlock[ch].coefficients = *juce::dsp::IIR::Coefficients<float>::makeHighPass (sr, 25.0f, 0.707f);
        }
        updateEQ (0.5f, 0.5f, 0.5f, true);
    }

    void setParameters (bool bypassed, int voicingIdx, float gain, float bass, float mid, float treble, float master)
    {
        isBypassed = bypassed;
        voicing    = juce::jlimit (0, 2, voicingIdx);
        gainAmt    = juce::jlimit (0.0f, 1.0f, gain);
        masterAmt  = juce::jlimit (0.0f, 1.0f, master);

        if (std::abs (bass - lastBass) > 0.002f || std::abs (mid - lastMid) > 0.002f || std::abs (treble - lastTreble) > 0.002f)
        {
            updateEQ (bass, mid, treble, false);
            lastBass = bass;
            lastMid  = mid;
            lastTreble = treble;
        }
    }

    void process (juce::AudioBuffer<float>& buffer)
    {
        if (isBypassed)
            return;

        const int numSamples  = buffer.getNumSamples();
        const int numChannels = std::min (2, buffer.getNumChannels());

        float preDrive = 1.5f;
        float bias = 0.04f;
        if (voicing == Clean)
        {
            preDrive = 1.2f + gainAmt * 3.5f;
            bias = 0.02f;
        }
        else if (voicing == Crunch)
        {
            preDrive = 2.8f + gainAmt * 14.0f;
            bias = 0.08f;
        }
        else // Lead
        {
            preDrive = 6.0f + gainAmt * 30.0f;
            bias = 0.12f;
        }

        const float outGain = masterAmt * 1.15f;

        for (int ch = 0; ch < numChannels; ++ch)
        {
            float* data = buffer.getWritePointer (ch);
            for (int i = 0; i < numSamples; ++i)
            {
                float x = data[i];

                // Stage 1 asymmetric tube saturation
                float s = std::tanh (x * preDrive + bias) - std::tanh (bias);
                if (voicing == Lead)
                    s = std::tanh (s * 2.2f);

                s = dcBlock[ch].processSample (s);
                s = bassFilter[ch].processSample (s);
                s = midFilter[ch].processSample (s);
                s = trebleFilter[ch].processSample (s);

                data[i] = s * outGain;
            }
        }
    }

private:
    void updateEQ (float bass, float mid, float treble, bool force)
    {
        juce::ignoreUnused (force);
        const float bassDb   = (bass - 0.5f) * 16.0f;
        const float midDb    = (mid - 0.5f) * 14.0f;
        const float trebleDb = (treble - 0.5f) * 16.0f;

        for (int ch = 0; ch < 2; ++ch)
        {
            *bassFilter[ch].coefficients   = *juce::dsp::IIR::Coefficients<float>::makeLowShelf (sr, 140.0f, 0.707f, juce::Decibels::decibelsToGain (bassDb));
            *midFilter[ch].coefficients    = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (sr, 750.0f, 0.9f, juce::Decibels::decibelsToGain (midDb));
            *trebleFilter[ch].coefficients = *juce::dsp::IIR::Coefficients<float>::makeHighShelf (sr, 2800.0f, 0.707f, juce::Decibels::decibelsToGain (trebleDb));
        }
    }

    double sr = 48000.0;
    bool isBypassed = false;
    int voicing = Crunch;
    float gainAmt = 0.45f;
    float masterAmt = 0.65f;
    float lastBass = -1.0f, lastMid = -1.0f, lastTreble = -1.0f;

    juce::dsp::IIR::Filter<float> bassFilter[2];
    juce::dsp::IIR::Filter<float> midFilter[2];
    juce::dsp::IIR::Filter<float> trebleFilter[2];
    juce::dsp::IIR::Filter<float> dcBlock[2];
};

} // namespace mctonelab
