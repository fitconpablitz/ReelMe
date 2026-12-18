#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include <map>

namespace
{
constexpr float kPi = juce::MathConstants<float>::pi;

float clamp01 (float v) { return juce::jlimit (0.0f, 1.0f, v); }
float onePoleCoeff (float cutoffHz, double sr)
{
    cutoffHz = juce::jlimit (10.0f, (float) (sr * 0.45), cutoffHz);
    return 1.0f - std::exp (-2.0f * kPi * cutoffHz / (float) sr);
}
float softCeiling (float x)
{
    const float a = std::abs (x);
    if (a <= 0.92f) return x;
    return std::copysign (0.92f + 0.07f * std::tanh ((a - 0.92f) / 0.07f), x);
}
} // namespace

const juce::StringArray& HBNReelMeAudioProcessor::formatNames()
{
    static const juce::StringArray names { "Reel", "Cassette", "VHS Hi-Fi",
                                           "VHS Lo-Fi", "Microcassette",
                                           "Betamax", "8-Track", "DAT" };
    return names;
}
const juce::StringArray& HBNReelMeAudioProcessor::transportNames()
{
    static const juce::StringArray names { "Play", "Stop", "Rewind",
                                           "Fast Forward", "Reverse" };
    return names;
}
const juce::StringArray& HBNReelMeAudioProcessor::presetNames()
{
    static const juce::StringArray names {
        "Default", "Studio Reel 15 ips", "Warm Cassette", "Rental VHS",
        "Camcorder 1994", "Broken Dictaphone", "Exorcism Failed",
        "Betamax Hi-Fi", "8-Track Highway", "DAT Clean" };
    return names;
}

juce::AudioProcessorValueTreeState::ParameterLayout
HBNReelMeAudioProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;
    auto pct = [] (const char* id, const char* name, float def)
    {
        return std::make_unique<AudioParameterFloat> (
            ParameterID { id, 1 }, name,
            NormalisableRange<float> (0.0f, 100.0f, 1.0f), def,
            AudioParameterFloatAttributes().withLabel ("%"));
    };

    layout.add (std::make_unique<AudioParameterChoice> (
        ParameterID { "format", 1 }, "Format", formatNames(), 1));
    layout.add (std::make_unique<AudioParameterChoice> (
        ParameterID { "transport", 1 }, "Transport", transportNames(), 0));
    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "possession", 1 }, "Possession",
        NormalisableRange<float> (0.0f, 200.0f, 1.0f), 35.0f,
        AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "speed", 1 }, "Speed",
        NormalisableRange<float> (0.1f, 4.0f, 0.1f, 0.45f), 1.0f,
        AudioParameterFloatAttributes().withLabel ("x")));
    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "jumpBars", 1 }, "Jump Back",
        NormalisableRange<float> (1.0f, 16.0f, 1.0f), 4.0f,
        AudioParameterFloatAttributes().withLabel ("bars")));
    layout.add (pct ("mix", "Master Mix", 100.0f));
    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "output", 1 }, "Output",
        NormalisableRange<float> (-24.0f, 12.0f, 1.0f), -2.0f,
        AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (pct ("limiter", "Warm Limiter", 70.0f));
    layout.add (std::make_unique<AudioParameterBool> (
        ParameterID { "bypass", 1 }, "Bypass", false));

    // Tape
    layout.add (pct ("drive", "Drive", 45.0f));
    layout.add (pct ("bias", "Bias", 50.0f));
    layout.add (pct ("age", "Age", 20.0f));
    layout.add (pct ("hfLoss", "HF Loss", 25.0f));
    layout.add (pct ("azimuth", "Azimuth", 10.0f));
    layout.add (pct ("headBump", "Head Bump", 45.0f));
    // Motion
    layout.add (pct ("wow", "Wow", 25.0f));
    layout.add (pct ("flutter", "Flutter", 18.0f));
    layout.add (pct ("wobble", "Wobble", 20.0f));
    layout.add (pct ("inertia", "Inertia", 55.0f));
    layout.add (pct ("motorDrift", "Motor Drift", 12.0f));
    layout.add (pct ("stereoDrift", "Stereo Drift", 20.0f));
    // Pitch
    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "pitch", 1 }, "Pitch",
        NormalisableRange<float> (-24.0f, 24.0f, 1.0f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("st")));
    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "fine", 1 }, "Fine",
        NormalisableRange<float> (-100.0f, 100.0f, 1.0f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("ct")));
    layout.add (pct ("formant", "Formant", 50.0f));
    layout.add (pct ("pitchMix", "Pitch Mix", 100.0f));
    layout.add (pct ("dive", "Dive", 0.0f));
    layout.add (std::make_unique<AudioParameterChoice> (
        ParameterID { "harmony", 1 }, "Harmony",
        StringArray { "Off", "-12 st", "-7 st", "-5 st", "Tritone",
                      "+5 st", "+7 st", "+12 st" }, 0));
    // Echo
    layout.add (std::make_unique<AudioParameterInt> (
        ParameterID { "echoHeads", 1 }, "Heads", 1, 8, 3));
    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "echoTime", 1 }, "Echo Time",
        NormalisableRange<float> (1.0f, 8000.0f, 1.0f, 0.35f), 375.0f,
        AudioParameterFloatAttributes().withLabel ("ms")));
    layout.add (pct ("echoFeedback", "Feedback", 45.0f));
    layout.add (pct ("echoMix", "Echo Mix", 25.0f));
    layout.add (pct ("echoDegrade", "Degrade", 45.0f));
    layout.add (std::make_unique<AudioParameterBool> (
        ParameterID { "pingPong", 1 }, "Ping-Pong", false));
    layout.add (std::make_unique<AudioParameterChoice> (
        ParameterID { "nominalSpeed", 1 }, "Nominal Speed",
        StringArray { "High", "Mid", "Low" }, 1));
    layout.add (std::make_unique<AudioParameterChoice> (
        ParameterID { "transportRate", 1 }, "Rewind/FF Rate",
        StringArray { "4x", "8x", "16x" }, 1));
    layout.add (std::make_unique<AudioParameterBool> (
        ParameterID { "echoSync", 1 }, "Echo Sync", false));
    layout.add (std::make_unique<AudioParameterChoice> (
        ParameterID { "echoDivision", 1 }, "Echo Division",
        StringArray { "1/16", "1/8", "3/16", "1/4", "3/8", "1/2",
                      "1 bar", "2 bars" }, 3));
    layout.add (std::make_unique<AudioParameterBool> (
        ParameterID { "feedbackSync", 1 }, "Feedback Sync", false));
    layout.add (std::make_unique<AudioParameterChoice> (
        ParameterID { "feedbackDecay", 1 }, "Feedback Decay",
        StringArray { "1/2 bar", "1 bar", "2 bars", "4 bars", "8 bars" }, 1));
    layout.add (std::make_unique<AudioParameterChoice> (
        ParameterID { "delayMode", 1 }, "Delay Mode",
        StringArray { "Normal", "Ping-Pong", "Reverse", "Freeze", "Dub",
                      "Multi-Tap", "Pitch Shift", "Granular", "Ducking",
                      "Slapback" }, 0));
    // Damage
    layout.add (pct ("hiss", "Hiss", 25.0f));
    layout.add (pct ("dropouts", "Dropouts", 10.0f));
    layout.add (pct ("crackle", "Crackle", 8.0f));
    layout.add (pct ("print", "Print-Through", 12.0f));
    layout.add (pct ("crosstalk", "Crosstalk", 18.0f));
    layout.add (pct ("tracking", "Tracking", 20.0f));
    return layout;
}

HBNReelMeAudioProcessor::HBNReelMeAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createLayout())
{
}

HBNReelMeAudioProcessor::FormatProfile
HBNReelMeAudioProcessor::profileFor (int format)
{
    switch (format)
    {
        case 0: return { 18000.0f, 20.0f, 0.25f, 0.45f, 0.45f, 0.70f, 0.35f, 0.0f };
        case 2: return { 19000.0f, 35.0f, 0.50f, 0.80f, 1.20f, 0.80f, 0.80f, 1.0f };
        case 3: return { 6500.0f, 55.0f, 1.60f, 1.30f, 1.60f, 1.20f, 1.50f, 1.8f };
        case 4: return { 4200.0f, 180.0f, 2.20f, 1.80f, 2.00f, 1.50f, 1.80f, 0.0f };
        case 5: return { 20000.0f, 25.0f, 0.35f, 0.55f, 0.80f, 0.75f, 0.55f, 0.65f };
        case 6: return { 10000.0f, 45.0f, 1.25f, 1.25f, 1.35f, 1.15f, 1.20f, 0.0f };
        case 7: return { 20000.0f, 15.0f, 0.08f, 0.12f, 0.18f, 0.25f, 0.65f, 0.0f };
        case 1:
        default: return { 12000.0f, 35.0f, 1.00f, 1.00f, 1.00f, 1.00f, 1.00f, 0.0f };
    }
}

bool HBNReelMeAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    return in == out && (in == juce::AudioChannelSet::mono()
                         || in == juce::AudioChannelSet::stereo());
}

void HBNReelMeAudioProcessor::prepareToPlay (double sr, int)
{
    sampleRate = sr;
    tapeSize = (int) std::ceil (kBufferSeconds * sr) + 4096;
    pitchSize = (int) std::ceil (0.30 * sr) + 4096;
    echoSize = (int) std::ceil (9.5 * sr) + 4096;
    tapeBuffer.setSize (2, tapeSize);
    pitchBuffer.setSize (2, pitchSize);
    echoBuffer.setSize (2, echoSize);
    tapeBuffer.clear();
    pitchBuffer.clear();
    echoBuffer.clear();
    writeAbs = 0.0;
    playAbs = -kMinLagSeconds * sr;
    spliceRemaining = 0;
    currentSpeed = 1.0;
    pitchWrite = 0;
    echoWrite = 0;
    pitchPhase = 0.0;
    harmonyPhase = 0.25;
    dropoutGain = 1.0f;
    dropoutRemaining = 0;
    crackleState = 0.0f;
    for (int ch = 0; ch < 2; ++ch)
        lpState[ch] = hpState[ch] = hpPrevIn[ch] = bumpState[ch]
            = formantState[ch] = echoLpState[ch] = prevPlayback[ch] = 0.0f;
    jumpCount.store (0);
    setLatencySamples ((int) std::round (kMinLagSeconds * sr));
}

float HBNReelMeAudioProcessor::readTape (int channel, double pos) const
{
    if (tapeSize <= 0) return 0.0f;
    const double base = std::floor (pos);
    const float frac = (float) (pos - base);
    const long long i0 = (long long) base;
    auto idx = [this] (long long i)
    {
        long long m = i % tapeSize;
        if (m < 0) m += tapeSize;
        return (int) m;
    };
    const float a = tapeBuffer.getSample (channel, idx (i0));
    const float b = tapeBuffer.getSample (channel, idx (i0 + 1));
    return a + (b - a) * frac;
}

float HBNReelMeAudioProcessor::readDelay (const juce::AudioBuffer<float>& buffer,
                                            int channel, double delaySamples) const
{
    const int size = buffer.getNumSamples();
    if (size <= 0) return 0.0f;
    double pos = (double) echoWrite - delaySamples;
    while (pos < 0.0) pos += size;
    const int i0 = (int) std::floor (pos) % size;
    const int i1 = (i0 + 1) % size;
    const float frac = (float) (pos - std::floor (pos));
    const float a = buffer.getSample (channel, i0);
    const float b = buffer.getSample (channel, i1);
    return a + (b - a) * frac;
}

void HBNReelMeAudioProcessor::beginSplice (double oldPosition)
{
    spliceOldAbs = oldPosition;
    spliceTotal = 256;
    spliceRemaining = spliceTotal;
}

int HBNReelMeAudioProcessor::getNumPrograms() { return presetNames().size(); }
const juce::String HBNReelMeAudioProcessor::getProgramName (int index)
{
    return presetNames()[juce::jlimit (0, presetNames().size() - 1, index)];
}
void HBNReelMeAudioProcessor::setCurrentProgram (int index)
{
    currentProgram = juce::jlimit (0, getNumPrograms() - 1, index);
    applyPreset (currentProgram);
}

void HBNReelMeAudioProcessor::applyPreset (int index)
{
    std::map<const char*, float> values;
    switch (index)
    {
        case 1: values = { { "format", 0 }, { "possession", 22 }, { "drive", 38 },
                           { "age", 8 }, { "hfLoss", 10 }, { "wow", 12 },
                           { "flutter", 8 }, { "hiss", 8 }, { "dropouts", 2 },
                           { "echoMix", 18 } }; break;
        case 3: values = { { "format", 2 }, { "possession", 82 }, { "drive", 48 },
                           { "age", 42 }, { "hfLoss", 28 }, { "wow", 42 },
                           { "flutter", 48 }, { "hiss", 30 }, { "dropouts", 24 },
                           { "tracking", 55 } }; break;
        case 4: values = { { "format", 3 }, { "possession", 109 }, { "drive", 62 },
                           { "age", 68 }, { "hfLoss", 72 }, { "wow", 58 },
                           { "flutter", 66 }, { "hiss", 58 }, { "dropouts", 42 },
                           { "tracking", 78 }, { "crackle", 28 } }; break;
        case 5: values = { { "format", 4 }, { "possession", 100 }, { "drive", 70 },
                           { "age", 58 }, { "hfLoss", 82 }, { "wow", 72 },
                           { "flutter", 64 }, { "hiss", 72 }, { "dropouts", 38 },
                           { "crackle", 34 } }; break;
        case 6: values = { { "format", 1 }, { "possession", 149 }, { "drive", 84 },
                           { "bias", 13 }, { "age", 91 }, { "hfLoss", 76 },
                           { "azimuth", 64 }, { "wow", 82 }, { "flutter", 74 },
                           { "wobble", 93 }, { "hiss", 76 }, { "dropouts", 82 },
                           { "crackle", 64 }, { "print", 58 }, { "echoFeedback", 88 },
                           { "echoMix", 42 }, { "pitch", -7 } }; break;
        case 7: values = { { "format", 5 }, { "possession", 40 }, { "drive", 42 },
                           { "age", 18 }, { "hfLoss", 14 }, { "wow", 20 },
                           { "flutter", 24 }, { "hiss", 16 }, { "dropouts", 8 },
                           { "tracking", 30 } }; break;
        case 8: values = { { "format", 6 }, { "possession", 87 }, { "drive", 58 },
                           { "age", 52 }, { "hfLoss", 48 }, { "wow", 55 },
                           { "flutter", 50 }, { "hiss", 48 }, { "dropouts", 26 },
                           { "crosstalk", 72 } }; break;
        case 9: values = { { "format", 7 }, { "possession", 18 }, { "drive", 12 },
                           { "age", 6 }, { "hfLoss", 4 }, { "wow", 5 },
                           { "flutter", 5 }, { "hiss", 4 }, { "dropouts", 14 } }; break;
        case 0: values = { { "format", 1 }, { "possession", 20 }, { "drive", 35 },
                           { "bias", 50 }, { "age", 10 }, { "hfLoss", 15 },
                           { "azimuth", 5 }, { "headBump", 40 }, { "wow", 15 },
                           { "flutter", 10 }, { "wobble", 10 }, { "inertia", 55 },
                           { "motorDrift", 8 }, { "stereoDrift", 10 },
                           { "pitch", 0 }, { "fine", 0 }, { "formant", 50 },
                           { "pitchMix", 100 }, { "dive", 0 }, { "harmony", 0 },
                           { "echoHeads", 3 }, { "echoTime", 375 },
                           { "echoFeedback", 45 }, { "echoMix", 0 },
                           { "echoDegrade", 35 }, { "pingPong", 0 },
                           { "echoSync", 0 }, { "feedbackSync", 0 },
                           { "delayMode", 0 }, { "nominalSpeed", 1 },
                           { "transportRate", 1 }, { "hiss", 15 },
                           { "dropouts", 5 }, { "crackle", 4 }, { "print", 8 },
                           { "crosstalk", 10 }, { "tracking", 10 },
                           { "limiter", 70 }, { "output", -2 },
                           { "jumpBars", 4 } }; break;
        case 2:
        default: values = { { "format", 1 }, { "possession", 51 }, { "drive", 46 },
                            { "age", 24 }, { "hfLoss", 32 }, { "wow", 28 },
                            { "flutter", 20 }, { "hiss", 28 }, { "dropouts", 10 },
                            { "echoMix", 22 } }; break;
    }
    values["transport"] = 0.0f;
    values["speed"] = 1.0f;
    values["mix"] = 100.0f;
    if (index != 6) values["pitch"] = 0.0f;
    for (auto& [id, value] : values)
        if (auto* p = apvts.getParameter (id))
            p->setValueNotifyingHost (p->convertTo0to1 (value));
}

void HBNReelMeAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                              juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    if (numSamples <= 0 || numChannels <= 0 || tapeSize <= 0) return;

    auto val = [this] (const char* id)
    { return apvts.getRawParameterValue (id)->load(); };

    const int format = juce::jlimit (0, 7, (int) std::round (val ("format")));
    const int transport = juce::jlimit (0, 4, (int) std::round (val ("transport")));
    auto profile = profileFor (format);
    const int nominal = juce::jlimit (0, 2, (int) std::round (val ("nominalSpeed")));
    if (nominal == 0)
    {
        profile.bandwidthHz *= 1.15f; profile.hissScale *= 0.80f;
        profile.wowScale *= 0.80f; profile.flutterScale *= 0.85f;
        profile.saturationScale *= 0.85f;
    }
    else if (nominal == 2)
    {
        profile.bandwidthHz *= 0.55f; profile.hissScale *= 1.40f;
        profile.wowScale *= 1.50f; profile.flutterScale *= 1.35f;
        profile.saturationScale *= 1.30f;
    }
    // Possession 0-200% recalibrado: 0-100 musical, 100-200 extremo.
    const float possessionRaw = juce::jlimit (0.0f, 200.0f, val ("possession"));
    const float possession = possessionRaw <= 100.0f
        ? (possessionRaw / 100.0f) * 0.55f
        : 0.55f + ((possessionRaw - 100.0f) / 100.0f) * 0.75f;
    const float speedParam = val ("speed");
    const float mix = clamp01 (val ("mix") / 100.0f);
    const float outputGain = juce::Decibels::decibelsToGain (val ("output"));
    const bool bypass = val ("bypass") > 0.5f;

    double bpm = 120.0;
    if (auto* playhead = getPlayHead())
        if (auto pos = playhead->getPosition())
            if (pos->getBpm().hasValue() && *pos->getBpm() > 20.0)
                bpm = *pos->getBpm();
    const double jumpSamples = juce::jmin (
        (double) tapeSize * 0.80,
        (double) val ("jumpBars") * 4.0 * 60.0 / bpm * sampleRate);
    const double minLag = kMinLagSeconds * sampleRate;

    if (resetRequested.exchange (false))
    {
        // Reset duro: borra la cache de cinta/eco/pitch y vuelve al vivo
        // de inmediato, sin la inercia musical de Return Live.
        tapeBuffer.clear();
        pitchBuffer.clear();
        echoBuffer.clear();
        writeAbs = 0.0;
        playAbs = -minLag;
        spliceRemaining = 0;
        currentSpeed = speedParam;
        pitchWrite = 0;
        echoWrite = 0;
        dropoutGain = 1.0f;
        dropoutRemaining = 0;
        crackleState = 0.0f;
        limiterEnvelope = 0.0f;
        limiterGain = 1.0f;
        jumpCount.store (0);
        dubThrowRemaining = 0;
        dubThrowActivity.store (0.0f);
        for (int ch = 0; ch < 2; ++ch)
            lpState[ch] = hpState[ch] = hpPrevIn[ch] = bumpState[ch]
                = formantState[ch] = echoLpState[ch] = prevPlayback[ch] = 0.0f;
    }
    if (dubThrowRequested.exchange (false))
        dubThrowRemaining = (int) juce::jmax (
            0.5 * sampleRate, val ("echoTime") / 1000.0 * sampleRate * 2.0);
    if (returnLiveRequested.exchange (false))
    {
        beginSplice (playAbs);
        playAbs = writeAbs - minLag;
    }

    double targetSpeed = speedParam;
    const double rateChoices[] = { 4.0, 8.0, 16.0 };
    const double extreme = rateChoices[juce::jlimit (
        0, 2, (int) std::round (val ("transportRate")))]
        * (1.0 + possession * 0.25);
    if (transport == 1) targetSpeed = 0.0;
    else if (transport == 2) targetSpeed = -extreme;
    else if (transport == 3) targetSpeed = extreme;
    else if (transport == 4) targetSpeed = -speedParam;

    const double inertiaNorm = val ("inertia") / 100.0;
    const double tau = 0.02 + std::pow (inertiaNorm, 1.5) * 0.90;
    const double speedAlpha = 1.0 - std::exp (-1.0 / (sampleRate * tau));

    const float driveNorm = clamp01 (val ("drive") / 100.0f);
    const float recordGain = 1.0f + driveNorm * 5.0f * profile.saturationScale
                             * (0.65f + possession * 0.8f);
    const float biasOffset = (val ("bias") - 50.0f) / 50.0f * 0.10f;
    const float ageNorm = clamp01 (val ("age") / 100.0f);
    const float hfNorm = clamp01 (val ("hfLoss") / 100.0f);
    float cutoff = profile.bandwidthHz
                   * std::pow (0.08f, hfNorm * 0.75f + ageNorm * 0.45f
                                            + possession * 0.22f);
    cutoff = juce::jmax (700.0f, cutoff);
    const float lpCoeff = onePoleCoeff (cutoff, sampleRate);
    const float hpCoeff = onePoleCoeff (profile.lowCutHz + ageNorm * 90.0f,
                                        sampleRate);
    const float bumpCoeff = onePoleCoeff (95.0f, sampleRate);
    const float bumpAmount = clamp01 (val ("headBump") / 100.0f) * 0.55f;

    const float wowDepth = clamp01 (val ("wow") / 100.0f) * 0.014f
                           * profile.wowScale * (0.30f + possession * 2.0f);
    const float flutterDepth = clamp01 (val ("flutter") / 100.0f) * 0.006f
                               * profile.flutterScale * (0.30f + possession * 2.2f);
    const float wobbleDepth = clamp01 (val ("wobble") / 100.0f) * 0.018f
                              * (0.20f + possession * 2.4f);
    const float driftDepth = clamp01 (val ("motorDrift") / 100.0f) * 0.012f
                             * (0.25f + possession * 2.0f);

    const float pitchSemitones = val ("pitch") + val ("fine") / 100.0f
                                 - clamp01 (val ("dive") / 100.0f) * 12.0f;
    const double pitchRatio = std::pow (2.0, pitchSemitones / 12.0);
    const int harmonyIndex = (int) std::round (val ("harmony"));
    const float harmonySemitones[] = { 0, -12, -7, -5, 6, 5, 7, 12 };
    const double harmonyRatio = std::pow (
        2.0, harmonySemitones[juce::jlimit (0, 7, harmonyIndex)] / 12.0);
    const float pitchMix = clamp01 (val ("pitchMix") / 100.0f);
    const float formantNorm = val ("formant") / 100.0f;

    const int delayMode = juce::jlimit (0, 9, (int) std::round (val ("delayMode")));
    int echoHeads = juce::jlimit (1, 8, (int) std::round (val ("echoHeads")));
    if (delayMode == 5) echoHeads = 8;       // Multi-Tap
    if (delayMode == 9) echoHeads = 1;       // Slapback
    const double divisionBeats[] = { 0.25, 0.5, 0.75, 1.0, 1.5, 2.0, 4.0, 8.0 };
    const double division = divisionBeats[juce::jlimit (
        0, 7, (int) std::round (val ("echoDivision")))];
    double echoDelay = val ("echoTime") / 1000.0 * sampleRate;
    if (val ("echoSync") > 0.5f)
        echoDelay = division * 60.0 / bpm * sampleRate;
    if (delayMode == 9)
        echoDelay = juce::jmin (echoDelay, 0.120 * sampleRate);
    echoDelay = juce::jlimit (0.001 * sampleRate, 8.0 * sampleRate, echoDelay);
    float echoFeedback = clamp01 (val ("echoFeedback") / 100.0f) * 0.92f;
    if (val ("echoSync") > 0.5f) // SYNC encadena Time y Feedback
    {
        const double decayBars[] = { 0.5, 1.0, 2.0, 4.0, 8.0 };
        const double bars = decayBars[juce::jlimit (
            0, 4, (int) std::round (val ("feedbackDecay")))];
        const double decaySeconds = juce::jmax (bars * 4.0 * 60.0 / bpm, 0.05);
        const double delaySeconds = juce::jmax (echoDelay / sampleRate, 0.001);
        echoFeedback = (float) juce::jlimit (
            0.05, 0.95, std::pow (0.001, delaySeconds / decaySeconds));
    }
    if (delayMode == 3) echoFeedback = 0.98f;  // Freeze
    if (delayMode == 4) echoFeedback = juce::jmax (echoFeedback, 0.90f); // Dub
    const float echoMix = clamp01 (val ("echoMix") / 100.0f);
    const float echoLpCoeff = onePoleCoeff (
        juce::jmap (clamp01 (val ("echoDegrade") / 100.0f), 9000.0f, 900.0f),
        sampleRate);
    const bool pingPong = val ("pingPong") > 0.5f || delayMode == 1;

    const float hissAmount = clamp01 (val ("hiss") / 100.0f) * 0.014f
                             * profile.hissScale * (0.35f + possession * 1.5f);
    const float crackleAmount = clamp01 (val ("crackle") / 100.0f)
                                * (0.25f + possession * 1.8f);
    const float printAmount = clamp01 (val ("print") / 100.0f) * 0.85f;
    const float crosstalk = clamp01 (val ("crosstalk") / 100.0f) * 0.35f;
    const float trackingAmount = clamp01 (val ("tracking") / 100.0f)
                                 * profile.trackingScale
                                 * (0.25f + possession * 1.7f);
    const float dropoutNorm = clamp01 (val ("dropouts") / 100.0f);

    auto random01 = [this]
    { return (float) (rng() & 0xffffff) / (float) 0x1000000; };
    auto randomBipolar = [&] { return random01() * 2.0f - 1.0f; };

    float blockPeak = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        float dry[2] = { buffer.getSample (0, i),
                         numChannels > 1 ? buffer.getSample (1, i)
                                         : buffer.getSample (0, i) };

        // Grabacion en cinta: saturacion + bias.
        const int writeIndex = (int) ((long long) writeAbs % tapeSize);
        for (int ch = 0; ch < 2; ++ch)
        {
            float recorded = std::tanh (dry[ch] * recordGain + biasOffset);
            recorded -= std::tanh (biasOffset) * 0.35f;
            recorded /= (0.72f + driveNorm * 0.55f);
            tapeBuffer.setSample (ch, writeIndex, recorded);
        }
        ++writeAbs;

        // Transporte con inercia + inestabilidad.
        currentSpeed += (targetSpeed - currentSpeed) * speedAlpha;
        wowPhase += 2.0 * juce::MathConstants<double>::pi * 0.55 / sampleRate;
        flutterPhase += 2.0 * juce::MathConstants<double>::pi * 7.3 / sampleRate;
        wobbleState += (randomBipolar() - wobbleState) * 0.00045f;
        driftState += (randomBipolar() - driftState) * 0.000035f;
        const double motionScale = juce::jmin (1.0, std::abs (currentSpeed));
        const double instSpeed = currentSpeed
            + motionScale * (std::sin (wowPhase) * wowDepth
                             + std::sin (flutterPhase) * flutterDepth
                             + wobbleState * wobbleDepth
                             + driftState * driftDepth);
        playAbs += instSpeed;
        if (spliceRemaining > 0) spliceOldAbs += instSpeed;

        double lag = writeAbs - playAbs;
        if (lag < minLag && currentSpeed > 1.02)
        {
            // Salto hacia atras: la cinta se empalma consigo misma.
            beginSplice (playAbs);
            playAbs -= jumpSamples;
            jumpCount.fetch_add (1);
            lag = writeAbs - playAbs;
        }
        else if (lag > (double) tapeSize - sampleRate)
        {
            beginSplice (playAbs);
            playAbs = writeAbs - ((double) tapeSize - sampleRate);
            lag = writeAbs - playAbs;
        }

        const float azimuthOffset = clamp01 (val ("azimuth") / 100.0f) * 36.0f;
        const float stereoOffset = (float) std::sin (wowPhase + 1.5708)
                                   * clamp01 (val ("stereoDrift") / 100.0f) * 18.0f;
        float playback[2];
        for (int ch = 0; ch < 2; ++ch)
        {
            const double offset = ch == 0 ? -stereoOffset
                                          : azimuthOffset + stereoOffset;
            float v = readTape (ch, playAbs + offset);
            if (spliceRemaining > 0)
            {
                const float old = readTape (ch, spliceOldAbs + offset);
                const float fade = 1.0f - (float) spliceRemaining
                                              / (float) spliceTotal;
                v = old * (1.0f - fade) + v * fade;
            }
            // Print-through: fantasma antes/despues.
            if (printAmount > 0.001f)
            {
                v += readTape (ch, playAbs - 0.38 * sampleRate) * printAmount;
                v += readTape (ch, playAbs - 0.76 * sampleRate) * printAmount * 0.45f;
                if (lag > 0.45 * sampleRate)
                    v += readTape (ch, playAbs + 0.38 * sampleRate)
                         * printAmount * 0.7f;
            }
            playback[ch] = v;
        }
        if (spliceRemaining > 0) --spliceRemaining;

        // Dropouts aleatorios.
        if (dropoutRemaining <= 0)
        {
            const float probability = dropoutNorm * profile.dropoutScale
                                      * (0.25f + possession * 1.6f)
                                      * 0.45f / (float) sampleRate;
            if (random01() < probability)
            {
                dropoutRemaining = (int) ((0.02f + random01() * 0.28f)
                                          * (float) sampleRate);
                dropoutTarget = 0.03f + random01() * 0.35f;
            }
            else dropoutTarget = 1.0f;
        }
        else --dropoutRemaining;
        dropoutGain += (dropoutTarget - dropoutGain) * 0.004f;

        trackingPhase += (0.37 + possession * 0.85) / sampleRate;
        const bool trackingBurst = profile.trackingScale > 0.0f
                                   && std::fmod (trackingPhase, 1.0) < 0.055;
        humPhase += 2.0 * juce::MathConstants<double>::pi * 60.0 / sampleRate;
        if (random01() < crackleAmount * 0.00045f)
            crackleState = randomBipolar() * (0.15f + random01() * 0.55f);
        crackleState *= 0.82f;

        float wet[2];
        for (int ch = 0; ch < 2; ++ch)
        {
            float v = playback[ch] * dropoutGain;
            lpState[ch] += lpCoeff * (v - lpState[ch]);
            v = lpState[ch];
            hpState[ch] += hpCoeff * (v - hpState[ch]);
            v -= hpState[ch];
            bumpState[ch] += bumpCoeff * (v - bumpState[ch]);
            v += bumpState[ch] * bumpAmount;
            if (trackingBurst)
                v = v * (1.0f - trackingAmount * 0.35f)
                    + randomBipolar() * trackingAmount * 0.055f
                    + (v - prevPlayback[ch]) * trackingAmount * 0.8f;
            prevPlayback[ch] = v;
            v += randomBipolar() * hissAmount;
            v += (float) (std::sin (humPhase)
                          + 0.45 * std::sin (humPhase * 2.0))
                 * hissAmount * 0.22f;
            v += crackleState * crackleAmount * 0.35f;
            wet[ch] = v;
        }
        const float left = wet[0] * (1.0f - crosstalk) + wet[1] * crosstalk;
        const float right = wet[1] * (1.0f - crosstalk) + wet[0] * crosstalk;
        wet[0] = left;
        wet[1] = right;

        // Pitch shifter granular (dos granos con ventana Hann).
        for (int ch = 0; ch < 2; ++ch)
            pitchBuffer.setSample (ch, pitchWrite, wet[ch]);
        auto advancePitchPhase = [] (double ratio, double& phase)
        {
            phase += (1.0 - ratio) / 2048.0;
            while (phase >= 1.0) phase -= 1.0;
            while (phase < 0.0) phase += 1.0;
        };
        auto readPitch = [&] (int ch, double phase)
        {
            const double window = 2048.0;
            float out = 0.0f;
            for (int grain = 0; grain < 2; ++grain)
            {
                double p = phase + grain * 0.5;
                if (p >= 1.0) p -= 1.0;
                const double delay = 64.0 + p * window;
                double pos = (double) pitchWrite - delay;
                while (pos < 0.0) pos += pitchSize;
                const int i0 = (int) std::floor (pos) % pitchSize;
                const int i1 = (i0 + 1) % pitchSize;
                const float frac = (float) (pos - std::floor (pos));
                const float sample = pitchBuffer.getSample (ch, i0)
                    + (pitchBuffer.getSample (ch, i1)
                       - pitchBuffer.getSample (ch, i0)) * frac;
                const float windowGain = 0.5f - 0.5f
                    * std::cos (2.0f * kPi * (float) p);
                out += sample * windowGain;
            }
            return out;
        };
        float pitched[2];
        const bool pitchActive = std::abs (pitchSemitones) > 0.02f;
        if (pitchActive) advancePitchPhase (pitchRatio, pitchPhase);
        if (harmonyIndex != 0) advancePitchPhase (harmonyRatio, harmonyPhase);
        for (int ch = 0; ch < 2; ++ch)
        {
            float p = pitchActive ? readPitch (ch, pitchPhase) : wet[ch];
            if (harmonyIndex != 0)
                p += readPitch (ch, harmonyPhase) * 0.38f;
            pitched[ch] = wet[ch] * (1.0f - pitchMix) + p * pitchMix;
            formantState[ch] += 0.08f * (pitched[ch] - formantState[ch]);
            pitched[ch] += (pitched[ch] - formantState[ch])
                           * (formantNorm - 0.5f) * 0.65f;
        }
        pitchWrite = (pitchWrite + 1) % pitchSize;

        // Tape echo multi-cabeza.
        float echoOut[2] = { 0.0f, 0.0f };
        float fullTap[2] = { 0.0f, 0.0f };
        for (int head = 1; head <= echoHeads; ++head)
        {
            const double fraction = (double) head / (double) echoHeads;
            double modulatedDelay = echoDelay * fraction
                * (1.0 + std::sin (flutterPhase) * flutterDepth * 2.0);
            if (delayMode == 2) // Reverse: la ventana se lee al reves
            {
                reversePhase += 1.0 / juce::jmax (echoDelay, 1.0);
                const double frac = reversePhase - std::floor (reversePhase);
                modulatedDelay = echoDelay * (1.0 - frac) * fraction;
            }
            else if (delayMode == 6) // Pitch Shift: tap que sube de tono
            {
                reversePhase += 0.5 / juce::jmax (echoDelay, 1.0);
                const double frac = reversePhase - std::floor (reversePhase);
                modulatedDelay = echoDelay * fraction * (1.0 - 0.5 * frac);
            }
            else if (delayMode == 7) // Granular: offsets pseudoaleatorios
            {
                const double jitter = std::sin ((double) head * 12.9898
                    + std::floor ((double) echoWrite / (0.05 * sampleRate)) * 78.233);
                modulatedDelay = echoDelay * fraction * (0.75 + 0.25 * jitter);
            }
            modulatedDelay = juce::jlimit (1.0, 8.5 * sampleRate, modulatedDelay);
            const float gain = 1.0f / (float) echoHeads
                               * (1.15f - 0.35f * (float) fraction);
            for (int ch = 0; ch < 2; ++ch)
            {
                const float tap = readDelay (echoBuffer, ch, modulatedDelay);
                echoOut[ch] += tap * gain;
                if (head == echoHeads) fullTap[ch] = tap;
            }
        }
        const bool dubThrowActive = dubThrowRemaining > 0;
        if (dubThrowActive) --dubThrowRemaining;
        const float effectiveFeedback = dubThrowActive
            ? juce::jmax (echoFeedback, 0.88f) : echoFeedback;
        float effectiveEchoMix = dubThrowActive
            ? juce::jmax (echoMix, 0.65f) : echoMix;
        if (delayMode == 8) // Ducking: el eco se aparta cuando entra senal
        {
            const float dryPeak = juce::jmax (std::abs (dry[0]), std::abs (dry[1]));
            duckEnvelope += (dryPeak - duckEnvelope)
                            * (dryPeak > duckEnvelope ? 0.01f : 0.0005f);
            effectiveEchoMix *= juce::jlimit (0.05f, 1.0f, 1.0f - duckEnvelope * 1.6f);
        }
        for (int ch = 0; ch < 2; ++ch)
        {
            const int feedbackChannel = pingPong ? 1 - ch : ch;
            echoLpState[ch] += echoLpCoeff
                               * (fullTap[feedbackChannel] - echoLpState[ch]);
            const float send = delayMode == 3 ? 0.0f  // Freeze no admite entrada
                : pitched[ch] * (dubThrowActive ? 2.5f : 1.0f);
            const float echoIn = send
                                 + echoLpState[ch] * effectiveFeedback;
            echoBuffer.setSample (ch, echoWrite, softCeiling (echoIn));
        }
        echoWrite = (echoWrite + 1) % echoSize;

        // Master Mix va antes del limitador calido final.
        float mixed[2];
        for (int ch = 0; ch < 2; ++ch)
        {
            const float wetSample = pitched[ch] + echoOut[ch] * effectiveEchoMix;
            mixed[ch] = bypass ? dry[ch]
                               : dry[ch] * (1.0f - mix) + wetSample * mix;
        }
        const float limiterAmount = clamp01 (val ("limiter") / 100.0f);
        float warmed[2];
        if (limiterAmount > 0.001f && ! bypass)
        {
            const float drive = 1.0f + limiterAmount * 3.4f;
            const float norm = 0.58f + limiterAmount * 0.30f;
            float peak = 0.0f;
            for (int ch = 0; ch < 2; ++ch)
            {
                warmed[ch] = std::tanh (mixed[ch] * outputGain * drive) / norm;
                peak = juce::jmax (peak, std::abs (warmed[ch]));
            }
            const float attack = 0.45f;
            const float release = 0.0009f;
            limiterEnvelope += (peak - limiterEnvelope)
                               * (peak > limiterEnvelope ? attack : release);
            const float ceiling = 0.97f;
            const float desiredGain = limiterEnvelope > ceiling
                ? ceiling / limiterEnvelope : 1.0f;
            limiterGain += (desiredGain - limiterGain)
                           * (desiredGain < limiterGain ? 0.55f : 0.0012f);
            limiterGainReduction.store (1.0f - limiterGain);
        }
        else
        {
            warmed[0] = mixed[0] * outputGain;
            warmed[1] = mixed[1] * outputGain;
            limiterGain = 1.0f;
            limiterGainReduction.store (0.0f);
        }
        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float out = softCeiling (warmed[ch] * limiterGain);
            buffer.setSample (ch, i, out);
            blockPeak = juce::jmax (blockPeak, std::abs (out));
        }
    }

    dubThrowActivity.store (dubThrowRemaining > 0 ? 1.0f : 0.0f);
    lagSeconds.store ((float) ((writeAbs - playAbs) / sampleRate));
    currentSpeedUi.store ((float) currentSpeed);
    outputLevel.store (juce::jmax (blockPeak, outputLevel.load() * 0.82f));
}

juce::AudioProcessorEditor* HBNReelMeAudioProcessor::createEditor()
{
    return new HBNReelMeAudioProcessorEditor (*this);
}

void HBNReelMeAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}
void HBNReelMeAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}
juce::AudioProcessorParameter* HBNReelMeAudioProcessor::getBypassParameter() const
{
    return apvts.getParameter ("bypass");
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new HBNReelMeAudioProcessor();
}
