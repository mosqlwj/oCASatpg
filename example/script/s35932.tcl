read_vy --report_levelize --prim /workspace/CASDFT/oCAS/case/s35932/5_casdftscan/s35932_prim.vy --cell /workspace/CASDFT/oCAS/case/s35932/5_casdftscan/s35932_cell.vy
run_drc /workspace/CASDFT/oCAS/case/s35932/5_casdftscan/s35932_atpg.conf
run_learning -r -r
comb_loop_check
set_fault --fault_src internal --collapsed true
add_fault
set_atpg --abort_limit 10
run_atpg --report_ffr --report_spop
dump_eqv_flist /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/s35932
dump_scoap --COP --out /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/s35932
dump_pattern /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/s35932
dump_stil -o /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/s35932
exit