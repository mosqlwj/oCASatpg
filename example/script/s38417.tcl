read_vy --report_levelize --prim /workspace/CASDFT/oCAS/case/s38417/5_casdftscan/s38417_prim.vy --cell /workspace/CASDFT/oCAS/case/s38417/5_casdftscan/s38417_cell.vy
run_drc /workspace/CASDFT/oCAS/case/s38417/5_casdftscan/s38417_atpg.conf
run_learning -r -r
comb_loop_check
set_fault --fault_src internal --collapsed true
add_fault
set_atpg --abort_limit 10
run_atpg --report_ffr --report_spop
dump_eqv_flist /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/s38417
dump_scoap --COP --out /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/s38417
dump_pattern /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/s38417
dump_stil -o /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/s38417
exit