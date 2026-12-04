#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace resonanz {

inline constexpr int kMaxPartials = 14;
inline constexpr int kMaxVoices = 24;
inline constexpr double kPi = 3.14159265358979323846;

struct PianoParams {
  // Hammer (Martelo)
  double hammerHardness = 0.62;      // 0.1 - 1.0
  double strikePoint = 0.125;        // 0.08 - 0.25 (x_h / L)
  double actionNoise = 0.28;         // 0.0 - 1.0
  // Strings (Cordas)
  double stiffness = 1.0;            // 0.0 - 2.0 (inharmonicity B scale)
  double unisonWidth = 0.9;          // 0.0 - 2.5 (cents)
  double sympathetic = 0.55;         // 0.0 - 1.0
  // Soundboard (Tampo Harmonico)
  double soundboardResonance = 0.65; // 0.0 - 1.0
  double lidPosition = 0.92;         // 0.1 - 1.0
  double decayScale = 1.05;          // 0.4 - 1.6
  // Space & Tuning (Sala & Afinacao)
  double reverbMix = 0.32;           // 0.0 - 0.85
  double a4Hz = 440.0;               // 432 - 448 Hz
  double stretchTuning = 1.0;        // 0.0 - 1.5
  double masterVolume = 0.82;        // 0.0 - 1.0
};

struct PianoPreset {
  const char* id;
  const char* name;
  const char* subtitle;
  PianoParams params;
};

struct PartialSpec {
  int n = 1;
  double freq = 440.0;
  double amp = 0.0;
  double decaySec = 1.0;
  double dampedDecaySec = 0.08;
  double beatHz = 0.0;
};

struct PartialBank {
  std::array<PartialSpec, kMaxPartials> items{};
  int count = 0;
};

inline constexpr std::array<PianoPreset, 4> kPresets{{
    {
        "concert-d274",
        "Concert D-274",
        "Cauda de concerto 274 cm - tampa aberta",
        {0.62, 0.125, 0.28, 1.0, 0.9, 0.55, 0.65, 0.92, 1.05, 0.32, 440.0, 1.0, 0.82},
    },
    {
        "intimate-studio",
        "Studio M-180",
        "Meia-cauda proximo - microfones intimos",
        {0.48, 0.135, 0.42, 1.15, 0.65, 0.42, 0.72, 0.62, 0.92, 0.16, 440.0, 0.95, 0.84},
    },
    {
        "bright-chamber",
        "Chamber Brillante",
        "Martelos firmes - brilho de musica de camara",
        {0.82, 0.112, 0.24, 0.88, 1.15, 0.62, 0.58, 1.0, 1.15, 0.38, 442.0, 1.1, 0.80},
    },
    {
        "felt-cinema",
        "Feltro Cinema",
        "Feltro macio entre martelos e cordas",
        {0.22, 0.16, 0.62, 0.80, 1.35, 0.72, 0.82, 0.38, 1.25, 0.48, 438.0, 0.85, 0.88},
    },
}};

inline double clampValue(double v, double lo, double hi) {
  if (!std::isfinite(v)) return lo;
  return std::min(hi, std::max(lo, v));
}

inline int clampMidiNote(int midi) {
  return std::min(108, std::max(21, midi));
}

inline double clampVelocity(double vel) {
  return clampValue(vel, 0.05, 1.0);
}

inline PianoParams clampPianoParams(const PianoParams& p) {
  PianoParams out;
  out.hammerHardness = clampValue(p.hammerHardness, 0.1, 1.0);
  out.strikePoint = clampValue(p.strikePoint, 0.08, 0.25);
  out.actionNoise = clampValue(p.actionNoise, 0.0, 1.0);
  out.stiffness = clampValue(p.stiffness, 0.0, 2.0);
  out.unisonWidth = clampValue(p.unisonWidth, 0.0, 2.5);
  out.sympathetic = clampValue(p.sympathetic, 0.0, 1.0);
  out.soundboardResonance = clampValue(p.soundboardResonance, 0.0, 1.0);
  out.lidPosition = clampValue(p.lidPosition, 0.1, 1.0);
  out.decayScale = clampValue(p.decayScale, 0.4, 1.6);
  out.reverbMix = clampValue(p.reverbMix, 0.0, 0.85);
  out.a4Hz = clampValue(p.a4Hz, 432.0, 448.0);
  out.stretchTuning = clampValue(p.stretchTuning, 0.0, 1.5);
  out.masterVolume = clampValue(p.masterVolume, 0.0, 1.0);
  return out;
}

inline double railsbackStretchCents(int midi, double stretchAmount) {
  const int n = clampMidiNote(midi);
  const double s = clampValue(stretchAmount, 0.0, 1.5);
  const double x = static_cast<double>(n - 69) / 39.0;
  const double cents = 26.0 * x * x * x + 4.5 * x;
  return cents * s;
}

inline double midiToFundamentalHz(int midi, double a4Hz, double stretchAmount) {
  const int n = clampMidiNote(midi);
  const double refA4 = clampValue(a4Hz, 432.0, 448.0);
  const double cents = railsbackStretchCents(n, stretchAmount);
  return refA4 * std::pow(2.0, (static_cast<double>(n - 69) + cents / 100.0) / 12.0);
}

inline double inharmonicityB(int midi, double stiffnessScale) {
  const int n = clampMidiNote(midi);
  const double scale = clampValue(stiffnessScale, 0.0, 2.0);
  const double bassTerm = 0.00028 * std::exp(-static_cast<double>(n - 21) / 8.5);
  const double trebleTerm = 0.000038 * std::exp(static_cast<double>(n - 45) / 11.2);
  return (bassTerm + trebleTerm) * scale;
}

inline double partialFrequencyHz(double f0, int partialNumber, double B) {
  const double n = static_cast<double>(std::max(1, partialNumber));
  const double bSafe = std::max(0.0, B);
  return n * f0 * std::sqrt(1.0 + bSafe * n * n);
}

inline double strikePointWeight(int partialNumber, double strikeAlpha) {
  const double alpha = clampValue(strikeAlpha, 0.08, 0.25);
  return std::abs(std::sin(static_cast<double>(partialNumber) * kPi * alpha));
}

inline PartialBank computeVoicePartials(
    int midi,
    double velocity,
    const PianoParams& rawParams,
    bool unaCorda,
    double nyquist = 20000.0) {
  const PianoParams params = clampPianoParams(rawParams);
  const int nMidi = clampMidiNote(midi);
  const double vel = clampVelocity(velocity);
  const double f0 = midiToFundamentalHz(nMidi, params.a4Hz, params.stretchTuning);
  const double B = inharmonicityB(nMidi, params.stiffness);

  const double effectiveHardness = params.hammerHardness * (unaCorda ? 0.68 : 1.0);
  const double rolloffExp = 2.35 - effectiveHardness * 0.95 - vel * 0.65;
  const double cutoffHz =
      (680.0 + 5200.0 * effectiveHardness * (0.28 + 0.92 * vel * vel)) *
      (0.45 + 0.65 * params.lidPosition);

  const double baseDecaySec =
      (5.4 * std::pow(0.958, static_cast<double>(nMidi - 21)) + 0.55) * params.decayScale;
  const bool hasDamper = nMidi < 89;

  PartialBank bank{};
  double energy = 0.0;

  for (int n = 1; n <= kMaxPartials; ++n) {
    const double freq = partialFrequencyHz(f0, n, B);
    if (freq >= nyquist * 0.92) break;

    const double strikeW = 0.22 + 0.78 * strikePointWeight(n, params.strikePoint);
    const double harmonicDecay = std::pow(static_cast<double>(n), -std::max(0.65, rolloffExp));
    const double hammerFilter = 1.0 / std::sqrt(1.0 + std::pow(freq / cutoffHz, 3.0));
    const double bassBoost = (n == 1 && nMidi < 42) ? 0.78 : 1.0;
    const double amp = strikeW * harmonicDecay * hammerFilter * bassBoost;

    const double nm1 = static_cast<double>(n - 1);
    const double decaySec =
        baseDecaySec / (1.0 + 0.19 * nm1 * nm1 * 0.35 + (freq / 4200.0) * 0.9);
    const double dampedDecaySec =
        hasDamper
            ? std::min(decaySec, 0.045 + 0.085 * std::exp(-static_cast<double>(nMidi - 21) / 36.0))
            : decaySec;

    const double unisonFactor = nMidi < 34 ? 0.35 : (nMidi < 45 ? 0.7 : 1.0);
    const double beatHz =
        (params.unisonWidth > 0.01 && n <= 6)
            ? freq * (std::pow(2.0, (params.unisonWidth * unisonFactor * (unaCorda ? 0.45 : 1.0)) / 1200.0) - 1.0)
            : 0.0;

    bank.items[static_cast<size_t>(bank.count)] = {n, freq, amp, decaySec, dampedDecaySec, beatHz};
    bank.count++;
    energy += amp;
  }

  if (energy <= 0.0) energy = 1.0;
  const double gain = (0.14 + 0.86 * std::pow(vel, 1.35)) * (unaCorda ? 0.72 : 1.0);
  for (int i = 0; i < bank.count; ++i) {
    bank.items[static_cast<size_t>(i)].amp = (bank.items[static_cast<size_t>(i)].amp / energy) * gain;
  }

  return bank;
}

} // namespace resonanz