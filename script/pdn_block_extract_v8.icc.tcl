# base on pdn_block_extract_v4.icc.tcl
proc pdn_block_extract {llx lly urx ury} {
    # pdn block: .pdn_block llx lly urx ury \n
    # bump: .bump x y P/G \n
    # metal: .metal llx lly urx ury metal_layer \n
    # via: .via x y layer \n
    
    # config: set PDN metal layers
    set pdn_metal_layers [list MRDL M7 M6]
    # config: set PDN metal layers direction
    set pdn_metal_dirs [list VWIRE HWIRE VWIRE]
    # config: set PDN via layers. need via between last PDN layer & last PDN -1 layer
    set pdn_via_layers [list VIARDL VIA8 VIA7 VIA6 VIA5]
    # config: P/G bump cell name
    set p_bump_cell_name BUMP_P
    set g_bump_cell_name BUMP_G

    #gui_remove_all_annotations
    #gui_change_highlight -remove -all_colors

    if { $llx > $urx } { error "llx > urx" }
    if { $lly > $ury } { error "lly > ury" }
    
    # get bumps
    set p_bumps ""
    append_to_collection p_bumps [get_cells -all -quiet    -intersect [list $llx $lly $urx $ury] \
                                -filter [format "ref_name == %s" $p_bump_cell_name] \
                                ]
    append_to_collection p_bumps [get_cells -all -quiet    -within [list $llx $lly $urx $ury] \
                                -filter [format "ref_name == %s" $p_bump_cell_name] \
                                ]
    set g_bumps ""
    append_to_collection g_bumps [get_cells -all -quiet    -intersect [list $llx $lly $urx $ury] \
                                -filter [format "ref_name == %s" $g_bump_cell_name] \
                                ]
    append_to_collection g_bumps [get_cells -all -quiet    -within [list $llx $lly $urx $ury] \
                                -filter [format "ref_name == %s" $g_bump_cell_name] \
                                ]
    
    # get PDN metal
    set pg_metals ""
    for {set i 0} {$i < [llength $pdn_metal_layers]} {incr i} {
        append_to_collection pg_metals [get_net_shapes -quiet    -intersect [list $llx $lly $urx $ury] \
                                        -filter [format "net_type == Power && layer == %s && object_type == %s" \
                                        [lindex $pdn_metal_layers $i] [lindex $pdn_metal_dirs $i]] \
                                        ]
        append_to_collection pg_metals [get_net_shapes -quiet  -touching [list $llx $lly $urx $ury] \
                                        -filter [format "net_type == Power && layer == %s && object_type == %s" \
                                        [lindex $pdn_metal_layers $i] [lindex $pdn_metal_dirs $i]] \
                                        ]
        append_to_collection pg_metals [get_net_shapes -quiet  -intersect [list $llx $lly $urx $ury] \
                                        -filter [format "net_type == Ground && layer == %s && object_type == %s" \
                                        [lindex $pdn_metal_layers $i] [lindex $pdn_metal_dirs $i]] \
                                        ]
        append_to_collection pg_metals [get_net_shapes -quiet  -touching [list $llx $lly $urx $ury] \
                                        -filter [format "net_type == Ground && layer == %s && object_type == %s" \
                                        [lindex $pdn_metal_layers $i] [lindex $pdn_metal_dirs $i]] \
                                        ]
    }
    set pg_metals [sort_collection -descending $pg_metals {layer bbox} ]
    #puts [sizeof_collection $pg_rails]
    #puts [get_attribute [index_collection $pg_rails 0] net_type]

    #gui_add_annotation -type rect -color yellow [list [list $llx $lly] [list $urx $ury]]

    #puts [format "%.3f %.3f %.3f %.3f" $llx $lly $urx $ury]
    set pg_vias ""
    foreach via $pdn_via_layers {
        append_to_collection pg_vias [get_vias -quiet   -within [list $llx $lly $urx $ury] \
                                -filter [format "net_type == Power && via_layer == %s" $via] \
                                ]
        append_to_collection pg_vias [get_vias -quiet    -intersect [list $llx $lly $urx $ury] \
                                                -filter [format "net_type == Power && via_layer == %s" $via] \
                                ]
        append_to_collection pg_vias [get_vias -quiet    -within [list $llx $lly $urx $ury] \
                                                -filter [format "net_type == Ground && via_layer == %s" $via] \
                                ]
        append_to_collection pg_vias [get_vias -quiet    -intersect [list $llx $lly $urx $ury] \
                                                -filter [format "net_type == Ground && via_layer == %s" $via] \
                                ]
    }
    set pg_vias [sort_collection $pg_vias {center via_layer}]
    
    # print results
    puts [format ".pdn_block %.3f %.3f %.3f %.3f" $llx $lly $urx $ury]
    
    foreach_in_collection bump $p_bumps {
        set bump_bbox [get_attribute $bump bbox]
        set bump_bbox_llx [lindex [lindex $bump_bbox 0] 0]
        set bump_bbox_lly [lindex [lindex $bump_bbox 0] 1]
        set bump_bbox_urx [lindex [lindex $bump_bbox 1] 0]
        set bump_bbox_ury [lindex [lindex $bump_bbox 1] 1]
        set bump_center_x [expr ($bump_bbox_llx + $bump_bbox_urx) / 2]
        set bump_center_y [expr ($bump_bbox_lly + $bump_bbox_ury) / 2]

        #gui_add_annotation -type rect -color blue $bump_bbox

        puts [format ".bump %.3f %.3f P" \
            $bump_center_x \
            $bump_center_y \
        ]
    }
    
    foreach_in_collection bump $g_bumps {
        set bump_bbox [get_attribute $bump bbox]
        set bump_bbox_llx [lindex [lindex $bump_bbox 0] 0]
        set bump_bbox_lly [lindex [lindex $bump_bbox 0] 1]
        set bump_bbox_urx [lindex [lindex $bump_bbox 1] 0]
        set bump_bbox_ury [lindex [lindex $bump_bbox 1] 1]
        set bump_center_x [expr ($bump_bbox_llx + $bump_bbox_urx) / 2]
        set bump_center_y [expr ($bump_bbox_lly + $bump_bbox_ury) / 2]

        #gui_add_annotation -type rect -color blue $bump_bbox

        puts [format ".bump %.3f %.3f G" \
            $bump_center_x \
            $bump_center_y \
        ]
    }
    
    foreach_in_collection metal $pg_metals {
        set metal_bbox [get_attribute $metal bbox]
        #puts $metal_bbox
        set metal_bbox_llx [lindex [lindex $metal_bbox 0] 0]
        set metal_bbox_lly [lindex [lindex $metal_bbox 0] 1]
        set metal_bbox_urx [lindex [lindex $metal_bbox 1] 0]
        set metal_bbox_ury [lindex [lindex $metal_bbox 1] 1]
        set metal_layer [get_attribute $metal layer]
        set metal_type [get_attribute $metal net_type]

        if {$metal_bbox_llx < $llx} { set metal_bbox_llx $llx }
        if {$metal_bbox_urx > $urx} { set metal_bbox_urx $urx }
        if {$metal_bbox_lly < $lly} { set metal_bbox_lly $lly }
        if {$metal_bbox_ury > $ury} { set metal_bbox_ury $ury }

        #gui_add_annotation -type rect -color green [list [list $metal_bbox_llx $metal_bbox_lly] [list $metal_bbox_urx $metal_bbox_ury]]

        puts [format ".metal %.3f %.3f %.3f %.3f %s %s" \
            $metal_bbox_llx \
            $metal_bbox_lly \
            $metal_bbox_urx \
            $metal_bbox_ury \
            $metal_layer \
            $metal_type \
        ]
    }
    foreach_in_collection via $pg_vias {
        set via_center [get_attribute $via center]
        set via_layer [get_attribute $via via_layer]
        set via_bbox_llx [get_attribute $via bbox_llx]
        set via_bbox_lly [get_attribute $via bbox_lly]
        set via_bbox_urx [get_attribute $via bbox_urx]
        set via_bbox_ury [get_attribute $via bbox_ury]
        set via_width [expr $via_bbox_urx - $via_bbox_llx]
        set via_height [expr $via_bbox_ury - $via_bbox_lly]

        #gui_add_annotation -type rect -color red [get_attribute $via bbox]

        puts [format ".via %.3f %.3f %s %.3f %.3f" \
            [lindex $via_center 0] \
            [lindex $via_center 1] \
            $via_layer \
            $via_width \
            $via_height \
        ]
    }
}

# test case 1
#pdn_block_extract 1402.538 1318.420 1456.506 1351.134
# test case 2 & 3
#pdn_block_extract 1345.725 1194.304 1558.387 1405.423 
#pdn_block_extract 1558.387 1194.304 1871.049 1405.423
# test case 4
#pdn_block_extract 1350.000 1350.000 1451.000 1403.520
#pdn_block_extract 1451.000 1350.000 1552.000 1403.520
# test case 5 (tt)
#pdn_block_extract 423.411 733.099 669.155 964.730
#pdn_block_extract 669.155 733.099 914.899 964.730
# test case 6
#pdn_block_extract 1645.725 1694.304 1858.387 1905.423 
#pdn_block_extract 1858.387 1694.304 2171.049 1905.423
# test case 9v1
#pdn_block_extract 1650.000 1500.000 2152.000 2002.000
# test case 11 center
pdn_block_extract 1042.000 1050.000 1552.000 1555.000 
