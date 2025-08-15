read_vy --report_levelize --prim /home/lwj/workspace/atomgit/oCASatpg/example/data/s38584/s38584_prim.vy --cell /home/lwj/workspace/atomgit/oCASatpg/example/data/s38584/s38584_cell.vy
run_drc -c /home/lwj/workspace/atomgit/oCASatpg/example/data/s38584/s38584_atpg.conf
set_fault --fault_src internal --collapsed true
add_fault
add_pattern --pattern_per_sim 64 --pattern_src external --external_file /home/lwj/workspace/atomgit/oCASatpg/example/data/s38584/s38584.pat
run_gsim --report --report_event_queue --debug_mode --report_detail_runtime --function_flow --report_mem_usage
run_fsim --report --debug_mode --report_detail_runtime --function_flow --report_mem_usage
dump_eqv_flist -o /home/lwj/workspace/atomgit/oCASatpg/example/data/s38584
exit