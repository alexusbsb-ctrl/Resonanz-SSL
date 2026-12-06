#include "PluginEditor.h"

static const juce::Colour panel (0xff3a3d40), cream (0xffe8dcc0), ink (0xff1a1a1a);

void VintageLnF::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s) {
    auto r = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (6);
    float rad = juce::jmin (r.getWidth(), r.getHeight()) / 2, cx = r.getCentreX(), cy = r.getCentreY();
    g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillEllipse (cx - rad + 2, cy - rad + 3, rad * 2, rad * 2);
    juce::ColourGradient gr (s.findColour (juce::Slider::thumbColourId).brighter (0.4f), cx, cy - rad,
                             s.findColour (juce::Slider::thumbColourId).darker (0.6f), cx, cy + rad, false);
    g.setGradientFill (gr); g.fillEllipse (cx - rad, cy - rad, rad * 2, rad * 2);
    g.setColour (juce::Colours::black); g.drawEllipse (cx - rad, cy - rad, rad * 2, rad * 2, 1.2f);
    float ang = a0 + pos * (a1 - a0);
    juce::Path p; p.addRoundedRectangle (-1.5f, -rad, 3.f, rad * 0.55f, 1.f);
    g.setColour (juce::Colours::white); g.fillPath (p, juce::AffineTransform::rotation (ang).translated (cx, cy));
}

void VUMeter::paint (juce::Graphics& g) {
    auto b = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff2a2117)); g.fillRoundedRectangle (b, 6);
    auto face = b.reduced (6);
    juce::ColourGradient cg (juce::Colour (0xfff6e7b8), face.getCentreX(), face.getY(), juce::Colour (0xffd9b979), face.getCentreX(), face.getBottom(), false);
    g.setGradientFill (cg); g.fillRoundedRectangle (face, 4);
    float cx = face.getCentreX(), cy = face.getBottom() + face.getHeight() * 0.25f, R = face.getHeight() * 0.95f;
    const float aMin = -0.8f, aMax = 0.8f;
    // escala -20..+3 VU
    const float marks[] = { -20, -10, -7, -5, -3, -2, -1, 0, 1, 2, 3 };
    auto toA = [&] (float vu) { float n = (juce::Decibels::decibelsToGain (vu) - 0.1f) / (1.413f - 0.1f); return aMin + juce::jlimit (0.f, 1.f, n) * (aMax - aMin); };
    g.setFont (juce::FontOptions (10.f, juce::Font::bold));
    for (float m : marks) {
        float a = toA (m);
        g.setColour (m > 0 ? juce::Colour (0xffb01818) : ink);
        juce::Point<float> p1 (cx + std::sin (a) * R * 0.82f, cy - std::cos (a) * R * 0.82f), p2 (cx + std::sin (a) * R * 0.9f, cy - std::cos (a) * R * 0.9f);
        g.drawLine ({ p1, p2 }, 1.5f);
        g.drawText (juce::String ((int) m), juce::Rectangle<float> (0, 0, 24, 12).withCentre ({ cx + std::sin (a) * R * 0.98f, cy - std::cos (a) * R * 0.98f }), juce::Justification::centred);
    }
    g.setColour (ink); g.drawText (label, face.removeFromBottom (face.getHeight() * 0.35f), juce::Justification::centred);
    // value = nível RMS linear. Calibração: 0 VU = -14 dBFS RMS (ganho 5.01)
    float vu = juce::Decibels::gainToDecibels (value * 5.012f, -40.f);
    float a = toA (vu);
    g.setColour (juce::Colour (0xff111111));
    g.drawLine (cx, cy, cx + std::sin (a) * R * 0.9f, cy - std::cos (a) * R * 0.9f, 1.6f);
    g.setColour (juce::Colours::black.withAlpha (0.15f)); g.fillRoundedRectangle (b.reduced (6).removeFromTop (8), 4);
}

ResonanzSSLAudioProcessorEditor::ResonanzSSLAudioProcessorEditor (ResonanzSSLAudioProcessor& p) : AudioProcessorEditor (p), proc (p) {
    setLookAndFeel (&lnf);
    vuL.label = "VU  L"; vuR.label = "VU  R"; vuGR.label = "GR";
    for (auto* m : { &vuL, &vuR, &vuGR }) addAndMakeVisible (m);
    struct K { const char* id; const char* name; juce::uint32 col; };
    const K ks[] = { { "drive", "DRIVE", 0xffb02020 }, { "hpf", "HPF", 0xff606060 }, { "low", "LF", 0xff202020 },
        { "lmid", "LMF", 0xff2050a0 }, { "lmidf", "LMF Hz", 0xff2050a0 }, { "hmid", "HMF", 0xff20803a }, { "hmidf", "HMF Hz", 0xff20803a },
        { "high", "HF", 0xffb02020 }, { "thresh", "THRESH", 0xff707070 }, { "makeup", "MAKEUP", 0xff707070 },
        { "output", "OUTPUT", 0xffc0a030 }, { "mix", "MIX", 0xffc0a030 } };
    for (auto& k : ks) {
        auto* s = knobs.add (new juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow));
        s->setColour (juce::Slider::thumbColourId, juce::Colour (k.col));
        s->setColour (juce::Slider::textBoxTextColourId, cream);
        s->setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        s->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 14);
        addAndMakeVisible (s);
        att.add (new juce::AudioProcessorValueTreeState::SliderAttachment (p.apvts, k.id, *s));
        auto* l = labels.add (new juce::Label ({}, k.name));
        l->setJustificationType (juce::Justification::centred); l->setColour (juce::Label::textColourId, cream);
        l->setFont (juce::FontOptions (11.f, juce::Font::bold)); addAndMakeVisible (l);
    }
    ratio.addItemList ({ "2:1", "4:1", "10:1" }, 1); attack.addItemList ({ "0.1", "0.3", "1", "3", "10", "30" }, 1);
    release.addItemList ({ "0.1", "0.3", "0.6", "1.2", "Auto" }, 1);
    for (auto* c : { &ratio, &attack, &release }) addAndMakeVisible (c);
    addAndMakeVisible (clipBtn); clipBtn.setColour (juce::ToggleButton::textColourId, cream);
    rA = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, "ratio", ratio);
    aA = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, "attack", attack);
    reA = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, "release", release);
    cA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "clip", clipBtn);
    for (int i = 0; i < p.getNumPrograms(); ++i) presetBox.addItem (p.getProgramName (i), i + 1);
    presetBox.setSelectedId (p.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this] { const int id = presetBox.getSelectedId(); if (id > 0) proc.setCurrentProgram (id - 1); };
    addAndMakeVisible (presetBox);
    setSize (900, 520); startTimerHz (30);
}
ResonanzSSLAudioProcessorEditor::~ResonanzSSLAudioProcessorEditor() { setLookAndFeel (nullptr); }

void ResonanzSSLAudioProcessorEditor::paint (juce::Graphics& g) {
    juce::ColourGradient bg (panel.brighter (0.15f), 0, 0, panel.darker (0.4f), 0, (float) getHeight(), false);
    g.setGradientFill (bg); g.fillAll();
    juce::Random r (42); g.setColour (juce::Colours::black.withAlpha (0.05f));
    for (int i = 0; i < 1500; ++i) g.fillRect (r.nextInt (getWidth()), r.nextInt (getHeight()), 1, 1); // textura gasta
    g.setColour (juce::Colour (0xff1c1c1c)); g.fillRect (0, 0, getWidth(), 50);
    g.setColour (cream); g.setFont (juce::FontOptions (26.f, juce::Font::bold));
    g.drawText ("RESONANZ SSL", 20, 8, 400, 34, juce::Justification::centredLeft);
    g.setFont (juce::FontOptions (11.f)); g.drawText ("SERIES 4000 CHANNEL & BUS COMPRESSOR  -  1981", getWidth() - 300, 8, 280, 34, juce::Justification::centredRight);
    for (int x : { 10, getWidth() - 20 }) for (int y : { 60, getHeight() - 20 }) { g.setColour (juce::Colours::silver); g.fillEllipse ((float) x, (float) y, 10, 10); }
}

void ResonanzSSLAudioProcessorEditor::resized() {
    vuL.setBounds (40, 65, 260, 150); vuR.setBounds (320, 65, 260, 150); vuGR.setBounds (600, 65, 260, 150);
    int kw = 140, x0 = 30;
    for (int i = 0; i < knobs.size(); ++i) {
        int row = i / 6, col = i % 6, x = x0 + col * kw, y = 235 + row * 135;
        labels[i]->setBounds (x, y, 100, 14); knobs[i]->setBounds (x, y + 14, 100, 100);
    }
    ratio.setBounds (30, 490, 90, 22); attack.setBounds (130, 490, 90, 22); release.setBounds (230, 490, 90, 22);
    clipBtn.setBounds (740, 488, 140, 26);
    presetBox.setBounds (getWidth() / 2 - 20, 14, 200, 22);
}

void ResonanzSSLAudioProcessorEditor::timerCallback() {
    vuL.value = proc.vuL.load(); vuR.value = proc.vuR.load();
    // GR: ponteiro em 0 VU sem compressão, desce conforme a redução de ganho
    vuGR.value = juce::Decibels::decibelsToGain (-proc.grMeter.load()) / 5.012f;
    if (presetBox.getSelectedId() != proc.getCurrentProgram() + 1)
        presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification); vuL.repaint(); vuR.repaint(); vuGR.repaint();
}
