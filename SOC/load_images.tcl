proc load_soc_images {rom ram} {
    foreach path [list $rom $ram] {
        if {![file isfile $path]} {error "Missing COE: $path"}
    }
    foreach ip {inst_rom data_ram} path [list $rom $ram] {
        set_property CONFIG.coefficient_file [file normalize $path] [get_ips $ip]
    }
    generate_target all [get_ips {inst_rom data_ram}]
}
