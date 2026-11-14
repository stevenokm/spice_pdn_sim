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
spice_folder=${spice_prefix}_mod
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
  python ../../${ir_plot_dir}/ir_map_plot.py \
    ${spice_prefix}_mod_${nv}.ic0 \
    voltage_hotspot_${nv}_${DATE}.map
  cp voltage.txt voltage_mod_${nv}_${DATE}.map
  cp eff_voltage.txt eff_voltage_mod_${nv}_${DATE}.map
  cp voltage_nom_abs.png ../voltage_nom_abs_mod_${nv}_${DATE}.png
  cp voltage_nom_abs_odd.png ../voltage_nom_abs_mod_odd_${nv}_${DATE}.png
  cp voltage_nom_abs_even.png ../voltage_nom_abs_mod_even_${nv}_${DATE}.png
  cp voltage_nom_abs.txt voltage_nom_abs_mod_${nv}_${DATE}.map
  cp eff_voltage_nom_abs.png ../eff_voltage_nom_abs_mod_${nv}_${DATE}.png
  cp eff_voltage_nom_abs.txt eff_voltage_nom_abs_mod_${nv}_${DATE}.map
  cp voltage_nom_gradient.png ../voltage_nom_gradient_mod_${nv}_${DATE}.png
  cp voltage_nom_gradient_odd.png ../voltage_nom_gradient_mod_odd_${nv}_${DATE}.png
  cp voltage_nom_gradient_even.png ../voltage_nom_gradient_mod_even_${nv}_${DATE}.png
  cp voltage_nom_gradient_x.txt voltage_nom_gradient_x_mod_${nv}_${DATE}.map
done
nv='Nv1'
${join_csv} voltage_nom_abs_${nv}_${DATE}.map voltage_nom_abs_mod_${nv}_${DATE}.map | sed 's/_/,/g' > voltage_nom_abs_${nv}_${DATE}.join.csv
python ../../${ir_plot_dir}/csv_delta_historgram.py \
  voltage_nom_abs_${nv}_${DATE}.join.csv \
  voltage_hotspot_${nv}_${DATE}.map
cp data_cmp.png ../voltage_data_cmp_${DATE}.png
cp data_diff.png ../voltage_data_diff_${DATE}.png
cp data_diff_ratio.png ../voltage_data_diff_ratio_${DATE}.png

${join_csv} eff_voltage_nom_abs_${nv}_${DATE}.map eff_voltage_nom_abs_mod_${nv}_${DATE}.map | sed 's/_/,/g' > eff_voltage_nom_abs_${nv}_${DATE}.join.csv
python ../../${ir_plot_dir}/csv_delta_historgram.py \
  eff_voltage_nom_abs_${nv}_${DATE}.join.csv \
  voltage_hotspot_${nv}_${DATE}.map
cp data_cmp.png ../eff_voltage_data_cmp_${DATE}.png
cp data_diff.png ../eff_voltage_data_diff_${DATE}.png
cp data_diff_ratio.png ../eff_voltage_data_diff_ratio_${DATE}.png

# modify & modified design sim end
cd ${OLDPWD}
