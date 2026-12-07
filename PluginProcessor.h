#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

class BuildupProcessor : public juce::AudioProcessor
{
public:
    BuildupProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Noxenz Build"; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    float param (const char* id) const { return apvts.getRawParameterValue (id)->load(); }

    double sr = 44100.0;
    int maxDelaySamples = 1;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> buildSmooth, delaySmooth;
    juce::dsp::StateVariableTPTFilter<float> hp, noiseHp;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delay { 4096 };
    juce::dsp::Limiter<float> limiter;
    juce::Reverb reverb;
    juce::AudioBuffer<float> revBuf;
    std::vector<float> buildValues;
    juce::Random rndL, rndR;

    float fbLpL = 0.f, fbLpR = 0.f, playFade = 0.f;
    double gatePhase = 0.0;
};
