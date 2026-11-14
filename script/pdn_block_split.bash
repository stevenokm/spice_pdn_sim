#!/bin/bash
filename=$(basename "$1")
extension="${filename##*.}"
filename="${filename%.*}"

grep '^\.pdn_block\|^\.bump' $1 > "${filename}_header.${extension}"
grep '^\.pdn_block\|^\.bump\|^\.via' $1 > "${filename}_via.${extension}"
grep '^\.pdn_block\|^\.bump\|^\.metal' $1 > "${filename}_metal.${extension}"

