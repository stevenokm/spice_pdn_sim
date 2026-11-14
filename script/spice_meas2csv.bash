#!/bin/bash
filename=$(basename "$1")
extension="${filename##*.}"
filename="${filename%.*}"

keywords="voltage_eff voltage_avg_ng voltage_avg_n"

currentfile=`mktemp`
tfile=${currentfile}

for token in `tail -n +3 $1`; do
    echo ${token} >> ${currentfile}
    
    if [ "${token: -1}" == "#" ]; then 
        currentfile=`mktemp`
        tfile="${tfile} ${currentfile}"
    fi
done

paste -d"," ${tfile} > ${filename}.${extension}.csv

rm -v ${tfile}

for key in ${keywords}; do
    grep ${key}_ ${filename}.${extension}.csv | sed -e "s/${key}_//g" > ${filename}.${extension}.${key}.csv
done
