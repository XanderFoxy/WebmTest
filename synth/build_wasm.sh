#!/usr/bin/env bash
# build_wasm.sh - baut den C++-Kern nach WebAssembly.
#
# Bewusst ohne Emscripten: clang kann seit Jahren direkt nach wasm32 uebersetzen.
# Das Ergebnis ist ein einzelnes .wasm ohne JS-Glue, ohne Runtime, ohne
# Abhaengigkeiten - wenige Dutzend Kilobyte, die der AudioWorklet direkt laedt.
# Moeglich ist das, weil der Kern freistehend ist: keine libc, keine libm,
# keine Allokation (siehe dsp/DspMath.h).

set -euo pipefail
cd "$(dirname "$0")/.."

OUT="synth/synth.wasm"

EXPORTS=(
  synth_init synth_note_on synth_note_off synth_all_notes_off synth_panic
  synth_pitch_bend synth_set_param synth_set_param_norm synth_get_param
  synth_num_params synth_active_voices synth_peak_level
  synth_out_left synth_out_right synth_render_block
)
EXPORT_FLAGS=()
for e in "${EXPORTS[@]}"; do EXPORT_FLAGS+=("-Wl,--export=$e"); done

clang++ \
  --target=wasm32 \
  -std=c++17 -O3 -ffp-contract=off \
  -nostdlib -ffreestanding \
  -fno-exceptions -fno-rtti -fno-threadsafe-statics \
  -fvisibility=hidden \
  -Wall -Wextra \
  -Wl,--no-entry \
  -Wl,--export=__wasm_call_ctors \
  -Wl,--initial-memory=2097152 \
  -Wl,--stack-first \
  -Wl,--strip-all \
  "${EXPORT_FLAGS[@]}" \
  -o "$OUT" \
  dsp/SynthApi.cpp

printf 'gebaut: %s (%s Bytes)\n' "$OUT" "$(stat -c%s "$OUT")"
