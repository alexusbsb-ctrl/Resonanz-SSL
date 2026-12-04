#include "PluginEditor.h"
#include "BinaryData.h"

namespace {
constexpr uint32_t kBgDark = 0xff121110;
constexpr uint32_t kPanelBg = 0xff1b1917;
constexpr uint32_t kBorderCol = 0xff302c28;
constexpr uint32_t kBrass = 0xffd4a259;
constexpr uint32_t kIvory = 0xfff2ece1;
constexpr uint32_t kMuted = 0xff9e9589;
constexpr int kStageY = 76;
constexpr int kStageH = 220;
constexpr int kShift = kStageH + 12; // everything below the stage moves down

struct StageImage { const char* data; int size; const char* caption; };

StageImage stageForInstrument(int idx) {
  switch (idx) {
    case 1: return {BinaryData::stage_electric_piano_jpg, BinaryData::stage_electric_piano_jpgSize, "RHODES"};
    case 2: return {BinaryData::stage_synth_jpg, BinaryData::stage_synth_jpgSize, "SYNTH"};
    case 3: return {BinaryData::stage_synth_jpg, BinaryData::stage_synth_jpgSize, "PAD"};
    case 4: return {BinaryData::stage_harpsichord_jpg, BinaryData::stage_harpsichord_jpgSize, "CRAVO"};
    case 5: return {BinaryData::stage_mallets_jpg, BinaryData::stage_mallets_jpgSize, "CELESTA"};
    case 6: return {BinaryData::stage_mallets_jpg, BinaryData::stage_mallets_jpgSize, "VIBRAFONE"};
    default: return {BinaryData::stage_grand_piano_jpg, BinaryData::stage_grand_piano_jpgSize, "PIANO ACUSTICO"};
  }
}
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

  auto setupChoice = [this](juce::ComboBox& box, const char* paramId,
                             std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>& att) {
    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*>(processorRef.apvts.getParameter(paramId))) {
      box.addItemList(choice->choices, 1);
    }
    addAndMakeVisible(box);
    att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processorRef.apvts, paramId, box);
  };
  setupChoice(instrumentBox, "instrument", instrumentAttachment);
  setupChoice(temperamentBox, "temperament", temperamentAttachment);
  setupChoice(rootBox, "temperamentRoot", rootAttachment);
  for (auto* l : {&temperamentLabel, &rootLabel}) {
    l->setColour(juce::Label::textColourId, juce::Colour(kMuted));
    l->setFont(juce::Font(juce::FontOptions(12.0f)));
    addAndMakeVisible(*l);
  }
  temperamentLabel.setText("Temperamento", juce::dontSendNotification);
  rootLabel.setText("Tonica", juce::dontSendNotification);

  // MARTELO
  setupKnob(knobs[0], "hammerHardness", "Dureza", "");
  setupKnob(knobs[1], "strikePoint", "Ponto", "");
  setupKnob(knobs[2], "actionNoise", "Mecanismo", "");
  setupKnob(knobs[3], "velocityCurve", "Curva Vel.", "");
  setupKnob(knobs[4], "dynamicsDb", "Dinamica", " dB");
  // CORDAS
  setupKnob(knobs[5], "stiffness", "Rigidez B", "");
  setupKnob(knobs[6], "unisonWidth", "Unissono", " ct");
  setupKnob(knobs[7], "sympathetic", "Simpatica", "");
  setupKnob(knobs[8], "duplexScale", "Duplex", "");
  setupKnob(knobs[9], "condition", "Condicao", "");
  // TAMPO & MECANICA
  setupKnob(knobs[10], "soundboardResonance", "Tampo", "");
  setupKnob(knobs[11], "lidPosition", "Tampa", "");
  setupKnob(knobs[12], "decayScale", "Decaimento", "x");
  setupKnob(knobs[13], "releaseNoise", "Abafador", "");
  setupKnob(knobs[14], "pedalNoise", "Ruido Pedal", "");
  // SALA & MICROFONE
  setupKnob(knobs[15], "reverbMix", "Sala", "");
  setupKnob(knobs[16], "roomSize", "Tamanho", "");
  setupKnob(knobs[17], "micDistance", "Dist. Mic", "");
  setupKnob(knobs[18], "stereoWidth", "Estereo", "");
  setupKnob(knobs[19], "masterVolume", "Volume", "");
  // AFINACAO
  setupKnob(knobs[20], "a4Hz", "A4", " Hz");
  setupKnob(knobs[21], "stretchTuning", "Railsback", "");
  setupKnob(knobs[22], "pitchBendRange", "Pitch Bend", " st");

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

  setSize(1180, 660 + kShift);
  startTimerHz(24);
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
  voiceLabel.setText("Vozes: " + juce::String(processorRef.getActiveVoices()) + " / " + juce::String(resonanz::kMaxVoices), juce::dontSendNotification);
  meterLevel = processorRef.getOutputPeak();
  sustainLevel = processorRef.getSustainLevel();
  presetBox.setSelectedId(processorRef.getCurrentProgram() + 1, juce::dontSendNotification);
  repaint(getWidth() - 200, 0, 200, 64);
  repaint(0, 440 + kShift, getWidth(), 50);
  if (auto* inst = processorRef.apvts.getRawParameterValue("instrument")) {
    const int idx = static_cast<int>(std::lround(inst->load()));
    if (idx != currentInstrument) {
      currentInstrument = idx;
      const auto st = stageForInstrument(idx);
      stageImage = juce::ImageCache::getFromMemory(st.data, st.size);
      stageCaption = st.caption;
      stageFade = 0.0f;
    }
  }
  if (stageFade < 1.0f) {
    stageFade = std::min(1.0f, stageFade + 0.12f);
    repaint(0, kStageY, getWidth(), kStageH);
  }
  unaCordaBtn.setToggleState(processorRef.isUnaCordaDown(), juce::dontSendNotification);
  sostenutoBtn.setToggleState(processorRef.isSostenutoDown(), juce::dontSendNotification);
  sustainBtn.setToggleState(processorRef.isSustainDown(), juce::dontSendNotification);
}

void ResonanzAudioProcessorEditor::paint(juce::Graphics& g) {
  g.fillAll(juce::Colour(kBgDark));

  g.setColour(juce::Colour(kPanelBg));
  g.fillRect(0, 0, getWidth(), 64);
  g.setColour(juce::Colour(kBorderCol));
  g.drawLine(0.0f, 64.0f, static_cast<float>(getWidth()), 64.0f, 1.0f);

  g.setColour(juce::Colour(kBrass));
  g.setFont(juce::Font(juce::FontOptions(22.0f, juce::Font::bold)));
  g.drawText("RESONANZ D-274", 20, 10, 260, 26, juce::Justification::centredLeft);
  g.setColour(juce::Colour(kMuted));
  g.setFont(juce::Font(juce::FontOptions(12.0f)));
  g.drawText("Modelagem Fisica v2.0 - VST3", 20, 36, 300, 18, juce::Justification::centredLeft);

  // Output meter (header, right)
  {
    const auto meter = juce::Rectangle<float>(static_cast<float>(getWidth() - 36), 12.0f, 12.0f, 40.0f);
    g.setColour(juce::Colour(kBorderCol));
    g.fillRoundedRectangle(meter, 3.0f);
    const float h = meter.getHeight() * juce::jlimit(0.0f, 1.0f, meterLevel);
    g.setColour(meterLevel > 0.95f ? juce::Colour(0xffd9534f) : juce::Colour(kBrass));
    g.fillRoundedRectangle(meter.withTop(meter.getBottom() - h), 3.0f);
  }

  // Instrument stage: picture of the selected instrument in the centre
  {
    const auto stage = juce::Rectangle<float>(16.0f, static_cast<float>(kStageY), static_cast<float>(getWidth() - 32), static_cast<float>(kStageH));
    juce::Path clip;
    clip.addRoundedRectangle(stage, 10.0f);
    g.saveState();
    g.reduceClipRegion(clip);
    g.setColour(juce::Colour(0xff0b0a09));
    g.fillRect(stage);
    if (stageImage.isValid()) {
      g.setOpacity(stageFade);
      g.drawImage(stageImage, stage, juce::RectanglePlacement::centred | juce::RectanglePlacement::fillDestination);
      g.setOpacity(1.0f);
    }
    // Vignette: darken edges and bottom so the caption reads well
    g.setGradientFill(juce::ColourGradient(juce::Colours::transparentBlack, stage.getCentreX(), stage.getY(),
                                           juce::Colour(0xe0121110), stage.getCentreX(), stage.getBottom(), false));
    g.fillRect(stage.withTop(stage.getCentreY()));
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xc0121110), stage.getX(), 0.0f,
                                           juce::Colours::transparentBlack, stage.getX() + 220.0f, 0.0f, false));
    g.fillRect(stage.withWidth(220.0f));
    g.setGradientFill(juce::ColourGradient(juce::Colours::transparentBlack, stage.getRight() - 220.0f, 0.0f,
                                           juce::Colour(0xc0121110), stage.getRight(), 0.0f, false));
    g.fillRect(stage.withLeft(stage.getRight() - 220.0f));
    g.restoreState();
    g.setColour(juce::Colour(kBorderCol));
    g.drawRoundedRectangle(stage, 10.0f, 1.0f);

    g.setColour(juce::Colour(kBrass).withAlpha(stageFade));
    g.setFont(juce::Font(juce::FontOptions(26.0f, juce::Font::bold)));
    g.drawText(stageCaption, stage.withTrimmedBottom(14.0f), juce::Justification::centredBottom);
    g.setColour(juce::Colour(kBrass).withAlpha(0.8f * stageFade));
    g.fillRect(stage.getCentreX() - 30.0f, stage.getBottom() - 10.0f, 60.0f, 2.0f);
  }

  const char* titles[5] = {"MARTELO", "CORDAS", "TAMPO & MECANICA", "SALA & MICROFONE", "AFINACAO"};
  const int pad = 16, gap = 12, topY = 80 + kShift, panelH = 350;
  const int colW = (getWidth() - pad * 2 - gap * 4) / 5;
  for (int i = 0; i < 5; ++i) {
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

  // Half-pedal position bar under the sustain button
  const auto bar = juce::Rectangle<float>(static_cast<float>(sustainBtn.getX()), static_cast<float>(sustainBtn.getBottom() + 5), static_cast<float>(sustainBtn.getWidth()), 5.0f);
  g.setColour(juce::Colour(kBorderCol));
  g.fillRoundedRectangle(bar, 2.5f);
  g.setColour(juce::Colour(kBrass));
  g.fillRoundedRectangle(bar.withWidth(bar.getWidth() * juce::jlimit(0.0f, 1.0f, sustainLevel)), 2.5f);
}

void ResonanzAudioProcessorEditor::resized() {
  presetBox.setBounds(getWidth() / 2 - 250, 17, 260, 30);
  instrumentBox.setBounds(getWidth() / 2 + 20, 17, 170, 30);
  voiceLabel.setBounds(getWidth() - 200, 20, 150, 24);

  const int pad = 16, gap = 12, topY = 80 + kShift;
  const int colW = (getWidth() - pad * 2 - gap * 4) / 5;
  const int cellH = 104;

  auto cell = [&](int colIdx, int i, int& kx, int& ky, int& cellW) {
    const int x = pad + colIdx * (colW + gap);
    cellW = (colW - 16) / 2;
    kx = x + 8 + (i % 2) * cellW;
    ky = topY + 32 + (i / 2) * cellH;
  };
  auto layoutGroup = [&](int colIdx, int startIdx, int count) {
    for (int i = 0; i < count; ++i) {
      int kx, ky, cw;
      cell(colIdx, i, kx, ky, cw);
      auto& unit = knobs[static_cast<size_t>(startIdx + i)];
      unit.label.setBounds(kx, ky, cw, 18);
      unit.slider.setBounds(kx, ky + 18, cw, cellH - 20);
    }
  };
  layoutGroup(0, 0, 5);
  layoutGroup(1, 5, 5);
  layoutGroup(2, 10, 5);
  layoutGroup(3, 15, 5);
  layoutGroup(4, 20, 3);

  // Temperament selectors fill the remaining tuning cells
  const int tx = pad + 4 * (colW + gap) + 12;
  const int ty = topY + 32 + 2 * cellH;
  temperamentLabel.setBounds(tx, ty + 4, colW - 24, 16);
  temperamentBox.setBounds(tx, ty + 20, colW - 24, 26);
  rootLabel.setBounds(tx, ty + 50, colW - 24, 16);
  rootBox.setBounds(tx, ty + 66, colW - 24, 26);

  const int pedalY = 446 + kShift, pedalW = 170, pedalGap = 16;
  const int startX = (getWidth() - (pedalW * 3 + pedalGap * 2)) / 2;
  unaCordaBtn.setBounds(startX, pedalY, pedalW, 30);
  sostenutoBtn.setBounds(startX + pedalW + pedalGap, pedalY, pedalW, 30);
  sustainBtn.setBounds(startX + (pedalW + pedalGap) * 2, pedalY, pedalW, 30);

  keyboard.setBounds(16, 496 + kShift, getWidth() - 32, getHeight() - 510 - kShift);
}
