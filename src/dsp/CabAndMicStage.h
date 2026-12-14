#pragma once
#include <juce_dsp/juce_dsp.h>
#include "BinaryData.h"
#include <cmath>

namespace mctonelab
{

/**
 * Cabinet & Microphone Emulation Stage
 * - 4 Impulse Response Cabinets via juce::dsp::Convolution
 * - 4 Studio Microphones (SM57, R121, C414, MD421)
 * - Mic Axis (Center <-> Edge) and Distance (Close <-> Room)
 */
class CabAndMicStage
{
public:
    enum CabType { British4x12V30 = 0, American2x12Twin = 1, British2x12Blue = 2, Modern4x12G12T = 3 };
    enum MicType { Dynamic57 = 0, Ribbon121 = 1, Condenser414 = 2, Dynamic421 = 3 };

    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sr = spec.sampleRate;
        currentSpec = spec;
        convolution.prepare (spec);
        loadCabIR (currentCab, true);

        for (int ch = 0; ch < 2; ++ch)
        {
            micEq1[ch].prepare (spec);
            micEq2[ch].prepare (spec);
            axisLpf[ch].prepare (spec);
            proximityShelf[ch].prepare (spec);
        }

        roomReverb.prepare (spec);
        juce::dsp::Reverb::Parameters rp;
        rp.roomSize   = 0.38f;
        rp.damping    = 0.65f;
        rp.width      = 0.85f;
        rp.wetLevel   = 1.0f;
        rp.dryLevel   = 0.0f;
        roomReverb.setParameters (rp);

        dryBuffer.setSize (static_cast<int> (spec.numChannels), static_cast<int> (spec.maximumBlockSize));
        updateMicFilters (true);
    }

    void setParameters (bool cabBypassed, int cabIdx, int micIdx, float axis, float distance)
    {
        isCabBypassed = cabBypassed;
        const int clampedCab = juce::jlimit (0, 3, cabIdx);
        const int clampedMic = juce::jlimit (0, 3, micIdx);

        if (clampedCab != currentCab)
        {
            currentCab = clampedCab;
            loadCabIR (currentCab, false);
        }

        bool needsFilterUpdate = false;
        if (clampedMic != currentMic)
        {
            currentMic = clampedMic;
            needsFilterUpdate = true;
        }
        if (std::abs (axis - micAxis) > 0.002f)
        {
            micAxis = juce::jlimit (0.0f, 1.0f, axis);
            needsFilterUpdate = true;
        }
        if (std::abs (distance - micDistance) > 0.002f)
        {
            micDistance = juce::jlimit (0.0f, 1.0f, distance);
            needsFilterUpdate = true;
        }

        if (needsFilterUpdate)
            updateMicFilters (false);
    }

    void process (juce::AudioBuffer<float>& buffer)
    {
        if (! isCabBypassed)
        {
            juce::dsp::AudioBlock<float> block (buffer);
            juce::dsp::ProcessContextReplacing<float> ctx (block);
            convolution.process (ctx);
        }

        const int numSamples  = buffer.getNumSamples();
        const int numChannels = std::min (2, buffer.getNumChannels());

        for (int ch = 0; ch < numChannels; ++ch)
        {
            float* data = buffer.getWritePointer (ch);
            for (int i = 0; i < numSamples; ++i)
            {
                float x = data[i];
                x = micEq1[ch].processSample (x);
                x = micEq2[ch].processSample (x);
                x = axisLpf[ch].processSample (x);
                x = proximityShelf[ch].processSample (x);
                data[i] = x;
            }
        }

        // Room ambience blend based on micDistance (0 = close dry, 1 = room ambience)
        if (micDistance > 0.05f)
        {
            dryBuffer.makeCopyOf (buffer, true);
            juce::dsp::AudioBlock<float> wetBlock (buffer);
            juce::dsp::ProcessContextReplacing<float> wetCtx (wetBlock);
            roomReverb.process (wetCtx);

            const float roomMix = micDistance * 0.28f;
            for (int ch = 0; ch < numChannels; ++ch)
            {
                const float* dry = dryBuffer.getReadPointer (ch);
                float* wet       = buffer.getWritePointer (ch);
                for (int i = 0; i < numSamples; ++i)
                    wet[i] = dry[i] * (1.0f - roomMix * 0.3f) + wet[i] * roomMix;
            }
        }
    }

private:
    void loadCabIR (int cabIdx, bool force)
    {
        juce::ignoreUnused (force);
        const void* data = nullptr;
        size_t size = 0;

        switch (cabIdx)
        {
            case British4x12V30:
                data = BinaryData::cab_british_4x12_v30_wav;
                size = BinaryData::cab_british_4x12_v30_wavSize;
                break;
            case American2x12Twin:
                data = BinaryData::cab_american_2x12_twin_wav;
                size = BinaryData::cab_american_2x12_twin_wavSize;
                break;
            case British2x12Blue:
                data = BinaryData::cab_british_2x12_blue_wav;
                size = BinaryData::cab_british_2x12_blue_wavSize;
                break;
            case Modern4x12G12T:
            default:
                data = BinaryData::cab_modern_4x12_g12t_wav;
                size = BinaryData::cab_modern_4x12_g12t_wavSize;
                break;
        }

        if (data != nullptr && size > 0)
        {
            convolution.loadImpulseResponse (data, size,
                                             juce::dsp::Convolution::Stereo::no,
                                             juce::dsp::Convolution::Trim::yes,
                                             0,
                                             juce::dsp::Convolution::Normalise::yes);
        }
    }

    void updateMicFilters (bool force)
    {
        juce::ignoreUnused (force);

        // Mic character EQ
        float eq1Freq = 5000.0f, eq1Gain = 1.0f;
        float eq2Freq = 120.0f,  eq2Gain = 1.0f;

        switch (currentMic)
        {
            case Dynamic57: // SM57: 5kHz presence bump, tight bass
                eq1Freq = 4800.0f; eq1Gain = juce::Decibels::decibelsToGain (4.0f);
                eq2Freq = 130.0f;  eq2Gain = juce::Decibels::decibelsToGain (-2.0f);
                break;
            case Ribbon121: // R121: Warm low-mids, smooth high-end
                eq1Freq = 4500.0f; eq1Gain = juce::Decibels::decibelsToGain (-3.5f);
                eq2Freq = 180.0f;  eq2Gain = juce::Decibels::decibelsToGain (3.0f);
                break;
            case Condenser414: // C414: Airy top end, studio clarity
                eq1Freq = 6500.0f; eq1Gain = juce::Decibels::decibelsToGain (3.5f);
                eq2Freq = 90.0f;   eq2Gain = juce::Decibels::decibelsToGain (1.0f);
                break;
            case Dynamic421: // MD421: Fat low-mid punch, 4kHz bite
                eq1Freq = 3900.0f; eq1Gain = juce::Decibels::decibelsToGain (3.0f);
                eq2Freq = 220.0f;  eq2Gain = juce::Decibels::decibelsToGain (2.5f);
                break;
        }

        // Axis: 0 = Center (bright, 9.5 kHz) -> 1 = Edge (dark, 2.8 kHz)
        const float axisCutoff = 9500.0f - micAxis * 6700.0f;

        // Proximity effect: close mic (distance=0) boosts 110 Hz by +3.5 dB
        const float proxDb = (1.0f - micDistance) * 3.5f;

        for (int ch = 0; ch < 2; ++ch)
        {
            *micEq1[ch].coefficients         = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (sr, eq1Freq, 1.3f, eq1Gain);
            *micEq2[ch].coefficients         = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (sr, eq2Freq, 1.0f, eq2Gain);
            *axisLpf[ch].coefficients        = *juce::dsp::IIR::Coefficients<float>::makeLowPass (sr, axisCutoff, 0.707f);
            *proximityShelf[ch].coefficients = *juce::dsp::IIR::Coefficients<float>::makeLowShelf (sr, 115.0f, 0.707f, juce::Decibels::decibelsToGain (proxDb));
        }
    }

    double sr = 48000.0;
    juce::dsp::ProcessSpec currentSpec {};
    bool isCabBypassed = false;
    int currentCab = British4x12V30;
    int currentMic = Dynamic57;
    float micAxis = 0.25f;
    float micDistance = 0.15f;

    juce::dsp::Convolution convolution;
    juce::dsp::IIR::Filter<float> micEq1[2];
    juce::dsp::IIR::Filter<float> micEq2[2];
    juce::dsp::IIR::Filter<float> axisLpf[2];
    juce::dsp::IIR::Filter<float> proximityShelf[2];
    juce::dsp::Reverb roomReverb;
    juce::AudioBuffer<float> dryBuffer;
};

} // namespace mctonelab
