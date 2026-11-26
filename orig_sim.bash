#!/bin/bash

DATE=${DATE:-$(date +%s)}
sim_dir=./sim
work_dir=${sim_dir}/tmp-${DATE}
bin_dir=./bin
script_dir=./script
ir_plot_dir=./ir_map_plot
spice_prefix="PDN"
spice_folder=${spice_prefix}
extract_nv="Nv1 Nv7"
join_csv='join -t ,'

filename1=$(basename "$1")
extension1="${filename1##*.}"
filename1="${filename1%.*}"
filename2=$(basename "$2")
extension2="${filename2##*.}"
filename2="${filename2%.*}"

if [ ! -d ${work_dir} ]; then
  mkdir ${work_dir}
fi

if [ -z ${1} ] || [ -z ${2} ]; then
  echo "Please specified input files"
  exit -1
fi

cp ${1} ${2} ${work_dir}

cd ${work_dir}

# original design sim start

printf "%s\n%s" ${filename1}.${extension1} ${filename2}.${extension2} > file_list.txt

bash -x ../../${script_dir}/row_block_split.bash ${filename1}.${extension1}
bash -x ../../${script_dir}/pdn_block_split.bash ${filename2}.${extension2}

set -e
../../${bin_dir}/pdnrw \
    --row_block_header ${filename1}_header.${extension1} \
    --pdn_block ${filename2}.${extension2} \
    --row_block_via_output ${filename1}_via_pdnrw.${extension1} \
    --pdn_block_output ${filename2}_pdnrw.${extension2} \
    --spice spice_meas.sp
set +e

#exit 0

bash -x ../../${script_dir}/row_block_merge.bash \
    ${filename1}_header.${extension1} \
    ${filename1}_cell.${extension1} \
    ${filename1}_via_pdnrw.${extension1} \
    > ${filename1}_pdnrw.${extension1}

cp ${filename1}_pdnrw.${extension1} ../${filename1}_pdnrw_${DATE}.${extension1}
cp ${filename2}_pdnrw.${extension2} ../${filename2}_pdnrw_${DATE}.${extension2}

mkdir ${spice_folder}

cd ${spice_folder}

set -e
../../../${bin_dir}/PDN_metal_1 \
    ../${filename1}_pdnrw.${extension1} \
    > ${filename1}_pdnrw.sp
set +e
set -e
../../../${bin_dir}/high_level_PDN \
    ../${filename2}_pdnrw.${extension2} \
    > ${filename2}_pdnrw.sp
set +e

printf ".INCLUDE ${filename1}_pdnrw.sp\n.INCLUDE ${filename2}_pdnrw.sp\n" > spice_models.sp

# set -e
# ../../../script/hspice.csh ${spice_folder} ../../../script/${spice_folder}.sp
# set +e
set -e
bash -x ../../../script/xyce.sh ${spice_folder} ../../../script/${spice_folder}_xyce.sp
set +e

cd ${OLDPWD}

