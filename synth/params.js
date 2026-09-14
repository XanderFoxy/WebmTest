// AUTOMATISCH ERZEUGT aus dsp/Params.def - nicht von Hand aendern.
// Neu erzeugen mit: python3 tools/gen_params.py

export const PARAMS = [
  { id: 0, key: "osc1Wave", label: "Welle", group: "Oszillator 1", min: 0, max: 3, def: 0, curve: "step", choices: ["Saege", "Rechteck", "Dreieck", "Sinus"] },
  { id: 1, key: "osc1Octave", label: "Oktave", group: "Oszillator 1", min: -2, max: 2, def: 0, curve: "step" },
  { id: 2, key: "osc1Semi", label: "Halbton", group: "Oszillator 1", min: -12, max: 12, def: 0, curve: "step", unit: "HT" },
  { id: 3, key: "osc1Fine", label: "Fein", group: "Oszillator 1", min: -50, max: 50, def: 0, curve: "lin", unit: "ct" },
  { id: 4, key: "osc1Pw", label: "Pulsbreite", group: "Oszillator 1", min: 0.05, max: 0.95, def: 0.5, curve: "lin" },
  { id: 5, key: "osc1Level", label: "Pegel", group: "Oszillator 1", min: 0, max: 1, def: 0.8, curve: "lin" },
  { id: 6, key: "osc2Wave", label: "Welle", group: "Oszillator 2", min: 0, max: 3, def: 1, curve: "step", choices: ["Saege", "Rechteck", "Dreieck", "Sinus"] },
  { id: 7, key: "osc2Octave", label: "Oktave", group: "Oszillator 2", min: -2, max: 2, def: 0, curve: "step" },
  { id: 8, key: "osc2Semi", label: "Halbton", group: "Oszillator 2", min: -12, max: 12, def: 0, curve: "step", unit: "HT" },
  { id: 9, key: "osc2Fine", label: "Fein", group: "Oszillator 2", min: -50, max: 50, def: 7, curve: "lin", unit: "ct" },
  { id: 10, key: "osc2Pw", label: "Pulsbreite", group: "Oszillator 2", min: 0.05, max: 0.95, def: 0.5, curve: "lin" },
  { id: 11, key: "osc2Level", label: "Pegel", group: "Oszillator 2", min: 0, max: 1, def: 0.5, curve: "lin" },
  { id: 12, key: "subLevel", label: "Sub", group: "Mixer", min: 0, max: 1, def: 0.3, curve: "lin" },
  { id: 13, key: "noiseLevel", label: "Rauschen", group: "Mixer", min: 0, max: 1, def: 0, curve: "lin" },
  { id: 14, key: "cutoff", label: "Cutoff", group: "Filter", min: 20, max: 20000, def: 1200, curve: "exp", unit: "Hz" },
  { id: 15, key: "resonance", label: "Resonanz", group: "Filter", min: 0, max: 1, def: 0.35, curve: "lin" },
  { id: 16, key: "filterDrive", label: "Drive", group: "Filter", min: 0, max: 1, def: 0.2, curve: "lin" },
  { id: 17, key: "filterEnv", label: "Env-Menge", group: "Filter", min: -1, max: 1, def: 0.45, curve: "lin" },
  { id: 18, key: "filterKey", label: "Key-Track", group: "Filter", min: 0, max: 1, def: 0.3, curve: "lin" },
  { id: 19, key: "fAttack", label: "Attack", group: "Filter-Huellkurve", min: 0.001, max: 10, def: 0.005, curve: "exp", unit: "s" },
  { id: 20, key: "fDecay", label: "Decay", group: "Filter-Huellkurve", min: 0.001, max: 10, def: 0.35, curve: "exp", unit: "s" },
  { id: 21, key: "fSustain", label: "Sustain", group: "Filter-Huellkurve", min: 0, max: 1, def: 0.15, curve: "lin" },
  { id: 22, key: "fRelease", label: "Release", group: "Filter-Huellkurve", min: 0.001, max: 10, def: 0.3, curve: "exp", unit: "s" },
  { id: 23, key: "aAttack", label: "Attack", group: "Amp-Huellkurve", min: 0.001, max: 10, def: 0.004, curve: "exp", unit: "s" },
  { id: 24, key: "aDecay", label: "Decay", group: "Amp-Huellkurve", min: 0.001, max: 10, def: 0.6, curve: "exp", unit: "s" },
  { id: 25, key: "aSustain", label: "Sustain", group: "Amp-Huellkurve", min: 0, max: 1, def: 0.7, curve: "lin" },
  { id: 26, key: "aRelease", label: "Release", group: "Amp-Huellkurve", min: 0.001, max: 10, def: 0.25, curve: "exp", unit: "s" },
  { id: 27, key: "lfoWave", label: "Welle", group: "LFO", min: 0, max: 3, def: 0, curve: "step", choices: ["Sinus", "Dreieck", "Rechteck", "S&H"] },
  { id: 28, key: "lfoRate", label: "Rate", group: "LFO", min: 0.01, max: 30, def: 5, curve: "exp", unit: "Hz" },
  { id: 29, key: "lfoPitch", label: "-> Tonhoehe", group: "LFO", min: 0, max: 12, def: 0, curve: "lin" },
  { id: 30, key: "lfoCutoff", label: "-> Cutoff", group: "LFO", min: 0, max: 1, def: 0, curve: "lin" },
  { id: 31, key: "lfoPw", label: "-> Pulsbr.", group: "LFO", min: 0, max: 1, def: 0, curve: "lin" },
  { id: 32, key: "glide", label: "Glide", group: "Spiel", min: 0, max: 2, def: 0, curve: "lin", unit: "s" },
  { id: 33, key: "monoMode", label: "Modus", group: "Spiel", min: 0, max: 2, def: 0, curve: "step", choices: ["Poly", "Mono", "Legato"] },
  { id: 34, key: "bendRange", label: "Bend", group: "Spiel", min: 0, max: 24, def: 2, curve: "step", unit: "HT" },
  { id: 35, key: "velAmount", label: "Velocity", group: "Spiel", min: 0, max: 1, def: 0.6, curve: "lin" },
  { id: 36, key: "spread", label: "Stereo", group: "Spiel", min: 0, max: 1, def: 0.35, curve: "lin" },
  { id: 37, key: "delayTime", label: "Zeit", group: "Delay", min: 0.02, max: 2, def: 0.28, curve: "exp", unit: "s" },
  { id: 38, key: "delayFeedback", label: "Feedback", group: "Delay", min: 0, max: 0.95, def: 0.32, curve: "lin" },
  { id: 39, key: "delayMix", label: "Mix", group: "Delay", min: 0, max: 1, def: 0.2, curve: "lin" },
  { id: 40, key: "masterDrive", label: "Drive", group: "Master", min: 0, max: 1, def: 0.15, curve: "lin" },
  { id: 41, key: "volume", label: "Lautstaerke", group: "Master", min: 0, max: 1, def: 0.7, curve: "lin" },
];

export const P = Object.fromEntries(PARAMS.map((p) => [p.key, p.id]));

export const GROUPS = PARAMS.reduce((acc, p) => {
  (acc[p.group] ||= []).push(p);
  return acc;
}, {});
