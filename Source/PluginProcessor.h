#pragma once
#include <JuceHeader.h>

// Modelo físico simplificado de um canal + bus compressor estilo console SSL anos 80
struct TransformerModel {           // histerese/saturação de transformador + não linearidade de op-amp
    float state = 0.f, hp = 0.f;
    float process (float x, float drive) {
        float in = x * drive;
        float y = std::tanh (in + 0.12f * state);         // memória magnética (histerese aprox.)
        state = 0.995f * state + 0.005f * (in - y);
        y += 0.02f * in * in * (in > 0 ? 1.f : -0.6f);    // assimetria -> harmônicos pares
        float out = y - hp; hp += 0.0005f * out;          // acoplamento DC (capacitor)
        return out / juce::jmax (1.f, drive * 0.8f);
    }
};

class ResonanzSSLAudioProcessor : public juce::AudioProcessor {
public:
    ResonanzSSLAudioProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Resonanz SSL"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> vuL { 0 }, vuR { 0 }, grMeter { 0 };
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void updateFilters();
    using Filter = juce::dsp::IIR::Filter<float>;
    std::array<Filter, 2> hpf, low, lmid, hmid, high;
    std::array<TransformerModel, 2> pre, outT;
    juce::dsp::Oversampling<float> os { 2, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR };
    double sr = 44100;
    float postGain = 1, compEnv = 0, limEnv = 1, vuState[2] {};
    int currentProgram = 0;
};
