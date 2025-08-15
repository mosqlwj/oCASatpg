read_vy --report_levelize --prim /workspace/CASDFT/oCAS/case/picorv32/5_casdftscan/picorv32_prim.vy --cell /workspace/CASDFT/oCAS/case/picorv32/5_casdftscan/picorv32_cell.vy
run_drc -c /workspace/CASDFT/oCAS/case/picorv32/5_casdftscan/picorv32_atpg.conf
set_fault --fault_src internal --collapsed true
add_fault
add_pattern --pattern_per_sim 64 --pattern_src external --external_file /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/picorv32/picorv32.pat
run_gsim --report --report_event_queue --debug_mode --report_detail_runtime --function_flow --report_mem_usage
run_fsim --report --debug_mode --report_detail_runtime --function_flow --report_mem_usage
dump_eqv_flist -o /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/picorv32
exit