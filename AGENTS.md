# Agent guidance for `spice_pdn_sim`

## Project purpose and status

This repository is a legacy research prototype for static power-delivery-network (PDN) analysis and local IR-drop reduction. Its intended flow extracts layout and cell-current data, builds a resistive SPICE model, computes voltage-drop and gradient maps, proposes M6 insertion and/or M7 widening, then re-simulates and compares the modified design.

The end-to-end workflow is **not yet validated**. Geometry and electrical correctness, reproducible inputs and builds, simulator compatibility, and the complete baseline-to-modified flow all need work. Do not present thesis-reported results as newly reproduced measurements or describe dynamic/transient IR drop as validated.

The project direction is to replace Synopsys HSPICE with Xyce. Commit `31261e8c44fdb86df35b225f3ebc1c4f342c6866` changed the run scripts to invoke the Xyce runner and enabled both `Nv1` and `Nv7` plotting. Commit `462734b8e37a1281dd651251ef622d735b40df62` added a Docker image and changed the runner toward Docker. The user reports successfully building and running the Xyce image; the wrapper and end-to-end PDN integration still have the blockers below.

### Evidence and scope

- Use the checked-out implementation and its callers as the source of truth for current behavior. Recheck dated status notes when working on the affected code.
- The 2026-11-14 review inspected `spice_pdn_sim` at `4dd54cbd395a713e6646efd4479033f316d97ca6` and the `pdn_tree_model` submodule at `56218c8c5e3d062b3f5d00ae75ded371eaa9da8e`. The full referenced conversations, thesis, and original source archive were not available to that review; historical statements below are inherited from earlier project notes and should be checked against primary sources when used in research.
- Workflow updates in commit `31261e8c44fdb86df35b225f3ebc1c4f342c6866` were subsequently inspected against the scripts; this was a source review, not a simulator run.
- The Docker image was previously smoke-tested with XyceNF 7.10.0 and a small DC circuit using a temporary certificate for the testing environment's network proxy. The user subsequently reported a successful image build and run. Neither establishes that the PDN wrapper or optimization workflow works end to end.
- The historical thesis, when available, is Yi-Wen Hung, *Strategies for Power Delivery Network Optimization*, Yuan Ze University, July 2017. The thesis describes research intent; it is not proof that this checkout reproduces its results.
- The previous notes refer to `spice_pdn_sim.md`, `MS_thesis.md.pdf`, and `pdn_project_analysis_report.md`. They are not part of the current checkout. Do not assume historical archive examples are tracked here.

## Repository layout

| Path | Role |
|---|---|
| `pdn_tree_model/` | Git submodule for the separate `stevenokm/pdn_tree_model` repository; the parent records a specific commit. |
| `pdn_tree_model/pdn_tree/` | `metal<T>` and two-level `pdn_tree<T>` geometry model, indexing, split, merge, and iteration. |
| `pdn_tree_model/pdnrw/` | Parse/rewrite PDN and row-related data and generate vias. |
| `pdn_tree_model/gen_via/` | Legacy standalone row-block via generator. |
| `pdn_tree_model/ir_pdn_mod/` | Import drop/gradient maps, modify M6/M7 geometry, and regenerate vias. |
| `pdn_tree_model/test/` | GoogleTest-based tree-model tests. |
| `PDN_metal_1/` | Generate the M1 cell-row resistor and current-source model. |
| `high_level_PDN/` | Generate upper-layer metal, bump, and via connection models. |
| `script/*.icc.tcl` | IC Compiler extraction and annotation scripts. |
| `script/PDN.sp`, `script/hspice.csh` | Original HSPICE-oriented DC deck and site-specific runner. |
| `script/PDN_xyce.sp`, `script/xyce.sh` | Separate Xyce DC deck and runner. |
| `script/xyce_raw_to_ic0.py` | Independent Python 3 converter for the supported ASCII RAW-to-legacy-`.ic0` subset. |
| `ir_map_plot/` | Node extraction, voltage/drop/gradient maps, plots, and comparisons; the plotting scripts currently use Python 2 syntax. |
| `orig_sim.bash`, `orig_draw.bash` | Baseline model generation, simulation, and postprocessing. |
| `mod_sim.bash`, `mod_draw.bash` | Intended modified-geometry simulation and comparison. |
| `run_all.bash`, `build.bash` | Experiment orchestration and build entry points. |
| `Dockerfile` | Rocky Linux 8.9 minimal Xyce 7.10.0 image built from a user-provided RPM; see the README for build and run instructions. |
| `row_block/`, `pdn_block/` | Input locations; the current checkout tracks placeholders, not the configured testcase files. |
| `bin/`, `sim/` | Tracked relative executable symlinks and generated per-run workspaces, respectively. |

Clone with `git clone --recurse-submodules https://github.com/stevenokm/spice_pdn_sim.git`, or run `git submodule update --init --recursive` in an existing clone. A submodule is a separate repository, not copied source: when a task changes it, preserve its history and make its commit available in the submodule remote before publishing a parent commit that points to it. Do not silently replace it with a directory or switch its pinned revision.

## Intended dataflow

```text
IC layout + cell-current data
  -> Tcl extraction -> row-block and PDN-block text
  -> split/parse -> pdnrw -> rewritten geometry and vias
  -> PDN_metal_1 + high_level_PDN -> generated SPICE includes
  -> DC operating-point simulation -> node voltages
  -> extract_nvX + ir_map_plot -> drop, hotspot and gradient maps
  -> ir_pdn_mod -> modified M6/M7 geometry and regenerated vias
  -> regenerate SPICE -> simulate modified design -> compare results
```

This is the intended flow, not a claim that the current scripts complete it. Keep the same input pair and `DATE` across stages; the scripts use `sim/tmp-${DATE}/` as a per-run workspace. Generated files such as `Bump_input.sp`, `VIA_connection.sp`, `VIA_connection_high.sp`, `spice_models.sp`, and `Cell_current.sp` are run artifacts, not missing source files.

### Known workflow blockers (reviewed 2026-11-15)

- `run_all.bash` calls all four baseline/modified stages, but pipes them through `tee` without `pipefail`; a failed upstream command can be masked.
- `script/xyce.sh` stores the entire `docker run ...` invocation as one string, then passes it as a single command name to `command -v` and to execution. A check against commit `462734b` failed with exit 127 before simulation. The error's `XYCE_BIN` suggestion is stale: the script no longer reads that variable.
- The Docker command mounts only the current simulation directory at `/work`. The existing `../../../script/PDN.sp` deck path refers outside that mount and is not available inside the container. Plan container-visible deck and include paths when repairing the runner.
- `orig_sim.bash` calls `script/xyce.sh` directly, and the later simulation section of `mod_sim.bash` does likewise; the old HSPICE calls are commented out. Both pass `script/PDN.sp`, the HSPICE deck, rather than `script/PDN_xyce.sp`. The runner is tracked without execute permission, so direct invocation also fails in a normal checkout until the mode or invocation is corrected.
- `mod_sim.bash` still exits unconditionally after `ir_pdn_mod`, before its modified-netlist generation and Xyce invocation. Its later Xyce call is therefore currently unreachable.
- Both `orig_draw.bash` and `mod_draw.bash` now request `Nv1` and `Nv7`, matching the two gradient names consumed by `mod_sim.bash`; verify actual generation and compatibility of both maps. In `ir_pdn_mod/main.cpp`, a successful M7 map open can reset the gradient-availability flag after an M1 open failure; validate both inputs together.
- The testcase paths configured in `run_all.bash` are not tracked in the current checkout. Obtain suitable data or create a small, shareable fixture; do not claim the old archive's sample pair is bundled here.
- `script/hspice.csh` sources a site-specific Synopsys environment. HSPICE and IC Compiler are external; do not assume a license or installation.
- `ir_map_plot.py` and `csv_delta_historgram.py` use Python 2 syntax. A Python 3 port needs validated behavior and numerical/plotting dependencies.

## Xyce contract

- `script/PDN_xyce.sp` is a **separate top-level deck** derived from `PDN.sp`; do not generate a wrapper or rewritten temporary deck for Xyce. Its includes resolve from the generated simulation working directory.
- The Xyce deck retains the 1.05 V supply and DC `.OP` intent, and explicitly references `GND` to node `0`. Validate this reference, generated HSPICE-style expressions, and electrical equivalence with a real simulator and hand-checkable circuits.
- `Dockerfile` uses `rockylinux:8.9-minimal` and installs an x86-64 Xyce 7.10.0 RPM supplied through the `XYCE_RPM` build argument. The RPM path is relative to the build context; `*.rpm` files are ignored by Git. The image's entry point is Xyce and its working directory is `/work`.
- `script/xyce.sh OUTPUT_PREFIX DECK_PATH` is intended to run the `xyce:7.10` Docker image with HSPICE compatibility options and request ASCII RAW output, but the command-string bug prevents execution. It also requires host Python 3 to call the separate `script/xyce_raw_to_ic0.py` converter. That converter handles a restricted real, single-point operating-point result and selected `NvX_<x>_<y>` voltages, not general RAW or HSPICE `.ic0` files.
- The runner is tracked without its executable bit, while both simulation scripts invoke it directly and pass `PDN.sp`. Align the command representation, container mounts, permissions and deck path as part of completing integration; the modified-design call is additionally blocked by the early exit. Required generated includes must be accessible from the container's simulation working directory.
- Verify real Xyce command-line behavior and output format, node coverage, `.ic0` extraction, and downstream maps. A synthetic RAW fixture alone is not a successful Xyce simulation. Compare with analytical results and, when available, an HSPICE reference.

## Geometry, electrical, and scientific invariants

- The C++ model generally scales extracted micrometer coordinates by 1,000 to integer nanometer-style units. Preserve units and test rounding, boundaries, and conversion when changing geometry or formats.
- `metal<T>` carries rectangle bounds, layer, orientation, net identity, and payload. Preserve the relevant net and payload during split, merge, reindexing, and serialization.
- `pdn_tree` uses nested maps. Vertical layers are indexed by X then segment-start Y; horizontal layers by Y then segment-start X. Check the implementation's centerline conventions when modifying indexes.
- Generate vias only for genuine two-dimensional overlap between compatible, connectable nets and layers, with any modeled enclosure rules respected. Never merge power and ground or incompatible layers/orientations.
- Preserve VDD/VSS connectivity, bump boundary conditions, cell current loads, layer/via resistance, and consistent node names. Detect invalid dimensions, unconnected loads, nonfinite values, and missing supplies or maps. A geometry change may alter electrical results even if a netlist parses.
- `script/PDN.sp` uses a 1.05 V nominal supply and DC `.OP`; `.TRAN` is commented out. External simulators solve the generated circuit; the C++ generators do not themselves perform a SPICE solve.
- The plotting code infers effective voltage from neighboring rows and interpolates sparse data. Validate row pairing, sampling, interpolation, units, and boundary behavior before treating the output as per-cell truth.
- Distinguish percentage points of nominal supply, relative voltage-drop reduction, and relative metal-utilization increase. `ir_pdn_mod` uses a `0.015` marking threshold while its imported map name suggests effective drop; investigate its meaning against the historical 3% effective-drop criterion before changing it. The code also defines an M7 maximum scaling ratio of 2.0. Document intentional changes to physical constants and numerical assumptions.

## Correctness and safety baseline

Recheck these findings when working on affected code; do not treat the incorrect behavior as expected behavior:

| Finding | Location and evidence | Desired validation |
|---|---|---|
| False via | `pdnrw/util.cpp::gen_two_layer_via()` and the mirrored optimizer routine can emit a via for physically disjoint same-net rectangles. Reproduced with synthetic segments in the 2026-11-14 review. | True crossing, disjoint in either dimension, different net, edge-touch and enclosure cases. |
| Cross-net merge | `pdn_tree_impl.hpp::merge()` accepted adjacent `Power` and `Ground` segments in a synthetic check. | Reject incompatible nets, layers and orientations; cover adjacency, overlap and containment. |
| Lost split payload | `pdn_tree_impl.hpp::split()` produced payloads `77` and `0` when splitting a segment carrying `77`. | Preserve payload and net identity in both halves. |
| Buffer overflow risk | Both `PDN_metal_1.cpp` and `high_level_PDN.cpp` pass a 1,000-byte buffer to `getline` with a 10,000-byte bound. | Bound reads by actual storage and test long/malformed lines. |
| Container and numerical hazards | Earlier review flagged non-strict comparators, missing return paths, iterator/bounds problems, sparse-map and zero-denominator cases. | Reproduce each relevant case and test with sanitizers where practical. |

Keep geometry validation independent of circuit generation where possible. Do not infer electrical correctness from a successful compile or a SPICE parser accepting a deck.

## Build and validation

Prerequisites for the legacy build include a GNU-compatible C++11 compiler, `make`, CMake, and Boost `program_options`. The CMake test configuration downloads GoogleTest from its moving `master` branch during configuration, so it requires network access and is not reproducible as pinned. Xyce or a separately installed/licensed HSPICE is needed for actual simulation; IC Compiler is needed for live extraction. Python 2 plus compatible NumPy/Matplotlib is needed for the unchanged plot scripts, while the converter uses Python 3.

After initializing the submodule, the legacy build entry point is:

```bash
bash build.bash
```

It builds the two generators and configures/builds the submodule utilities; availability and compatibility of its dependencies must be checked on the host. `bin/` contains relative symlinks to expected build outputs. The tracked testcase placeholders are not usable input data.

Useful lightweight checks from the repository root include:

```bash
bash -n build.bash run_all.bash orig_sim.bash orig_draw.bash mod_sim.bash mod_draw.bash script/xyce.sh
g++ -std=c++11 -fsyntax-only PDN_metal_1/PDN_metal_1.cpp
g++ -std=c++11 -fsyntax-only high_level_PDN/high_level_PDN.cpp
python3 -c 'import ast, pathlib; ast.parse(pathlib.Path("script/xyce_raw_to_ic0.py").read_text())'
```

Choose tests appropriate to the change. For geometry or electrical changes, add focused deterministic regressions, including malformed and boundary inputs, net/payload preservation, and small hand-computable resistor networks; run AddressSanitizer/UndefinedBehaviorSanitizer where practical. For the Xyce path, test converter failure modes and real simulator output separately. For script changes, test missing inputs and exit-status propagation. State clearly which full builds, simulators, or physical-design tools were unavailable. Do not report syntax checks as behavioral or end-to-end validation.

## Historical research results

Earlier project notes attribute the following five-region averages to the 2017 thesis. They have **not** been independently verified in the current checkout. The available project summary describes five regions of one OpenCores `double_fpu` design, SAED 32 nm, HSPICE, and one optimization pass.

| Metric | M6 insertion | M7 width scaling | Combined |
|---|---:|---:|---:|
| Change in maximum effective drop, percentage points of nominal supply | -0.491 | -0.492 | -1.375 |
| Average relative hotspot drop reduction | 9.735% | 20.995% | 30.127% |
| Mean of maximum local hotspot reductions | 68.134% | 34.821% | 77.842% |
| Relative vertical metal utilization increase | 111.713% | 0% | 111.713% |
| Relative horizontal metal utilization increase | 0% | 48.808% | 48.808% |

The old notes state that regions 3 and 4 remained above a 3% maximum-effective-drop target after the combined pass. A mean hotspot reduction or maximum local reduction is not the reduction in the design-wide worst case. Verify definitions and primary sources before quoting numerical results; label them thesis-reported rather than reproduced.

## Working practices

- Inspect affected implementations, callers, inputs, and output consumers before editing. Keep changes scoped to the requested task; avoid silently changing research assumptions or interfaces.
- Preserve baseline and modified artifacts separately. Do not hide errors with unconditional success, silently reuse stale outputs, or fabricate successful simulation results.
- Avoid committing credentials, EDA license files, proprietary libraries, private design data, or large generated simulation outputs.
- For each change, report what changed, checks actually run and their results, relevant numerical/electrical impact, and material validation limits. Keep this file synchronized when the workflow, dependencies, or verified issue baseline changes.
