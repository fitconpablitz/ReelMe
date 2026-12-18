#pragma once
#include <juce_core/juce_core.h>
#include <juce_data_structures/juce_data_structures.h>
#include <juce_events/juce_events.h>
#include <juce_graphics/juce_graphics.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>
#include <array>
#include <random>

// HBN Reel Me v0.3.0 (antes TapeDeck)
// Maquina de cinta hibrida: emulacion realista (reel / cassette / VHS /
// microcassette) + transporte creativo imposible (rewind, fast-forward,
// reverse, tape stop, salto hacia atras al alcanzar el borde en vivo).
// El corazon es un buffer circular de 60 s que graba siempre; la cabeza
// de reproduccion se mueve sobre ese material.
class HBNReelMeAudioProcessor : public juce::AudioProcessor
{
public:
    HBNReelMeAudioProcessor();
    ~HBNReelMeAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "HBN Reel Me"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;
    juce::AudioProcessorParameter* getBypassParameter() const override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static const juce::StringArray& formatNames();
    static const juce::StringArray& transportNames();
    static const juce::StringArray& presetNames();

    // Estado para la UI / pruebas.
    std::atomic<float> lagSeconds { 0.12f };
    std::atomic<float> currentSpeedUi { 1.0f };
    std::atomic<float> outputLevel { 0.0f };
    std::atomic<int> jumpCount { 0 };
    std::atomic<bool> returnLiveRequested { false };
    std::atomic<bool> resetRequested { false };
    std::atomic<bool> dubThrowRequested { false };
    std::atomic<float> dubThrowActivity { 0.0f };
    std::atomic<float> limiterGainReduction { 0.0f };

private:
    struct FormatProfile
    {
        float bandwidthHz;
        float lowCutHz;
        float hissScale;
        float wowScale;
        float flutterScale;
        float saturationScale;
        float dropoutScale;
        float trackingScale;
    };
    static FormatProfile profileFor (int format);

    float readTape (int channel, double absolutePosition) const;
    float readDelay (const juce::AudioBuffer<float>& buffer, int channel,
                     double delaySamples) const;
    void beginSplice (double oldPosition);
    void applyPreset (int index);

    double sampleRate = 48000.0;
    static constexpr double kBufferSeconds = 60.0;
    static constexpr double kMinLagSeconds = 0.12;

    juce::AudioBuffer<float> tapeBuffer;
    juce::AudioBuffer<float> pitchBuffer;
    juce::AudioBuffer<float> echoBuffer;
    int tapeSize = 0;
    int pitchSize = 0;
    int echoSize = 0;
    double writeAbs = 0.0;
    double playAbs = 0.0;
    double spliceOldAbs = 0.0;
    int spliceRemaining = 0;
    int spliceTotal = 1;
    double currentSpeed = 1.0;

    // Filtros de reproduccion (1 polo) y estados auxiliares.
    float lpState[2] = { 0.0f, 0.0f };
    float hpState[2] = { 0.0f, 0.0f };
    float hpPrevIn[2] = { 0.0f, 0.0f };
    float bumpState[2] = { 0.0f, 0.0f };
    float formantState[2] = { 0.0f, 0.0f };
    float echoLpState[2] = { 0.0f, 0.0f };
    float prevPlayback[2] = { 0.0f, 0.0f };

    double wowPhase = 0.0;
    double flutterPhase = 0.0;
    double trackingPhase = 0.0;
    double humPhase = 0.0;
    float wobbleState = 0.0f;
    float driftState = 0.0f;
    float dropoutGain = 1.0f;
    int dropoutRemaining = 0;
    float dropoutTarget = 1.0f;
    float crackleState = 0.0f;

    // Pitch shifter granular de dos granos.
    int pitchWrite = 0;
    double pitchPhase = 0.0;
    double harmonyPhase = 0.25;
    int echoWrite = 0;
    int dubThrowRemaining = 0;
    double reversePhase = 0.0;
    float duckEnvelope = 0.0f;

    float limiterEnvelope = 0.0f;
    float limiterGain = 1.0f;
    std::mt19937 rng { 0x48424e54u };
    int currentProgram = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HBNReelMeAudioProcessor)
};
