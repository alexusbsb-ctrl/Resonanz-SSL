#pragma once

#include "PianoPhysics.h"
#include "PianoSynthEngine.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>

#include <atomic>

class ResonanzAudioProcessor : public juce::AudioProcessor {
 public:
  ResonanzAudioProcessor();
  ~ResonanzAudioProcessor() override = default;

  void prepareToPlay(double sampleRate, int samplesPerBlock) override;
  void releaseResources() override;
  bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
  void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

  juce::AudioProcessorEditor* createEditor() override;
  bool hasEditor() const override { return true; }

  const juce::String getName() const override { return JucePlugin_Name; }
  bool acceptsMidi() const override { return true; }
  bool producesMidi() const override { return false; }
  bool isMidiEffect() const override { return false; }
  double getTailLengthSeconds() const override { return 6.0; }

  int getNumPrograms() override { return static_cast<int>(resonanz::kPresets.size()); }
  int getCurrentProgram() override { return currentPresetIndex.load(); }
  void setCurrentProgram(int index) override;
  const juce::String getProgramName(int index) override;
  void changeProgramName(int, const juce::String&) override {}

  void getStateInformation(juce::MemoryBlock& destData) override;
  void setStateInformation(const void* data, int sizeInBytes) override;

  void setPedalFromUI(int ccNumber, bool down);
  bool isSustainDown() const { return sustainState.load(); }
  bool isSostenutoDown() const { return sostenutoState.load(); }
  bool isUnaCordaDown() const { return unaCordaState.load(); }
  int getActiveVoices() const { return activeVoices.load(); }
  float getOutputPeak() const { return outputPeak.load(); }
  float getSustainLevel() const { return sustainLevelUI.load(); }

  juce::AudioProcessorValueTreeState apvts;
  juce::MidiKeyboardState keyboardState;

  static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

 private:
  resonanz::PianoParams readParamsFromAPVTS() const;
  void applyPresetParams(const resonanz::PianoParams& p);

  resonanz::PianoSynthEngine engine;
  std::atomic<int> currentPresetIndex{0};
  std::atomic<int> activeVoices{0};
  std::atomic<float> outputPeak{0.0f};
  std::atomic<float> sustainLevelUI{0.0f};
  std::atomic<bool> sustainState{false};
  std::atomic<bool> sostenutoState{false};
  std::atomic<bool> unaCordaState{false};
  std::atomic<int> pendingPedalMask{0};
  std::atomic<int> pendingPedalValues{0};

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ResonanzAudioProcessor)
};