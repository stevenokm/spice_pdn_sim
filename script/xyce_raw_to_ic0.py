#!/usr/bin/env python3
"""Convert a single-point Xyce ASCII RAW .OP result into legacy PDN .ic0 text.

Usage:
    python3 xyce_raw_to_ic0.py PDN.raw PDN.ic0

The output contains only the NvX_<x>_<y> voltage nodes used by the existing
spice_pdn_sim/ir_map_plot/extract_nvX.bash and ir_map_plot.py scripts, e.g.:
    + Nv1_100_200 = 1.045000000000e+00

Xyce must have been run with '-r PDN.raw -a' to produce ASCII RAW data.
Not a general HSPICE .ic0 converter: complex data and multiple analysis
points (AC, transient or DC sweeps) are deliberately rejected.
"""

from __future__ import annotations

import argparse
import math
import re
import sys
from pathlib import Path

NODE_PATTERN = re.compile(r"^V\(NV([1-9M])_(\d+)_(\d+)\)$", re.IGNORECASE)
NUMBER_PATTERN = re.compile(r"^[+-]?(?:\d+(?:\.\d*)?|\.\d+)(?:[Ee][+-]?\d+)?$")


def extract_node_voltages(raw_path: Path) -> dict[str, float]:
    """Read the first (and only) real operating point from a Xyce ASCII RAW."""
    with raw_path.open("r", encoding="utf-8", errors="replace") as stream:
        number_of_variables = None
        number_of_points = None
        flags = ""

        for line in stream:
            stripped = line.strip()
            lower = stripped.lower()
            if lower.startswith("no. variables:"):
                number_of_variables = int(stripped.split(":", 1)[1].strip())
            elif lower.startswith("no. points:"):
                number_of_points = int(stripped.split(":", 1)[1].strip())
            elif lower.startswith("flags:"):
                flags = stripped.split(":", 1)[1].strip().lower()
            elif lower == "variables:":
                break
        else:
            raise ValueError("RAW Variables section missing")

        if (
            number_of_variables is None
            or number_of_variables <= 0
            or number_of_points not in (0, 1)
            or "complex" in flags
        ):
            raise ValueError("expected real, single-point .OP RAW data")

        variables = []
        for index in range(number_of_variables):
            parts = stream.readline().split()
            if len(parts) < 3 or parts[0] != str(index):
                raise ValueError(f"malformed RAW variable definition #{index}")
            variables.append(parts[1])

        for line in stream:
            if line.strip().lower() == "values:":
                break
        else:
            raise ValueError("RAW Values section missing")

        values: list[float] = []
        started = False
        for line in stream:
            parts = line.split()
            if not parts:
                continue
            if not started:
                if parts.pop(0) != "0":
                    raise ValueError("unexpected RAW first-point index")
                started = True
            for token in parts:
                if not NUMBER_PATTERN.fullmatch(token):
                    raise ValueError("invalid RAW voltage token: " + token)
                value = float(token)
                if not math.isfinite(value):
                    raise ValueError("nonfinite RAW value")
                values.append(value)
                if len(values) == number_of_variables:
                    break
            if len(values) == number_of_variables:
                break
        if len(values) != number_of_variables:
            raise ValueError(
                f"incomplete RAW solution ({len(values)}/{number_of_variables})"
            )

    nodes: dict[str, float] = {}
    for variable, voltage in zip(variables, values):
        match = NODE_PATTERN.fullmatch(variable)
        if match:
            layer, x, y = match.groups()
            name = f"Nv{layer.lower() if layer.upper() == 'M' else layer}_{x}_{y}"
            if name in nodes:
                raise ValueError("duplicate node: " + name)
            nodes[name] = voltage

    if not nodes:
        raise ValueError("no V(NvX_<x>_<y>) PDN nodes found in RAW")
    return nodes


def convert(raw_path: Path, output_path: Path) -> int:
    """Write legacy lines atomically; return the number of converted nodes."""
    try:
        nodes = extract_node_voltages(raw_path)
        temporary = output_path.with_name(output_path.name + ".tmp")
        try:
            with temporary.open("w", encoding="utf-8") as stream:
                stream.write("* One-point Xyce DC voltage extract (legacy .ic0 subset)\n")
                for name in sorted(nodes):
                    stream.write(f"+ {name} = {nodes[name]:.12e}\n")
            temporary.replace(output_path)
        finally:
            temporary.unlink(missing_ok=True)
        return len(nodes)
    except (ValueError, OSError):
        output_path.unlink(missing_ok=True)
        raise


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("raw", type=Path, help="Xyce ASCII RAW file (-r ... -a)")
    parser.add_argument("ic0", type=Path, help="Output legacy HSPICE-like .ic0 file")
    args = parser.parse_args(argv)
    if args.raw.resolve() == args.ic0.resolve():
        parser.error("input RAW and output .ic0 paths must differ")

    try:
        count = convert(args.raw, args.ic0)
    except (ValueError, OSError) as exc:
        print(f"[Xyce] RAW-to-.ic0 conversion error: {exc}", file=sys.stderr)
        return 1
    print(f"[Xyce] Wrote {count} PDN node voltages to {args.ic0}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
