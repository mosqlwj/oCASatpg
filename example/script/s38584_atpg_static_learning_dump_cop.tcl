read_vy --report_levelize --prim /workspace/CASDFT/oCAS/case/s38584/5_casdftscan/s38584_prim.vy --cell /workspace/CASDFT/oCAS/case/s38584/5_casdftscan/s38584_cell.vy --debug_mode --report_detail_runtime --function_flow --report_mem_usage
run_drc -c /workspace/CASDFT/oCAS/case/s38584/5_casdftscan/s38584_atpg.conf --debug_mode --report_detail_runtime --function_flow --report_mem_usage
run_learning -s --debug_mode --report_detail_runtime --function_flow --report_mem_usage
comb_loop_check --debug_mode --report_detail_runtime --function_flow --report_mem_usage
set_fault --fault_src internal --collapsed true
add_fault
set_atpg --abort_limit 10
run_atpg --report_ffr --report_spop --debug_mode --report_detail_runtime --function_flow --report_mem_usage
dump_eqv_flist -o /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/s38584
dump_scoap --COP --out /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/s38584 --debug_mode --report_detail_runtime --function_flow --report_mem_usage
dump_pattern -o /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/s38584 --report_detail_runtime --report_mem_usage
dump_stil -o /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/s38584
exit