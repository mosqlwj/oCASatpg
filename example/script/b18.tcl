read_vy --report_levelize --prim /workspace/CASDFT/oCAS/case/b18/5_casdftscan/b18_prim.vy --cell /workspace/CASDFT/oCAS/case/b18/5_casdftscan/b18_cell.vy
run_drc /workspace/CASDFT/oCAS/case/b18/5_casdftscan/b18_atpg.conf
run_learning -r -r
comb_loop_check
set_fault --fault_src internal --collapsed true
add_fault
set_atpg --abort_limit 10
run_atpg --report_ffr --report_spop
dump_eqv_flist /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/b18
dump_scoap --COP --out /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/b18
dump_pattern /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/b18
dump_stil -o /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/b18
exit