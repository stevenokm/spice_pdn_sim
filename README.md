# pdn block & row block spice simulate environment

## Xyce 7.10 Docker image

Download `Install_Xyce_Release7.10.0_Intel64_RHEL8_Serial-gcc_norad.rpm` from the [Xyce executables page](https://xyce.sandia.gov/downloads/executables/) and place it in the Docker build context. The RPM is not included in this repository; the published package identifies itself as XyceNF and contains its license terms.

For example, if the RPM was downloaded to `~/Downloads`, copy it into the repository root before building:

```bash
cp "$HOME/Downloads/Install_Xyce_Release7.10.0_Intel64_RHEL8_Serial-gcc_norad.rpm" .
```

Then, from the repository root:

```bash
export XYCE_RPM=Install_Xyce_Release7.10.0_Intel64_RHEL8_Serial-gcc_norad.rpm
docker build --platform linux/amd64 --build-arg XYCE_RPM="$XYCE_RPM" -t xyce:7.10 .
docker run --rm --platform linux/amd64 xyce:7.10 -v
```

`XYCE_RPM` is a **build argument** and its value is relative to the build context (`.` above). If the Dockerfile reports that the RPM was not found, check the filename and location, and pass the relative path using `--build-arg`; exporting a variable alone does not override the Dockerfile's `ARG`. Docker cannot copy a file outside the build context. The image installs the x86-64 RPM, so other host architectures need AMD64 emulation.

To run a netlist with its output written to the current directory:

```bash
docker run --rm --platform linux/amd64 --user "$(id -u):$(id -g)" \
  -v "$PWD:/work" xyce:7.10 circuit.sp
```

Make the netlist and its included files accessible in the mounted directory. The image supplies Xyce, not the complete PDN workflow. The user reported successfully building and running the image; the PDN wrapper and full workflow still need validation.

In the current `script/xyce.sh`, the Docker command is stored as a single string but checked and invoked as one executable; it fails its `command -v` check. Its working-directory-only mount also does not expose the existing `../../../script/PDN.sp` path inside the container. The runner is not executable in Git, the simulation scripts still select the HSPICE deck, and `mod_sim.bash` exits before its modified simulation. Resolve these integration issues before relying on `run_all.bash` for an end-to-end Xyce run.

## Project setup

The `pdn_tree_model` repository is included as a Git submodule at
`pdn_tree_model/`. Clone this repository with its submodule:

```bash
git clone --recurse-submodules https://github.com/stevenokm/spice_pdn_sim.git
```

For an existing clone, initialize it before building:

```bash
git submodule update --init --recursive
```

1. build executable files with running `build.bash` script

2. configure `run_all.bash` script to specify target pdn block file & row block file pairs with following syntax:

``` bash
# config: target row block file & pdn block file pairs
# syntax "<row_block_file_path> <pdn_block_file_path>"
file_list=( \
  "row_block/row_block_a.txt pdn_block/pdn_block_a.txt" \
  "row_block/row_block_b.txt pdn_block/pdn_block_b.txt" \
# .............. 
  )
```

the sequence of target pdn block file & row block file pairs is VERRRRRY IMPROTENT.

3. run the `run_all.bash` script, the modifed results will located in `sim` folder and simulation results will in `sim/tmp-<time in unix second>` folder.

# pdn block & row block files location

please put your row block files & pdn block files in $spice_pdn_sim_root/row_block & $spice_pdn_sim_root/pdn_block respectively.
