set top s27
set_context pattern -scan
read_cell_library /workspace/share/lib/smic40/smic40.mdt
read_verilog /workspace/CASDFT/CASDFT-jiutian/4-benchmarks-atpg/picorv32/casdftscan/picorv32_mem_bypass.netlist.v
set_current_design picorv32
dofile /workspace/CASDFT/CASDFT-jiutian/4-benchmarks-atpg/picorv32/tessent/picorv32.spf.do
add_output_mask -all

set_transition_holdpi Off
set_system_mode analysis
# set_fault_type transition
# set_fault_type P
# read_faults /workspace/CASDFT/CASDFT-jiutian-250212/4-flow/all_flist/picorv32_tf.tessent.common.before.flist
# report_faults -sum
set_atpg -capture_cycles 2
set_possible_credit 0
set_pattern_type -sequential 0
create_patterns -compaction high
write_patterns /workspace/CASDFT/CASDFT-jiutian-250212/4-flow/result/picorv32_tessent_atpg_tf_pattern.stil -stil2 -replace -pattern_sets scan
write_patterns /workspace/CASDFT/CASDFT-jiutian-250212/4-flow/result/picorv32_tessent_atpg_tf_pattern.tessent_pat -replace -pattern_sets scan
write_patterns /workspace/user/lijinge/DFTcore_new/CASDFTcore/out/1/picorv32/picorv32.wgl -replace -pattern_sets scan -wgl
report_statistics -detailed_analysis