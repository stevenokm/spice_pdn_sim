#!/bin/bash
set -e

cd ./PDN_metal_1
make clean
cd ${OLDPWD}

cd ./high_level_PDN
make clean
cd ${OLDPWD} 

rm -rvf ./pdn_tree_model/build
cd ${OLDPWD}
