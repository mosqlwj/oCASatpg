read_vy --report_levelize --prim /workspace/CASDFT/oCAS/case/s35932/5_casdftscan/s35932_prim.vy --cell /workspace/CASDFT/oCAS/case/s35932/5_casdftscan/s35932_cell.vy
#run_learning
#comb_loop_check
run_drc /workspace/CASDFT/oCAS/case/s35932/5_casdftscan/s35932_atpg.conf
add_pattern --pattern_src internal
#add_pattern --pattern_per_sim 64 --pattern_src external --external_file /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/s35932/ictest.pat
set_fault --fault_src internal --collapsed true
add_fault
set_atpg  --abort_limit 10
run_atpg --report_spop
#run_gsim --report
#run_fsim --ffr --report
#dump_pattern /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/s35932
#dump_eqv_flist /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/s35932
#dump_scoap --out /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/s35932
#dump_scoap --COP --out /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/s35932
#pattern_compaction /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/s35932
dump_stil -o /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/s35932
exit