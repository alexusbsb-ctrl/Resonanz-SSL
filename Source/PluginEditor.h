#pragma once

#include "PluginProcessor.h"

#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_extra/juce_gui_extra.h>

#include <array>
#include <memory>

class ResonanzLookAndFeel : public juce::LookAndFeel_V4 {
 public:
  ResonanzLookAndFeel();

  void drawRotarySlider(
      juce::Graphics& g,
      int x,
      int y,
      int width,
      int height,
      float sliderPosProportional,
      float rotaryStartAngle,
      float rotaryEndAngle,
      juce::Slider& slider) override;
};

class ResonanzAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer {
 public:
  explicit ResonanzAudioProcessorEditor(ResonanzAudioProcessor& p);
  ~ResonanzAudioProcessorEditor() override;

  void paint(juce::Graphics& g) override;
  void resized() override;

 private:
  struct KnobUnit {
    juce::Slider slider;
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
  };

  void timerCallback() override;
  void setupKnob(KnobUnit& unit, const juce::String& paramId, const juce::String& caption, const juce::String& suffix);

  ResonanzAudioProcessor& processorRef;
  ResonanzLookAndFeel lookAndFeel;

  juce::ComboBox presetBox;
  juce::Label voiceLabel;

  std::array<KnobUnit, 13> knobs;
  juce::TextButton unaCordaBtn{"Una Corda (CC67)"};
  juce::TextButton sostenutoBtn{"Sostenuto (CC66)"};
  juce::TextButton sustainBtn{"Sustain (CC64)"};
  juce::MidiKeyboardComponent keyboard;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ResonanzAudioProcessorEditor)
};