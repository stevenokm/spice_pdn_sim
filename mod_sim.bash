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
join_csv='join -t ,'
file_list='file_list.txt'

if [ ! -d ${work_dir} ]; then
  echo "${work_dir} is not exist. Please specify right DATE variable"
  exit -1
fi

cd ${work_dir}

if [ -f ${file_list} ]; then
  filename1=`head -n 1 ${file_list}`
  filename2=`tail -n 1 ${file_list}`
elif [ ! -z ${1} ] && [ ! -z ${2} ]; then
  filename1=$(basename "$1")
  filename2=$(basename "$2")
else
  echo "${file_list} file is missed. Please specified input files"
  exit -1
fi

extension1="${filename1##*.}"
filename1="${filename1%.*}"
extension2="${filename2##*.}"
filename2="${filename2%.*}"

if [ ! -f ${file_list} ]; then
  printf "%s\n%s" ${filename1}.${extension1} ${filename2}.${extension2} > file_list.txt
fi

# modify & modified design sim start
m1=`echo ${extract_nv} | awk '{print $1}'`
m7=`echo ${extract_nv} | awk '{print $2}'`

set -e
../../${bin_dir}/ir_pdn_mod \
    --row_block_header ${filename1}_header.${extension1} \
    --pdn_block ${filename2}_pdnrw.${extension2} \
    --row_block_via_output ${filename1}_via_mod.${extension1} \
    --pdn_block_output ${filename2}_mod.${extension2} \
    --ir_map eff_voltage_nom_abs_${m1}_${DATE}.map \
    --ir_gradient_m1 voltage_nom_gradient_x_${m1}_${DATE}.map \
    --ir_gradient_m7 voltage_nom_gradient_x_${m7}_${DATE}.map \
    --spice spice_meas.sp
set +e

#exit 0

bash ../../${script_dir}/row_block_merge.bash \
    ${filename1}_header.${extension1} \
    ${filename1}_cell.${extension1} \
    ${filename1}_via_mod.${extension1} \
    > ${filename1}_mod.${extension1}

cp ${filename1}_mod.${extension1} ../${filename1}_mod_${DATE}.${extension1}
cp ${filename2}_mod.${extension2} ../${filename2}_mod_${DATE}.${extension2}

mkdir ${spice_folder}

cd ${spice_folder}

set -e
../../../${bin_dir}/PDN_metal_1 \
    ../${filename1}_mod.${extension1} \
    > ${filename1}_mod.sp
set +e
set -e
../../../${bin_dir}/high_level_PDN \
    ../${filename2}_mod.${extension2} \
    > ${filename2}_mod.sp
set +e

printf ".INCLUDE ${filename1}_mod.sp\n.INCLUDE ${filename2}_mod.sp\n" > spice_models.sp

# set -e
# ../../../script/hspice.csh ${spice_folder} ../../../script/${spice_prefix}.sp
# set +e
set -e
bash -x ../../../script/xyce.sh ${spice_folder} ../../../script/${spice_prefix}_xyce.sp
set +e

cd ${OLDPWD}

