#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace resonanz {

inline constexpr int kMaxPartials = 24;   // up from 14: richer bass spectra
inline constexpr int kMaxVoices = 64;     // up from 24: Pianoteq-class polyphony
inline constexpr int kRhodesPartials = 14;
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
  // Instrument model (see InstrumentModel)
  int instrument = 0;
  // --- v2.0 (Pianoteq-style) ---
  double velocityCurve = 1.0;        // 0.4 - 2.5 (exponent: <1 soft touch, >1 hard touch)
  double dynamicsDb = 42.0;          // 20 - 60 dB dynamic range pp..fff
  int temperament = 0;               // see Temperament
  int temperamentRoot = 0;           // 0 = C ... 11 = B
  double condition = 0.04;           // 0.0 - 1.0 (aging: random detune & hammer wear)
  double releaseNoise = 0.30;        // 0.0 - 1.0 (damper felt touching strings)
  double pedalNoise = 0.25;          // 0.0 - 1.0 (sustain pedal mechanics)
  double duplexScale = 0.35;         // 0.0 - 1.0 (aliquot / duplex string resonance)
  double stereoWidth = 1.0;          // 0.0 - 1.5
  double micDistance = 0.35;         // 0.0 close - 1.0 far (listening position)
  double roomSize = 0.60;            // 0.0 - 1.0
  double pitchBendRange = 2.0;       // 0 - 12 semitones
};

enum InstrumentModel : int {
  kPiano = 0, kRhodes = 1, kSynth = 2, kPad = 3,
  kHarpsichord = 4, kCelesta = 5, kVibraphone = 6
};
inline constexpr int kNumInstrumentModels = 7;

enum Temperament : int {
  kEqual = 0, kWerckmeister3 = 1, kKirnberger3 = 2, kVallotti = 3,
  kMeantoneQuarter = 4, kPythagorean = 5, kJustMajor = 6
};
inline constexpr int kNumTemperaments = 7;

// Cent offsets from equal temperament per pitch class, relative to the root (C).
inline constexpr std::array<std::array<double, 12>, kNumTemperaments> kTemperamentCents{{
    {{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}},
    {{0, -9.78, -7.82, -5.87, -9.78, -1.96, -11.73, -3.91, -7.82, -11.73, -3.91, -7.82}},
    {{0, -9.78, -6.84, -5.87, -13.69, -1.96, -9.78, -3.42, -7.82, -10.26, -3.91, -11.73}},
    {{0, -5.87, -3.91, -1.96, -7.82, 1.96, -7.82, -1.96, -3.91, -5.87, 0.0, -9.78}},
    {{0, -23.95, -6.84, 10.26, -13.69, 3.42, -20.53, -3.42, -27.37, -10.26, 6.84, -17.11}},
    {{0, 13.69, 3.91, -5.87, 7.82, -1.96, 11.73, 1.96, 15.64, 5.87, -3.91, 9.78}},
    {{0, 11.73, 3.91, 15.64, -13.69, -1.96, -9.78, 1.96, 13.69, -15.64, 17.60, -11.73}},
}};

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

inline constexpr std::array<PianoPreset, 20> kPresets{{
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
    {
        "vintage-upright",
        "Vintage Upright",
        "Piano de armario antigo - cordas curtas e leve desafinacao",
        {0.58, 0.14, 0.55, 1.45, 1.9, 0.35, 0.78, 0.50, 0.78, 0.18, 440.0, 0.70, 0.82},
    },
    {
        "jazz-club-grand",
        "Jazz Club Grand",
        "Cauda media quente - ataque definido e sala pequena",
        {0.66, 0.13, 0.35, 1.05, 1.0, 0.48, 0.70, 0.72, 0.98, 0.24, 440.0, 0.95, 0.83},
    },
    {
        "cathedral-hall",
        "Cathedral Hall",
        "Cauda de concerto em sala ampla - reverberacao longa",
        {0.55, 0.125, 0.20, 1.0, 0.85, 0.70, 0.62, 0.95, 1.30, 0.70, 440.0, 1.05, 0.78},
    },
    {
        "pop-bright",
        "Pop Bright",
        "Martelos duros e brilho moderno - corta bem na mixagem",
        {0.95, 0.10, 0.22, 0.95, 0.75, 0.40, 0.50, 1.0, 0.85, 0.14, 441.0, 1.15, 0.78},
    },
    {
        "synth-analog-lead",
        "Synth Analog Lead",
        "Dente-de-serra brilhante - sustain enquanto a tecla segura",
        {0.85, 0.10, 0.0, 0.0, 1.6, 0.0, 0.25, 0.95, 1.0, 0.18, 440.0, 0.0, 0.72, kSynth},
    },
    {
        "synth-warm-poly",
        "Synth Warm Poly",
        "Polifonico quente - filtro mais fechado e detune largo",
        {0.45, 0.14, 0.0, 0.0, 2.2, 0.0, 0.40, 0.55, 1.2, 0.30, 440.0, 0.0, 0.76, kSynth},
    },
    {
        "pad-aurora",
        "Pad Aurora",
        "Ataque lento e cauda longa - textura etérea",
        {0.40, 0.15, 0.0, 0.0, 2.0, 0.30, 0.45, 0.70, 1.5, 0.62, 440.0, 0.0, 0.80, kPad},
    },
    {
        "pad-deep-strings",
        "Pad Deep Strings",
        "Pad escuro e encorpado - ideal para fundos",
        {0.25, 0.18, 0.0, 0.0, 2.5, 0.40, 0.70, 0.40, 1.6, 0.55, 440.0, 0.0, 0.84, kPad},
    },
    {
        "rhodes-classic",
        "Rhodes Classic",
        "Piano eletrico de tine - corpo redondo e sino suave",
        {0.55, 0.12, 0.0, 0.0, 0.5, 0.20, 0.35, 0.75, 1.0, 0.20, 440.0, 0.0, 0.84, kRhodes},
    },
    {
        "rhodes-bell",
        "Rhodes Bell",
        "Tine em destaque - brilho de sino e chorus",
        {0.90, 0.10, 0.0, 0.0, 1.4, 0.25, 0.30, 0.95, 1.2, 0.35, 440.0, 0.0, 0.80, kRhodes},
    },
    // ---- v2.0 presets (Pianoteq 9-style instruments, temperaments and mic positions) ----
    {
        "bach-werckmeister",
        "Bach Werckmeister III",
        "Cauda classica em temperamento historico Werckmeister III",
        {0.55, 0.125, 0.25, 1.0, 0.7, 0.70, 0.66, 0.85, 1.1, 0.34, 440.0, 0.9, 0.82, kPiano,
         1.0, 40.0, kWerckmeister3, 0, 0.02, 0.30, 0.20, 0.40, 1.0, 0.45, 0.70, 2.0},
    },
    {
        "player-close",
        "Concert D-274 Player",
        "Posicao do pianista - microfones proximos, estereo largo",
        {0.64, 0.125, 0.34, 1.0, 0.9, 0.58, 0.68, 0.92, 1.05, 0.20, 440.0, 1.0, 0.82, kPiano,
         1.0, 46.0, kEqual, 0, 0.03, 0.45, 0.35, 0.45, 1.35, 0.05, 0.45, 2.0},
    },
    {
        "honky-tonk-saloon",
        "Honky-Tonk Saloon",
        "Piano de bar envelhecido - condicao gasta e desafinacao",
        {0.78, 0.13, 0.60, 1.4, 2.5, 0.45, 0.80, 0.55, 0.80, 0.18, 440.0, 0.7, 0.80, kPiano,
         0.9, 34.0, kEqual, 0, 0.85, 0.55, 0.50, 0.20, 0.8, 0.30, 0.35, 2.0},
    },
    {
        "baroque-harpsichord",
        "Baroque Harpsichord",
        "Cravo flamengo 8' - temperamento de Vallotti em La 415 aproximado",
        {0.75, 0.12, 0.35, 0.3, 0.6, 0.40, 0.75, 0.90, 1.0, 0.28, 432.0, 0.3, 0.80, kHarpsichord,
         1.0, 24.0, kVallotti, 0, 0.05, 0.40, 0.0, 0.0, 1.0, 0.40, 0.55, 2.0},
    },
    {
        "celesta-nutcracker",
        "Celesta Nutcracker",
        "Celesta de orquestra - barras de aco e ressonador de madeira",
        {0.60, 0.12, 0.0, 0.0, 0.0, 0.30, 0.60, 0.90, 1.0, 0.40, 440.0, 0.0, 0.84, kCelesta,
         1.0, 36.0, kEqual, 0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.50, 0.75, 2.0},
    },
    {
        "vibraphone-motor",
        "Vibraphone Motor",
        "Vibrafone com motor de tremolo ligado",
        {0.55, 0.12, 0.0, 0.0, 1.8, 0.20, 0.30, 0.95, 1.1, 0.30, 440.0, 0.0, 0.84, kVibraphone,
         1.0, 38.0, kEqual, 0, 0.0, 0.0, 0.0, 0.0, 1.1, 0.35, 0.55, 2.0},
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
  out.instrument = std::min(kNumInstrumentModels - 1, std::max(0, p.instrument));
  out.velocityCurve = clampValue(p.velocityCurve, 0.4, 2.5);
  out.dynamicsDb = clampValue(p.dynamicsDb, 20.0, 60.0);
  out.temperament = std::min(kNumTemperaments - 1, std::max(0, p.temperament));
  out.temperamentRoot = std::min(11, std::max(0, p.temperamentRoot));
  out.condition = clampValue(p.condition, 0.0, 1.0);
  out.releaseNoise = clampValue(p.releaseNoise, 0.0, 1.0);
  out.pedalNoise = clampValue(p.pedalNoise, 0.0, 1.0);
  out.duplexScale = clampValue(p.duplexScale, 0.0, 1.0);
  out.stereoWidth = clampValue(p.stereoWidth, 0.0, 1.5);
  out.micDistance = clampValue(p.micDistance, 0.0, 1.0);
  out.roomSize = clampValue(p.roomSize, 0.0, 1.0);
  out.pitchBendRange = clampValue(p.pitchBendRange, 0.0, 12.0);
  return out;
}

// Historical temperament offset (cents) for a MIDI note.
inline double temperamentCents(int midi, int temperament, int root) {
  const int t = std::min(kNumTemperaments - 1, std::max(0, temperament));
  const int r = ((root % 12) + 12) % 12;
  const int pc = (((midi - r) % 12) + 12) % 12;
  // Normalise so A (pc of 9 relative to C) keeps the chosen A4 reference.
  const int aPc = (((9 - r) % 12) + 12) % 12;
  return kTemperamentCents[static_cast<size_t>(t)][static_cast<size_t>(pc)] -
         kTemperamentCents[static_cast<size_t>(t)][static_cast<size_t>(aPc)];
}

// Deterministic per-note pseudo-random value in [-1, 1].
inline double noteHash(int midi, uint32_t salt) {
  uint32_t x = static_cast<uint32_t>(midi) * 2654435761u ^ (salt * 0x9E3779B9u);
  x ^= x >> 15; x *= 0x2C1B3C6Du; x ^= x >> 12; x *= 0x297A2D39u; x ^= x >> 15;
  return (static_cast<double>(x) / 2147483648.0) - 1.0;
}

// "Condition" ages the instrument: up to +/-7 cents of per-note detune.
inline double conditionDetuneCents(int midi, double condition) {
  return noteHash(midi, 17u) * 7.0 * clampValue(condition, 0.0, 1.0);
}

// Touch response: maps MIDI velocity through a curve exponent.
inline double applyVelocityCurve(double vel, double curve) {
  return std::pow(clampVelocity(vel), clampValue(curve, 0.4, 2.5));
}

// Gain in linear units for a (curved) velocity given the dynamic range in dB.
inline double dynamicsGain(double curvedVel, double rangeDb) {
  return std::pow(10.0, -clampValue(rangeDb, 20.0, 60.0) * (1.0 - clampValue(curvedVel, 0.0, 1.0)) / 20.0);
}

inline double tunedFundamentalHz(int midi, const PianoParams& p);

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

inline double tunedFundamentalHz(int midi, const PianoParams& p) {
  const int n = clampMidiNote(midi);
  const double extra = temperamentCents(n, p.temperament, p.temperamentRoot) +
                       conditionDetuneCents(n, p.condition);
  return midiToFundamentalHz(n, p.a4Hz, p.stretchTuning) * std::pow(2.0, extra / 1200.0);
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

// Non-piano models (Rhodes tine, subtractive-style synth, pad). Harmonic spectra
// with model-specific envelopes; hammerHardness acts as brightness, decayScale
// as release/sustain length, unisonWidth as chorus detune (cents).
inline PartialBank computeElectricPartials(
    int nMidi, double vel, const PianoParams& params, double f0, double nyquist) {
  PartialBank bank{};
  double energy = 0.0;
  const double bright = params.hammerHardness;
  const int model = params.instrument;

  for (int n = 1; n <= kMaxPartials; ++n) {
    double ratio = static_cast<double>(n);
    if (model == kRhodes && n > kRhodesPartials) break;
    if (model == kRhodes && n == kRhodesPartials) ratio = 7.1;  // tine bell component
    // Free-free bar modes (celesta) and tuned vibraphone bars
    if (model == kCelesta) {
      constexpr double kBar[8] = {1.0, 2.756, 5.404, 8.933, 13.34, 18.64, 24.81, 31.87};
      if (n > 8) break;
      ratio = kBar[n - 1];
    } else if (model == kVibraphone) {
      constexpr double kVib[6] = {1.0, 4.0, 10.0, 2.76, 5.4, 15.9};
      if (n > 6) break;
      ratio = kVib[n - 1];
    }
    const double freq = f0 * ratio;
    if (freq >= nyquist * 0.92) break;
    const double nd = static_cast<double>(n);

    double amp = 0.0, decaySec = 1.0, dampedDecaySec = 0.2;
    if (model == kRhodes) {
      const double tineRoll = 2.6 - bright * 0.9 - vel * 0.7;
      amp = n == kRhodesPartials ? (0.10 + 0.35 * bright) * vel * vel
                              : std::pow(nd, -std::max(1.2, tineRoll));
      if (n == 2) amp *= 0.6 + 0.5 * vel;  // bark grows with velocity
      const double base = (3.6 * std::pow(0.965, static_cast<double>(nMidi - 21)) + 0.9) * params.decayScale;
      decaySec = n == kRhodesPartials ? 0.12 + 0.1 * bright : base / (1.0 + 0.55 * (nd - 1.0));
      dampedDecaySec = std::min(decaySec, 0.09);
    } else if (model == kSynth) {
      amp = 1.0 / nd;  // sawtooth
      const double cutoff = 300.0 + 7000.0 * bright * (0.5 + 0.5 * vel);
      amp /= std::sqrt(1.0 + std::pow(freq / cutoff, 4.0));
      decaySec = 40.0 * params.decayScale;  // sustains while held
      dampedDecaySec = 0.08 + 0.25 * params.decayScale;
    } else if (model == kHarpsichord) {
      // Plucked string: plectrum position comb + bright, slow rolloff
      const double pluck = 0.15 + 0.85 * strikePointWeight(n, params.strikePoint);
      amp = pluck * std::pow(nd, -(1.05 - 0.4 * bright));
      decaySec = (4.2 * std::pow(0.962, static_cast<double>(nMidi - 21)) + 0.5) * params.decayScale / (1.0 + 0.08 * nd);
      dampedDecaySec = std::min(decaySec, 0.07);
    } else if (model == kCelesta) {
      amp = std::pow(nd, -1.6) * (n == 1 ? 1.0 : (0.35 + 0.6 * bright * vel));
      decaySec = (2.6 * std::pow(0.975, static_cast<double>(nMidi - 21)) + 0.6) * params.decayScale / (1.0 + 0.9 * (nd - 1.0));
      dampedDecaySec = std::min(decaySec, 0.12);
    } else if (model == kVibraphone) {
      amp = n == 1 ? 1.0 : (n <= 3 ? 0.25 + 0.3 * bright * vel : 0.08 * bright);
      decaySec = (7.0 * std::pow(0.98, static_cast<double>(nMidi - 21)) + 1.2) * params.decayScale / (1.0 + 1.6 * (nd - 1.0));
      dampedDecaySec = std::min(decaySec, 0.15);
    } else {  // Pad
      amp = std::pow(nd, -1.5) * (n % 2 == 0 ? 0.7 : 1.0);
      const double cutoff = 250.0 + 3800.0 * bright;
      amp /= std::sqrt(1.0 + std::pow(freq / cutoff, 4.0));
      decaySec = 60.0 * params.decayScale;
      dampedDecaySec = 0.6 + 1.4 * params.decayScale;
    }

    double beatHz = (params.unisonWidth > 0.01 && n <= 8 && model != kCelesta)
        ? freq * (std::pow(2.0, params.unisonWidth / 1200.0) - 1.0)
        : 0.0;
    // Vibraphone motor tremolo: unisonWidth sets the rotor speed (0 - 7.5 Hz)
    if (model == kVibraphone) beatHz = params.unisonWidth * 3.0;
    bank.items[static_cast<size_t>(bank.count)] = {n, freq, amp, decaySec, dampedDecaySec, beatHz};
    bank.count++;
    energy += amp;
  }

  if (energy <= 0.0) energy = 1.0;
  const double curved = applyVelocityCurve(vel, params.velocityCurve);
  const double velCurve = model == kPad ? 0.55 + 0.45 * curved
      : (model == kHarpsichord ? 0.75 + 0.25 * curved : dynamicsGain(curved, params.dynamicsDb));
  const double modelGain = model == kSynth ? 1.25 : (model == kPad ? 1.6 : 1.0);
  for (int i = 0; i < bank.count; ++i) {
    bank.items[static_cast<size_t>(i)].amp = (bank.items[static_cast<size_t>(i)].amp / energy) * velCurve * modelGain;
  }
  return bank;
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
  const double f0 = tunedFundamentalHz(nMidi, params);
  const double B = inharmonicityB(nMidi, params.stiffness);

  if (params.instrument != kPiano) {
    return computeElectricPartials(nMidi, vel, params, f0, nyquist);
  }

  // Hammer felt hardens with velocity (non-linear felt) and with wear ("condition").
  const double curvedVel = applyVelocityCurve(vel, params.velocityCurve);
  const double effectiveHardness =
      clampValue(params.hammerHardness * (0.85 + 0.3 * curvedVel) + 0.12 * params.condition, 0.05, 1.1) *
      (unaCorda ? 0.68 : 1.0);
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

  // Duplex scale / aliquot: short non-harmonic resonances above the speaking length
  if (params.duplexScale > 0.01) {
    constexpr double kDuplexRatios[2] = {4.62, 6.87};
    for (double ratio : kDuplexRatios) {
      if (bank.count >= kMaxPartials) break;
      const double freq = f0 * ratio;
      if (freq >= nyquist * 0.92) break;
      const double amp = params.duplexScale * 0.05 * (0.4 + 0.6 * effectiveHardness);
      const double d = 0.35 + 0.5 * params.decayScale;
      bank.items[static_cast<size_t>(bank.count)] = {0, freq, amp, d, std::min(d, 0.06), 0.0};
      bank.count++;
      energy += amp;
    }
  }

  if (energy <= 0.0) energy = 1.0;
  const double gain = dynamicsGain(curvedVel, params.dynamicsDb) * (unaCorda ? 0.72 : 1.0);
  for (int i = 0; i < bank.count; ++i) {
    bank.items[static_cast<size_t>(i)].amp = (bank.items[static_cast<size_t>(i)].amp / energy) * gain;
  }

  return bank;
}

} // namespace resonanz