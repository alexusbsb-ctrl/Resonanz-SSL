#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;
ResonanzSSLAudioProcessor::ResonanzSSLAudioProcessor()
 : AudioProcessor (BusesProperties().withInput ("In", juce::AudioChannelSet::stereo(), true)
                                    .withOutput ("Out", juce::AudioChannelSet::stereo(), true)),
   apvts (*this, nullptr, "PARAMS", createLayout()) {}

APVTS::ParameterLayout ResonanzSSLAudioProcessor::createLayout() {
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    auto f = [&] (const char* id, const char* n, float a, float b, float d, float skew = 1.f) {
        p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, n,
                     juce::NormalisableRange<float> (a, b, 0.01f, skew), d)); };
    f ("drive", "Input Drive", 0.f, 24.f, 6.f);
    f ("hpf", "HPF", 16.f, 350.f, 16.f, 0.4f);
    f ("low", "Low dB", -15.f, 15.f, 0.f);  f ("lmid", "LMF dB", -15.f, 15.f, 0.f);
    f ("lmidf", "LMF Hz", 200.f, 2500.f, 600.f, 0.4f);
    f ("hmid", "HMF dB", -15.f, 15.f, 0.f); f ("hmidf", "HMF Hz", 1500.f, 7000.f, 3000.f, 0.4f);
    f ("high", "High dB", -15.f, 15.f, 0.f);
    f ("thresh", "Comp Thresh", -30.f, 0.f, -10.f);
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "ratio", 1 }, "Ratio", juce::StringArray { "2:1", "4:1", "10:1" }, 1));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "attack", 1 }, "Attack", juce::StringArray { "0.1", "0.3", "1", "3", "10", "30" }, 3));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "release", 1 }, "Release", juce::StringArray { "0.1", "0.3", "0.6", "1.2", "Auto" }, 4));
    f ("makeup", "Makeup", 0.f, 15.f, 0.f);
    f ("output", "Output", -24.f, 12.f, 0.f);
    f ("mix", "Mix", 0.f, 100.f, 100.f);
    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "clip", 1 }, "Safety Clipper", true));
    auto b = [&] (const char* id, const char* n, bool d) {
        p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, n, d)); };
    b ("eqIn", "EQ In", true); b ("dynIn", "Dynamics In", true);
    b ("solo", "Solo (Mono)", false); b ("cut", "Cut", false); b ("dim", "Dim", false);
    f ("fader", "Fader", -60.f, 10.f, 0.f, 2.f);
    return { p.begin(), p.end() };
}

bool ResonanzSSLAudioProcessor::isBusesLayoutSupported (const BusesLayout& l) const {
    auto o = l.getMainOutputChannelSet();
    return (o == juce::AudioChannelSet::stereo() || o == juce::AudioChannelSet::mono()) && o == l.getMainInputChannelSet();
}

void ResonanzSSLAudioProcessor::prepareToPlay (double s, int block) {
    sr = s; os.initProcessing ((size_t) block); setLatencySamples ((int) os.getLatencyInSamples());
    for (auto* a : { &hpf, &low, &lmid, &hmid, &high }) for (auto& x : *a) x.reset();
    compEnv = 0; limEnv = 1; updateFilters();
}

void ResonanzSSLAudioProcessor::updateFilters() {
    using C = juce::dsp::IIR::Coefficients<float>;
    auto v = [&] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    auto db = [] (float d) { return juce::Decibels::decibelsToGain (d); };
    auto H = C::makeHighPass (sr, v ("hpf"), 0.707f);
    auto L = C::makeLowShelf (sr, 100.f, 0.6f, db (v ("low")));
    // Q proporcional ao ganho (comportamento "E-series" / Q dinâmico)
    auto qd = [] (float g) { return 0.7f + std::abs (g) / 15.f * 1.8f; };
    auto M1 = C::makePeakFilter (sr, v ("lmidf"), qd (v ("lmid")), db (v ("lmid")));
    auto M2 = C::makePeakFilter (sr, v ("hmidf"), qd (v ("hmid")), db (v ("hmid")));
    auto Hi = C::makeHighShelf (sr, 10000.f, 0.6f, db (v ("high")));
    for (int c = 0; c < 2; ++c) { *hpf[c].coefficients = *H; *low[c].coefficients = *L;
        *lmid[c].coefficients = *M1; *hmid[c].coefficients = *M2; *high[c].coefficients = *Hi; }
}

static inline float sanitize (float x) noexcept {
    if (! std::isfinite (x)) return 0.f;                 // NaN / Inf
    if (std::abs (x) < 1.0e-15f) return 0.f;             // denormals
    return x;
}

void ResonanzSSLAudioProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;
    const int nCh = juce::jmin (2, buf.getNumChannels()), n = buf.getNumSamples();
    for (int c = nCh; c < getTotalNumOutputChannels(); ++c) buf.clear (c, 0, n);
    updateFilters();
    auto v = [&] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    const float drive = juce::Decibels::decibelsToGain (v ("drive"));
    const float thr = v ("thresh"), ratio = std::array<float,3> { 2.f, 4.f, 10.f } [(int) v ("ratio")];
    const float atkMs = std::array<float,6> { .1f, .3f, 1, 3, 10, 30 } [(int) v ("attack")];
    const int relIdx = (int) v ("release");
    const float relMs = relIdx < 4 ? std::array<float,4> { 100, 300, 600, 1200 } [relIdx] : 0.f;
    const float makeup = juce::Decibels::decibelsToGain (v ("makeup"));
    const float outG = juce::Decibels::decibelsToGain (v ("output")), mix = v ("mix") / 100.f;
    const bool clip = v ("clip") > 0.5f;
    const bool eqIn = v ("eqIn") > 0.5f, dynIn = v ("dynIn") > 0.5f, mono = v ("solo") > 0.5f;
    // Ganho pós-processamento: fader x DIM (-20 dB) x CUT (mute); suavizado para não estalar
    const float faderDb = v ("fader");
    const float postTarget = (v ("cut") > 0.5f ? 0.f : 1.f) * (v ("dim") > 0.5f ? 0.1f : 1.f)
                           * (faderDb <= -59.9f ? 0.f : juce::Decibels::decibelsToGain (faderDb));
    const float postC = std::exp (-1.f / (0.01f * (float) sr));

    juce::AudioBuffer<float> dry; dry.makeCopyOf (buf, true);

    // Pré-amp com oversampling 4x (reduz aliasing da saturação)
    juce::dsp::AudioBlock<float> blk (buf.getArrayOfWritePointers(), (size_t) nCh, (size_t) n);
    auto up = os.processSamplesUp (blk);
    for (size_t c = 0; c < up.getNumChannels(); ++c) {
        auto* d = up.getChannelPointer (c);
        for (size_t i = 0; i < up.getNumSamples(); ++i) d[i] = pre[c].process (d[i], drive);
    }
    os.processSamplesDown (blk);

    const float aC = std::exp (-1.f / (0.001f * atkMs * (float) sr));
    const float limRel = std::exp (-1.f / (0.05f * (float) sr));
    float maxGr = 0, pk[2] {}, sq[2] {};
    for (int i = 0; i < n; ++i) {
        float s[2] {};
        for (int c = 0; c < nCh; ++c) {
            float x = buf.getSample (c, i);
            if (eqIn) x = high[c].processSample (hmid[c].processSample (lmid[c].processSample (low[c].processSample (hpf[c].processSample (x)))));
            s[c] = x;
        }
        // Bus compressor VCA (sidechain estéreo linkado, feed-forward)
        float det = juce::jmax (std::abs (s[0]), nCh > 1 ? std::abs (s[1]) : 0.f);
        float lvl = juce::Decibels::gainToDecibels (det, -120.f);
        float over = juce::jmax (0.f, lvl - thr), gr = over * (1.f - 1.f / ratio);
        float rMs = relMs > 0 ? relMs : juce::jlimit (100.f, 1200.f, 100.f + compEnv * 80.f); // auto release
        float rC = std::exp (-1.f / (0.001f * rMs * (float) sr));
        compEnv = gr > compEnv ? aC * compEnv + (1 - aC) * gr : rC * compEnv + (1 - rC) * gr;
        compEnv = sanitize (compEnv);
        float g = 1.f;
        if (dynIn) { maxGr = juce::jmax (maxGr, compEnv); g = juce::Decibels::decibelsToGain (-compEnv) * makeup; }
        postGain = postC * postGain + (1 - postC) * postTarget;
        for (int c = 0; c < nCh; ++c) {
            float y = outT[c].process (s[c] * g, 1.2f);               // transformador de saída
            y = (y * mix + dry.getSample (c, i) * (1 - mix)) * outG * postGain;
            s[c] = y;
        }
        if (mono && nCh > 1) s[0] = s[1] = 0.5f * (s[0] + s[1]);   // SOLO: escuta em mono
        // Limiter de segurança (brickwall -0.3 dBFS, linkado)
        const float ceil = 0.966f;
        float peak = juce::jmax (std::abs (s[0]), std::abs (s[1]));
        float target = peak > ceil ? ceil / peak : 1.f;
        limEnv = target < limEnv ? target : limRel * limEnv + (1 - limRel) * target;
        for (int c = 0; c < nCh; ++c) {
            float y = s[c] * limEnv;
            if (clip) y = std::abs (y) < 0.9f ? y : std::copysign (0.9f + 0.1f * std::tanh ((std::abs (y) - 0.9f) * 10.f), y); // soft clip
            y = juce::jlimit (-1.f, 1.f, sanitize (y));                // proteção final NaN/denormal/hard ceiling
            buf.setSample (c, i, y);
            pk[c] = juce::jmax (pk[c], std::abs (y));
            sq[c] += y * y;
        }
    }
    // Balística VU (~300 ms) sobre RMS (energia), não pico — o VU real responde à média
    const float vuC = std::exp (-(float) n / (0.3f * (float) sr));
    for (int c = 0; c < 2; ++c) {
        const float ms = n > 0 ? sq[nCh > 1 ? c : 0] / (float) n : 0.f;
        vuState[c] = sanitize (vuC * vuState[c] + (1 - vuC) * ms);
    }
    vuL = std::sqrt (vuState[0]); vuR = std::sqrt (vuState[1]); grMeter = maxGr;
}

// ---------------- Presets de fábrica ----------------
namespace {
struct Preset {
    const char* name;
    float drive, hpf, low, lmid, lmidf, hmid, hmidf, high, thresh;
    int ratio, attack, release;
    float makeup, output, mix; bool clip;
};
const Preset presets[] = {
    //  nome                 drive hpf  low  lmid lmidf  hmid hmidf  high thr  rat atk rel  mk   out  mix  clip
    { "Init / Clean",          6, 16,   0,   0,  600,   0, 3000,   0, -10, 1,  3,  4,   0,   0, 100, true },
    { "Mix Bus Glue",          4, 20,   1,   0,  600,  0.5f, 3500, 1.5f, -14, 0, 4,  4,   2,   0, 100, true },
    { "Punchy Drums",         10, 30,   3, -2.5f, 450, 2, 4000,   2,   -18, 1,  3,  1,   4,  -1,  80, true },
    { "Warm Vocal",            8, 90,  -1, -1.5f, 350, 2.5f, 3000, 3, -16, 1,  2,  2,   3,   0, 100, true },
    { "Fat Bass",             12, 25,   4,   2,  250, -1.5f, 2500, -2, -15, 1, 4,  3,   3,  -1, 100, true },
    { "Master Polish",         3, 18, 0.5f, -0.5f, 500, 0.5f, 5000, 1.5f, -8, 0, 5, 4,  1.5f, -0.5f, 100, true },
    { "Acoustic Guitar",       6, 100, -1.5f, -1, 400, 1.5f, 4500, 2.5f, -14, 0, 3, 2,  2.5f, 0, 100, true },
    { "Snare Crack",          14, 40,  2, -2,  500, 3, 3500, 3,   -20, 1,  2,  1,  5,  -1.5f, 90, true },
    { "Kick Thump",           10, 30,  4.5f, -3, 350, 1, 3000, -1, -18, 1,  3,  2,  4,  -1,  100, true },
    { "Piano Air",             4, 60,  0.5f, -1, 600, 1, 6000, 3,  -10, 0,  4,  3,  2,  0,  100, true },
    { "Parallel Smash",       20, 20,  3,  0,   400, 2, 4000, 2.5f, -28, 1, 1,  1,  8,  -3,  50, true },
    { "Lo-Fi Radio",           6, 300, -6, 3,  1200, -2, 3000, -6, -16, 1,  3,  2,  4,  -1, 100, true },
    { "Bus Master Gentle",     3, 20,  0.5f, 0,  600, 0.5f, 4000, 1,  -10, 0, 5,  4,  1,   0, 100, true },
    { "Bus Master Punch",      5, 25,  1.5f, -1, 400, 1, 3500, 1.5f, -16, 0, 4, 1, 2.5f, -0.5f, 100, true },
    { "Bus Master Warm",       6, 18,  2, 0.5f, 300, -0.5f, 3000, 0.5f, -14, 0, 5, 3, 2, 0, 100, true },
    { "Bus Master Loud",       8, 22,  1, -0.5f, 500, 1, 5000, 2, -20, 1, 4, 4, 4, -0.5f, 100, true },
};
constexpr int numPresets = (int) (sizeof (presets) / sizeof (presets[0]));
}

int ResonanzSSLAudioProcessor::getNumPrograms() { return numPresets; }
const juce::String ResonanzSSLAudioProcessor::getProgramName (int i) {
    return juce::isPositiveAndBelow (i, numPresets) ? juce::String (presets[i].name) : juce::String();
}
void ResonanzSSLAudioProcessor::setCurrentProgram (int i) {
    if (! juce::isPositiveAndBelow (i, numPresets)) return;
    currentProgram = i;
    const auto& p = presets[i];
    auto set = [&] (const char* id, float v) {
        if (auto* prm = apvts.getParameter (id))
            prm->setValueNotifyingHost (prm->convertTo0to1 (v));
    };
    set ("drive", p.drive); set ("hpf", p.hpf); set ("low", p.low); set ("lmid", p.lmid);
    set ("lmidf", p.lmidf); set ("hmid", p.hmid); set ("hmidf", p.hmidf); set ("high", p.high);
    set ("thresh", p.thresh); set ("ratio", (float) p.ratio); set ("attack", (float) p.attack);
    set ("release", (float) p.release); set ("makeup", p.makeup); set ("output", p.output);
    set ("mix", p.mix); set ("clip", p.clip ? 1.f : 0.f);
    set ("eqIn", 1.f); set ("dynIn", 1.f); set ("solo", 0.f); set ("cut", 0.f); set ("dim", 0.f); set ("fader", 0.f);
}

void ResonanzSSLAudioProcessor::getStateInformation (juce::MemoryBlock& d) {
    if (auto x = apvts.copyState().createXml()) copyXmlToBinary (*x, d);
}
void ResonanzSSLAudioProcessor::setStateInformation (const void* d, int s) {
    if (auto x = getXmlFromBinary (d, s)) apvts.replaceState (juce::ValueTree::fromXml (*x));
}
juce::AudioProcessorEditor* ResonanzSSLAudioProcessor::createEditor() { return new ResonanzSSLAudioProcessorEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ResonanzSSLAudioProcessor(); }
