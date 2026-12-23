#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "GrainEngine.h"

class ExpProcessor : public juce::AudioProcessor {
public:
    ExpProcessor();
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Expericiencia"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override;
    int getCurrentProgram() override { return program; }
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int) override;
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> level { 0.0f };
    std::array<std::atomic<float>, GrainEngine::maxGrains> vizAge, vizPan, vizPitch; // edad < 0 = inactivo

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    float v(const char* id) const { return apvts.getRawParameterValue(id)->load(); }
    void processChunk(juce::dsp::AudioBlock<float>, double bpm, double ppq, bool playing);

    GrainEngine engine;
    juce::Reverb reverb;
    juce::dsp::Chorus<float> chorus;
    juce::dsp::Compressor<float> comp;
    juce::dsp::StateVariableTPTFilter<float> filter;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> echo;
    juce::AudioBuffer<float> wet;
    juce::SmoothedValue<float> mix, gain, echoTime;
    double sr = 44100, lfoPhase = 0, freeBeat = 0;
    long long lastStep = -1;
    float held[2] {}; int holdCount = 0, program = 0;
};
