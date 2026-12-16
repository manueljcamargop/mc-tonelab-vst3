#include "PluginProcessor.h"
#include "PluginEditor.h"

MCToneLabProcessor::MCToneLabProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "MCToneLabState", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout MCToneLabProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Input / Gate
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("inGain",    "Input Gain",     -12.0f, 12.0f, 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("gateThresh","Gate Threshold", -70.0f, -15.0f, -58.0f));

    // Pedal 1: Green Screamer (TS808)
    params.push_back (std::make_unique<juce::AudioParameterBool>  ("odOn",    "Overdrive On",    true));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("odDrive", "OD Drive",        0.0f, 1.0f, 0.42f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("odTone",  "OD Tone",         0.0f, 1.0f, 0.55f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("odLevel", "OD Level",        0.0f, 1.0f, 0.65f));

    // Pedal 2: Big Fuzz (Big Muff Pi)
    params.push_back (std::make_unique<juce::AudioParameterBool>  ("fuzzOn",      "Fuzz On",      false));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("fuzzSustain", "Fuzz Sustain", 0.0f, 1.0f, 0.62f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("fuzzTone",    "Fuzz Tone",    0.0f, 1.0f, 0.50f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("fuzzVol",     "Fuzz Volume",  0.0f, 1.0f, 0.55f));

    // Pedal 3: Analog Chorus (Boss CE-2)
    params.push_back (std::make_unique<juce::AudioParameterBool>  ("chorusOn",    "Chorus On",    false));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("chorusRate",  "Chorus Rate",  0.0f, 1.0f, 0.28f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("chorusDepth", "Chorus Depth", 0.0f, 1.0f, 0.48f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("chorusMix",   "Chorus Mix",   0.0f, 1.0f, 0.45f));

    // Pedal 4: Tape Echo (RE-201)
    params.push_back (std::make_unique<juce::AudioParameterBool>  ("delayOn",       "Delay On",       true));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("delayTime",     "Delay Time",     0.0f, 1.0f, 0.36f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("delayFeedback", "Delay Feedback", 0.0f, 1.0f, 0.34f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("delayMix",      "Delay Mix",      0.0f, 1.0f, 0.28f));

    // Amp Preamp
    params.push_back (std::make_unique<juce::AudioParameterBool>   ("ampOn",      "Amp On",      true));
    params.push_back (std::make_unique<juce::AudioParameterChoice> ("ampVoicing", "Amp Voicing", juce::StringArray { "Clean (US)", "Crunch (UK)", "Lead (Hi-Gain)" }, 1));
    params.push_back (std::make_unique<juce::AudioParameterFloat>  ("ampGain",    "Amp Gain",    0.0f, 1.0f, 0.45f));
    params.push_back (std::make_unique<juce::AudioParameterFloat>  ("ampBass",    "Amp Bass",    0.0f, 1.0f, 0.52f));
    params.push_back (std::make_unique<juce::AudioParameterFloat>  ("ampMid",     "Amp Mid",     0.0f, 1.0f, 0.55f));
    params.push_back (std::make_unique<juce::AudioParameterFloat>  ("ampTreble",  "Amp Treble",  0.0f, 1.0f, 0.58f));
    params.push_back (std::make_unique<juce::AudioParameterFloat>  ("ampMaster",  "Amp Master",  0.0f, 1.0f, 0.65f));

    // Cabinet & Microphone
    params.push_back (std::make_unique<juce::AudioParameterBool>   ("cabOn",       "Cab On",       true));
    params.push_back (std::make_unique<juce::AudioParameterChoice> ("cabType",     "Cabinet",      juce::StringArray { "British 4x12 V30", "American 2x12 Twin", "British 2x12 Blue", "Modern 4x12 G12T" }, 0));
    params.push_back (std::make_unique<juce::AudioParameterChoice> ("micType",     "Microphone",   juce::StringArray { "Dynamic 57 (SM57)", "Ribbon 121 (R-121)", "Condenser 414 (C414)", "Dynamic 421 (MD421)" }, 0));
    params.push_back (std::make_unique<juce::AudioParameterFloat>  ("micAxis",     "Mic Axis",     0.0f, 1.0f, 0.25f));
    params.push_back (std::make_unique<juce::AudioParameterFloat>  ("micDistance", "Mic Distance", 0.0f, 1.0f, 0.18f));

    // Output
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("outGain", "Output Gain", -18.0f, 12.0f, 0.0f));

    return { params.begin(), params.end() };
}

void MCToneLabProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::dsp::ProcessSpec spec;
    spec.sampleRate       = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32> (samplesPerBlock);
    spec.numChannels      = static_cast<juce::uint32> (juce::jmax (1, getTotalNumOutputChannels()));

    noiseGate.prepare (sampleRate);
    overdrive.prepare (spec);
    fuzz.prepare (spec);
    chorus.prepare (spec);
    delay.prepare (spec);
    ampStage.prepare (spec);
    cabAndMic.prepare (spec);
}

void MCToneLabProcessor::releaseResources() {}

bool MCToneLabProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto outSet = layouts.getMainOutputChannelSet();
    if (outSet != juce::AudioChannelSet::mono() && outSet != juce::AudioChannelSet::stereo())
        return false;

    return layouts.getMainInputChannelSet() == outSet
        || layouts.getMainInputChannelSet() == juce::AudioChannelSet::mono();
}

void MCToneLabProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const int totalNumInputChannels  = getTotalNumInputChannels();
    const int totalNumOutputChannels = getTotalNumOutputChannels();
    for (int i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    // Duplicate mono input to stereo if needed
    if (totalNumInputChannels == 1 && totalNumOutputChannels == 2)
        buffer.copyFrom (1, 0, buffer, 0, 0, buffer.getNumSamples());

    // Input gain & metering
    const float inGainLin = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("inGain")->load());
    buffer.applyGain (inGainLin);

    float inPeak = buffer.getMagnitude (0, buffer.getNumSamples());
    inputLevelDb.store (juce::Decibels::gainToDecibels (inPeak, -60.0f));

    // Noise Gate
    noiseGate.setThresholdDb (apvts.getRawParameterValue ("gateThresh")->load());
    noiseGate.process (buffer);
    gateIsOpen.store (noiseGate.getIsOpen());

    // Pedal 1: Green Screamer
    overdrive.setParameters (
        apvts.getRawParameterValue ("odOn")->load() < 0.5f,
        apvts.getRawParameterValue ("odDrive")->load(),
        apvts.getRawParameterValue ("odTone")->load(),
        apvts.getRawParameterValue ("odLevel")->load());
    overdrive.process (buffer);

    // Pedal 2: Big Fuzz
    fuzz.setParameters (
        apvts.getRawParameterValue ("fuzzOn")->load() < 0.5f,
        apvts.getRawParameterValue ("fuzzSustain")->load(),
        apvts.getRawParameterValue ("fuzzTone")->load(),
        apvts.getRawParameterValue ("fuzzVol")->load());
    fuzz.process (buffer);

    // Amp Preamp / Power Amp
    ampStage.setParameters (
        apvts.getRawParameterValue ("ampOn")->load() < 0.5f,
        static_cast<int> (apvts.getRawParameterValue ("ampVoicing")->load()),
        apvts.getRawParameterValue ("ampGain")->load(),
        apvts.getRawParameterValue ("ampBass")->load(),
        apvts.getRawParameterValue ("ampMid")->load(),
        apvts.getRawParameterValue ("ampTreble")->load(),
        apvts.getRawParameterValue ("ampMaster")->load());
    ampStage.process (buffer);

    // Pedal 3 & 4 (Post-amp / FX loop style for clarity)
    chorus.setParameters (
        apvts.getRawParameterValue ("chorusOn")->load() < 0.5f,
        apvts.getRawParameterValue ("chorusRate")->load(),
        apvts.getRawParameterValue ("chorusDepth")->load(),
        apvts.getRawParameterValue ("chorusMix")->load());
    chorus.process (buffer);

    delay.setParameters (
        apvts.getRawParameterValue ("delayOn")->load() < 0.5f,
        apvts.getRawParameterValue ("delayTime")->load(),
        apvts.getRawParameterValue ("delayFeedback")->load(),
        apvts.getRawParameterValue ("delayMix")->load());
    delay.process (buffer);

    // Cabinet IR + Microphone
    cabAndMic.setParameters (
        apvts.getRawParameterValue ("cabOn")->load() < 0.5f,
        static_cast<int> (apvts.getRawParameterValue ("cabType")->load()),
        static_cast<int> (apvts.getRawParameterValue ("micType")->load()),
        apvts.getRawParameterValue ("micAxis")->load(),
        apvts.getRawParameterValue ("micDistance")->load());
    cabAndMic.process (buffer);

    // Output gain & safety soft-clip limiter
    const float outGainLin = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("outGain")->load());
    buffer.applyGain (outGainLin);

    for (int ch = 0; ch < totalNumOutputChannels; ++ch)
    {
        float* data = buffer.getWritePointer (ch);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            data[i] = std::tanh (data[i]);
    }

    float outPeak = buffer.getMagnitude (0, buffer.getNumSamples());
    outputLevelDb.store (juce::Decibels::gainToDecibels (outPeak, -60.0f));
}

namespace
{
struct PresetDef
{
    const char* name;
    float gateThresh;
    float odOn, odDrive, odTone, odLevel;
    float fuzzOn, fuzzSustain, fuzzTone, fuzzVol;
    float chorusOn, chorusRate, chorusDepth, chorusMix;
    float delayOn, delayTime, delayFeedback, delayMix;
    float ampOn, ampVoicing, ampGain, ampBass, ampMid, ampTreble, ampMaster;
    float cabOn, cabType, micType, micAxis, micDistance;
    float outGain;
};

constexpr PresetDef kPresets[] = {
    // 0: Classic Crunch (Default)
    { "Classic Crunch (TS808 + 4x12 V30)",
      -58.0f, 1.0f, 0.45f, 0.58f, 0.68f, 0.0f, 0.62f, 0.50f, 0.55f,
      0.0f, 0.28f, 0.48f, 0.45f, 1.0f, 0.35f, 0.30f, 0.22f,
      1.0f, 1.0f, 0.48f, 0.50f, 0.58f, 0.58f, 0.65f,
      1.0f, 0.0f, 0.0f, 0.25f, 0.15f, 0.0f },

    // 1: Pure Studio Clean
    { "Clean - Pure Studio (Twin 2x12)",
      -64.0f, 0.0f, 0.20f, 0.55f, 0.50f, 0.0f, 0.50f, 0.50f, 0.50f,
      0.0f, 0.25f, 0.40f, 0.35f, 0.0f, 0.35f, 0.25f, 0.18f,
      1.0f, 0.0f, 0.24f, 0.52f, 0.48f, 0.62f, 0.72f,
      1.0f, 1.0f, 2.0f, 0.20f, 0.22f, 1.0f },

    // 2: Glassy Clean Chorus
    { "Clean - Glassy Chorus (Twin 2x12)",
      -62.0f, 0.0f, 0.25f, 0.55f, 0.55f, 0.0f, 0.50f, 0.50f, 0.50f,
      1.0f, 0.25f, 0.55f, 0.52f, 1.0f, 0.42f, 0.35f, 0.30f,
      1.0f, 0.0f, 0.30f, 0.50f, 0.46f, 0.64f, 0.70f,
      1.0f, 1.0f, 2.0f, 0.18f, 0.25f, 0.5f },

    // 3: Warm Jazz Clean
    { "Clean - Warm Jazz (Twin + R121)",
      -65.0f, 0.0f, 0.20f, 0.40f, 0.50f, 0.0f, 0.50f, 0.50f, 0.50f,
      0.0f, 0.20f, 0.35f, 0.30f, 1.0f, 0.28f, 0.22f, 0.15f,
      1.0f, 0.0f, 0.22f, 0.58f, 0.56f, 0.42f, 0.74f,
      1.0f, 1.0f, 1.0f, 0.48f, 0.20f, 1.5f },

    // 4: Texas Blues Drive
    { "Blues - Texas Breakup (TS808 + AC30)",
      -60.0f, 1.0f, 0.38f, 0.56f, 0.72f, 0.0f, 0.50f, 0.50f, 0.50f,
      0.0f, 0.28f, 0.40f, 0.35f, 1.0f, 0.22f, 0.22f, 0.18f,
      1.0f, 1.0f, 0.34f, 0.54f, 0.62f, 0.56f, 0.68f,
      1.0f, 2.0f, 0.0f, 0.28f, 0.18f, 0.0f },

    // 5: British Chime Echo
    { "Crunch - British Chime Echo (AC30 + R121)",
      -60.0f, 1.0f, 0.25f, 0.62f, 0.60f, 0.0f, 0.50f, 0.50f, 0.50f,
      0.0f, 0.28f, 0.45f, 0.40f, 1.0f, 0.48f, 0.45f, 0.38f,
      1.0f, 1.0f, 0.35f, 0.48f, 0.60f, 0.64f, 0.68f,
      1.0f, 2.0f, 1.0f, 0.30f, 0.28f, 0.5f },

    // 6: Hard Rock Rhythm
    { "Rhythm - Hard Rock (Plexi + 4x12 V30)",
      -52.0f, 1.0f, 0.22f, 0.62f, 0.74f, 0.0f, 0.50f, 0.50f, 0.50f,
      0.0f, 0.28f, 0.45f, 0.35f, 0.0f, 0.32f, 0.24f, 0.16f,
      1.0f, 1.0f, 0.68f, 0.46f, 0.64f, 0.62f, 0.64f,
      1.0f, 0.0f, 3.0f, 0.22f, 0.14f, -0.5f },

    // 7: Singing Lead Solo
    { "Solo - Singing Lead (TS808 + Lead + Echo)",
      -54.0f, 1.0f, 0.34f, 0.60f, 0.76f, 0.0f, 0.60f, 0.50f, 0.55f,
      0.0f, 0.26f, 0.45f, 0.35f, 1.0f, 0.44f, 0.42f, 0.34f,
      1.0f, 2.0f, 0.64f, 0.44f, 0.70f, 0.60f, 0.64f,
      1.0f, 0.0f, 0.0f, 0.26f, 0.22f, 0.0f },

    // 8: Liquid Fusion Solo
    { "Solo - Liquid Fusion (Lead + Chorus + Echo)",
      -55.0f, 1.0f, 0.28f, 0.58f, 0.70f, 0.0f, 0.60f, 0.50f, 0.55f,
      1.0f, 0.32f, 0.42f, 0.34f, 1.0f, 0.50f, 0.46f, 0.36f,
      1.0f, 2.0f, 0.60f, 0.46f, 0.68f, 0.58f, 0.64f,
      1.0f, 0.0f, 1.0f, 0.24f, 0.24f, 0.0f },

    // 9: Modern High-Gain Metal
    { "Metal - Tight Modern (TS808 + G12T)",
      -46.0f, 1.0f, 0.12f, 0.68f, 0.85f, 0.0f, 0.60f, 0.50f, 0.55f,
      0.0f, 0.28f, 0.40f, 0.30f, 0.0f, 0.32f, 0.22f, 0.15f,
      1.0f, 2.0f, 0.78f, 0.42f, 0.46f, 0.68f, 0.62f,
      1.0f, 3.0f, 0.0f, 0.18f, 0.10f, -1.0f },

    // 10: Stoner Fuzz Wall
    { "Fuzz - Stoner Wall (Big Muff + G12T)",
      -52.0f, 0.0f, 0.40f, 0.55f, 0.60f, 1.0f, 0.80f, 0.44f, 0.62f,
      0.0f, 0.28f, 0.45f, 0.40f, 0.0f, 0.35f, 0.28f, 0.20f,
      1.0f, 2.0f, 0.55f, 0.54f, 0.52f, 0.56f, 0.62f,
      1.0f, 3.0f, 3.0f, 0.35f, 0.12f, -0.5f },

    // 11: Ambient Shoegaze Wash
    { "Ambient - Shoegaze Wash (Fuzz + Chorus + Echo)",
      -58.0f, 0.0f, 0.35f, 0.55f, 0.55f, 1.0f, 0.66f, 0.52f, 0.58f,
      1.0f, 0.22f, 0.64f, 0.56f, 1.0f, 0.62f, 0.58f, 0.48f,
      1.0f, 0.0f, 0.36f, 0.50f, 0.52f, 0.58f, 0.66f,
      1.0f, 1.0f, 2.0f, 0.32f, 0.42f, 0.0f }
};

constexpr int kNumPresets = static_cast<int> (sizeof (kPresets) / sizeof (kPresets[0]));
} // namespace

int MCToneLabProcessor::getNumPrograms() { return kNumPresets; }
int MCToneLabProcessor::getCurrentProgram() { return currentProgramIndex; }

const juce::String MCToneLabProcessor::getProgramName (int index)
{
    if (index >= 0 && index < kNumPresets)
        return kPresets[index].name;
    return "Default";
}

void MCToneLabProcessor::setCurrentProgram (int index)
{
    currentProgramIndex = juce::jlimit (0, kNumPresets - 1, index);
    const auto& pr = kPresets[currentProgramIndex];

    auto setVal = [this] (const juce::String& id, float v)
    {
        if (auto* p = apvts.getParameter (id))
            p->setValueNotifyingHost (p->convertTo0to1 (v));
    };

    setVal ("inGain",        0.0f);
    setVal ("gateThresh",    pr.gateThresh);
    setVal ("odOn",          pr.odOn);
    setVal ("odDrive",       pr.odDrive);
    setVal ("odTone",        pr.odTone);
    setVal ("odLevel",       pr.odLevel);
    setVal ("fuzzOn",        pr.fuzzOn);
    setVal ("fuzzSustain",   pr.fuzzSustain);
    setVal ("fuzzTone",      pr.fuzzTone);
    setVal ("fuzzVol",       pr.fuzzVol);
    setVal ("chorusOn",      pr.chorusOn);
    setVal ("chorusRate",    pr.chorusRate);
    setVal ("chorusDepth",   pr.chorusDepth);
    setVal ("chorusMix",     pr.chorusMix);
    setVal ("delayOn",       pr.delayOn);
    setVal ("delayTime",     pr.delayTime);
    setVal ("delayFeedback", pr.delayFeedback);
    setVal ("delayMix",      pr.delayMix);
    setVal ("ampOn",         pr.ampOn);
    setVal ("ampVoicing",    pr.ampVoicing);
    setVal ("ampGain",       pr.ampGain);
    setVal ("ampBass",       pr.ampBass);
    setVal ("ampMid",        pr.ampMid);
    setVal ("ampTreble",     pr.ampTreble);
    setVal ("ampMaster",     pr.ampMaster);
    setVal ("cabOn",         pr.cabOn);
    setVal ("cabType",       pr.cabType);
    setVal ("micType",       pr.micType);
    setVal ("micAxis",       pr.micAxis);
    setVal ("micDistance",   pr.micDistance);
    setVal ("outGain",       pr.outGain);
}

void MCToneLabProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void MCToneLabProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessorEditor* MCToneLabProcessor::createEditor()
{
    return new MCToneLabEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MCToneLabProcessor();
}
