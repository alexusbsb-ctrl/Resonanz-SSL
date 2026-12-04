#include "PluginEditor.h"

namespace {
constexpr uint32_t kBgDark = 0xff121110;
constexpr uint32_t kPanelBg = 0xff1b1917;
constexpr uint32_t kBorderCol = 0xff302c28;
constexpr uint32_t kBrass = 0xffd4a259;
constexpr uint32_t kIvory = 0xfff2ece1;
constexpr uint32_t kMuted = 0xff9e9589;
} // namespace

ResonanzLookAndFeel::ResonanzLookAndFeel() {
  setColour(juce::ResizableWindow::backgroundColourId, juce::Colour(kBgDark));
  setColour(juce::ComboBox::backgroundColourId, juce::Colour(kPanelBg));
  setColour(juce::ComboBox::outlineColourId, juce::Colour(kBorderCol));
  setColour(juce::ComboBox::textColourId, juce::Colour(kIvory));
  setColour(juce::PopupMenu::backgroundColourId, juce::Colour(kPanelBg));
  setColour(juce::PopupMenu::textColourId, juce::Colour(kIvory));
  setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(kBrass));
  setColour(juce::PopupMenu::highlightedTextColourId, juce::Colour(kBgDark));
  setColour(juce::Slider::textBoxTextColourId, juce::Colour(kIvory));
  setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
  setColour(juce::TextButton::buttonColourId, juce::Colour(kPanelBg));
  setColour(juce::TextButton::buttonOnColourId, juce::Colour(kBrass));
  setColour(juce::TextButton::textColourOffId, juce::Colour(kIvory));
  setColour(juce::TextButton::textColourOnId, juce::Colour(kBgDark));
}

void ResonanzLookAndFeel::drawRotarySlider(
    juce::Graphics& g,
    int x,
    int y,
    int width,
    int height,
    float sliderPos,
    float startAngle,
    float endAngle,
    juce::Slider&) {
  const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y), static_cast<float>(width), static_cast<float>(height)).reduced(6.0f);
  const float radius = std::min(bounds.getWidth(), bounds.getHeight()) * 0.5f;
  const auto centre = bounds.getCentre();
  const float angle = startAngle + sliderPos * (endAngle - startAngle);

  // Track arc
  juce::Path bgArc;
  bgArc.addCentredArc(centre.x, centre.y, radius, radius, 0.0f, startAngle, endAngle, true);
  g.setColour(juce::Colour(kBorderCol));
  g.strokePath(bgArc, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

  // Active brass arc
  juce::Path valArc;
  valArc.addCentredArc(centre.x, centre.y, radius, radius, 0.0f, startAngle, angle, true);
  g.setColour(juce::Colour(kBrass));
  g.strokePath(valArc, juce::PathStrokeType(3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

  // Knob body
  const float bodyR = radius * 0.72f;
  g.setColour(juce::Colour(0xff262320));
  g.fillEllipse(centre.x - bodyR, centre.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);
  g.setColour(juce::Colour(0xff3e3934));
  g.drawEllipse(centre.x - bodyR, centre.y - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.0f);

  // Indicator pointer
  juce::Path pointer;
  pointer.addRoundedRectangle(-1.4f, -bodyR * 0.85f, 2.8f, bodyR * 0.45f, 1.2f);
  pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));
  g.setColour(juce::Colour(kIvory));
  g.fillPath(pointer);
}

ResonanzAudioProcessorEditor::ResonanzAudioProcessorEditor(ResonanzAudioProcessor& p)
    : AudioProcessorEditor(&p),
      processorRef(p),
      keyboard(p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard) {
  setLookAndFeel(&lookAndFeel);

  for (size_t i = 0; i < resonanz::kPresets.size(); ++i) {
    presetBox.addItem(resonanz::kPresets[i].name, static_cast<int>(i) + 1);
  }
  presetBox.setSelectedId(processorRef.getCurrentProgram() + 1, juce::dontSendNotification);
  presetBox.onChange = [this] {
    const int idx = presetBox.getSelectedId() - 1;
    if (idx >= 0) processorRef.setCurrentProgram(idx);
  };
  addAndMakeVisible(presetBox);

  voiceLabel.setJustificationType(juce::Justification::centredRight);
  voiceLabel.setColour(juce::Label::textColourId, juce::Colour(kMuted));
  voiceLabel.setFont(juce::Font(juce::FontOptions(13.0f)));
  addAndMakeVisible(voiceLabel);

  setupKnob(knobs[0], "hammerHardness", "Dureza", "");
  setupKnob(knobs[1], "strikePoint", "Ponto", "");
  setupKnob(knobs[2], "actionNoise", "Mecanismo", "");
  setupKnob(knobs[3], "stiffness", "Rigidez B", "");
  setupKnob(knobs[4], "unisonWidth", "Unissono", " ct");
  setupKnob(knobs[5], "sympathetic", "Simpatica", "");
  setupKnob(knobs[6], "soundboardResonance", "Tampo", "");
  setupKnob(knobs[7], "lidPosition", "Tampa", "");
  setupKnob(knobs[8], "decayScale", "Decaimento", "x");
  setupKnob(knobs[9], "reverbMix", "Sala", "");
  setupKnob(knobs[10], "a4Hz", "A4", " Hz");
  setupKnob(knobs[11], "stretchTuning", "Railsback", "");
  setupKnob(knobs[12], "masterVolume", "Volume", "");

  auto wirePedal = [this](juce::TextButton& btn, int cc) {
    btn.setClickingTogglesState(true);
    btn.onClick = [this, &btn, cc] { processorRef.setPedalFromUI(cc, btn.getToggleState()); };
    addAndMakeVisible(btn);
  };
  wirePedal(unaCordaBtn, 67);
  wirePedal(sostenutoBtn, 66);
  wirePedal(sustainBtn, 64);

  keyboard.setAvailableRange(21, 108);
  keyboard.setLowestVisibleKey(36);
  keyboard.setKeyWidth(22.0f);
  addAndMakeVisible(keyboard);

  setSize(940, 560);
  startTimerHz(15);
}

ResonanzAudioProcessorEditor::~ResonanzAudioProcessorEditor() {
  stopTimer();
  setLookAndFeel(nullptr);
}

void ResonanzAudioProcessorEditor::setupKnob(
    KnobUnit& unit,
    const juce::String& paramId,
    const juce::String& caption,
    const juce::String& suffix) {
  unit.slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
  unit.slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 64, 18);
  unit.slider.setTextValueSuffix(suffix);
  addAndMakeVisible(unit.slider);

  unit.label.setText(caption, juce::dontSendNotification);
  unit.label.setJustificationType(juce::Justification::centred);
  unit.label.setColour(juce::Label::textColourId, juce::Colour(kMuted));
  unit.label.setFont(juce::Font(juce::FontOptions(12.0f)));
  addAndMakeVisible(unit.label);

  unit.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
      processorRef.apvts, paramId, unit.slider);
}

void ResonanzAudioProcessorEditor::timerCallback() {
  voiceLabel.setText("Vozes: " + juce::String(processorRef.getActiveVoices()) + " / 24", juce::dontSendNotification);
  unaCordaBtn.setToggleState(processorRef.isUnaCordaDown(), juce::dontSendNotification);
  sostenutoBtn.setToggleState(processorRef.isSostenutoDown(), juce::dontSendNotification);
  sustainBtn.setToggleState(processorRef.isSustainDown(), juce::dontSendNotification);
}

void ResonanzAudioProcessorEditor::paint(juce::Graphics& g) {
  g.fillAll(juce::Colour(kBgDark));

  // Top header bar
  g.setColour(juce::Colour(kPanelBg));
  g.fillRect(0, 0, getWidth(), 64);
  g.setColour(juce::Colour(kBorderCol));
  g.drawLine(0.0f, 64.0f, static_cast<float>(getWidth()), 64.0f, 1.0f);

  g.setColour(juce::Colour(kBrass));
  g.setFont(juce::Font(juce::FontOptions(22.0f, juce::Font::bold)));
  g.drawText("RESONANZ D-274", 20, 10, 260, 26, juce::Justification::centredLeft);

  g.setColour(juce::Colour(kMuted));
  g.setFont(juce::Font(juce::FontOptions(12.0f)));
  g.drawText("Modelagem Fisica de Piano de Cauda - VST3", 20, 36, 300, 18, juce::Justification::centredLeft);

  // Four parameter group cards
  const char* titles[4] = {"MARTELO", "CORDAS", "TAMPO HARMONICO", "SALA & AFINACAO"};
  const int pad = 16;
  const int gap = 12;
  const int topY = 80;
  const int panelH = 292;
  const int colW = (getWidth() - pad * 2 - gap * 3) / 4;

  for (int i = 0; i < 4; ++i) {
    const int x = pad + i * (colW + gap);
    const auto rect = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(topY), static_cast<float>(colW), static_cast<float>(panelH));
    g.setColour(juce::Colour(kPanelBg));
    g.fillRoundedRectangle(rect, 8.0f);
    g.setColour(juce::Colour(kBorderCol));
    g.drawRoundedRectangle(rect, 8.0f, 1.0f);

    g.setColour(juce::Colour(kBrass));
    g.setFont(juce::Font(juce::FontOptions(11.5f, juce::Font::bold)));
    g.drawText(titles[i], x + 12, topY + 10, colW - 24, 18, juce::Justification::centredLeft);
  }
}

void ResonanzAudioProcessorEditor::resized() {
  presetBox.setBounds(getWidth() / 2 - 120, 17, 240, 30);
  voiceLabel.setBounds(getWidth() - 160, 20, 140, 24);

  const int pad = 16;
  const int gap = 12;
  const int topY = 80;
  const int colW = (getWidth() - pad * 2 - gap * 3) / 4;

  auto layoutGroup = [&](int colIdx, int startIdx, int count) {
    const int x = pad + colIdx * (colW + gap);
    const int cols = 2;
    const int cellW = (colW - 16) / cols;
    const int cellH = 118;
    for (int i = 0; i < count; ++i) {
      const int r = i / cols;
      const int c = i % cols;
      const int kx = x + 8 + c * cellW;
      const int ky = topY + 34 + r * cellH;
      auto& unit = knobs[static_cast<size_t>(startIdx + i)];
      unit.label.setBounds(kx, ky, cellW, 18);
      unit.slider.setBounds(kx, ky + 18, cellW, cellH - 20);
    }
  };

  layoutGroup(0, 0, 3);
  layoutGroup(1, 3, 3);
  layoutGroup(2, 6, 3);
  layoutGroup(3, 9, 4);

  // Pedals row
  const int pedalY = 386;
  const int pedalW = 160;
  const int pedalGap = 16;
  const int startX = (getWidth() - (pedalW * 3 + pedalGap * 2)) / 2;
  unaCordaBtn.setBounds(startX, pedalY, pedalW, 30);
  sostenutoBtn.setBounds(startX + pedalW + pedalGap, pedalY, pedalW, 30);
  sustainBtn.setBounds(startX + (pedalW + pedalGap) * 2, pedalY, pedalW, 30);

  // Interactive MIDI keyboard at bottom
  keyboard.setBounds(16, 430, getWidth() - 32, getHeight() - 444);
}