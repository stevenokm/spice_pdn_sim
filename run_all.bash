#!/bin/bash

# config: target row block file & pdn block file pairs
# syntax "<row_block_file_path> <pdn_block_file_path>"
file_list=( \
  "row_block/row_block_v3_testcase13.txt pdn_block/pdn_block_v5_testcase13.txt" \
  )
#  "row_block/row_block_v3_testcase13.txt pdn_block/pdn_block_v4_testcase13.txt" \
#  "row_block/row_block_v3_testcase13.txt pdn_block/pdn_block_v5_testcase13.txt" \
#  "row_block/row_block_v3_testcase_11.txt pdn_block/pdn_block_v8_testcase_11.txt" \
#  "row_block/Routing/row_block_v3_testcase_11.txt pdn_block/Routing/pdn_block_v4_testcase_11.txt" \
#  "row_block/Routing/row_block_v3_testcase_12.txt pdn_block/Routing/pdn_block_v4_testcase_12.txt" \
#  "row_block/Routing/row_block_v3_testcase_13.txt pdn_block/Routing/pdn_block_v4_testcase_13.txt" \
#  "row_block/Routing/row_block_v3_testcase_14.txt pdn_block/Routing/pdn_block_v4_testcase_14.txt" \
#  "row_block/Routing/row_block_v3_testcase_15.txt pdn_block/Routing/pdn_block_v4_testcase_15.txt" \
#  "row_block/Routing/row_block_v3_testcase_16.txt pdn_block/Routing/pdn_block_v4_testcase_16.txt" \

extract_nv="Nv1 Nv7"

set -e
echo ${#file_list[@]}
for i in $(seq 0 `expr ${#file_list[@]} - 1`) ; do
  printf "%s %s\n" ${file_list[$i]}
  export DATE=$(date +%s)
  bash -x ./orig_sim.bash ${file_list[$i]} 2>&1 | tee -a run_${DATE}.log
  bash -x ./orig_draw.bash 2>&1 | tee -a run_${DATE}.log
  bash -x ./mod_sim.bash 2>&1 | tee -a run_${DATE}.log
  bash -x ./mod_draw.bash 2>&1 | tee -a run_${DATE}.log
done

