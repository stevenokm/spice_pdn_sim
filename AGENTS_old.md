# AGENTS.md — `spice_pdn_sim`

> Repository-level instructions for coding agents tasked with **reconstructing, packaging, repairing, testing, and documenting** the SPICE-based power-delivery-network (PDN) research codebase.
>
> **Current status:** legacy research prototype. Its C++ sources are substantially present, but the archived optimization/simulation pipeline is **not validated end to end**. Do not represent published thesis results as newly reproduced results.

## 1. Mission and scope

The project's research goal is to improve integrated-circuit **static power integrity** using local, non-uniform PDN modifications. The original approach:

1. Extracts cell-row placement/current information and PDN metal/via/bump geometry.
2. Builds M1 and upper-layer resistive SPICE equivalent circuits.
3. Uses external **Synopsys HSPICE** to solve DC node voltages.
4. Produces voltage-drop maps, hotspot annotations, and horizontal voltage gradients.
5. Repairs selected regions by **adding short vertical M6 power/ground segments** and/or **widening horizontal M7 segments**.
6. Rebuilds, re-simulates, and compares against the baseline (the *intended* full workflow).

When asked to "pack up" the codebase, prioritize **safe archival extraction, coherent repository structure, reproducible builds, correctness tests, documented workflow, and transparent limitations**. Do not silently re-engineer the algorithms or change numerical meanings.

### Sources of truth (in priority order)

1. **Current checked-out files** for what the implementation actually does, if a reconstructed working tree exists.
2. `spice_pdn_sim.md` for the original source archive. It consists of approximately **60 embedded files**, each introduced by a `# File: spice_pdn_sim/<relative-path>` heading and fenced content.
3. `MS_thesis.md.pdf` (Yi-Wen Hung, *Strategies for Power Delivery Network Optimization*, Yuan Ze University, July 2017) for **research intent, definitions, figures, and historical experimental results**.
4. `pdn_project_analysis_report.md` for module mapping, prior audit findings, prioritization, and prior test evidence.

If these sources disagree, **record the discrepancy**; do not quietly force the implementation to match the thesis. A prior analysis report is evidence of a review, **not** a substitute for verifying the current code.

## 2. Repository layout and ownership

The paths below are relative to the reconstructed `spice_pdn_sim/` root.

| Path | Responsibilities |
|---|---|
| `pdn_tree_model/pdn_tree/` | `metal<T>`, `pdn_tree<T>` two-level spatial indexing; metal insertion, split, merge, erase, legalization, iteration |
| `pdn_tree_model/pdnrw/` | Parse `.pdn_block`, `.metal`, `.bump`, `.row_block`/`.pg_pattern`; generate M1 rails and cross-layer/stacked vias |
| `pdn_tree_model/gen_via/` | Legacy standalone row-block via/sampling generator |
| `pdn_tree_model/ir_pdn_mod/` | Import voltage and gradient maps, mark repair candidates, insert M6 segments, scale M7 widths, regenerate metal/via output |
| `pdn_tree_model/test/` | C++ GoogleTest tests; add new regression cases here or alongside an isolated offline test harness |
| `PDN_metal_1/` | Generate M1 cell-row resistor/current-source model and SPICE include files |
| `high_level_PDN/` | Generate M6/M7/MRDL resistor network, bumps, via connections, and SPICE include files |
| `ir_map_plot/` | HSPICE node extraction; voltage/drop/gradient/hotspot maps and before/after comparison (legacy Python 2) |
| `script/` | IC Compiler Tcl extraction, input split/merge scripts, `PDN.sp` HSPICE deck, site-specific `hspice.csh` |
| `row_block/`, `pdn_block/` | Example structured physical-design input files |
| `orig_sim.bash`, `orig_draw.bash` | Baseline modeling, simulation, postprocessing |
| `mod_sim.bash`, `mod_draw.bash` | Intended geometry repair, modified simulation, comparison |
| `run_all.bash`, `build.bash`, `clean.bash`, `compress_all.bash` | Experiment orchestration and housekeeping |
| `README.md`, `tree.txt` | Legacy operator guidance and historical directory/symlink inventory |
| `bin/`, `sim/` | **Generated/runtime** links/binaries and per-run workspaces; not equivalent to original source |

The archive includes sample files `row_block/row_block_v3_testcase_11.txt` and `pdn_block/pdn_block_v8_testcase_11.txt`. These are a **single testcase pair**, not the full five-region experimental corpus.

## 3. Safe source reconstruction and packaging

If the working tree has not yet been reconstructed:

1. **Preserve immutable originals** (`spice_pdn_sim.md`, thesis PDF, analysis report). Never edit the monolithic archive in place as part of extraction.
2. Create a clean staging directory, then parse **only** headings matching `^# File: spice_pdn_sim/` and the following fenced file contents. Preserve nested relative paths, hidden dotfiles, line endings where practical, and source bytes. Do **not** infer a file by splitting arbitrary `#` lines from source or data. Reject absolute paths and `..` path components.
3. Verify that the expected embedded-file count is **60**, check duplicate/conflicting paths, and compare the resulting inventory with `tree.txt`. Do not confuse the historical `tree.txt` count with the archive's file count (the tree inventory omits some ancillary files).
4. **Hash** the archive, reconstructed source files, and both large example inputs; store a deterministic extraction manifest under documentation or `packaging/` (a new location, not an original source path). For re-extraction, fail or request review rather than overwriting edited files.
5. Recreate `bin/` entry points **only after building**. Historical link targets in `tree.txt` point to binaries under `PDN_metal_1/`, `high_level_PDN/`, and `pdn_tree_model/build/`. Prefer relative symlinks or documented launcher scripts that work on the target platform.
6. Create `sim/` at runtime. Exclude temporary netlists, `.ic0` outputs, plots, compiled binaries, profiler files, logs, and downloaded test sources from a source-only package. If preserving example generated outputs, place them in an explicitly named, provenance-tagged fixtures/artifacts package.
7. Include or generate a top-level README explaining prerequisites, **offline build and smoke-test steps**, input schemas, expected outputs, known limitations, and how to enable an externally licensed HSPICE environment.
8. Use version-controlled, reproducible packaging (e.g. a deterministic source tarball with manifest). Never bundle licensed SAED PDK, Synopsys tooling, credentials, or site-specific configuration without explicit redistribution permission.

**Packaging acceptance:** the archive can be re-extracted from scratch; file inventory and hashes match; code can be built in a documented environment; tests run without requiring HSPICE; the source package contains no accidental generated run outputs or private EDA files.

## 4. Data contracts and scientific invariants

### Geometry

- Internal C++ coordinates are generally integers with extracted coordinates scaled by **1,000** (the supplied convention maps micrometers to nanometer-style integer units). Preserve conversions explicitly and test rounding and boundary behavior.
- A `metal<T>` carries rectangle bounds, layer, orientation, supply/ground net identity, and payload. Do not drop **net identity or payload** when splitting, merging, or reindexing.
- The `pdn_tree` structure uses `std::map<int, std::map<int, metal<T>>>`:
  - **Vertical:** first index = X; second = segment-start Y.
  - **Horizontal:** first index = Y; second = segment-start X.
- A via must correspond to a **genuine two-dimensional overlap** of eligible rectangles on adjacent/connectable layers, with compatible net identity and, when modeled, legal contact/enclosure. Bounding one coordinate alone is insufficient.
- Never merge different nets (`Power` versus `Ground`), or mismatched layers/orientations; maintain nonempty, sorted, valid geometry without invalidated iterators.
- Keep geometry validation separate from electrical model generation so connectivity can be tested independently.

### Electrical model

- The supplied deck `script/PDN.sp` has nominal supply **1.05 V**, parameters for M1/M6/M7/MRDL and via resistances, and enables `.OP` (DC operating-point analysis). Its `.TRAN` line is commented out. Do **not** claim transient IR-drop validation for this archive.
- HSPICE is **external**: generators write netlists; they do not perform a SPICE solve themselves.
- The generators also produce auxiliary includes such as `Bump_input.sp`, `VIA_connection.sp`, `VIA_connection_high.sp`, and `Cell_current.sp`. Treat them as **generated artifacts**, not inherently missing tracked source files.
- Keep **VDD and VSS** connectivity, bump boundary conditions, standard-cell current loads, layer resistance, and via count/resistance consistent when changing generated netlists.
- Guard against NaN/Inf, zero-length segments, invalid widths, duplicate node IDs, missing supplies, and unconnected loads.

### Optimization metrics

- Thesis experiment criteria: **3% maximum effective cell voltage drop** relative to nominal supply; **1.5% for each individual VDD/VSS drop**; maximum M7 scaling **2×** original width.
- Explicitly distinguish:
  1. **Percentage points of nominal voltage** (e.g. change in maximum effective drop),
  2. **Relative percent reduction** against the original local drop,
  3. **Relative percent increase** against original metal-layer utilization.
- `ir_pdn_mod` currently uses a `0.015` repair-marking threshold on an imported map whose script name suggests *effective* drop. That may conflict with a 3% effective-drop limit. **Investigate and document first**; do not silently switch thresholds.
- The thesis describes iterative optimization and a cost-calculation step; its published tables evaluate **one optimization pass**. Do not claim that the current workflow implements a complete iterative optimizer or routing-cost search.

## 5. Intended dataflow and current blockers

```text
IC layout + cell characterization
   -> Tcl extraction -> row-block and PDN-block text
   -> split/parse -> pdnrw -> corrected geometry + vias
   -> PDN_metal_1 + high_level_PDN -> SPICE include files
   -> HSPICE .OP -> PDN.ic0
   -> extract_nvX + ir_map_plot -> voltage maps / gradients / hotspots
   -> ir_pdn_mod -> modified M6/M7 geometry and regenerated vias
   -> regenerate SPICE -> HSPICE -> compare baseline and modified maps
```

**Do not assume this whole pipeline currently runs.** Known blockers:

- `run_all.bash` invokes `orig_sim.bash`; baseline plotting, modification, and modified plotting calls are commented out.
- `mod_sim.bash` has an **unconditional `exit 0`** after invoking `ir_pdn_mod`, before modified netlist generation and HSPICE.
- `orig_draw.bash` is configured to extract `Nv1`, whereas `mod_sim.bash` requires **both `Nv1` and `Nv7`** gradients.
- `ir_map_plot.py` and `csv_delta_historgram.py` use Python 2 constructs; verify port behavior before switching to Python 3.
- `script/hspice.csh` sources a machine-specific Synopsys environment path. Do not hard-code a replacement site path or assert HSPICE is available.

Restore the pipeline incrementally with **fail-fast checks** and explicit artifacts; avoid making unvalidated electrical results look authoritative.

## 6. Known issues to prioritize (audit baseline)

These were documented in `pdn_project_analysis_report.md`. Reproduce them against the current code before declaring fixes.

| ID | Priority | Location | Required repair/test |
|---|---|---|---|
| C1 | P0 | `pdn_tree_model/pdnrw/util.cpp::gen_two_layer_via()` and mirrored optimizer routine | Prevent vias between physically disjoint same-net metal rectangles; test true/false overlaps and boundaries |
| C2 | P0 | `pdn_tree_model/pdn_tree/pdn_tree_impl.hpp::merge()` | Never merge `Power` and `Ground`; test opposite-net adjacency, overlap, and containment |
| C3 | P0 | `pdn_tree_impl.hpp::split()` | Preserve original segment payload in both halves; test nontrivial payload values |
| S1 | P0 | `PDN_metal_1/PDN_metal_1.cpp` | Fix buffer-size mismatch (`char buff[1000]` versus `getline(..., 10000)`) |
| S2–S4 | P0/P1 | Large C++ generators, geometry containers | Fix non-strict sort comparators (`<=`), missing return paths, invalid generic ordering, unsafe `begin()/end()` dereferences |
| S5 | P1 | `ir_pdn_mod/util.cpp` | Guard sparse-map bounds, zero denominators, invalid iterators and modified geometry dimensions |
| S6–S8 | P1 | `mod_sim.bash`, `run_all.bash`, `orig_draw.bash`, `ir_map_plot/` | Re-enable the complete path and port visualization to Python 3 with tests |
| S9–S13 | P2 | Map interpolation, sampling, build, thresholds, physical legality | Validate numerical inputs, samples, build dependencies, threshold semantics, and post-modification design rules |

Prior review reported small **reproduction tests** with these observations:

```text
SPLIT_PAYLOADS 77 0
MERGE_DIFF_NET Power
PHYSICALLY_SEPARATED_VIA_GENERATED yes
```

Those outputs document the **pre-fix** faults; they must eventually become **negative regression tests** proving the bad behavior no longer occurs. Do not encode the incorrect outputs as desired behavior.

## 7. Build and test instructions

### Prerequisites

- GNU-compatible C++ compiler with **C++11** support; `make`, `cmake`, and Boost **program_options** for the CMake-based utilities.
- GoogleTest for the legacy unit tests. The current `pdn_tree_model/test/CMakeLists.txt.in` downloads GoogleTest from moving `master` during CMake configuration, which may fail offline and is **not reproducible**. Prefer a pinned/system/local test dependency, with documented selection.
- Python 2 for the unchanged plotting scripts, **or** an explicitly validated Python 3 port with pinned numerical/plotting dependencies.
- `bash`, `csh`, and a **separately installed/licensed** Synopsys HSPICE for full simulation. IC Compiler is needed only for live physical-design extraction; bundled testcase text can be used without it.

### Legacy build from reconstructed root

```bash
bash build.bash
```

This builds `PDN_metal_1`, `high_level_PDN`, and the `pdn_tree_model` CMake targets, but can fail in the legacy GoogleTest download stage. Check `tree.txt` and create `bin/` entry points after the executables exist. Do not describe this command as verified for every host.

### Lightweight checks without EDA tools

```bash
bash -n build.bash run_all.bash orig_sim.bash orig_draw.bash mod_sim.bash mod_draw.bash
# For each applicable C++ source / include path:
g++ -std=c++11 -fsyntax-only PDN_metal_1/PDN_metal_1.cpp
g++ -std=c++11 -fsyntax-only high_level_PDN/high_level_PDN.cpp
# Run only after porting the legacy Python scripts:
python3 -m py_compile ir_map_plot/ir_map_plot.py ir_map_plot/csv_delta_historgram.py
```

For all fixes add deterministic tests of:

- geometry insert/split/merge/delete, empty trees and iterator boundaries;
- via generation for true crossing, no crossing, adjacent-but-disjoint, differing net, and edge-touch cases;
- payload/net preservation and roundtrip parse/serialize;
- tiny hand-computable resistor networks, node IDs, supply/ground signs and unit conversion;
- map import and finite-difference gradients at zero, sparse and missing-data boundaries;
- script-level missing-file and dependency errors (must produce nonzero exit status).

Run AddressSanitizer and UndefinedBehaviorSanitizer builds for geometry and netlist modules where possible; do not treat `-fsyntax-only` as a behavioral test. If a complete HSPICE/SAED environment is unavailable, state **"not run — proprietary EDA dependency unavailable"** and validate independent components instead.

### Full workflow (only after blockers are fixed)

Baseline should be runnable from repository root with the supplied testcase pair after building and setting up `bin/`, `sim/` and HSPICE:

```bash
bash orig_sim.bash row_block/row_block_v3_testcase_11.txt pdn_block/pdn_block_v8_testcase_11.txt
```

The script uses `DATE` to create `sim/tmp-${DATE}/`. The exact generated names should be discovered and checked, not assumed. For plotting/modification, preserve the **same `DATE` and paired filenames across all stages**. `run_all.bash` also depends on the order of row/PDN file pairs; do not reorder or mix them.

## 8. Agent work protocol

Before changing code:

1. Identify whether the request concerns **archive packaging**, **geometry/electrical correctness**, **simulation restoration**, or **scientific reproduction**.
2. Read the affected implementation, its callers and output consumers; consult the thesis only when its research semantics matter.
3. Describe the **invariant**, original failure case, expected behavior, and smallest regression test.
4. Make narrowly scoped changes; avoid broad refactors of old C++ while debugging physics-sensitive behavior.
5. Keep a **change log** listing source paths changed, commands actually executed, outputs observed, remaining blockers, and any intentional changes to numerical assumptions.

When implementing:

- Preserve existing CLI flags, input formats and node naming unless a versioned migration is explicitly planned.
- Prefer adding input validation and isolated pure helpers over rewriting the entire research method.
- Do not hide failed commands with `|| true`, empty catch handlers, or unconditional `exit 0`.
- Separate generated artifact directories from source trees; use deterministic input/output naming and avoid overwriting baseline run outputs.
- Do not modify technology resistances, nominal voltage, 3%/1.5% limits, M7 2× cap, or physical dimensions without documenting the experiment/configuration change.
- Never commit EDA license files, credentials, machine-specific secrets, proprietary PDK libraries, or huge simulator outputs into a public source package.
- Do not add unverified numerical values or synthetic "successful simulation" plots to reports.

Every finished task should report:

```text
Changed:
- <paths and behavior>
Validated:
- <exact commands and observed results>
Not validated:
- <dependencies/tests unavailable and why>
Electrical/algorithmic impact:
- <preserved, changed intentionally, or unknown>
Next steps:
- <smallest remaining blocker>
```

## 9. Packaging and stabilization milestones

**Milestone 0 — Recoverable source:** preserve archive; unpack all expected embedded files; reproducible manifest; document licenses, tool dependencies, symlinks and artifact exclusions.

**Milestone 1 — Electrically safe geometry:** fix C1–C3 and memory/iterator/comparator hazards; pass geometry tests and sanitizer checks before running optimization.

**Milestone 2 — Reproducible independent tools:** compile generators offline, port plotting safely, create smoke-test inputs/expected structural outputs, add CI that needs no commercial EDA installation.

**Milestone 3 — End-to-end experimental runner:** fix orchestration and map contracts, preserve pre/post run artifacts, validate both `Nv1` and `Nv7` paths, and run HSPICE only on a licensed host.

**Milestone 4 — Research reproduction:** if the five-region original inputs and licensed toolchain are available, reproduce thesis tables with declared tolerances, region identity, metal utilization, worst-case and average voltage drops, and negative local effects.

**Milestone 5 — New research extensions:** iterative convergence, routing/DRC/timing/electromigration checks, congestion-aware cost, new process nodes, and dynamic IR drop are **future work**, not current validated features.

## 10. Interpretation of published results

The **2017 thesis**, not this archived snapshot, reports these five-region averages:

| Metric | M6 insertion | M7 width scaling | Combined |
|---|---:|---:|---:|
| Maximum effective voltage-drop change (percentage points of nominal supply) | −0.491 | −0.492 | −1.375 |
| Average relative hotspot voltage-drop reduction | 9.735% | 20.995% | 30.127% |
| Mean of maximum local hotspot reductions | 68.134% | 34.821% | 77.842% |
| Relative vertical metal utilization increase | 111.713% | 0% | 111.713% |
| Relative horizontal metal utilization increase | 0% | 48.808% | 48.808% |

**Important limitation:** after one combined pass, thesis Regions **3 and 4** remain above the **3%** maximum-effective-drop target. A local improvement, averaged improvement, and full constraint satisfaction are **not interchangeable**. Label these numbers **"thesis-reported, not independently reproduced"** until the complete setup has been validated.

## 11. Definition of done for a codebase-packaging task

A packaging/cleanup change is done only when another engineer or agent can:

- identify the original inputs and restore the expected source tree **without modifying archived evidence**;
- locate key components, know which files are generated, and follow documented relative paths;
- build/test noncommercial components with versioned dependencies and repeatable commands;
- see all remaining blockers prominently, including **false vias, cross-net merging, payload loss, interrupted modified run, Python 2 compatibility, and missing HSPICE setup** if still unresolved;
- understand exactly what has and has **not** been tested, and reproduce the reported test evidence;
- produce a clean source package without HSPICE artifacts, large temporary data, licensed libraries, or private files;
- distinguish **historical thesis results** from **new measurements** and preserve scientific provenance.

Keep this document synchronized when interfaces, dependencies, workflow state, or the issue baseline change. **A successful archive extraction is not the same as an electrically validated PDN simulator.**
