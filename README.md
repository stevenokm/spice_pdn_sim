# SPICE PDN simulation prototype

This repository is a legacy research prototype for **static** power-delivery
network (PDN) analysis and local IR-drop reduction. It converts extracted
row, cell-current, and PDN data into a resistive SPICE model, simulates a DC
operating point, generates voltage and gradient maps, and proposes M6/M7
geometry changes for a second simulation.

## Status

**The end-to-end flow and its physical results are not validated.** In a
local testcase-13 run on 2026-11-18 (`1794996066`), both baseline and modified
Xyce 7.10 DC solves completed, but modified Nv7 plotting failed. The script
then copied stale Nv1 output under Nv7 filenames and returned success despite
the failure. Do not use that run's modified Nv7 plots or maps.

Other findings from that run include opposite-net M7 rectangle overlaps in
the modified geometry, baseline VIA6 candidates without compatible
center-point crossings, and comparison joins that reported unsorted input.
The simulator also reported many single-terminal nodes. A successful solve
does not establish correct connectivity, VIA enclosure, physical-design-rule
compliance, or IR-drop improvement. Dynamic/transient IR drop is not
validated.

Experimental testcase-13 fixes for optimizer VIAs, duplicate M1 VIA
positions, and repeated upper-metal zero ties are provided in
`patches/testcase13/`. They are not a complete physical fix; in the working
tree used for the run the optimizer fix was an uncommitted change inside the
`pdn_tree_model` submodule. It is now included in submodule commit `38d9110`.
Check the actual source and submodule status before interpreting or
reproducing results.

## Setup and dependencies

Clone with the submodule, or initialize it in an existing checkout:

```bash
git clone --recurse-submodules https://github.com/stevenokm/spice_pdn_sim.git
# Existing checkout:
git submodule update --init --recursive
```

The legacy build requires a GNU-compatible C++11 compiler, `make`, CMake and
Boost `program_options`. `bash build.bash` sources `install_deps.sh`, which
runs `sudo apt install cmake libboost-all-dev`; review it before running.
The submodule's CMake test setup downloads GoogleTest v1.12.0 and requires
network access; the tag is not pinned to a commit hash.

The current plotting and conversion scripts use Python 3 with NumPy and
Matplotlib. A local environment can be prepared with:

```bash
python3 -m venv .venv
.venv/bin/python -m pip install -r requirements.txt
```

`script/xyce.sh` currently invokes `sudo docker run` with a locally available
`xyce:7.10` image. The included `Dockerfile` expects a separately obtained
Xyce 7.10 RPM in the build context; the RPM and simulator are not bundled as
tracked source. The runner uses the separate `script/PDN_xyce.sp` DC deck and
converts its ASCII RAW result to a restricted `.ic0`-like voltage format.
HSPICE and IC Compiler, used by legacy paths, require separate installations
and, where applicable, licenses.

### Building the Xyce Docker image

Download `Install_Xyce_Release7.10.0_Intel64_RHEL8_Serial-gcc_norad.rpm` from
the [Xyce executables page](https://xyce.sandia.gov/downloads/executables/) and
place it in the Docker build context. The RPM is not included in this
repository; the published XyceNF package contains its license terms. For
example, if it was downloaded to `~/Downloads`:

```bash
cp "$HOME/Downloads/Install_Xyce_Release7.10.0_Intel64_RHEL8_Serial-gcc_norad.rpm" .
export XYCE_RPM=Install_Xyce_Release7.10.0_Intel64_RHEL8_Serial-gcc_norad.rpm
docker build --platform linux/amd64 --build-arg XYCE_RPM="$XYCE_RPM" -t xyce:7.10 .
docker run --rm --platform linux/amd64 xyce:7.10 -v
```

`XYCE_RPM` is a Docker **build argument**, relative to the build context
(`.` above); exporting it alone does not override the Dockerfile's `ARG`.
Docker cannot copy a file outside that context. The RPM is x86-64, so other
host architectures need AMD64 emulation. To run an independent netlist:

```bash
docker run --rm --platform linux/amd64 --user "$(id -u):$(id -g)" \
  -v "$PWD:/work" xyce:7.10 circuit.sp
```

Make the netlist and its includes available in the mounted directory. The
image supplies Xyce, not a validated PDN workflow.

## Experimental workflow

1. Place suitable input files under `row_block/` and `pdn_block/`. These
   directories ignore local design data; only placeholders are tracked.
   The testcase-13 paths currently configured in `run_all.bash` are **not
   bundled in a clean clone**.
2. Build with `bash build.bash`, after reviewing its dependency installation
   and ensuring the submodule is initialized.
3. Configure `file_list` in `run_all.bash`, with the **row-block path first**
   and PDN-block path second:

   ```bash
   file_list=( \
     "row_block/row_block_a.txt pdn_block/pdn_block_a.txt" \
   )
   ```

4. Activate the Python environment or put its `bin/` on `PATH`, then run
   `bash run_all.bash`. The scripts use `sim/tmp-<timestamp>/` for a run
   workspace and place timestamped copies and plots under `sim/`.

The scripts currently do not reliably propagate failures or prevent stale
plot outputs from being copied. Inspect `run_<timestamp>.log`, both Xyce logs,
and the generated files; a zero shell exit status is **not** proof of success.
Do not overwrite existing run or reference artifacts.

## Validation and local notes

Run focused checks appropriate to a change, for example:

```bash
bash -n build.bash run_all.bash orig_sim.bash orig_draw.bash mod_sim.bash mod_draw.bash script/xyce.sh
.venv/bin/python -m unittest discover -s tests -p 'test_xyce_raw_to_ic0.py'
.venv/bin/python -m unittest discover -s tests -p 'test_ir_map_plot.py'
```

These checks are not a substitute for simulator, geometry, and electrical
validation. See `AGENTS.md` for the known issue baseline and working
practices. Intermediate agent-generated reports are local-only under the
ignored `AGENTS.d/` directory and may not be present in another checkout.
