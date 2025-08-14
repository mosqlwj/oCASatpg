read_netlist /workspace/CASDFT/oCAS/case/s35932/5_casdftscan/s35932_SC.v
read_netlist /workspace/share/lib/smic40/smic40.v
run_build_model s35932
add_clocks 0 { blif_clk_net } -shift -timing { 100 50 80 40 } -unit ns
add_clocks 0 { blif_reset_net }  -timing { 100 50 80 40 } -unit ns
add_pi_constraints 0 blif_reset_net
add_pi_constraints 1 test_mode
add_scan_enables 1 test_se
add_scan_chain sc0 test_si0 test_so0
add_scan_chain sc1 test_si1 test_so1
run_drc
add_faults -all
set_patterns -external /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/s35932/s35932.stil -sensitive
run_fault_sim -ndetects 1
write_faults /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/s35932/s35932_tmax_report.log -summary -replace
exit
