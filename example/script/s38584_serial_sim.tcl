read_vy --report_levelize --prim /workspace/CASDFT/oCAS/case/s38584/5_casdftscan/s38584_prim.vy --cell /workspace/CASDFT/oCAS/case/s38584/5_casdftscan/s38584_cell.vy
run_drc -c /workspace/CASDFT/oCAS/case/s38584/5_casdftscan/s38584_atpg.conf
set_fault --fault_src internal --collapsed true
add_fault
add_pattern --report_detail_runtime --report_mem_usage --pattern_per_sim 1 --pattern_src external --external_file /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/s38584/s38584.pat
run_gsim --report --report_event_queue --debug_mode --report_detail_runtime --function_flow --report_mem_usage
run_fsim --report --debug_mode --report_detail_runtime --function_flow --report_mem_usage
dump_eqv_flist -o /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/s38584
exit