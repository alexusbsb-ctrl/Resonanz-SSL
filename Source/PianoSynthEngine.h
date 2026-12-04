#pragma once

#include "PianoPhysics.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace resonanz {

class StereoBiquad {
 public:
  void reset() {
    z1L = z2L = z1R = z2R = 0.0;
  }

  void setPeaking(double sampleRate, double freqHz, double q, double gainDb) {
    const double clampedFreq = std::min(sampleRate * 0.45, std::max(20.0, freqHz));
    const double A = std::pow(10.0, gainDb / 40.0);
    const double w0 = 2.0 * kPi * clampedFreq / sampleRate;
    const double cosW = std::cos(w0);
    const double sinW = std::sin(w0);
    const double alpha = sinW / (2.0 * std::max(0.1, q));

    const double a0 = 1.0 + alpha / A;
    b0 = (1.0 + alpha * A) / a0;
    b1 = (-2.0 * cosW) / a0;
    b2 = (1.0 - alpha * A) / a0;
    a1 = (-2.0 * cosW) / a0;
    a2 = (1.0 - alpha / A) / a0;
  }

  void setLowpass(double sampleRate, double freqHz, double q) {
    const double clampedFreq = std::min(sampleRate * 0.45, std::max(40.0, freqHz));
    const double w0 = 2.0 * kPi * clampedFreq / sampleRate;
    const double cosW = std::cos(w0);
    const double sinW = std::sin(w0);
    const double alpha = sinW / (2.0 * std::max(0.1, q));

    const double a0 = 1.0 + alpha;
    b0 = ((1.0 - cosW) * 0.5) / a0;
    b1 = (1.0 - cosW) / a0;
    b2 = ((1.0 - cosW) * 0.5) / a0;
    a1 = (-2.0 * cosW) / a0;
    a2 = (1.0 - alpha) / a0;
  }

  void process(double& left, double& right) {
    const double outL = b0 * left + z1L;
    z1L = b1 * left - a1 * outL + z2L;
    z2L = b2 * left - a2 * outL;
    left = outL;

    const double outR = b0 * right + z1R;
    z1R = b1 * right - a1 * outR + z2R;
    z2R = b2 * right - a2 * outR;
    right = outR;
  }

 private:
  double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;
  double z1L = 0.0, z2L = 0.0, z1R = 0.0, z2R = 0.0;
};

// Freeverb-style hall: 8 parallel damped combs + 4 series allpasses per side,
// with pre-delay and variable room size.
class ConcertHallReverb {
 public:
  void prepare(double sampleRate) {
    sr = sampleRate;
    const double scale = sampleRate / 44100.0;
    constexpr std::array<int, 8> kComb{{1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617}};
    constexpr std::array<int, 4> kAp{{556, 441, 341, 225}};
    constexpr int kSpread = 23;
    for (size_t i = 0; i < 8; ++i) {
      combL[i].resize(std::max(16, static_cast<int>(kComb[i] * scale)));
      combR[i].resize(std::max(16, static_cast<int>((kComb[i] + kSpread) * scale)));
    }
    for (size_t i = 0; i < 4; ++i) {
      allpassL[i].resize(std::max(16, static_cast<int>(kAp[i] * scale)));
      allpassR[i].resize(std::max(16, static_cast<int>((kAp[i] + kSpread) * scale)));
    }
    preDelay.assign(static_cast<size_t>(sampleRate * 0.08) + 4, 0.0);
    reset();
  }

  void setRoom(double roomSize) {
    const double r = clampValue(roomSize, 0.0, 1.0);
    feedback = 0.70 + 0.27 * r;
    damp = 0.42 - 0.22 * r;
    preDelaySamples = std::min(preDelay.size() - 1, static_cast<size_t>(sr * (0.004 + 0.05 * r)));
  }

  void reset() {
    for (auto& c : combL) c.clear();
    for (auto& c : combR) c.clear();
    for (auto& a : allpassL) a.clear();
    for (auto& a : allpassR) a.clear();
    std::fill(preDelay.begin(), preDelay.end(), 0.0);
    pdIdx = 0;
  }

  void process(double inL, double inR, double& wetL, double& wetR) {
    double monoIn = (inL + inR) * 0.11;
    if (!preDelay.empty()) {
      preDelay[pdIdx] = monoIn;
      const size_t readIdx = (pdIdx + preDelay.size() - preDelaySamples) % preDelay.size();
      monoIn = preDelay[readIdx];
      if (++pdIdx >= preDelay.size()) pdIdx = 0;
    }
    double accL = 0.0, accR = 0.0;
    for (size_t i = 0; i < 8; ++i) {
      accL += combL[i].process(monoIn, feedback, damp);
      accR += combR[i].process(monoIn, feedback, damp);
    }
    for (size_t i = 0; i < 4; ++i) {
      accL = allpassL[i].process(accL, 0.5);
      accR = allpassR[i].process(accR, 0.5);
    }
    wetL = accL * 0.32;
    wetR = accR * 0.32;
  }

 private:
  struct CombFilter {
    std::vector<double> buf;
    size_t idx = 0;
    double lpState = 0.0;
    void resize(int size) { buf.assign(static_cast<size_t>(size), 0.0); idx = 0; lpState = 0.0; }
    void clear() { std::fill(buf.begin(), buf.end(), 0.0); idx = 0; lpState = 0.0; }
    double process(double input, double fb, double dmp) {
      if (buf.empty()) return 0.0;
      const double out = buf[idx];
      lpState = out * (1.0 - dmp) + lpState * dmp;
      buf[idx] = input + lpState * fb;
      if (++idx >= buf.size()) idx = 0;
      return out;
    }
  };
  struct AllpassFilter {
    std::vector<double> buf;
    size_t idx = 0;
    void resize(int size) { buf.assign(static_cast<size_t>(size), 0.0); idx = 0; }
    void clear() { std::fill(buf.begin(), buf.end(), 0.0); idx = 0; }
    double process(double input, double fb) {
      if (buf.empty()) return input;
      const double bufOut = buf[idx];
      const double out = -input + bufOut;
      buf[idx] = input + bufOut * fb;
      if (++idx >= buf.size()) idx = 0;
      return out;
    }
  };

  double sr = 44100.0;
  double feedback = 0.84;
  double damp = 0.3;
  std::vector<double> preDelay;
  size_t pdIdx = 0;
  size_t preDelaySamples = 0;
  std::array<CombFilter, 8> combL, combR;
  std::array<AllpassFilter, 4> allpassL, allpassR;
};

// Early reflections for the virtual microphone/listening position.
class EarlyReflections {
 public:
  void prepare(double sampleRate) {
    buf.assign(static_cast<size_t>(sampleRate * 0.05) + 4, 0.0);
    constexpr std::array<double, 6> kMs{{7.1, 11.3, 17.9, 23.4, 31.7, 41.2}};
    for (size_t i = 0; i < 6; ++i) taps[i] = static_cast<size_t>(kMs[i] * 0.001 * sampleRate);
    idx = 0;
  }
  void reset() { std::fill(buf.begin(), buf.end(), 0.0); idx = 0; }
  void process(double inL, double inR, double& outL, double& outR) {
    outL = outR = 0.0;
    if (buf.empty()) return;
    buf[idx] = (inL + inR) * 0.5;
    constexpr std::array<double, 6> kGain{{0.62, 0.51, 0.43, 0.35, 0.27, 0.2}};
    for (size_t i = 0; i < 6; ++i) {
      const double v = buf[(idx + buf.size() - taps[i]) % buf.size()] * kGain[i];
      if (i % 2 == 0) { outL += v; outR += v * 0.55; } else { outR += v; outL += v * 0.55; }
    }
    if (++idx >= buf.size()) idx = 0;
  }
 private:
  std::vector<double> buf;
  std::array<size_t, 6> taps{};
  size_t idx = 0;
};

class PianoSynthEngine {
 public:
  PianoSynthEngine() { prepare(44100.0); }

  void prepare(double newSampleRate) {
    sampleRate = std::max(22050.0, newSampleRate);
    reverb.prepare(sampleRate);
    early.prepare(sampleRate);
    for (auto& f : bodyFilters) f.reset();
    lidFilter.reset();
    micFilter.reset();
    for (auto& v : voices) v.active = false;
    allNotesOff();
    pedalEnv = 0.0;
    dcL = dcR = dcInL = dcInR = 0.0;
    updateFilterCoefficients();
  }

  void updateParams(const PianoParams& next) {
    params = clampPianoParams(next);
    updateFilterCoefficients();
  }

  const PianoParams& getParams() const { return params; }

  void noteOn(int midi, double velocity) {
    const int n = clampMidiNote(midi);
    const double vel = clampVelocity(velocity);
    const PartialBank partials = computeVoicePartials(n, vel, params, unaCorda, sampleRate * 0.5);

    // Re-strike: the hammer hits a still-vibrating string; quickly fade the old voice
    for (auto& v : voices) {
      if (v.active && v.midi == n && !v.fastKill) v.fastKill = true;
    }

    // Sympathetic resonance of undamped strings (held keys, sustain or sostenuto)
    if (params.sympathetic > 0.02 && partials.count > 0) {
      const double f0 = partials.items[0].freq;
      const double exc = params.sympathetic * vel * (0.012 + 0.014 * sustainLevel);
      for (auto& v : voices) {
        if (!v.active || v.fastKill || v.dampAmount > 0.5 || v.midi == n) continue;
        const int limit = std::min(8, v.modeCount);
        for (int i = 0; i < limit; ++i) {
          auto& m = v.modes[static_cast<size_t>(i)];
          const double ratio = m.freq / f0;
          const int nearestInt = static_cast<int>(std::llround(ratio));
          if (nearestInt >= 1 && nearestInt <= 5 && std::abs(ratio - nearestInt) < 0.018) {
            m.c += exc / static_cast<double>(nearestInt);
          }
          const double inv = f0 / m.freq;  // sub-harmonic coupling
          const int nearestSub = static_cast<int>(std::llround(inv));
          if (nearestSub >= 2 && nearestSub <= 4 && std::abs(inv - nearestSub) < 0.018) {
            m.c += exc * 0.5 / static_cast<double>(nearestSub);
          }
        }
      }
    }

    Voice* slot = nullptr;
    for (auto& v : voices) {
      if (!v.active) { slot = &v; break; }
    }
    if (!slot) {  // steal quietest released voice, else the oldest
      for (auto& v : voices) {
        if (v.dampAmount > 0.5 && (!slot || v.lastPeak < slot->lastPeak)) slot = &v;
      }
      if (!slot) {
        slot = &voices[0];
        for (auto& v : voices) if (v.sampleAge > slot->sampleAge) slot = &v;
      }
    }

    slot->active = true;
    slot->midi = n;
    slot->keyDown = true;
    slot->fastKill = false;
    slot->dampAmount = 0.0;
    slot->releaseEnv = 0.0;
    slot->lastPeak = 1.0;
    const double width = params.stereoWidth;
    const double pan = clampValue((static_cast<double>(n - 60) / 44.0) * 0.55 * width, -0.95, 0.95);
    double attackSec = 0.0012 + (1.0 - vel) * 0.0032;
    if (params.instrument == kRhodes) attackSec = 0.002;
    else if (params.instrument == kSynth) attackSec = 0.006;
    else if (params.instrument == kPad) attackSec = 0.45 + 0.6 * params.decayScale;
    else if (params.instrument == kHarpsichord) attackSec = 0.0006;
    slot->attackSamples = std::max(12, static_cast<int>(attackSec * sampleRate));
    slot->sampleAge = 0;
    const bool hammered = params.instrument == kPiano || params.instrument == kHarpsichord;
    slot->thumpEnv = hammered ? params.actionNoise * (0.045 + 0.14 * vel * vel) : 0.0;
    slot->thumpDecay = std::exp(-1.0 / (0.011 * sampleRate));
    slot->thumpLp = 0.0;
    const double hammerCutoff = 450.0 + params.hammerHardness * 2600.0 * vel;
    slot->thumpAlpha = std::min(0.85, (2.0 * kPi * hammerCutoff) / sampleRate);
    slot->releaseDecay = std::exp(-1.0 / (0.028 * sampleRate));
    slot->releaseLp = 0.0;
    slot->releaseAlpha = std::min(0.6, (2.0 * kPi * (300.0 + 3.0 * partials.items[0].freq)) / sampleRate);
    slot->modeCount = partials.count;

    for (int i = 0; i < partials.count; ++i) {
      const auto& p = partials.items[static_cast<size_t>(i)];
      auto& md = slot->modes[static_cast<size_t>(i)];
      md.freq = p.freq;
      md.baseW = (2.0 * kPi * p.freq) / sampleRate;
      const double w = std::min(kPi * 0.95, md.baseW * bendRatio);
      md.cosW = std::cos(w);
      md.sinW = std::sin(w);
      md.c = p.amp;
      md.s = 0.0;
      md.decay = std::exp(-1.0 / std::max(0.01, p.decaySec * sampleRate));
      md.dampedDecay = std::exp(-1.0 / std::max(0.008, p.dampedDecaySec * sampleRate));
      md.beatW = p.beatHz > 0.0 ? (2.0 * kPi * p.beatHz) / sampleRate : 0.0;
      md.beatPhase = (nextNoise() + 1.0) * kPi;
      // Each partial radiates from a slightly different spot on the soundboard
      const double spread = (i % 2 == 0 ? 1.0 : -1.0) * 0.12 * width * std::min(1.0, i / 3.0);
      const double mp = clampValue(pan + spread, -1.0, 1.0);
      md.gL = std::cos((mp + 1.0) * kPi * 0.25);
      md.gR = std::sin((mp + 1.0) * kPi * 0.25);
    }
  }

  void noteOff(int midi) {
    const int n = clampMidiNote(midi);
    for (auto& v : voices) {
      if (v.active && v.midi == n && v.keyDown) {
        v.keyDown = false;
        refreshDamping(v);
      }
    }
  }

  // Continuous sustain (half-pedaling): 0 = up, 1 = fully down.
  void setSustainLevel(double level) {
    const double prev = sustainLevel;
    // Dampers start lifting at ~15% travel and are fully clear at ~85%
    sustainLevel = clampValue((clampValue(level, 0.0, 1.0) - 0.15) / 0.7, 0.0, 1.0);
    if ((prev < 0.5) != (sustainLevel < 0.5) && params.pedalNoise > 0.001 && params.instrument == kPiano) {
      pedalEnv += params.pedalNoise * (sustainLevel >= 0.5 ? 0.035 : 0.022);
    }
    for (auto& v : voices) if (v.active) refreshDamping(v);
  }

  void setSustain(bool down) { setSustainLevel(down ? 1.0 : 0.0); }

  void setSostenuto(bool down) {
    sostenuto = down;
    sostenutoMask.fill(false);
    if (down) {
      for (const auto& v : voices) {
        if (v.active && v.keyDown) sostenutoMask[static_cast<size_t>(v.midi)] = true;
      }
    }
    for (auto& v : voices) if (v.active) refreshDamping(v);
  }

  void setUnaCorda(bool down) { unaCorda = down; }

  // normalised -1..1 from the MIDI pitch wheel
  void setPitchBend(double normalised) {
    const double semis = clampValue(normalised, -1.0, 1.0) * params.pitchBendRange;
    bendRatio = std::pow(2.0, semis / 12.0);
    for (auto& v : voices) {
      if (!v.active) continue;
      for (int m = 0; m < v.modeCount; ++m) {
        auto& md = v.modes[static_cast<size_t>(m)];
        const double w = std::min(kPi * 0.95, md.baseW * bendRatio);
        md.cosW = std::cos(w);
        md.sinW = std::sin(w);
      }
    }
  }

  void allNotesOff() {
    sustainLevel = 0.0;
    sostenuto = false;
    sostenutoMask.fill(false);
    for (auto& v : voices) {
      if (v.active) { v.keyDown = false; refreshDamping(v); }
    }
  }

  int getActiveVoiceCount() const {
    int count = 0;
    for (const auto& v : voices) if (v.active) ++count;
    return count;
  }

  double getSustainLevel() const { return sustainLevel; }
  float getOutputPeak() const { return outputPeak; }

  void processBlock(float* outL, float* outR, int numSamples) {
    const double dryGain = (1.0 - params.reverbMix * 0.45) * (1.0 - 0.35 * params.micDistance);
    const double wetGain = params.reverbMix * 0.9 * (0.7 + 0.5 * params.micDistance);
    const double earlyGain = 0.08 + 0.55 * params.micDistance;
    const double masterGain = params.masterVolume * 0.85;
    const double pedalDecay = std::exp(-1.0 / (0.06 * sampleRate));
    const double pedalAlpha = (2.0 * kPi * 180.0) / sampleRate;
    const double dcCoef = 1.0 - (2.0 * kPi * 12.0) / sampleRate;
    float peak = 0.0f;

    for (int i = 0; i < numSamples; ++i) {
      double sumL = 0.0, sumR = 0.0;

      for (auto& v : voices) {
        if (!v.active) continue;
        double sL = 0.0, sR = 0.0;
        const double da = v.dampAmount;
        for (int m = 0; m < v.modeCount; ++m) {
          auto& md = v.modes[static_cast<size_t>(m)];
          const double r = v.fastKill ? 0.992 : md.decay + (md.dampedDecay - md.decay) * da;
          const double nextC = (md.c * md.cosW - md.s * md.sinW) * r;
          const double nextS = (md.c * md.sinW + md.s * md.cosW) * r;
          md.c = nextC;
          md.s = nextS;
          double contribution = nextS;
          if (md.beatW > 0.0) {
            md.beatPhase += md.beatW;
            if (md.beatPhase > 2.0 * kPi) md.beatPhase -= 2.0 * kPi;
            contribution *= 0.82 + 0.18 * std::cos(md.beatPhase);
          }
          sL += contribution * md.gL;
          sR += contribution * md.gR;
        }

        double noiseSum = 0.0;
        if (v.thumpEnv > 0.0001) {
          v.thumpLp += v.thumpAlpha * (nextNoise() - v.thumpLp);
          noiseSum += v.thumpLp * v.thumpEnv;
          v.thumpEnv *= v.thumpDecay;
        }
        if (v.releaseEnv > 0.00005) {
          v.releaseLp += v.releaseAlpha * (nextNoise() - v.releaseLp);
          noiseSum += v.releaseLp * v.releaseEnv;
          v.releaseEnv *= v.releaseDecay;
        }
        sL += noiseSum * 0.707;
        sR += noiseSum * 0.707;

        if (v.sampleAge < v.attackSamples) {
          const double t = static_cast<double>(v.sampleAge) / static_cast<double>(v.attackSamples);
          const double g = t * t * (3.0 - 2.0 * t);
          sL *= g; sR *= g;
        }
        v.sampleAge++;

        const double absS = std::max(std::abs(sL), std::abs(sR));
        if (absS > v.blockPeak) v.blockPeak = absS;
        sumL += sL;
        sumR += sR;
      }

      if (pedalEnv > 0.00005) {
        pedalLp += pedalAlpha * (nextNoise() - pedalLp);
        sumL += pedalLp * pedalEnv;
        sumR += pedalLp * pedalEnv;
        pedalEnv *= pedalDecay;
      }

      sumL = std::tanh(sumL * 1.15);
      sumR = std::tanh(sumR * 1.15);

      for (auto& f : bodyFilters) f.process(sumL, sumR);
      lidFilter.process(sumL, sumR);
      micFilter.process(sumL, sumR);

      double erL = 0.0, erR = 0.0;
      early.process(sumL, sumR, erL, erR);
      double wetL = 0.0, wetR = 0.0;
      if (params.reverbMix > 0.001) reverb.process(sumL + erL * 0.5, sumR + erR * 0.5, wetL, wetR);

      double mixL = (sumL + erL * earlyGain) * dryGain + wetL * wetGain;
      double mixR = (sumR + erR * earlyGain) * dryGain + wetR * wetGain;

      // DC blocker
      const double yL = mixL - dcInL + dcCoef * dcL; dcInL = mixL; dcL = yL;
      const double yR = mixR - dcInR + dcCoef * dcR; dcInR = mixR; dcR = yR;

      const float fL = static_cast<float>(std::tanh(yL * masterGain));
      const float fR = static_cast<float>(std::tanh(yR * masterGain));
      peak = std::max(peak, std::max(std::abs(fL), std::abs(fR)));
      if (outR) {
        outL[i] = fL;
        outR[i] = fR;
      } else {
        outL[i] = 0.5f * (fL + fR);
      }
    }
    outputPeak = peak;

    for (auto& v : voices) {
      if (v.active && v.sampleAge > 400 && v.blockPeak < 0.00004) v.active = false;
      v.lastPeak = v.blockPeak;
      v.blockPeak = 0.0;
    }
  }

 private:
  struct ModeState {
    double freq = 440.0;
    double baseW = 0.0;
    double cosW = 1.0;
    double sinW = 0.0;
    double c = 0.0;
    double s = 0.0;
    double decay = 0.9999;
    double dampedDecay = 0.995;
    double beatW = 0.0;
    double beatPhase = 0.0;
    double gL = 0.707;
    double gR = 0.707;
  };

  struct Voice {
    bool active = false;
    int midi = 60;
    bool keyDown = false;
    bool fastKill = false;
    double dampAmount = 0.0;  // 0 = string free, 1 = damper fully on
    int attackSamples = 64;
    int sampleAge = 0;
    double thumpEnv = 0.0, thumpDecay = 0.998, thumpLp = 0.0, thumpAlpha = 0.2;
    double releaseEnv = 0.0, releaseDecay = 0.999, releaseLp = 0.0, releaseAlpha = 0.1;
    double blockPeak = 0.0;
    double lastPeak = 0.0;
    int modeCount = 0;
    std::array<ModeState, kMaxPartials> modes{};
  };

  void refreshDamping(Voice& v) {
    const bool held = v.keyDown || (sostenuto && sostenutoMask[static_cast<size_t>(v.midi)]);
    const double prev = v.dampAmount;
    v.dampAmount = held ? 0.0 : 1.0 - sustainLevel;
    // Damper felt landing on a vibrating string
    if (prev < 0.5 && v.dampAmount >= 0.5 && v.midi < 89 && params.instrument == kPiano) {
      v.releaseEnv = params.releaseNoise * 0.012 * std::min(1.0, v.lastPeak * 6.0 + 0.15);
    }
  }

  double nextNoise() {
    uint32_t x = noiseSeed;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    noiseSeed = x;
    return (static_cast<double>(x) / 2147483648.0) - 1.0;
  }

  void updateFilterCoefficients() {
    struct BodySpec { double freq, q, baseGain; };
    constexpr std::array<BodySpec, 7> kBodySpecs{{
        {62.0, 1.8, 2.2},
        {112.0, 2.2, 3.4},
        {245.0, 2.6, 2.8},
        {520.0, 3.0, 1.9},
        {880.0, 3.4, 1.1},
        {1380.0, 2.4, 1.5},
        {2950.0, 2.8, -1.4},
    }};
    const bool acoustic = params.instrument == kPiano || params.instrument == kHarpsichord || params.instrument == kCelesta;
    for (size_t i = 0; i < kBodySpecs.size(); ++i) {
      bodyFilters[i].setPeaking(sampleRate, kBodySpecs[i].freq, kBodySpecs[i].q,
                                acoustic ? kBodySpecs[i].baseGain * params.soundboardResonance : 0.0);
    }
    const double lidCutoff = 1600.0 + std::pow(params.lidPosition, 1.8) * 14500.0;
    lidFilter.setLowpass(sampleRate, lidCutoff, 0.65);
    // Air absorption: distant microphones lose top end
    micFilter.setLowpass(sampleRate, 19000.0 - 11000.0 * params.micDistance, 0.6);
    reverb.setRoom(params.roomSize);
  }

  double sampleRate = 44100.0;
  PianoParams params = kPresets[0].params;
  std::array<Voice, kMaxVoices> voices{};
  std::array<StereoBiquad, 7> bodyFilters{};
  StereoBiquad lidFilter{};
  StereoBiquad micFilter{};
  ConcertHallReverb reverb{};
  EarlyReflections early{};
  double sustainLevel = 0.0;
  bool sostenuto = false;
  bool unaCorda = false;
  double bendRatio = 1.0;
  double pedalEnv = 0.0, pedalLp = 0.0;
  double dcL = 0.0, dcR = 0.0, dcInL = 0.0, dcInR = 0.0;
  float outputPeak = 0.0f;
  std::array<bool, 128> sostenutoMask{};
  uint32_t noiseSeed = 2463534242u;
};

}  // namespace resonanz
