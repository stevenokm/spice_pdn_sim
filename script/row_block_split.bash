#!/bin/bash
filename=$(basename "$1")
extension="${filename##*.}"
filename="${filename%.*}"

grep '^\.row_block\|^\.pg_pattern' $1 > "${filename}_header.${extension}"
grep '^\.row_block\|^\.pg_pattern\|^\.via' $1 > "${filename}_via.${extension}"
grep '^\.row_block\|^\.pg_pattern\|^\.cell' $1 > "${filename}_cell.${extension}"

