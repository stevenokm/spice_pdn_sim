* PDN Simulation Version5
* Testcase_06_extend
*
*----------------------------------------------------
* Parameter and models
*----------------------------------------------------
*
*Seperate SPICE file---------------------------------
*
.INCLUDE 'Bump_input.sp'
*.INCLUDE 'Input.sp'
.INCLUDE 'VIA_connection.sp'
.INCLUDE 'VIA_connection_high.sp'
*.INCLUDE 'row_block_v3_testcase_06_tt.sp'
*.INCLUDE 'pdn_block_testcase06.sp'
.INCLUDE 'spice_models.sp'
*.INCLUDE 'Voltage_eff.sp'
.INCLUDE 'Cell_current.sp'
*.INCLUDE 'Measure_voltage.sp'
*.INCLUDE 'Measure_ground.sp'
*
*---------------------------------------------------

.PARAM SUPPLY=1.05v

.PARAM R_M1='0.1/0.06u'
* metal width = 0.06u
.PARAM Rs_M6='0.1'
.PARAM Rs_M7='0.1'
.PARAM Rs_MRDL='0.35'

.PARAM R_VIA1='1/8'			
*1-8  array R=1
.PARAM R_VIA2='0.5/8'
*1-8  array R=0.5
.PARAM R_VIA3='0.5/8'
*1-8  array R=0.5
.PARAM R_VIA4='0.5/8'
*1-8  array R=0.5
.PARAM R_VIA5='0.5/7'
*1-7  array R=0.5
.PARAM R_VIA6='0.5/55'
*11-5 array R=0.5
.PARAM R_VIA7='0.5/1771'
*11-161 array R=0.5
.PARAM R_VIA8='0.1/960'
*8-120 array R=0.1
.PARAM R_VIARDL='0.05/7'
*1-7 array R=0.05

.OPTION POST_VERSION = 2001 POST = 2
.OPTION NUMDGT = 9
.OPTION MEASDGT = 9 
.GLOBAL GND

*----------------------------------------------------
* Simulation netlist
*----------------------------------------------------
*Vvdd   VDD    0      'SUPPLY'
*Vgnd   GND    0      0

* RDL ideal power source
* Bump > Bump_input.sp
* PDN  > pdn_block_testcase06.sp

* Follow PIN > VIA_connection.sp + VIA_connection_high.sp

* Standard Cells 
* Metal 1 connection > row_block_testcase06.sp
* Metal 1 Current    > Cell_current.sp

*----------------------------------------------------
* Stimulation & Measurement
*----------------------------------------------------
* WaveForm
*V1 input 0 DC PWL 0, 0V, 100p, 0V, 150p, 1.2V, 250p, 1.2V, 300p, 0V, 400p, 0V 
V1 input GND 'SUPPLY' 

* Dump voltage for each node

* Measure Function
* Power  > Measure_voltage.sp
* Ground > Measure_ground.sp
* Cell   > Voltage_eff.sp

*.TRAN 1p 5n
.OP VOLTAGE 0
.TEMP 25
.END

