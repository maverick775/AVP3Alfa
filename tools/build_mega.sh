#!/usr/bin/env bash
# Compila el esqueleto MEGA SIN flashear y reporta la SRAM estática (DB-8).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${OUT:-$ROOT/build/mega}"
FQBN="arduino:avr:mega:cpu=atmega2560"
arduino-cli version
arduino-cli core list | grep -E '^arduino:avr' || true
arduino-cli compile --fqbn "$FQBN" --warnings all \
  --library "$ROOT/lib/AVP3Alfa_Bridge" \
  --output-dir "$OUT" "$ROOT/firmware/mega/AVP3_MEGA"
ELF="$OUT/AVP3_MEGA.ino.elf"
avr-size -A "$ELF" | grep -E '^\.(data|bss|text)'
DATA=$(avr-size -A "$ELF" | awk '$1==".data"{print $2}')
BSS=$(avr-size -A "$ELF" | awk '$1==".bss"{print $2}')
echo "SRAM estática (.data+.bss) = $((DATA+BSS)) B  (límite DB-8: 6116 B)"
[ $((DATA+BSS)) -le 6116 ] || { echo "FALLA DB-8"; exit 1; }
