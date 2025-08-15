read_vy --report_levelize --prim /workspace/CASDFT/oCAS/case/aes_cipher_top/5_casdftscan/aes_cipher_top_prim.vy --cell /workspace/CASDFT/oCAS/case/aes_cipher_top/5_casdftscan/aes_cipher_top_cell.vy
run_drc -c /workspace/CASDFT/oCAS/case/aes_cipher_top/5_casdftscan/aes_cipher_top_atpg.conf
set_fault --fault_src internal --collapsed true
add_fault
add_pattern --pattern_per_sim 64 --pattern_src external --external_file /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/aes_cipher_top/aes_cipher_top.pat
run_gsim --report --report_event_queue --debug_mode --report_detail_runtime --function_flow --report_mem_usage
run_fsim --report --debug_mode --report_detail_runtime --function_flow --report_mem_usage
dump_eqv_flist -o /workspace/user/lijinge/OpenSourceATPG/example/out/new_case/aes_cipher_top
exit