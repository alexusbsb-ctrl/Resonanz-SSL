#pragma once
#include "PluginProcessor.h"

class VintageLnF : public juce::LookAndFeel_V4 {
public:
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
};

// Medidor de LEDs estilo console. Modo nível: value = RMS linear (0 VU = -14 dBFS).
// Modo GR: value = redução de ganho em dB (acende de cima para baixo).
class VUMeter : public juce::Component {
public:
    float value = 0; juce::String label; bool grMode = false;
    void paint (juce::Graphics&) override;
};

class ResonanzSSLAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit ResonanzSSLAudioProcessorEditor (ResonanzSSLAudioProcessor&);
    ~ResonanzSSLAudioProcessorEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override;
    ResonanzSSLAudioProcessor& proc;
    VintageLnF lnf;
    VUMeter vuL, vuR, vuGR;
    juce::OwnedArray<juce::Slider> knobs;
    juce::OwnedArray<juce::Label> labels;
    juce::OwnedArray<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    juce::ComboBox ratio, attack, release, presetBox;
    juce::ToggleButton clipBtn { "SAFETY CLIP" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> rA, aA, reA;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> cA;
    // Botões de console: EQ, DYN, SOLO, CUT, DIM + fader
    juce::TextButton eqBtn { "EQ" }, dynBtn { "DYN" }, soloBtn { "SOLO" }, cutBtn { "CUT" }, dimBtn { "DIM" };
    juce::OwnedArray<juce::AudioProcessorValueTreeState::ButtonAttachment> btnAtt;
    juce::Slider fader { juce::Slider::LinearVertical, juce::Slider::TextBoxBelow };
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> fA;
};
