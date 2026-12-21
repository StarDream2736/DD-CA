set prepare [expr {$argc == 5 && [lindex $argv 4] eq "prepare"}]
if {$argc != 4 && !$prepare} {error "Expected output_directory cg_fpga_directory rom.coe ram.coe ?prepare?"}
lassign $argv dest ip rom ram
set root [file dirname [file normalize [info script]]]
set dest [file normalize $dest]
set ip [file normalize $ip]
if {[file exists $dest]} {error "Output directory already exists: $dest"}
foreach path [list $ip/component.xml $rom $ram] {
    if {![file isfile $path]} {error "Missing input: $path"}
}
file mkdir $dest/SOC
file copy $rom $dest/rom.coe
file copy $ram $dest/ram.coe
file copy $root/Loongarch32_Lite_FullSyS.xpr $root/load_images.tcl $dest/SOC
foreach dir {SOC/Loongarch32_Lite_FullSyS.srcs CPU/Mcpu/Loongarch32_Lite.srcs} {
    set source $dir/sources_1/new
    file mkdir $dest/$source
    foreach path [glob -directory $root/../$source *.sv *.v] {
        file copy $path $dest/$source
    }
}
foreach name {inst_rom data_ram} {
    set dir Loongarch32_Lite_FullSyS.srcs/sources_1/ip/$name
    file mkdir $dest/SOC/$dir
    file copy $root/$dir/$name.xci $dest/SOC/$dir
}
cd $dest
open_project SOC/Loongarch32_Lite_FullSyS.xpr
set_property ip_repo_paths $ip [current_project]
update_ip_catalog
source SOC/load_images.tcl
set_property generate_synth_checkpoint 0 [get_files {inst_rom.xci data_ram.xci}]
load_soc_images rom.coe ram.coe
update_compile_order -fileset sources_1
create_bd_design board
create_bd_cell -type ip -vlnv educg.net:user:cg_fpga:1.4 platform
create_bd_cell -type ip -vlnv xilinx.com:ip:clk_wiz:6.0 clocks
set_property -dict [list CONFIG.PRIM_SOURCE {No_buffer} CONFIG.CLKOUT1_REQUESTED_OUT_FREQ {50.000} CONFIG.RESET_TYPE {ACTIVE_LOW}] [get_bd_cells clocks]
create_bd_cell -type module -reference top soc
foreach {a b} {
platform/clk_100M clocks/clk_in1 platform/btn_rst clocks/resetn
clocks/clk_out1 soc/clk clocks/locked soc/locked
platform/tx_0 soc/rxd soc/txd platform/rx_0
platform/btn soc/btn platform/gpio_sw_1 soc/sw_1 platform/gpio_sw_2 soc/sw_2
soc/led platform/gpio_led soc/seg_cs platform/seg_cs soc/seg_data platform/seg_data
} {connect_bd_net [get_bd_pins $a] [get_bd_pins $b]}
foreach p {DDR FIXED_IO} {make_bd_intf_pins_external [get_bd_intf_pins platform/$p]}
validate_bd_design
save_bd_design
set bd [get_files board.bd]
set_property synth_checkpoint_mode None $bd
generate_target all $bd
add_files -norecurse [make_wrapper -files $bd -top]
set_property top board_wrapper [current_fileset]
update_compile_order -fileset sources_1
if {$prepare} {
    close_project
    puts BOARD_PREPARED
    exit
}
launch_runs impl_1 -to_step write_bitstream -jobs 4
wait_on_run impl_1
if {[get_property PROGRESS [get_runs impl_1]] ne "100%"} {error "Implementation failed"}
open_run impl_1
report_timing_summary -report_unconstrained -file timing.rpt
report_utilization -file area.rpt
report_drc -file drc.rpt
report_route_status -file route.rpt
report_clocks -file clocks.rpt
foreach type {max min} {
set path [get_timing_paths -delay_type $type -max_paths 1]
if {![llength $path] || [get_property SLACK $path] < 0} {error "Timing failed: $type"}
}
file copy [file join [get_property DIRECTORY [get_runs impl_1]] board_wrapper.bit] [file tail [pwd]].bit
puts BOARD_PASS
exit
