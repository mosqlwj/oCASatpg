read_netlist /workspace/CASDFT/oCAS/case/b18/5_casdftscan/b18_SC.v
read_netlist /workspace/share/lib/smic40/smic40.v
run_build_model b18
add_clocks 0 { clock } -shift -timing { 100 50 80 40 } -unit ns
add_clocks 0 { reset }  -timing { 100 50 80 40 } -unit ns
add_pi_constraints 0 reset
add_pi_constraints 1 test_mode
add_scan_enables 1 test_se
add_scan_chain sc0 test_si0 test_so0
add_scan_chain sc1 test_si1 test_so1
run_drc
add_faults -all
set_patterns -external /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/b18/b18.stil -sensitive
run_fault_sim -ndetects 1
write_faults /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/b18/b18_tmax_report.log -summary -replace
exit
