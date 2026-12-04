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

class ConcertHallReverb {
 public:
  void prepare(double sampleRate) {
    const double scale = sampleRate / 44100.0;
    constexpr std::array<int, 4> kCombBaseL{{1557, 1617, 1491, 1422}};
    constexpr std::array<int, 4> kCombBaseR{{1580, 1640, 1514, 1445}};
    constexpr std::array<int, 2> kAllpassBaseL{{556, 441}};
    constexpr std::array<int, 2> kAllpassBaseR{{579, 464}};

    for (size_t i = 0; i < 4; ++i) {
      combL[i].resize(std::max(16, static_cast<int>(kCombBaseL[i] * scale)));
      combR[i].resize(std::max(16, static_cast<int>(kCombBaseR[i] * scale)));
    }
    for (size_t i = 0; i < 2; ++i) {
      allpassL[i].resize(std::max(16, static_cast<int>(kAllpassBaseL[i] * scale)));
      allpassR[i].resize(std::max(16, static_cast<int>(kAllpassBaseR[i] * scale)));
    }
    reset();
  }

  void reset() {
    for (auto& c : combL) c.clear();
    for (auto& c : combR) c.clear();
    for (auto& a : allpassL) a.clear();
    for (auto& a : allpassR) a.clear();
  }

  void process(double inL, double inR, double& wetL, double& wetR) {
    const double monoIn = (inL + inR) * 0.22;
    double accL = 0.0;
    double accR = 0.0;
    for (size_t i = 0; i < 4; ++i) {
      accL += combL[i].process(monoIn, 0.84, 0.32);
      accR += combR[i].process(monoIn, 0.84, 0.32);
    }
    for (size_t i = 0; i < 2; ++i) {
      accL = allpassL[i].process(accL, 0.5);
      accR = allpassR[i].process(accR, 0.5);
    }
    wetL = accL * 0.42;
    wetR = accR * 0.42;
  }

 private:
  struct CombFilter {
    std::vector<double> buf;
    size_t idx = 0;
    double lpState = 0.0;

    void resize(int size) {
      buf.assign(static_cast<size_t>(size), 0.0);
      idx = 0;
      lpState = 0.0;
    }
    void clear() {
      std::fill(buf.begin(), buf.end(), 0.0);
      idx = 0;
      lpState = 0.0;
    }
    double process(double input, double feedback, double damp) {
      if (buf.empty()) return 0.0;
      const double out = buf[idx];
      lpState = out * (1.0 - damp) + lpState * damp;
      buf[idx] = input + lpState * feedback;
      if (++idx >= buf.size()) idx = 0;
      return out;
    }
  };

  struct AllpassFilter {
    std::vector<double> buf;
    size_t idx = 0;

    void resize(int size) {
      buf.assign(static_cast<size_t>(size), 0.0);
      idx = 0;
    }
    void clear() {
      std::fill(buf.begin(), buf.end(), 0.0);
      idx = 0;
    }
    double process(double input, double feedback) {
      if (buf.empty()) return input;
      const double bufOut = buf[idx];
      const double out = -input + bufOut;
      buf[idx] = input + bufOut * feedback;
      if (++idx >= buf.size()) idx = 0;
      return out;
    }
  };

  std::array<CombFilter, 4> combL;
  std::array<CombFilter, 4> combR;
  std::array<AllpassFilter, 2> allpassL;
  std::array<AllpassFilter, 2> allpassR;
};

class PianoSynthEngine {
 public:
  PianoSynthEngine() {
    prepare(44100.0);
  }

  void prepare(double newSampleRate) {
    sampleRate = std::max(22050.0, newSampleRate);
    reverb.prepare(sampleRate);
    for (auto& f : bodyFilters) f.reset();
    lidFilter.reset();
    allNotesOff();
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

    // Re-strike existing voice of same pitch smoothly
    for (auto& v : voices) {
      if (v.active && v.midi == n && !v.damped) {
        v.damped = true;
        v.fastKill = true;
      }
    }

    // Sympathetic string resonance across held/sustained strings
    if (params.sympathetic > 0.02 && partials.count > 0) {
      const double f0 = partials.items[0].freq;
      const double exc = params.sympathetic * vel * 0.018;
      for (auto& v : voices) {
        if (!v.active || v.damped || v.midi == n) continue;
        const int limit = std::min(6, v.modeCount);
        for (int i = 0; i < limit; ++i) {
          auto& m = v.modes[static_cast<size_t>(i)];
          const double ratio = m.freq / f0;
          const int nearestInt = static_cast<int>(std::llround(ratio));
          if (nearestInt >= 1 && nearestInt <= 4 && std::abs(ratio - nearestInt) < 0.018) {
            m.c += exc / static_cast<double>(nearestInt);
          }
        }
      }
    }

    // Allocate free voice or steal oldest voice
    Voice* slot = nullptr;
    for (auto& v : voices) {
      if (!v.active) {
        slot = &v;
        break;
      }
    }
    if (!slot) {
      slot = &voices[0];
      for (auto& v : voices) {
        if (v.sampleAge > slot->sampleAge) slot = &v;
      }
    }

    slot->active = true;
    slot->midi = n;
    slot->keyDown = true;
    slot->damped = false;
    slot->fastKill = false;
    const double pan = (static_cast<double>(n - 60) / 44.0) * 0.55;
    slot->panL = std::cos((pan + 1.0) * kPi * 0.25);
    slot->panR = std::sin((pan + 1.0) * kPi * 0.25);
    slot->attackSamples = std::max(12, static_cast<int>((0.0012 + (1.0 - vel) * 0.0032) * sampleRate));
    slot->sampleAge = 0;
    slot->thumpEnv = params.actionNoise * (0.045 + 0.14 * vel * vel);
    slot->thumpDecay = std::exp(-1.0 / (0.011 * sampleRate));
    slot->thumpLp = 0.0;
    const double hammerCutoff = 450.0 + params.hammerHardness * 2600.0 * vel;
    slot->thumpAlpha = std::min(0.85, (2.0 * kPi * hammerCutoff) / sampleRate);
    slot->modeCount = partials.count;

    for (int i = 0; i < partials.count; ++i) {
      const auto& p = partials.items[static_cast<size_t>(i)];
      const double w = (2.0 * kPi * p.freq) / sampleRate;
      auto& md = slot->modes[static_cast<size_t>(i)];
      md.freq = p.freq;
      md.cosW = std::cos(w);
      md.sinW = std::sin(w);
      md.c = p.amp;
      md.s = 0.0;
      md.decay = std::exp(-1.0 / std::max(0.01, p.decaySec * sampleRate));
      md.dampedDecay = std::exp(-1.0 / std::max(0.008, p.dampedDecaySec * sampleRate));
      md.beatW = p.beatHz > 0.0 ? (2.0 * kPi * p.beatHz) / sampleRate : 0.0;
      md.beatPhase = (nextNoise() + 1.0) * kPi;
    }
  }

  void noteOff(int midi) {
    const int n = clampMidiNote(midi);
    for (auto& v : voices) {
      if (v.active && v.midi == n && v.keyDown) {
        v.keyDown = false;
        if (!sustain && !sostenutoMask[static_cast<size_t>(n)]) {
          v.damped = true;
        }
      }
    }
  }

  void setSustain(bool down) {
    sustain = down;
    if (!down) {
      for (auto& v : voices) {
        if (v.active && !v.keyDown && !sostenutoMask[static_cast<size_t>(v.midi)]) {
          v.damped = true;
        }
      }
    }
  }

  void setSostenuto(bool down) {
    sostenuto = down;
    sostenutoMask.fill(false);
    if (down) {
      for (const auto& v : voices) {
        if (v.active && v.keyDown) {
          sostenutoMask[static_cast<size_t>(v.midi)] = true;
        }
      }
    } else if (!sustain) {
      for (auto& v : voices) {
        if (v.active && !v.keyDown) v.damped = true;
      }
    }
  }

  void setUnaCorda(bool down) { unaCorda = down; }

  void allNotesOff() {
    for (auto& v : voices) {
      if (v.active) v.damped = true;
    }
    sustain = false;
    sostenuto = false;
    sostenutoMask.fill(false);
  }

  int getActiveVoiceCount() const {
    int count = 0;
    for (const auto& v : voices) {
      if (v.active) ++count;
    }
    return count;
  }

  void processBlock(float* outL, float* outR, int numSamples) {
    const double dryGain = 1.0 - params.reverbMix * 0.45;
    const double wetGain = params.reverbMix * 0.9;
    const double masterGain = params.masterVolume * 0.85;

    for (int i = 0; i < numSamples; ++i) {
      double sumL = 0.0;
      double sumR = 0.0;

      for (auto& v : voices) {
        if (!v.active) continue;

        double sample = 0.0;
        for (int m = 0; m < v.modeCount; ++m) {
          auto& md = v.modes[static_cast<size_t>(m)];
          const double r = v.fastKill ? 0.992 : (v.damped ? md.dampedDecay : md.decay);
          const double nextC = (md.c * md.cosW - md.s * md.sinW) * r;
          const double nextS = (md.c * md.sinW + md.s * md.cosW) * r;
          md.c = nextC;
          md.s = nextS;

          double contribution = nextS;
          if (md.beatW > 0.0) {
            md.beatPhase += md.beatW;
            contribution *= 0.82 + 0.18 * std::cos(md.beatPhase);
          }
          sample += contribution;
        }

        if (v.thumpEnv > 0.0001) {
          const double noise = nextNoise();
          v.thumpLp += v.thumpAlpha * (noise - v.thumpLp);
          sample += v.thumpLp * v.thumpEnv;
          v.thumpEnv *= v.thumpDecay;
        }

        if (v.sampleAge < v.attackSamples) {
          const double t = static_cast<double>(v.sampleAge) / static_cast<double>(v.attackSamples);
          sample *= t * t * (3.0 - 2.0 * t);
        }
        v.sampleAge++;

        const double absS = std::abs(sample);
        if (absS > v.blockPeak) v.blockPeak = absS;

        sumL += sample * v.panL;
        sumR += sample * v.panR;
      }

      // Soft-clip protection before body/reverb chain
      sumL = std::tanh(sumL * 1.15);
      sumR = std::tanh(sumR * 1.15);

      // Spruce soundboard modal body resonances
      for (auto& f : bodyFilters) {
        f.process(sumL, sumR);
      }
      // Grand piano lid lowpass
      lidFilter.process(sumL, sumR);

      double wetL = 0.0;
      double wetR = 0.0;
      if (params.reverbMix > 0.001) {
        reverb.process(sumL, sumR, wetL, wetR);
      }

      const double finalL = std::tanh((sumL * dryGain + wetL * wetGain) * masterGain);
      const double finalR = std::tanh((sumR * dryGain + wetR * wetGain) * masterGain);

      outL[i] = static_cast<float>(finalL);
      if (outR) outR[i] = static_cast<float>(finalR);
    }

    // Retire silent voices at end of block
    for (auto& v : voices) {
      if (v.active && v.sampleAge > 400 && v.blockPeak < 0.00004) {
        v.active = false;
      }
      v.blockPeak = 0.0;
    }
  }

 private:
  struct ModeState {
    double freq = 440.0;
    double cosW = 1.0;
    double sinW = 0.0;
    double c = 0.0;
    double s = 0.0;
    double decay = 0.9999;
    double dampedDecay = 0.995;
    double beatW = 0.0;
    double beatPhase = 0.0;
  };

  struct Voice {
    bool active = false;
    int midi = 60;
    bool keyDown = false;
    bool damped = false;
    bool fastKill = false;
    double panL = 0.707;
    double panR = 0.707;
    int attackSamples = 64;
    int sampleAge = 0;
    double thumpEnv = 0.0;
    double thumpDecay = 0.998;
    double thumpLp = 0.0;
    double thumpAlpha = 0.2;
    double blockPeak = 0.0;
    int modeCount = 0;
    std::array<ModeState, kMaxPartials> modes{};
  };

  double nextNoise() {
    uint32_t x = noiseSeed;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    noiseSeed = x;
    return (static_cast<double>(x) / 2147483648.0) - 1.0;
  }

  void updateFilterCoefficients() {
    struct BodySpec {
      double freq;
      double q;
      double baseGain;
    };
    constexpr std::array<BodySpec, 5> kBodySpecs{{
        {112.0, 2.2, 3.4},
        {245.0, 2.6, 2.8},
        {520.0, 3.0, 1.9},
        {1380.0, 2.4, 1.5},
        {2950.0, 2.8, -1.4},
    }};
    for (size_t i = 0; i < kBodySpecs.size(); ++i) {
      bodyFilters[i].setPeaking(
          sampleRate,
          kBodySpecs[i].freq,
          kBodySpecs[i].q,
          kBodySpecs[i].baseGain * params.soundboardResonance);
    }
    const double lidCutoff = 1600.0 + std::pow(params.lidPosition, 1.8) * 14500.0;
    lidFilter.setLowpass(sampleRate, lidCutoff, 0.65);
  }

  double sampleRate = 44100.0;
  PianoParams params = kPresets[0].params;
  std::array<Voice, kMaxVoices> voices{};
  std::array<StereoBiquad, 5> bodyFilters{};
  StereoBiquad lidFilter{};
  ConcertHallReverb reverb{};
  bool sustain = false;
  bool sostenuto = false;
  bool unaCorda = false;
  std::array<bool, 128> sostenutoMask{};
  uint32_t noiseSeed = 2463534242u;
};

} // namespace resonanz