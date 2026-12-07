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
    g.setColour (juce::Colour (0xff0c0c0c)); g.fillRoundedRectangle (b, 3);
    auto lab = b.removeFromBottom (18);
    g.setColour (cream); g.setFont (juce::FontOptions (13.f, juce::Font::bold)); g.drawText (label, lab, juce::Justification::centred);
    auto col = b.reduced (b.getWidth() * 0.3f, 8);
    const int n = 16; const float segH = col.getHeight() / n;
    for (int i = 0; i < n; ++i) {               // i = 0 é o LED de baixo
        auto seg = juce::Rectangle<float> (col.getX(), col.getBottom() - (i + 1) * segH, col.getWidth(), segH).reduced (0, 2);
        bool on; juce::Colour c;
        if (grMode) {                           // 0..20 dB de redução, de cima para baixo
            int fromTop = n - 1 - i; on = value > fromTop * (20.f / n) + 0.25f;
            c = juce::Colour (0xffffa020);
        } else {                                // -24..+18 VU
            float db = -24.f + (i + 1) * (42.f / n);
            on = juce::Decibels::gainToDecibels (value * 5.012f, -60.f) >= db - 42.f / n;
            c = db > 9 ? juce::Colour (0xffe02010) : db > 1 ? juce::Colour (0xfff0b020) : juce::Colour (0xff30d040);
        }
        g.setColour (on ? c : c.withAlpha (0.15f)); g.fillRoundedRectangle (seg, 1.5f);
        if (on) { g.setColour (c.withAlpha (0.25f)); g.fillRoundedRectangle (seg.expanded (2), 3); }
    }
}

ResonanzSSLAudioProcessorEditor::ResonanzSSLAudioProcessorEditor (ResonanzSSLAudioProcessor& p) : AudioProcessorEditor (p), proc (p) {
    setLookAndFeel (&lnf);
    vuL.label = "L"; vuR.label = "R"; vuGR.label = "GR"; vuGR.grMode = true;
    for (auto* m : { &vuL, &vuR, &vuGR }) addAndMakeVisible (m);
    struct K { const char* id; const char* name; juce::uint32 col; };
    const K ks[] = { { "drive", "GAIN", 0xffc02020 }, { "hpf", "HPF", 0xffb0b0b0 }, { "low", "LF", 0xffc8c8c8 },
        { "lmid", "LMF", 0xff20a040 }, { "lmidf", "LMF Hz", 0xff20a040 }, { "hmid", "HMF", 0xff2060c0 }, { "hmidf", "HMF Hz", 0xff2060c0 },
        { "high", "HF", 0xffc8c8c8 }, { "thresh", "COMP", 0xff909090 }, { "makeup", "MAKEUP", 0xff909090 },
        { "output", "MASTER", 0xffa0a0a0 }, { "mix", "MIX", 0xff909090 } };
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
    struct B { juce::TextButton* b; const char* id; juce::uint32 on; };
    for (auto& x : { B { &eqBtn, "eqIn", 0xff30c050 }, B { &dynBtn, "dynIn", 0xffffa020 }, B { &soloBtn, "solo", 0xfff0d020 },
                     B { &cutBtn, "cut", 0xffe02010 }, B { &dimBtn, "dim", 0xfff0b020 } }) {
        x.b->setClickingTogglesState (true);
        x.b->setColour (juce::TextButton::buttonColourId, juce::Colour (0xff2a2a2a));
        x.b->setColour (juce::TextButton::buttonOnColourId, juce::Colour (x.on));
        x.b->setColour (juce::TextButton::textColourOffId, cream);
        x.b->setColour (juce::TextButton::textColourOnId, ink);
        addAndMakeVisible (x.b);
        btnAtt.add (new juce::AudioProcessorValueTreeState::ButtonAttachment (p.apvts, x.id, *x.b));
    }
    eqBtn.setTooltip ("Liga/desliga o equalizador"); dynBtn.setTooltip ("Liga/desliga o compressor");
    soloBtn.setTooltip ("Escuta em mono"); cutBtn.setTooltip ("Muta a saida"); dimBtn.setTooltip ("Abaixa a saida em 20 dB");
    fader.setColour (juce::Slider::thumbColourId, juce::Colour (0xffd8d8d8));
    fader.setColour (juce::Slider::trackColourId, juce::Colour (0xff101010));
    fader.setColour (juce::Slider::backgroundColourId, juce::Colour (0xff101010));
    fader.setColour (juce::Slider::textBoxTextColourId, cream);
    fader.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    fader.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 14);
    addAndMakeVisible (fader);
    fA = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.apvts, "fader", fader);
    setSize (1000, 560); startTimerHz (30);
}
ResonanzSSLAudioProcessorEditor::~ResonanzSSLAudioProcessorEditor() { setLookAndFeel (nullptr); }

// Layout inspirado no console SSL 4000 E: logo à esquerda, canal (EQ + COMP) no centro, MASTER à direita
namespace { const int xLogo = 0, xEq = 190, xComp = 450, xMaster = 690, W = 1000, H = 560; }

void ResonanzSSLAudioProcessorEditor::paint (juce::Graphics& g) {
    g.fillAll (juce::Colour (0xff1a1a1a));
    auto plate = [&] (int x, int w) {
        juce::Rectangle<float> r ((float) x + 3, 3, (float) w - 6, (float) H - 6);
        juce::ColourGradient bg (juce::Colour (0xff3a3a3a), r.getX(), 0, juce::Colour (0xff262626), r.getX(), (float) H, false);
        g.setGradientFill (bg); g.fillRoundedRectangle (r, 4);
        g.setColour (juce::Colours::black); g.drawRoundedRectangle (r, 4, 1.5f);
        for (float sx : { r.getX() + 8, r.getRight() - 18 }) for (float sy : { 10.f, (float) H - 20 }) {
            g.setColour (juce::Colour (0xff111111)); g.fillEllipse (sx, sy, 10, 10);
            g.setColour (juce::Colour (0xff555555)); g.drawLine (sx + 2, sy + 5, sx + 8, sy + 5, 1.f);
        }
    };
    plate (xLogo, xEq - xLogo); plate (xEq, xComp - xEq); plate (xComp, xMaster - xComp); plate (xMaster, W - xMaster);
    juce::Random rnd (42); g.setColour (juce::Colours::white.withAlpha (0.025f));
    for (int i = 0; i < 2500; ++i) g.fillRect (rnd.nextInt (W), rnd.nextInt (H), 1, 1); // textura metálica
    g.setColour (cream.withAlpha (0.9f)); g.setFont (juce::FontOptions ("Georgia", 34.f, juce::Font::bold));
    g.drawFittedText ("Resonanz\nSSL", xLogo + 10, 60, xEq - 20, 90, juce::Justification::centred, 2);
    g.setColour (cream.withAlpha (0.6f)); g.drawLine ((float) xLogo + 20, 170, (float) xEq - 20, 170, 1.f);
    g.setFont (juce::FontOptions (16.f, juce::Font::bold)); g.drawText ("SERIES 4000", xLogo, 185, xEq, 22, juce::Justification::centred);
    g.setFont (juce::FontOptions (12.f)); g.drawFittedText ("Channel Strip &\nBus Compressor", xLogo, 208, xEq, 34, juce::Justification::centred, 2);
    g.setFont (juce::FontOptions (11.f, juce::Font::bold)); g.drawText ("PRESET", xLogo, 290, xEq, 16, juce::Justification::centred);
    g.setFont (juce::FontOptions (13.f, juce::Font::bold));
    g.drawText ("EQUALISER", xEq, 14, xComp - xEq, 18, juce::Justification::centred);
    g.drawText ("DYNAMICS", xComp, 14, xMaster - xComp, 18, juce::Justification::centred);
    g.setFont (juce::FontOptions (20.f, juce::Font::bold)); g.drawText ("MASTER", xMaster, 14, W - xMaster, 26, juce::Justification::centred);
    g.setColour (juce::Colour (0xff080808)); g.fillRoundedRectangle ((float) xMaster + 30, 48, (float) W - xMaster - 60, 300, 3);
    // escala dos medidores master
    g.setColour (cream); g.setFont (juce::FontOptions (11.f, juce::Font::bold));
    const float top = 56, bot = 348 - 26;
    for (int m : { 18, 12, 6, 0, -6, -12, -18, -24 }) {
        float y = bot - (m + 24) / 42.f * (bot - top);
        g.drawText ((m > 0 ? "+" : "") + juce::String (m), xMaster + 34, (int) y - 7, 30, 14, juce::Justification::centredRight);
    }
    g.setFont (juce::FontOptions (12.f, juce::Font::bold));
    g.drawText ("RATIO", xComp + 18, 308, 90, 18, juce::Justification::centredLeft);
    g.drawText ("ATTACK ms", xComp + 18, 368, 100, 18, juce::Justification::centredLeft);
    g.drawText ("RELEASE s", xComp + 18, 428, 100, 18, juce::Justification::centredLeft);
    g.drawText ("FADER", xComp + 140, 308, 90, 18, juce::Justification::centred);
    g.setFont (juce::FontOptions (11.f, juce::Font::bold));
    g.drawText ("CHANNEL", xLogo, 352, xEq, 16, juce::Justification::centred);
    g.setColour (juce::Colour (0xff555555)); g.drawLine ((float) xComp + 20, 300, (float) xMaster - 20, 300, 1.f);
    g.setFont (juce::FontOptions ("Georgia", 34.f, juce::Font::bold)); g.setColour (cream.withAlpha (0.85f));
    g.drawText ("SSL", xMaster, H - 60, W - xMaster, 32, juce::Justification::centred);
    g.setFont (juce::FontOptions ("Georgia", 13.f, juce::Font::plain)); g.drawText ("Resonanz Audio", xMaster, H - 30, W - xMaster, 18, juce::Justification::centred);
}

void ResonanzSSLAudioProcessorEditor::resized() {
    auto place = [this] (int i, int x, int y, int sz) {
        labels[i]->setBounds (x + sz - 6, y + sz / 2 - 16, 70, 14);   // rótulo à direita do knob, como no console
        knobs[i]->setBounds (x, y, sz, sz + 14);
        knobs[i]->setTextBoxStyle (juce::Slider::TextBoxBelow, false, sz, 14);
    };
    // EQ: GAIN, HF, HMF, LMF, LF de cima para baixo; frequências e HPF na coluna da direita
    const int ex = xEq + 18, ex2 = xEq + 140, ry[] = { 40, 140, 240, 340, 440 };
    place (0, ex, ry[0], 80); place (7, ex, ry[1], 80); place (5, ex, ry[2], 80); place (3, ex, ry[3], 80); place (2, ex, ry[4], 80);
    place (6, ex2, ry[2] + 8, 64); place (4, ex2, ry[3] + 8, 64); place (1, ex2, ry[4] + 8, 64);
    // DYNAMICS: COMP (threshold), MAKEUP, MIX + seletores e medidor de GR
    const int cx = xComp + 18;
    place (8, cx, 40, 80); place (9, cx, 140, 70); place (11, cx + 120, 140, 70);
    vuGR.setBounds (xComp + 160, 40, 60, 95);
    ratio.setBounds (cx, 328, 90, 22); attack.setBounds (cx, 388, 90, 22); release.setBounds (cx, 448, 90, 22);
    fader.setBounds (xComp + 155, 328, 60, 210);
    // Botões do canal (coluna do logo): EQ / DYN em cima, SOLO / CUT embaixo
    const int bw = 70, bh = 30, bx = xLogo + (xEq - 2 * bw - 10) / 2;
    eqBtn.setBounds (bx, 372, bw, bh); dynBtn.setBounds (bx + bw + 10, 372, bw, bh);
    soloBtn.setBounds (bx, 412, bw, bh); cutBtn.setBounds (bx + bw + 10, 412, bw, bh);
    // MASTER: medidores L e R, knob de saída e safety clip
    vuL.setBounds (xMaster + 90, 52, 80, 292); vuR.setBounds (xMaster + 180, 52, 80, 292);
    place (10, xMaster + 105, 365, 90);
    clipBtn.setBounds (xMaster + 40, 470, 130, 24);
    dimBtn.setBounds (xMaster + 190, 467, 70, 30);
    presetBox.setBounds (xLogo + 15, 310, xEq - 30, 24);
}

void ResonanzSSLAudioProcessorEditor::timerCallback() {
    vuL.value = proc.vuL.load(); vuR.value = proc.vuR.load();
    // GR: ponteiro em 0 VU sem compressão, desce conforme a redução de ganho
    vuGR.value = proc.grMeter.load();   // dB de redução
    if (presetBox.getSelectedId() != proc.getCurrentProgram() + 1)
        presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification); vuL.repaint(); vuR.repaint(); vuGR.repaint();
}
