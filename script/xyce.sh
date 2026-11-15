#!/usr/bin/env bash
# Xyce runner for the static spice_pdn_sim/script/PDN_xyce.sp deck.
# Usage (same interface as hspice.csh): xyce.sh OUTPUT_PREFIX DECK_PATH
# Example from sim/tmp-DATE/PDN:
#   ../../../script/xyce.sh PDN ../../../script/PDN_xyce.sp
# The runner NEVER copies, edits, or generates a SPICE deck.
# The separate xyce_raw_to_ic0.py converts ASCII RAW results to the
# legacy .ic0 node-voltage subset used by the project's plot scripts.
set -euo pipefail

if [[ $# -ne 2 ]]; then
    echo "Usage: $0 OUTPUT_PREFIX DECK_PATH" >&2
    exit 2
fi
prefix=$1
deck=$2
xyce="docker run --rm --user "$(id -u):$(id -g)" -v "$PWD:/work" xyce:7.10"

[[ -f "$deck" ]] || { echo "ERROR: missing Xyce deck: $deck" >&2; exit 2; }
[[ -n "$prefix" && "$prefix" != -* ]] || { echo "ERROR: invalid output prefix" >&2; exit 2; }
[[ -d "$(dirname -- "$prefix")" ]] || { echo "ERROR: output folder missing" >&2; exit 2; }
command -v "$xyce" >/dev/null 2>&1 || { echo "ERROR: missing Xyce executable ($xyce). Set XYCE_BIN." >&2; exit 127; }
command -v python3 >/dev/null 2>&1 || { echo "ERROR: Python 3 is required" >&2; exit 127; }

raw="${prefix}.raw"
log="${prefix}.log"
ic0="${prefix}.ic0"

# .INCLUDE paths in PDN_xyce.sp refer to files produced in the current
# simulation working directory. Check before running for clearer errors.
for generated in Bump_input.sp VIA_connection.sp VIA_connection_high.sp \
                 spice_models.sp Cell_current.sp; do
    [[ -f "$generated" ]] || {
        echo "ERROR: expected generated include '$generated' in $(pwd)" >&2
        echo "Run from the per-case PDN/PDN_mod simulation directory." >&2
        exit 2
    }
done

rm -f -- "$raw" "$ic0"   # Do not reuse stale results after failure.
echo "[Xyce] Running static deck: $deck (working directory: $(pwd))"
# -hspice-ext accommodates HSPICE-style quoted parameter expressions in the
# generator-produced include files. No deck translation or wrapper is created.
"$xyce" -hspice-ext all -o "$prefix" -l "$log" -r "$raw" -a "$deck"
[[ -s "$raw" ]] || { echo "ERROR: Xyce produced no ASCII RAW output; inspect $log" >&2; exit 1; }

# Convert the Xyce ASCII RAW operating-point solution to the HSPICE-like
# .ic0 subset consumed by extract_nvX.bash and ir_map_plot.py.
# The converter is independent and can also be run on a previously saved RAW:
#   python3 script/xyce_raw_to_ic0.py PDN.raw PDN.ic0
script_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
converter="${script_dir}/xyce_raw_to_ic0.py"
[[ -f "$converter" ]] || { echo "ERROR: RAW converter not found: $converter" >&2; exit 2; }
python3 "$converter" "$raw" "$ic0"

echo "[Xyce] Success. Log=$log RAW=$raw Legacy voltages=$ic0"
