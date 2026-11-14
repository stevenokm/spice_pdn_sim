#!/bin/bash
filename_header=$(basename "$1")
extension_header="${filename_header##*.}"
filename_header="${filename_header%.*}"
filename1=$(basename "$2")
extension1="${filename1##*.}"
filename1="${filename1%.*}"
filename2=$(basename "$3")
extension2="${filename2##*.}"
filename2="${filename2%.*}"

diff3 -m $2 $1 $3 | grep '^\.row_block\|^\.pg_pattern\|^\.cell\|^\.via'
