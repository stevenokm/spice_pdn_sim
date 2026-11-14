#!/bin/bash
VIALIST="Nv1 Nv2 Nv3 Nv4 Nv5 Nv6 Nv7 Nv8 Nv9 Nvm \
        nv1 nv2 nv3 nv4 nv5 nv6 nv7 nv8 nv9 nvm"
filename=$(basename "$1")
extension="${filename##*.}"
filename="${filename%.*}"
for via in $VIALIST; do
    grep $via $1 | sed 's/ *$//' | sed 's/u$/e-06/' | sed 's/p$/e-12/' | sed 's/m$/e-03/' | sed 's/n$/e-09/' > "${filename}_${via}.${extension}"
done
