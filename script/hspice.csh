#!/bin/csh

source "/usr/cad/synopsys/CIC/hspice.cshrc"
# enable 64bits support of hspice
setenv HSPICE_64 1

hspice -case -o ${1} -i ${2}
