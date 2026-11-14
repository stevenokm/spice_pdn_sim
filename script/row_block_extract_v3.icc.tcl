proc row_block_extract {llx lly urx ury} {
    # row block: .row_block llx lly urx ury \n
    # pg: .pg_pattern [PGP GPG] \n
    # cell: .cell name llx lly urx ury current(uA) \n
    # via: .via x y layer \n
    
    # config: set stack via layers
    set stack_via_layers [list VIA1 VIA2 VIA3 VIA4 VIA5]
    # config: set min M1 length threshold 
    set m1_min_length 1

    #gui_remove_all_annotations
    #gui_change_highlight -remove -all_colors
    
    if { $llx > $urx } { error "llx > urx" }
    if { $lly > $ury } { error "lly > ury" }
    
    # enum row block
    set pg_rails [get_net_shapes -quiet    -intersect [list $llx $lly $urx $ury] \
                                    -filter "net_type == Power && layer == M1" \
                                    ]
    append_to_collection pg_rails [get_net_shapes -quiet  -touching [list $llx $lly $urx $ury] \
                                    -filter "net_type == Power && layer == M1" \
                                    ]
    append_to_collection pg_rails [get_net_shapes -quiet  -intersect [list $llx $lly $urx $ury] \
                                    -filter "net_type == Ground && layer == M1" \
                                    ]
    append_to_collection pg_rails [get_net_shapes -quiet  -touching [list $llx $lly $urx $ury] \
                                    -filter "net_type == Ground && layer == M1" \
                                    ]
    set pg_rails [sort_collection $pg_rails bbox_lly]
    
    # rail will be seperated randomly, need concate
    # hotfix: remove other metal in same row
    # redundent M1 under via
    # hotfix: remove M1 length less than threshold
    set pre_y NA
    foreach_in_collection shape $pg_rails {
        set current_length [get_attribute $shape length]
        if {[expr $current_length < $m1_min_length]} {
            set pg_rails [remove_from_collection $pg_rails $shape]
            continue
        }
        set current_y [lindex [lindex [get_attribute $shape points] 0] 1]
        if {$current_y == $pre_y} {
            set pg_rails [remove_from_collection $pg_rails $shape]
        } else {
            set pre_y $current_y
        }
    }

    #puts [sizeof_collection $pg_rails]
    #puts [get_attribute [index_collection $pg_rails 0] net_type]
    if { [string compare [get_attribute [index_collection $pg_rails 0] net_type] "Power"] == 0} {
        set pg_pattern "PGP"
    } elseif { [string compare [get_attribute [index_collection $pg_rails 0] net_type] "Ground"] == 0} {
        set pg_pattern "GPG"
    } else {
        set pg_pattern "unknown"
    }

    # debug begin
    set pre_row_hight 3.344
    # debug end

    for {set i 2} {$i < [sizeof_collection $pg_rails]} {set i [expr $i + 2]} {
        set row_block_llx $llx
        set row_block_lly [lindex [lindex [get_attribute [index_collection $pg_rails [expr $i - 2]] points] 0] 1]
        set row_block_urx $urx
        set row_block_ury [lindex [lindex [get_attribute [index_collection $pg_rails [expr $i]] points] 0] 1]
        
        # debug begin
        set current_row_hight [format "%.3f" [expr $row_block_ury - $row_block_lly]]
        if {$current_row_hight != $pre_row_hight} {
            puts "#row hight $current_row_hight"
            #set pre_row_hight $current_row_hight
        }
        # debug end
        
        #gui_add_annotation -type rect -color yellow [list [list $row_block_llx $row_block_lly] [list $row_block_urx $row_block_ury]]

        #puts [format "%.3f %.3f %.3f %.3f" $row_block_llx $row_block_lly $row_block_urx $row_block_ury]
        set std_cells [get_cells -quiet    -intersect [list $row_block_llx $row_block_lly $row_block_urx $row_block_ury] \
                                    ]
        foreach_in_collection cell $std_cells {
            set cell_bbox [get_attribute $cell bbox]
            #puts $cell_bbox
            set cell_bbox_llx [lindex [lindex $cell_bbox 0] 0]
            set cell_bbox_lly [lindex [lindex $cell_bbox 0] 1]
            set cell_bbox_urx [lindex [lindex $cell_bbox 1] 0]
            set cell_bbox_ury [lindex [lindex $cell_bbox 1] 1]
            #set cell_bbox_center_x [expr ($cell_bbox_llx + $cell_bbox_urx) / 2]
            if { $cell_bbox_urx < $row_block_llx || $cell_bbox_llx > $row_block_urx \
                    || $cell_bbox_lly < $row_block_lly || $cell_bbox_ury > $row_block_ury} {
                set std_cells [remove_from_collection $std_cells $cell]
            }
        }
        append_to_collection std_cells [get_cells -quiet    -within [list $row_block_llx $row_block_lly $row_block_urx $row_block_ury] \
                                                    ]
        set pg_vias ""
        foreach via $stack_via_layers {
            append_to_collection pg_vias [get_vias -quiet   -within [list $row_block_llx $row_block_lly $row_block_urx $row_block_ury] \
                                    -filter [format "net_type == Power && via_layer == %s" $via] \
                                    ]
            append_to_collection pg_vias [get_vias -quiet    -intersect [list $row_block_llx $row_block_lly $row_block_urx $row_block_ury] \
                                                    -filter [format "net_type == Power && via_layer == %s" $via] \
                                    ]
            append_to_collection pg_vias [get_vias -quiet    -within [list $row_block_llx $row_block_lly $row_block_urx $row_block_ury] \
                                                    -filter [format "net_type == Ground && via_layer == %s" $via] \
                                    ]
            append_to_collection pg_vias [get_vias -quiet    -intersect [list $row_block_llx $row_block_lly $row_block_urx $row_block_ury] \
                                                    -filter [format "net_type == Ground && via_layer == %s" $via] \
                                    ]
        }
        set pg_vias [sort_collection $pg_vias {center via_layer}]
        
        # print results
        puts [format ".row_block %.3f %.3f %.3f %.3f" $row_block_llx $row_block_lly $row_block_urx $row_block_ury]
        puts [format ".pg_pattern %s" $pg_pattern]
        
        #gui_change_highlight -add -color red -collection $std_cells
        
        foreach_in_collection cell $std_cells {
            set cell_full_name [get_attribute $cell full_name]
            #puts $cell_full_name
            set cell_bbox [get_attribute $cell bbox]
            #puts $cell_bbox
            set cell_bbox_llx [lindex [lindex $cell_bbox 0] 0]
            set cell_bbox_lly [lindex [lindex $cell_bbox 0] 1]
            set cell_bbox_urx [lindex [lindex $cell_bbox 1] 0]
            set cell_bbox_ury [lindex [lindex $cell_bbox 1] 1]
            set cell_pin  [format "%s/VDD" $cell_full_name]
            set cell_peak_current [get_attribute [get_pins -all $cell_pin] peak_current]
            #puts $cell_peak_current
            puts [format ".cell %s %.3f %.3f %.3f %.3f %.3f" \
                $cell_full_name \
                $cell_bbox_llx \
                $cell_bbox_lly \
                $cell_bbox_urx \
                $cell_bbox_ury \
                [expr $cell_peak_current * 1000000] \
            ]
        }
        foreach_in_collection via $pg_vias {
            set via_center [get_attribute $via center]
            set via_layer [get_attribute $via via_layer]
            puts [format ".via %.3f %.3f %s" \
                [lindex $via_center 0] \
                [lindex $via_center 1] \
                $via_layer \
            ]
        }
    }
}

# test case 1 & 4
#row_block_extract 1402.538 1318.420 1456.506 1351.134
# test case 2 & 3
#row_block_extract 1345.725 1194.304 1558.387 1405.423
#file copy -force temp2.txt temp3.txt
#row_block_extract 1558.387 1194.304 1871.049 1405.423
# test case 4
#row_block_extract 1350.000 1350.000 1451.000 1403.520
#row_block_extract 1451.000 1350.000 1552.000 1403.520
# test case 5 (tt)
#row_block_extract 423.411 733.099 669.155 964.730
#row_block_extract 669.155 733.099 914.899 964.730
# test case 6
#row_block_extract 1645.725 1694.304 1858.387 1905.423
#row_block_extract 1858.387 1694.304 2171.049 1905.423
# test case 11 center
row_block_extract 1042.000 1050.000 1552.000 1555.000 
