#!/bin/bash

DATE=${DATE:-$(date +%s)}
sim_dir=./sim
work_dir=${sim_dir}/tmp-${DATE}
bin_dir=./bin
script_dir=./script
ir_plot_dir=./ir_map_plot
spice_prefix="PDN"
extract_nv="Nv1 Nv7"

cd ${work_dir}

set -e

for nv in ${extract_nv}; do
  bzip2 -f voltage_nom_abs_${nv}_${DATE}.map
  bzip2 -f voltage_nom_abs_mod_${nv}_${DATE}.map
  bzip2 -f eff_voltage_nom_abs_${nv}_${DATE}.map
  bzip2 -f eff_voltage_nom_abs_mod_${nv}_${DATE}.map
  bzip2 -f voltage_nom_gradient_x_${nv}_${DATE}.map
  bzip2 -f voltage_nom_gradient_x_mod_${nv}_${DATE}.map
done

cd ${OLDPWD}

