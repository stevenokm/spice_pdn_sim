#!/bin/bash
set -e

cd ./PDN_metal_1
make
cd ${OLDPWD}

cd ./high_level_PDN
make
cd ${OLDPWD} 

if [ ! -d "./pdn_tree_model/build" ]; then
    mkdir ./pdn_tree_model/build
fi

cd ./pdn_tree_model/build
cmake ..
make
cd ${OLDPWD}
