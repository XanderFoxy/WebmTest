#!/usr/bin/env python3
"""gen_params.py - erzeugt die Parameterlisten fuer Web und iOS aus Params.def.

Die Parameterliste existiert genau einmal (in dsp/Params.def). C++ liest sie
per X-Makro, die Web-Oberflaeche und die Swift-App bekommen sie hierueber.
Damit kann keine der drei Seiten einen Parameter kennen, den die anderen nicht
haben - und die Reihenfolge (die als ID benutzt wird) bleibt zwangslaeufig
gleich.

    python3 tools/gen_params.py
"""
import re
import pathlib

ROOT = pathlib.Path(__file__).resolve().parent.parent
DEF = ROOT / "dsp" / "Params.def"
OUT_JS = ROOT / "synth" / "params.js"
OUT_SWIFT = ROOT / "ios" / "Synth" / "Params.swift"

PATTERN = re.compile(
    r'PARAM\(\s*(\w+)\s*,\s*"([^"]*)"\s*,\s*"([^"]*)"\s*,'
    r'\s*([-\d.f]+)\s*,\s*([-\d.f]+)\s*,\s*([-\d.f]+)\s*,\s*(\w+)\s*,\s*"([^"]*)"\s*\)'
)

CURVES = {"CURVE_LIN": "lin", "CURVE_EXP": "exp", "CURVE_STEP": "step"}

# Beschriftungen fuer die gestuften Parameter.
CHOICES = {
    "osc1Wave": ["Saege", "Rechteck", "Dreieck", "Sinus"],
    "osc2Wave": ["Saege", "Rechteck", "Dreieck", "Sinus"],
    "lfoWave":  ["Sinus", "Dreieck", "Rechteck", "S&H"],
    "monoMode": ["Poly", "Mono", "Legato"],
}

# Einheiten fuer die Wertanzeige.
UNITS = {
    "cutoff": "Hz", "lfoRate": "Hz", "osc1Fine": "ct", "osc2Fine": "ct",
    "fAttack": "s", "fDecay": "s", "fRelease": "s",
    "aAttack": "s", "aDecay": "s", "aRelease": "s",
    "delayTime": "s", "glide": "s", "bendRange": "HT",
    "osc1Semi": "HT", "osc2Semi": "HT",
}


def num(text):
    return float(text.rstrip("f"))


def main():
    source = DEF.read_text(encoding="utf-8")
    entries = []
    for index, match in enumerate(PATTERN.finditer(source)):
        ident, key, label, lo, hi, default, curve, group = match.groups()
        entry = {
            "id": index,
            "key": key,
            "label": label,
            "group": group,
            "min": num(lo),
            "max": num(hi),
            "def": num(default),
            "curve": CURVES[curve],
        }
        if key in CHOICES:
            entry["choices"] = CHOICES[key]
        if key in UNITS:
            entry["unit"] = UNITS[key]
        entries.append(entry)

    if not entries:
        raise SystemExit("Keine Parameter in Params.def gefunden")

    lines = [
        "// AUTOMATISCH ERZEUGT aus dsp/Params.def - nicht von Hand aendern.",
        "// Neu erzeugen mit: python3 tools/gen_params.py",
        "",
        "export const PARAMS = [",
    ]
    for entry in entries:
        parts = [
            f'id: {entry["id"]}',
            f'key: {entry["key"]!r}'.replace("'", '"'),
            f'label: "{entry["label"]}"',
            f'group: "{entry["group"]}"',
            f'min: {entry["min"]:g}',
            f'max: {entry["max"]:g}',
            f'def: {entry["def"]:g}',
            f'curve: "{entry["curve"]}"',
        ]
        if "unit" in entry:
            parts.append(f'unit: "{entry["unit"]}"')
        if "choices" in entry:
            joined = ", ".join(f'"{c}"' for c in entry["choices"])
            parts.append(f"choices: [{joined}]")
        lines.append("  { " + ", ".join(parts) + " },")
    lines += [
        "];",
        "",
        "export const P = Object.fromEntries(PARAMS.map((p) => [p.key, p.id]));",
        "",
        "export const GROUPS = PARAMS.reduce((acc, p) => {",
        "  (acc[p.group] ||= []).push(p);",
        "  return acc;",
        "}, {});",
        "",
    ]
    OUT_JS.write_text("\n".join(lines), encoding="utf-8")
    print(f"{OUT_JS.relative_to(ROOT)} geschrieben: {len(entries)} Parameter")

    write_swift(entries)


def swift_literal(value):
    return f"{value:g}"


def write_swift(entries):
    lines = [
        "// AUTOMATISCH ERZEUGT aus dsp/Params.def - nicht von Hand aendern.",
        "// Neu erzeugen mit: python3 tools/gen_params.py",
        "",
        "import Foundation",
        "",
        "enum ParamCurve { case linear, exponential, stepped }",
        "",
        "struct ParamInfo: Identifiable, Hashable {",
        "    let id: Int32",
        "    let key: String",
        "    let label: String",
        "    let group: String",
        "    let min: Float",
        "    let max: Float",
        "    let def: Float",
        "    let curve: ParamCurve",
        "    let unit: String?",
        "    let choices: [String]?",
        "",
        "    /// Reglerstellung 0...1 -> echter Wert. Gleiche Kurven wie in",
        "    /// dsp/Params.h und synth/app.js, damit ein Patch ueberall gleich klingt.",
        "    func fromNorm(_ n: Float) -> Float {",
        "        let c = Swift.min(1, Swift.max(0, n))",
        "        switch curve {",
        "        case .exponential: return min * powf(max / min, c)",
        "        case .stepped:     return (min + c * (max - min)).rounded()",
        "        case .linear:      return min + c * (max - min)",
        "        }",
        "    }",
        "",
        "    func toNorm(_ v: Float) -> Float {",
        "        let c = Swift.min(max, Swift.max(min, v))",
        "        if curve == .exponential { return logf(c / min) / logf(max / min) }",
        "        return (c - min) / (max - min)",
        "    }",
        "}",
        "",
        "enum Params {",
        "    static let all: [ParamInfo] = [",
    ]
    for entry in entries:
        curve = {"lin": ".linear", "exp": ".exponential", "step": ".stepped"}[entry["curve"]]
        unit = f'"{entry["unit"]}"' if "unit" in entry else "nil"
        if "choices" in entry:
            joined = ", ".join(f'"{c}"' for c in entry["choices"])
            choices = f"[{joined}]"
        else:
            choices = "nil"
        lines.append(
            f'        ParamInfo(id: {entry["id"]}, key: "{entry["key"]}", '
            f'label: "{entry["label"]}", group: "{entry["group"]}", '
            f'min: {swift_literal(entry["min"])}, max: {swift_literal(entry["max"])}, '
            f'def: {swift_literal(entry["def"])}, curve: {curve}, '
            f'unit: {unit}, choices: {choices}),'
        )
    lines += [
        "    ]",
        "",
        "    static let byKey: [String: ParamInfo] =",
        "        Dictionary(uniqueKeysWithValues: all.map { ($0.key, $0) })",
        "",
        "    static let groups: [String] = {",
        "        var seen = Set<String>()",
        "        return all.compactMap { seen.insert($0.group).inserted ? $0.group : nil }",
        "    }()",
        "",
        "    static func inGroup(_ group: String) -> [ParamInfo] {",
        "        all.filter { $0.group == group }",
        "    }",
        "}",
        "",
    ]
    OUT_SWIFT.parent.mkdir(parents=True, exist_ok=True)
    OUT_SWIFT.write_text("\n".join(lines), encoding="utf-8")
    print(f"{OUT_SWIFT.relative_to(ROOT)} geschrieben: {len(entries)} Parameter")


if __name__ == "__main__":
    main()
