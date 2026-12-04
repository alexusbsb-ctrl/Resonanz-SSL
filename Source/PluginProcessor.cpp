#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <algorithm>

ResonanzAudioProcessor::ResonanzAudioProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout()) {}

juce::AudioProcessorValueTreeState::ParameterLayout ResonanzAudioProcessor::createParameterLayout() {
  using FloatParam = juce::AudioParameterFloat;
  using Range = juce::NormalisableRange<float>;
  std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

  const auto& d = resonanz::kPresets[0].params;
  params.push_back(std::make_unique<FloatParam>(juce::ParameterID{"hammerHardness", 1}, "Hammer Hardness", Range(0.10f, 1.00f, 0.001f), static_cast<float>(d.hammerHardness)));
  params.push_back(std::make_unique<FloatParam>(juce::ParameterID{"strikePoint", 1}, "Strike Point", Range(0.08f, 0.25f, 0.001f), static_cast<float>(d.strikePoint)));
  params.push_back(std::make_unique<FloatParam>(juce::ParameterID{"actionNoise", 1}, "Action Noise", Range(0.00f, 1.00f, 0.001f), static_cast<float>(d.actionNoise)));

  params.push_back(std::make_unique<FloatParam>(juce::ParameterID{"stiffness", 1}, "String Stiffness", Range(0.00f, 2.00f, 0.001f), static_cast<float>(d.stiffness)));
  params.push_back(std::make_unique<FloatParam>(juce::ParameterID{"unisonWidth", 1}, "Unison Width", Range(0.00f, 2.50f, 0.001f), static_cast<float>(d.unisonWidth)));
  params.push_back(std::make_unique<FloatParam>(juce::ParameterID{"sympathetic", 1}, "Sympathetic Resonance", Range(0.00f, 1.00f, 0.001f), static_cast<float>(d.sympathetic)));

  params.push_back(std::make_unique<FloatParam>(juce::ParameterID{"soundboardResonance", 1}, "Soundboard Resonance", Range(0.00f, 1.00f, 0.001f), static_cast<float>(d.soundboardResonance)));
  params.push_back(std::make_unique<FloatParam>(juce::ParameterID{"lidPosition", 1}, "Lid Position", Range(0.10f, 1.00f, 0.001f), static_cast<float>(d.lidPosition)));
  params.push_back(std::make_unique<FloatParam>(juce::ParameterID{"decayScale", 1}, "Decay Scale", Range(0.40f, 1.60f, 0.001f), static_cast<float>(d.decayScale)));

  params.push_back(std::make_unique<FloatParam>(juce::ParameterID{"reverbMix", 1}, "Concert Hall Mix", Range(0.00f, 0.85f, 0.001f), static_cast<float>(d.reverbMix)));
  params.push_back(std::make_unique<FloatParam>(juce::ParameterID{"a4Hz", 1}, "A4 Tuning (Hz)", Range(432.0f, 448.0f, 0.1f), static_cast<float>(d.a4Hz)));
  params.push_back(std::make_unique<FloatParam>(juce::ParameterID{"stretchTuning", 1}, "Railsback Stretch", Range(0.00f, 1.50f, 0.001f), static_cast<float>(d.stretchTuning)));
  params.push_back(std::make_unique<FloatParam>(juce::ParameterID{"masterVolume", 1}, "Master Volume", Range(0.00f, 1.00f, 0.001f), static_cast<float>(d.masterVolume)));

  params.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"instrument", 1}, "Instrument", juce::StringArray{"Piano", "Rhodes", "Synth", "Pad", "Harpsichord", "Celesta", "Vibraphone"}, d.instrument));

  // v2.0 - Pianoteq 9-style parameters
  auto addF = [&params](const char* id, const char* name, float lo, float hi, float step, double def) {
    params.push_back(std::make_unique<FloatParam>(juce::ParameterID{id, 2}, name, Range(lo, hi, step), static_cast<float>(def)));
  };
  addF("velocityCurve", "Velocity Curve", 0.40f, 2.50f, 0.001f, d.velocityCurve);
  addF("dynamicsDb", "Dynamics (dB)", 20.0f, 60.0f, 0.1f, d.dynamicsDb);
  addF("condition", "Condition", 0.0f, 1.0f, 0.001f, d.condition);
  addF("releaseNoise", "Damper Noise", 0.0f, 1.0f, 0.001f, d.releaseNoise);
  addF("pedalNoise", "Pedal Noise", 0.0f, 1.0f, 0.001f, d.pedalNoise);
  addF("duplexScale", "Duplex Scale", 0.0f, 1.0f, 0.001f, d.duplexScale);
  addF("stereoWidth", "Stereo Width", 0.0f, 1.5f, 0.001f, d.stereoWidth);
  addF("micDistance", "Mic Distance", 0.0f, 1.0f, 0.001f, d.micDistance);
  addF("roomSize", "Room Size", 0.0f, 1.0f, 0.001f, d.roomSize);
  addF("pitchBendRange", "Pitch Bend Range", 0.0f, 12.0f, 1.0f, d.pitchBendRange);
  params.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"temperament", 2}, "Temperament",
      juce::StringArray{"Equal", "Werckmeister III", "Kirnberger III", "Vallotti", "Meantone 1/4", "Pythagorean", "Just (major)"}, d.temperament));
  params.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"temperamentRoot", 2}, "Temperament Root",
      juce::StringArray{"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"}, d.temperamentRoot));

  return {params.begin(), params.end()};
}

resonanz::PianoParams ResonanzAudioProcessor::readParamsFromAPVTS() const {
  auto getVal = [this](const char* id) -> double {
    if (auto* p = apvts.getRawParameterValue(id)) return static_cast<double>(p->load());
    return 0.0;
  };
  resonanz::PianoParams p;
  p.hammerHardness = getVal("hammerHardness");
  p.strikePoint = getVal("strikePoint");
  p.actionNoise = getVal("actionNoise");
  p.stiffness = getVal("stiffness");
  p.unisonWidth = getVal("unisonWidth");
  p.sympathetic = getVal("sympathetic");
  p.soundboardResonance = getVal("soundboardResonance");
  p.lidPosition = getVal("lidPosition");
  p.decayScale = getVal("decayScale");
  p.reverbMix = getVal("reverbMix");
  p.a4Hz = getVal("a4Hz");
  p.stretchTuning = getVal("stretchTuning");
  p.masterVolume = getVal("masterVolume");
  p.instrument = static_cast<int>(std::lround(getVal("instrument")));
  p.velocityCurve = getVal("velocityCurve");
  p.dynamicsDb = getVal("dynamicsDb");
  p.temperament = static_cast<int>(std::lround(getVal("temperament")));
  p.temperamentRoot = static_cast<int>(std::lround(getVal("temperamentRoot")));
  p.condition = getVal("condition");
  p.releaseNoise = getVal("releaseNoise");
  p.pedalNoise = getVal("pedalNoise");
  p.duplexScale = getVal("duplexScale");
  p.stereoWidth = getVal("stereoWidth");
  p.micDistance = getVal("micDistance");
  p.roomSize = getVal("roomSize");
  p.pitchBendRange = getVal("pitchBendRange");
  return p;
}

void ResonanzAudioProcessor::applyPresetParams(const resonanz::PianoParams& p) {
  auto setParam = [this](const char* id, double value) {
    if (auto* param = apvts.getParameter(id)) {
      param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(value)));
    }
  };
  setParam("hammerHardness", p.hammerHardness);
  setParam("strikePoint", p.strikePoint);
  setParam("actionNoise", p.actionNoise);
  setParam("stiffness", p.stiffness);
  setParam("unisonWidth", p.unisonWidth);
  setParam("sympathetic", p.sympathetic);
  setParam("soundboardResonance", p.soundboardResonance);
  setParam("lidPosition", p.lidPosition);
  setParam("decayScale", p.decayScale);
  setParam("reverbMix", p.reverbMix);
  setParam("a4Hz", p.a4Hz);
  setParam("stretchTuning", p.stretchTuning);
  setParam("masterVolume", p.masterVolume);
  setParam("instrument", static_cast<double>(p.instrument));
  setParam("velocityCurve", p.velocityCurve);
  setParam("dynamicsDb", p.dynamicsDb);
  setParam("temperament", static_cast<double>(p.temperament));
  setParam("temperamentRoot", static_cast<double>(p.temperamentRoot));
  setParam("condition", p.condition);
  setParam("releaseNoise", p.releaseNoise);
  setParam("pedalNoise", p.pedalNoise);
  setParam("duplexScale", p.duplexScale);
  setParam("stereoWidth", p.stereoWidth);
  setParam("micDistance", p.micDistance);
  setParam("roomSize", p.roomSize);
  setParam("pitchBendRange", p.pitchBendRange);
}

void ResonanzAudioProcessor::prepareToPlay(double sampleRate, int) {
  engine.prepare(sampleRate);
  engine.updateParams(readParamsFromAPVTS());
}

void ResonanzAudioProcessor::releaseResources() {
  engine.allNotesOff();
}

bool ResonanzAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
  const auto& out = layouts.getMainOutputChannelSet();
  return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void ResonanzAudioProcessor::setPedalFromUI(int ccNumber, bool down) {
  int bit = 0;
  if (ccNumber == 64) bit = 1;
  else if (ccNumber == 66) bit = 2;
  else if (ccNumber == 67) bit = 4;
  if (bit == 0) return;

  if (down) pendingPedalValues.fetch_or(bit);
  else pendingPedalValues.fetch_and(~bit);
  pendingPedalMask.fetch_or(bit);
}

void ResonanzAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) {
  juce::ScopedNoDenormals noDenormals;
  const int totalSamples = buffer.getNumSamples();
  buffer.clear();

  keyboardState.processNextMidiBuffer(midiMessages, 0, totalSamples, true);
  engine.updateParams(readParamsFromAPVTS());

  // Apply any UI pedal changes atomically
  const int mask = pendingPedalMask.exchange(0);
  if (mask != 0) {
    const int vals = pendingPedalValues.load();
    if (mask & 1) {
      const bool down = (vals & 1) != 0;
      sustainState.store(down);
      engine.setSustain(down);
      sustainLevelUI.store(down ? 1.0f : 0.0f);
    }
    if (mask & 2) {
      const bool down = (vals & 2) != 0;
      sostenutoState.store(down);
      engine.setSostenuto(down);
    }
    if (mask & 4) {
      const bool down = (vals & 4) != 0;
      unaCordaState.store(down);
      engine.setUnaCorda(down);
    }
  }

  float* outL = buffer.getWritePointer(0);
  float* outR = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : nullptr;

  int sampleCursor = 0;
  for (const auto metadata : midiMessages) {
    const int eventPos = std::clamp(metadata.samplePosition, sampleCursor, totalSamples);
    if (eventPos > sampleCursor) {
      const int chunk = eventPos - sampleCursor;
      engine.processBlock(outL + sampleCursor, outR ? outR + sampleCursor : nullptr, chunk);
      sampleCursor = eventPos;
    }

    const auto msg = metadata.getMessage();
    if (msg.isNoteOn()) {
      engine.noteOn(msg.getNoteNumber(), static_cast<double>(msg.getFloatVelocity()));
    } else if (msg.isNoteOff()) {
      engine.noteOff(msg.getNoteNumber());
    } else if (msg.isController()) {
      const int cc = msg.getControllerNumber();
      const bool down = msg.getControllerValue() >= 64;
      if (cc == 64) {
        // Continuous CC64 -> half-pedaling
        const double level = static_cast<double>(msg.getControllerValue()) / 127.0;
        engine.setSustainLevel(level);
        sustainState.store(engine.getSustainLevel() >= 0.5);
        sustainLevelUI.store(static_cast<float>(engine.getSustainLevel()));
      } else if (cc == 66) {
        sostenutoState.store(down);
        engine.setSostenuto(down);
      } else if (cc == 67) {
        unaCordaState.store(down);
        engine.setUnaCorda(down);
      }
    } else if (msg.isPitchWheel()) {
      engine.setPitchBend((static_cast<double>(msg.getPitchWheelValue()) - 8192.0) / 8192.0);
    } else if (msg.isAllNotesOff() || msg.isAllSoundOff()) {
      engine.allNotesOff();
      sustainState.store(false);
      sustainLevelUI.store(0.0f);
      sostenutoState.store(false);
    }
  }

  if (sampleCursor < totalSamples) {
    const int remaining = totalSamples - sampleCursor;
    engine.processBlock(outL + sampleCursor, outR ? outR + sampleCursor : nullptr, remaining);
  }

  activeVoices.store(engine.getActiveVoiceCount());
  outputPeak.store(std::max(engine.getOutputPeak(), outputPeak.load() * 0.85f));
}

void ResonanzAudioProcessor::setCurrentProgram(int index) {
  if (index < 0 || index >= static_cast<int>(resonanz::kPresets.size())) return;
  currentPresetIndex.store(index);
  applyPresetParams(resonanz::kPresets[static_cast<size_t>(index)].params);
}

const juce::String ResonanzAudioProcessor::getProgramName(int index) {
  if (index < 0 || index >= static_cast<int>(resonanz::kPresets.size())) return {};
  return resonanz::kPresets[static_cast<size_t>(index)].name;
}

void ResonanzAudioProcessor::getStateInformation(juce::MemoryBlock& destData) {
  auto state = apvts.copyState();
  std::unique_ptr<juce::XmlElement> xml(state.createXml());
  copyXmlToBinary(*xml, destData);
}

void ResonanzAudioProcessor::setStateInformation(const void* data, int sizeInBytes) {
  std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
  if (xmlState && xmlState->hasTagName(apvts.state.getType())) {
    apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
  }
}

juce::AudioProcessorEditor* ResonanzAudioProcessor::createEditor() {
  return new ResonanzAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
  return new ResonanzAudioProcessor();
}