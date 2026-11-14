#!/bin/bash

#DATE=${DATE:-$(date +%s)}
if [ -z ${DATE} ]; then
  echo "Please specified DATE variable"
  exit -1
fi

sim_dir=./sim
work_dir=${sim_dir}/tmp-${DATE}
bin_dir=./bin
script_dir=./script
ir_plot_dir=./ir_map_plot
spice_prefix="PDN"
spice_folder=${spice_prefix}
extract_nv="Nv1 Nv7"
# extract_nv="Nv1"
join_csv='join -t ,'

filename1=$(basename "$1")
extension1="${filename1##*.}"
filename1="${filename1%.*}"
filename2=$(basename "$2")
extension2="${filename2##*.}"
filename2="${filename2%.*}"

if [ ! -d ${work_dir} ]; then
  echo "${work_dir} is not exist. Please specify right DATE variable"
  exit -1
fi

cd ${work_dir}

../../${ir_plot_dir}/extract_nvX.bash ${spice_folder}/${spice_folder}.ic0

for nv in ${extract_nv}; do
  python ../../${ir_plot_dir}/ir_map_plot.py ${spice_prefix}_${nv}.ic0
  cp voltage.txt voltage_${nv}_${DATE}.map
  cp voltage_hotspot.txt voltage_hotspot_${nv}_${DATE}.map
  cp eff_voltage.txt eff_voltage_${nv}_${DATE}.map
  cp voltage_nom_abs.png ../voltage_nom_abs_${nv}_${DATE}.png
  cp voltage_nom_abs_odd.png ../voltage_nom_abs_odd_${nv}_${DATE}.png
  cp voltage_nom_abs_even.png ../voltage_nom_abs_even_${nv}_${DATE}.png
  cp voltage_nom_abs.txt voltage_nom_abs_${nv}_${DATE}.map
  cp eff_voltage_nom_abs.png ../eff_voltage_nom_abs_${nv}_${DATE}.png
  cp eff_voltage_nom_abs.txt eff_voltage_nom_abs_${nv}_${DATE}.map
  cp voltage_nom_gradient.png ../voltage_nom_gradient_${nv}_${DATE}.png
  cp voltage_nom_gradient_odd.png ../voltage_nom_gradient_odd_${nv}_${DATE}.png
  cp voltage_nom_gradient_even.png ../voltage_nom_gradient_even_${nv}_${DATE}.png
  cp voltage_nom_gradient_x.txt voltage_nom_gradient_x_${nv}_${DATE}.map
done

# original design sim end
cd ${OLDPWD}
