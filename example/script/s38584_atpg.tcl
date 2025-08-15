read_vy --report_levelize --prim /home/lwj/workspace/atomgit/oCASatpg/example/data/s38584/s38584_prim.vy --cell /home/lwj/workspace/atomgit/oCASatpg/example/data/s38584/s38584_cell.vy --debug_mode --report_detail_runtime --function_flow --report_mem_usage
run_drc -c /home/lwj/workspace/atomgit/oCASatpg/example/data/s38584/s38584_atpg.conf --debug_mode --report_detail_runtime --function_flow --report_mem_usage
run_learning -r --debug_mode --report_detail_runtime --function_flow --report_mem_usage
comb_loop_check --debug_mode --report_detail_runtime --function_flow --report_mem_usage
set_fault --fault_src internal --collapsed true
add_fault
set_atpg --abort_limit 10
run_atpg --report_ffr --report_spop --debug_mode --report_detail_runtime --function_flow --report_mem_usage
dump_eqv_flist -o /home/lwj/workspace/atomgit/oCASatpg/example/data/s38584
dump_scoap --out /home/lwj/workspace/atomgit/oCASatpg/example/data/s38584 --debug_mode --report_detail_runtime --function_flow --report_mem_usage
dump_pattern -o /home/lwj/workspace/atomgit/oCASatpg/example/data/s38584 --report_detail_runtime --report_mem_usage
dump_stil -o /home/lwj/workspace/atomgit/oCASatpg/example/data/s38584
exit