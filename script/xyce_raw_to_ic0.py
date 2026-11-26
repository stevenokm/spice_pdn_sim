#!/usr/bin/env python3
"""Convert a single real Xyce DC operating-point ASCII RAW to .ic0-like text.

Voltage node names use an uppercase first character and lowercase remainder.
Branch currents and the DC sweep variable are excluded. This is not a general
HSPICE .ic0 writer.
"""
from __future__ import annotations

import argparse
import math
import os
import re
import sys
import tempfile
from pathlib import Path

NUMBER = re.compile(r"^[+-]?(?:\d+(?:\.\d*)?|\.\d+)(?:[Ee][+-]?\d+)?$")


def convert(raw_path: Path, output_path: Path) -> int:
    if raw_path.resolve() == output_path.resolve():
        raise ValueError("input and output paths must differ")
    temporary = None
    try:
        with raw_path.open(encoding="utf-8") as raw:
            header = {}
            for line in raw:
                text = line.strip()
                if text.lower() == "variables:":
                    break
                if ":" in text:
                    key, value = text.split(":", 1)
                    header[key.strip().lower()] = value.strip()
            else:
                raise ValueError("RAW Variables section missing")
            try:
                count = int(header["no. variables"])
                points = int(header["no. points"])
            except (KeyError, ValueError) as exc:
                raise ValueError("invalid RAW variable or point count") from exc
            flags = header.get("flags", "").lower().split()
            plot = header.get("plotname", "").lower()
            if count < 1 or points != 1 or "real" not in flags or "complex" in flags:
                raise ValueError("expected real, single-point RAW data")
            if plot not in ("dc transfer characteristic", "operating point"):
                raise ValueError(f"expected DC operating point, got {plot!r}")

            # Keep only names and types; values are streamed to the output.
            variables = []
            seen = set()
            for index in range(count):
                fields = raw.readline().split()
                if len(fields) != 3 or fields[0] != str(index):
                    raise ValueError(f"malformed RAW variable definition #{index}")
                name, kind = fields[1], fields[2].lower()
                if kind == "voltage" and name.lower() not in ("sweep", "time"):
                    if name.upper().startswith("V(") and name.endswith(")"):
                        name = name[2:-1]
                    name = name[:1].upper() + name[1:].lower()
                    if not name or name in seen:
                        raise ValueError(f"invalid or duplicate voltage node: {name}")
                    seen.add(name)
                    variables.append(name)
                else:
                    variables.append(None)
            if not seen:
                raise ValueError("RAW contains no voltage nodes")
            for line in raw:
                if line.strip().lower() == "values:":
                    break
                if line.strip():
                    raise ValueError("unexpected content before RAW Values section")
            else:
                raise ValueError("RAW Values section missing")

            tokens = (token for line in raw for token in line.split())
            if next(tokens, None) != "0":
                raise ValueError("expected RAW point index 0")
            with tempfile.NamedTemporaryFile(
                mode="w", encoding="utf-8", dir=output_path.parent,
                prefix=output_path.name + ".", suffix=".tmp", delete=False,
            ) as out:
                temporary = Path(out.name)
                out.write("* Xyce DC operating-point voltages (HSPICE-like subset)\n.nodeset\n")
                for index, name in enumerate(variables):
                    token = next(tokens, None)
                    if token is None:
                        raise ValueError(f"incomplete RAW solution at variable {index}")
                    if not NUMBER.fullmatch(token):
                        raise ValueError(f"invalid RAW value at variable {index}: {token}")
                    value = float(token)
                    if not math.isfinite(value):
                        raise ValueError(f"nonfinite RAW value at variable {index}")
                    if name is not None:
                        out.write(f"+ {name} = {value:.12e}\n")
                if next(tokens, None) is not None:
                    raise ValueError("unexpected trailing RAW data")
        os.replace(temporary, output_path)
        return len(seen)
    finally:
        if temporary is not None:
            temporary.unlink(missing_ok=True)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("raw", type=Path, help="single-point real Xyce ASCII RAW")
    parser.add_argument("ic0", type=Path, help="output .ic0-like node-voltage text")
    args = parser.parse_args()
    try:
        count = convert(args.raw, args.ic0)
    except (ValueError, OSError, UnicodeError) as exc:
        print(f"[Xyce] RAW-to-.ic0 conversion error: {exc}", file=sys.stderr)
        return 1
    print(f"[Xyce] Wrote {count} node voltages to {args.ic0}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
