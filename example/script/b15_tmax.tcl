read_netlist /workspace/CASDFT/oCAS/case/b15/5_casdftscan/b15_SC.v
read_netlist /workspace/share/lib/smic40/smic40.v
run_build_model b15
add_clocks 0 { CLOCK } -shift -timing { 100 50 80 40 } -unit ns
add_clocks 0 { RESET }  -timing { 100 50 80 40 } -unit ns
add_pi_constraints 0 RESET
add_pi_constraints 1 test_mode
add_scan_enables 1 test_se
add_scan_chain sc0 test_si0 test_so0
add_scan_chain sc1 test_si1 test_so1
run_drc
add_faults -all
set_patterns -external /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/b15/b15.stil -sensitive
run_fault_sim -ndetects 1
write_faults /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/b15/b15_tmax_report.log -summary -replace
exit
