read_vy --report_levelize --prim /workspace/CASDFT/oCAS/case/b17/5_casdftscan/b17_prim.vy --cell /workspace/CASDFT/oCAS/case/b17/5_casdftscan/b17_cell.vy
run_drc -c /workspace/CASDFT/oCAS/case/b17/5_casdftscan/b17_atpg.conf
set_fault --fault_src internal --collapsed true
add_fault
add_pattern --pattern_per_sim 1 --pattern_src external --external_file /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/b17/b17.pat  --debug_mode --report_detail_runtime --report_mem_usage
# pattern_compaction -o /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/b17 --debug_mode --report_detail_runtime --report_mem_usage --function_flow
exit