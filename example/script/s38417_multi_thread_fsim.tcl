read_vy --report_levelize --prim /workspace/CASDFT/oCAS/case/s38417/5_casdftscan/s38417_prim.vy --cell /workspace/CASDFT/oCAS/case/s38417/5_casdftscan/s38417_cell.vy
run_drc -c /workspace/CASDFT/oCAS/case/s38417/5_casdftscan/s38417_atpg.conf
set_fault --fault_src internal --collapsed true
add_fault
add_pattern --pattern_per_sim 64 --pattern_src external --external_file /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/s38417/s38417.pat
run_gsim --report --report_event_queue --debug_mode --report_detail_runtime --function_flow --report_mem_usage
run_fsim --thread_nums 2 --report --debug_mode --report_detail_runtime --function_flow --report_mem_usage
dump_eqv_flist -o /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/s38417
exit