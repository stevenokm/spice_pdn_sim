# Agent guidance for `spice_pdn_sim`

## Project purpose and status

This repository is a legacy research prototype for static power-delivery-network (PDN) analysis and local IR-drop reduction. Its intended flow extracts layout and cell-current data, builds a resistive SPICE model, computes voltage-drop and gradient maps, proposes M6 insertion and/or M7 widening, then re-simulates and compares the modified design.

The end-to-end workflow is **not yet validated**. Geometry and electrical correctness, reproducible inputs and builds, simulator compatibility, and the complete baseline-to-modified flow all need work. Do not present thesis-reported results as newly reproduced measurements or describe dynamic/transient IR drop as validated.

The project direction is to replace Synopsys HSPICE with Xyce. Commit `31261e8c44fdb86df35b225f3ebc1c4f342c6866` changed the run scripts to invoke the Xyce runner and enabled `Nv1` and `Nv7` plotting; commit `462734b8e37a1281dd651251ef622d735b40df62` added a Docker image. A local testcase-13 run on 2026-11-18 (`1794996066`) completed baseline and modified Xyce 7.10 DC steps, but **did not complete correct postprocessing**: modified Nv7 plotting raised an `IndexError`, and the draw script copied stale Nv1 output under Nv7 names. The top-level command returned 0 despite the failure. The generated modified geometry also contained opposite-net M7 overlaps, and baseline VIA6 candidates failed a center-point compatibility screen. A solve is not evidence of physical or electrical correctness.

### Evidence and scope

- Use the checked-out implementation and its callers as the source of truth for current behavior. Recheck dated status notes when working on the affected code.
- The 2026-11-14 review inspected `spice_pdn_sim` at `4dd54cbd395a713e6646efd4479033f316d97ca6` and the `pdn_tree_model` submodule at `56218c8c5e3d062b3f5d00ae75ded371eaa9da8e`. The full referenced conversations, thesis, and original source archive were not available to that review; historical statements below are inherited from earlier project notes and should be checked against primary sources when used in research.
- Workflow updates in commit `31261e8c44fdb86df35b225f3ebc1c4f342c6866` were subsequently inspected against the scripts; this was a source review, not a simulator run.
- The later local `1794996066` run used existing executables, a Docker Xyce 7.10 image, and locally supplied testcase-13 inputs. The full run report is `AGENTS.d/TESTCASE13_FULL_RUN_1794996066_REPORT.md` when available. `AGENTS.d/` is ignored and local-only; do not assume its reports or the ignored run artifacts exist in a clean clone.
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
| `script/xyce_raw_to_ic0.py` | Python 3 converter for single-point DC ASCII RAW node voltages to `.ic0`-like text. |
| `ir_map_plot/` | Node extraction, voltage/drop/gradient maps, plots, and comparisons; the active plot and histogram scripts use Python 3 syntax, with `.py2.py` predecessors retained. |
| `orig_sim.bash`, `orig_draw.bash` | Baseline model generation, simulation, and postprocessing. |
| `mod_sim.bash`, `mod_draw.bash` | Intended modified-geometry simulation and comparison. |
| `run_all.bash`, `build.bash` | Experiment orchestration and build entry points. |
| `Dockerfile` | Rocky Linux 8.9 minimal Xyce 7.10.0 image built from a user-provided RPM; see the README for build and run instructions. |
| `row_block/`, `pdn_block/` | Input locations; the current checkout tracks placeholders, not the configured testcase files. |
| `bin/`, `sim/` | Tracked relative executable symlinks and generated per-run workspaces, respectively. |
| `patches/testcase13/` | Experimental patch files for optimizer VIAs, M1 VIA deduplication, and upper-metal zero ties. |
| `AGENTS.d/` | Ignored local-only intermediate agent reports; not part of a clean clone. |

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

### Known workflow blockers (reviewed 2026-11-26)

- `run_all.bash` calls all four baseline/modified stages, but pipes them through `tee` without `pipefail`; a failed upstream command can be masked.
- `orig_sim.bash` and `mod_sim.bash` currently invoke `script/xyce.sh` via `bash` with the separate `PDN_xyce.sp` deck; the previous HSPICE-deck and early-exit blockers are no longer present in these scripts. The runner currently depends on `sudo docker` and a local `xyce:7.10` image.
- Both draw scripts request `Nv1` and `Nv7`. Sparse modified Nv7 interpolation failed at `ir_map_plot.py:57` in run `1794996066`; `mod_draw.bash` continued and copied stale Nv1 outputs. Do not use that run's modified Nv7 maps or plots. The same scripts do not reliably stop on other failures, and their `join` inputs are not key-sorted.
- The histogram script uses Python 3 syntax and `sys.maxsize`, but initializes the hotspot maximum to zero, producing a false maximum for negative-only changes. Check empty hotspots, zero denominators, and hotspot coordinate alignment.
- `ir_map_plot.py` infers effective drop from adjacent sorted Y rows without checking electrical net/polarity. In the local run it paired near-supply Nv7 nodes and reported approximately 100% effective drop. Validate row pairing, supported interpolation, and map meanings before using them for optimization.
- In `ir_pdn_mod/main.cpp`, a successful M7 map open can reset the gradient-availability flag after an M1 open failure; validate both inputs together.
- The testcase paths configured in `run_all.bash` are not tracked in the current checkout. Obtain suitable data or create a small, shareable fixture; do not claim the old archive's sample pair is bundled here.
- `script/hspice.csh` sources a site-specific Synopsys environment. HSPICE and IC Compiler are external; do not assume a license or installation.
- Both active plotting scripts have been ported to Python 3 syntax, but the observed numerical, boundary, and failure-propagation defects remain.

## Xyce contract

- `script/PDN_xyce.sp` is a **separate top-level deck** derived from `PDN.sp`; do not generate a wrapper or rewritten deck for Xyce. Its includes resolve from the generated simulation working directory. The current local runner copies the deck there for Docker access.
- The Xyce deck retains the 1.05 V supply and DC `.OP` intent, and explicitly references `GND` to node `0`. Validate this reference, generated HSPICE-style expressions, and electrical equivalence with a real simulator and hand-checkable circuits.
- `Dockerfile` uses `rockylinux:8.9-minimal` and installs an x86-64 Xyce 7.10.0 RPM supplied through the `XYCE_RPM` build argument. The RPM path is relative to the build context; `*.rpm` files are ignored by Git. The image's entry point is Xyce and its working directory is `/work`.
- `script/xyce.sh OUTPUT_PREFIX DECK_PATH` requests ASCII RAW output and invokes `script/xyce_raw_to_ic0.py`. The converter accepts only a real, single-point DC operating-point RAW result and writes voltage node names with an uppercase first character and lowercase remainder in an `.ic0`-like subset, excluding sweep and branch-current variables. This is not a general RAW or HSPICE `.ic0` converter. Validate node coverage and numerical equivalence.
- Node names such as `Nv1_...` match the casing expected by `extract_nvX.bash`, `orig_draw.bash`, `mod_draw.bash`, and `ir_map_plot.py`; validate the complete map pipeline before claiming it works. The DC deck must not include incompatible transient measurement directives.
- From a populated `sim/tmp-<DATE>/PDN` directory, a manual invocation of the separate Xyce deck is `bash ../../../script/xyce.sh PDN ../../../script/PDN_xyce.sp`. Required generated includes must already exist in that directory. The current runner copies the deck into the work directory for Docker; use a fresh workspace and recheck invocation and dependencies.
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

Experimental testcase-13 patches change the optimizer's row and cross-layer
VIA generation, deduplicate M1 row VIA positions, and suppress repeated exact
upper-metal zero ties. See `patches/testcase13/` and, if locally available,
`AGENTS.d/TESTCASE13_PATCH_REGRESSION_REPORT.md`. The optimizer change was
uncommitted in the submodule working tree at the time of the reviewed run; it
is included in submodule commit `38d9110`. The VIA changes use inclusive
center-point coverage without enclosure and have not fixed the mirrored
`pdnrw` routine. Do not treat them as validated physical design rules.

| Finding | Location and evidence | Desired validation |
|---|---|---|
| False via | `pdnrw/util.cpp::gen_two_layer_via()` can emit a via for physically disjoint same-net rectangles. In run `1794996066`, 34 of 316 unique baseline VIA6 coordinates lacked a same-net center-point crossing; the optimizer path has an experimental, enclosure-free filter. | True crossing, disjoint in either dimension, different net, edge-touch and enclosure cases. |
| Opposite-net M7 overlap and scaling | The modified testcase-13 output had 154 positive-area Power/Ground M7 rectangle pairs. GDB observed repeated scaling of one segment to 2.088× nominal width, above the configured 2.0 ratio. Pair counts depend on segmentation; the 2026-11-18 historical result is not a validated oracle. | Enforce spacing and net exclusion, bound scaling and test geometry before circuit generation. |
| Cross-net merge | `pdn_tree_impl.hpp::merge()` accepted adjacent `Power` and `Ground` segments in a synthetic check. | Reject incompatible nets, layers and orientations; cover adjacency, overlap and containment. |
| Lost split payload | `pdn_tree_impl.hpp::split()` produced payloads `77` and `0` when splitting a segment carrying `77`. | Preserve payload and net identity in both halves. |
| Buffer overflow risk | Both `PDN_metal_1.cpp` and `high_level_PDN.cpp` pass a 1,000-byte buffer to `getline` with a 10,000-byte bound. | Bound reads by actual storage and test long/malformed lines. |
| Container and numerical hazards | Earlier review flagged non-strict comparators, missing return paths, iterator/bounds problems, sparse-map and zero-denominator cases. | Reproduce each relevant case and test with sanitizers where practical. |

Keep geometry validation independent of circuit generation where possible. Do not infer electrical correctness from a successful compile or a SPICE parser accepting a deck.

## Build and validation

Prerequisites for the legacy build include a GNU-compatible C++11 compiler, `make`, CMake, and Boost `program_options`. The CMake test configuration downloads GoogleTest v1.12.0 during configuration and requires network access; the tag is not pinned to a commit hash. `build.bash` sources `install_deps.sh`, which invokes `sudo apt install`; inspect it before running. The current Xyce runner requires Docker, sudo access, and a locally available `xyce:7.10` image; HSPICE and IC Compiler are external. The active plot, histogram, and converter scripts use Python 3; plots require compatible NumPy/Matplotlib.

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
python3 -m unittest discover -s tests -p 'test_xyce_raw_to_ic0.py'
python3 -m unittest discover -s tests -p 'test_ir_map_plot.py'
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
- Keep unfinished/intermediate agent-generated reports in ignored `AGENTS.d/`; they are local-only and must not be required for a clean clone. Summarize durable, verified project status in tracked documentation, and do not overwrite existing reports.
- For each change, report what changed, checks actually run and their results, relevant numerical/electrical impact, and material validation limits. Keep this file synchronized when the workflow, dependencies, or verified issue baseline changes.
