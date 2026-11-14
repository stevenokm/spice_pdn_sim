# pdn block & row block spice simulate environment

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
