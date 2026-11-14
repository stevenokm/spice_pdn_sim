# proc hsvToRgb from http://wiki.tcl.tk/19711
proc hsvToRgb {h s v} {
    set Hi [expr { int( double($h) / 60 ) % 6 }]
    set f [expr { double($h) / 60 - $Hi }]
    set s [expr { double($s)/255 }]
    set v [expr { double($v)/255 }]
    set p [expr { double($v) * (1 - $s) }]
    set q [expr { double($v) * (1 - $f * $s) }]
    set t [expr { double($v) * (1 - (1 - $f) * $s) }]
    switch -- $Hi {
        0 {
            set r $v
            set g $t
            set b $p
        }
        1 {
            set r $q
            set g $v
            set b $p
        }
        2 {
            set r $p
            set g $v
            set b $t
        }
        3 {
            set r $p
            set g $q
            set b $v
        }
        4 {
            set r $t
            set g $p
            set b $v
        }
        5 {
            set r $v
            set g $p
            set b $q
        }
        default {
            error "Wrong Hi value in hsvToRgb procedure! This should never happen!"
        }
    }
    set r [expr {round($r*255)}]
    set g [expr {round($g*255)}]
    set b [expr {round($b*255)}]
    return [format "#%02x%02x%02x" $r $g $b]
}
proc pr_annotation_peak_current {current_file} {
    define_user_attribute -quiet -type double -class pin peak_current
    set fp [open $current_file r]
    while {[gets $fp line] >= 0} {
        set pin_name [lindex $line 0]
        set current [lindex $line 1]
        set_attribute -quiet [get_pins -all $pin_name] peak_current $current
    }
    close $fp
}
proc pr_annotation_eff_voltage_drop {eff_voltage_file} {
    define_user_attribute -quiet -type double -class cell eff_voltage_drop
    set fp [open $eff_voltage_file r]
    while {[gets $fp line] >= 0} {
        set cell_name [lindex $line 0]
        set eff_voltage_drop [lindex $line 2]
        set_attribute -quiet [get_cells -all $cell_name] eff_voltage_drop $eff_voltage_drop
    }
    close $fp
}
proc pr_draw_eff_voltage_drop {nom_voltage threshold} {
    set max_threshold [expr min(max($threshold, 0), 1)]
    foreach_in_collection cell [get_cells -hier -all] {
        set eff_voltage_drop [get_attribute -quiet $cell eff_voltage_drop]
        if { [string length $eff_voltage_drop] > 0 } {
            set drop_ratio [expr double($eff_voltage_drop / $nom_voltage)]
            set color [hsvToRgb [expr 240 * (1 - min(max($drop_ratio / $max_threshold, 0), 1))] 255 255]
#            puts $color
            gui_add_annotation -group "eff_voltage_drop" \
                                -pattern "SolidPattern" \
                                -type rect \
                                -color $color \
                                -info_tip [format "%.3f" $drop_ratio] \
                                [get_attribute $cell bbox]

        }
    }
}
proc pr_clear_draw {} {
        gui_remove_all_annotations -group "eff_voltage_drop"
}
proc pr_annotation_voltage_drop_rise {voltage_file} {
    define_user_attribute -quiet -type double -class pin voltage_drop_rise
    set fp [open $voltage_file r]
    while {[gets $fp line] >= 0} {
        set pin_name [lindex $line 0]
        set voltage_drop_rise [lindex $line 1]
        set_attribute -quiet [get_pins -all $pin_name] voltage_drop_rise $voltage_drop_rise
    }
    close $fp
}
