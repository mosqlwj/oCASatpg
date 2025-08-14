import os
import argparse

exe_path = "/workspace/user/lijinge/OpenSourceATPG/cmake-build-release/test/TestShell"
log_path_exa = "${out_folder_path}/${top_name}/${top_name}.log"
script_folder_path = "/workspace/user/lijinge/OpenSourceATPG/example/script"
script_path_exa = "${script_folder_path}/${top_name}.tcl"
tmax_path_exa = "${script_folder_path}/${top_name}_tmax.tcl"

default_cir_names = [
    "b15",
    "b17",
    "b18",
    "s27",
    "s13207",
    "s15850",
    "s35932",
    "s38417",
    "s38584"
]
new_case_cir_names = [
    "aes_cipher_top",
    "b15",
    "b17",
    "b18",
    "gcd",
    "picorv32",
    "s35932",
    "s38417",
    "s38584",
    "sv_nyuzi",
]
default_case_script_obj = {
    "case_dir": "/workspace/user/lijinge/OpenSourceATPG/example/data/${top_name}",
    "out_folder_path": "/workspace/user/lijinge/OpenSourceATPG/example/out/ori_case",
    "drc_cfg_path": "${case_dir}/${top_name}.ictest.spf",
    "prim_path": "${case_dir}/${top_name}_primitives.vy",
    "cell_path": "${case_dir}/${top_name}_cells.vy",
    "cir_names": default_cir_names,
    "top_name": "",
    "netlist_file_path": [""],
    "learning_type": "r"
}
new_case_script_obj = {
    "case_dir": "/workspace/CASDFT/oCAS/case/${top_name}/5_casdftscan",
    "out_folder_path": "/workspace/user/lijinge/OpenSourceATPG/example/out/new_case",
    "drc_cfg_path": "${case_dir}/${top_name}_atpg.conf",
    "prim_path": "${case_dir}/${top_name}_prim.vy",
    "cell_path": "${case_dir}/${top_name}_cell.vy",
    "cir_names": new_case_cir_names,
    "top_name": "",
    "netlist_file_path":
        ["${case_dir}/${top_name}_SC.v",
         "/workspace/CASDFT/oCAS/case/${top_name}/4_dc/${top_name}_mem_bypass.netlist.v"],
    "lib_path": "/workspace/share/lib/smic40/smic40.v",
    "learning_type": "r",
    "scoap_option": "--COP",
}


def get_final_replaced_script_str(script_str, script_params_obj):
    return script_str \
        .replace("${drc_cfg_path}", script_params_obj["drc_cfg_path"]) \
        .replace("${prim_path}", script_params_obj["prim_path"]) \
        .replace("${cell_path}", script_params_obj["cell_path"]) \
        .replace("${case_dir}", script_params_obj["case_dir"]) \
        .replace("${out_folder_path}", script_params_obj["out_folder_path"]) \
        .replace("${top_name}", script_params_obj["top_name"])


# set_fault --collapsed true
# run_learning -r
# -s                                    [atpg_test2]
# comb_loop_check
# netlist_levelize --report_levelize
# run_atpg --report_ffr
# dump_scoap
# --COP                                 [atpg_test2]
# run_atpg --report_spop
# run_atpg
def get_atpg_test_script():
    return """read_vy --report_levelize --prim ${prim_path} --cell ${cell_path} --debug_mode --report_detail_runtime --function_flow --report_mem_usage
run_drc -c ${drc_cfg_path} --debug_mode --report_detail_runtime --function_flow --report_mem_usage
run_learning -r --debug_mode --report_detail_runtime --function_flow --report_mem_usage
comb_loop_check --debug_mode --report_detail_runtime --function_flow --report_mem_usage
set_fault --fault_src internal --collapsed true
add_fault
set_atpg --abort_limit 10
run_atpg --report_ffr --report_spop --debug_mode --report_detail_runtime --function_flow --report_mem_usage
dump_eqv_flist -o ${out_folder_path}/${top_name}
dump_scoap --out ${out_folder_path}/${top_name} --debug_mode --report_detail_runtime --function_flow --report_mem_usage
dump_pattern -o ${out_folder_path}/${top_name} --report_detail_runtime --report_mem_usage
dump_stil -o ${out_folder_path}/${top_name}
exit"""


# run_learning -s
# dump_scoap --COP
def get_atpg_test_script2():
    atpg_test_str = get_atpg_test_script()
    return atpg_test_str \
        .replace("run_learning -r", "run_learning -s") \
        .replace("pattern_compaction", "//pattern_compaction") \
        .replace("dump_scoap --out", "dump_scoap --COP --out")


# pattern_compaction
def get_pattern_compaction_test_script():
    return """read_vy --report_levelize --prim ${prim_path} --cell ${cell_path}
run_drc -c ${drc_cfg_path}
set_fault --fault_src internal --collapsed true
add_fault
add_pattern --pattern_per_sim 1 --pattern_src external --external_file ${out_folder_path}/${top_name}/${top_name}.pat  --debug_mode --report_detail_runtime --report_mem_usage
# pattern_compaction -o ${out_folder_path}/${top_name} --debug_mode --report_detail_runtime --report_mem_usage --function_flow
exit"""


# gsim --report_event_queue
# gsim --pattern_per_sim 1
# gsim --pattern_per_sim 64         [sim test2]
# fsim --pattern_per_sim 1
# fsim --pattern_per_sim 64         [sim test2]
# fsim --pattern_per_sim 1 --proofs [sim test3]
# fsim --thread_nums 2              [sim test4]
# fsim --pattern_per_sim 64 --ffr   [sim test5]
def get_sim_test_script():
    return """read_vy --report_levelize --prim ${prim_path} --cell ${cell_path}
run_drc -c ${drc_cfg_path}
set_fault --fault_src internal --collapsed true
add_fault
add_pattern --pattern_per_sim 1 --pattern_src external --external_file ${out_folder_path}/${top_name}/${top_name}.pat
run_gsim --report --report_event_queue --debug_mode --report_detail_runtime --function_flow --report_mem_usage
run_fsim --report --debug_mode --report_detail_runtime --function_flow --report_mem_usage
dump_eqv_flist -o ${out_folder_path}/${top_name}
exit"""


# gsim --pattern_per_sim 64
# fsim --pattern_per_sim 64
def get_sim_test_script2():
    return get_sim_test_script() \
        .replace("--pattern_per_sim 1", "--pattern_per_sim 64")


# fsim --pattern_per_sim 1 --proofs [sim test3]
def get_sim_test_script3():
    return get_sim_test_script() \
        .replace("run_fsim", "run_fsim --proofs")


# fsim --thread_nums 2              [sim test4]
def get_sim_test_script4():
    return get_sim_test_script() \
        .replace("--pattern_per_sim 1", "--pattern_per_sim 64") \
        .replace("run_fsim", "run_fsim --thread_nums 2")


# fsim --pattern_per_sim 64 --ffr   [sim test5]
def get_sim_test_script5():
    return get_sim_test_script() \
        .replace("--pattern_per_sim 1", "--pattern_per_sim 64") \
        .replace("run_fsim", "run_fsim --ffr")


# for tmax test
def get_scinfo_from_atpg_conf(atpg_cfg_path):
    fd = open(atpg_cfg_path)
    data = fd.readlines()
    fd.close()
    line_idx = 0
    atpg_params = {
        "clk": [],
        "master_clk": "",
        "scan_chain": [],
        "pi_constraint": [],
        "se": [],
        "tm": [],
        "rst": [],
    }
    while line_idx < len(data):
        line = data[line_idx]
        if line[0] == "#" and line.find("identify add rst") == -1:
            line_idx = line_idx + 1
            continue
        if line.find("add_clk") != -1:  # add_clk  clock  0
            line_data = line.split()
            atpg_params["clk"].append(line_data[1:])
        if line.find("add_master_clk") != -1:  # add_master_clk  clock
            line_data = line.split()
            atpg_params["master_clk"] = line_data[1]
        if line.find("add_scan_chain") != -1:  # add_scan_chain sc0  test_si0  test_so0
            line_data = line.split()
            atpg_params["scan_chain"].append(line_data[1:])
        if line.find("add_pi_constraint") != -1:  # add_pi_constraint  reset 0
            line_data = line.split()
            atpg_params["pi_constraint"].append(line_data[1:])
        if line.find("add_se") != -1:  # add_se  test_se  1
            line_data = line.split()
            atpg_params["se"].append(line_data[1:])
        if line.find("add_tm") != -1:  # add_tm  test_mode  1
            line_data = line.split()
            atpg_params["tm"].append(line_data[1:])
        if line.find("identify add rst") != -1:  # add_tm  test_mode  1
            line_data = data[line_idx + 1].split()
            atpg_params["rst"].append(line_data[1])
        line_idx = line_idx + 1
    return atpg_params


def get_tmax_atpg_test_script(script_params_obj):
    atpg_params = get_scinfo_from_atpg_conf(script_params_obj["drc_cfg_path"]
                                            .replace("${case_dir}", script_params_obj["case_dir"])
                                            .replace("${top_name}", script_params_obj["top_name"]))
    # "clk": [[]],
    # "master_clk": "",
    # "scan_chain": [[]],
    # "pi_constraint": [[]],
    # "se": [[]],
    # "tm": [[]],
    # "rst": [],
    insert_constraints_list = []
    for k in atpg_params:
        atpg_p_item = atpg_params[k]
        if k == "clk":
            for clk_item in atpg_p_item:
                cons_str = "add_clocks ${offset_value} { ${clk_name} } ${if_shift} -timing { 100 50 80 40 } -unit ns"
                cons_str = cons_str.replace("${offset_value}", clk_item[1])
                cons_str = cons_str.replace("${clk_name}", clk_item[0])
                if clk_item[0] == atpg_params["master_clk"]:
                    cons_str = cons_str.replace("${if_shift}", "-shift")
                else:
                    cons_str = cons_str.replace("${if_shift}", "")
                insert_constraints_list.append(cons_str)
                if clk_item[0] in atpg_params["rst"]:
                    insert_constraints_list.append("add_pi_constraints {} {}".format(clk_item[1], clk_item[0]))
        if k == "scan_chain":
            sc_idx = 0
            for sc_item in atpg_p_item:
                cons_str = "add_scan_chain sc{} {} {}".format(sc_idx, sc_item[1], sc_item[2])
                insert_constraints_list.append(cons_str)
                sc_idx = sc_idx + 1
        if k == "pi_constraint":
            for pi_cons_item in atpg_p_item:
                cons_str = "add_pi_constraints {} {}".format(pi_cons_item[1], pi_cons_item[0])
                insert_constraints_list.append(cons_str)
        if k == "se":
            for se_item in atpg_p_item:
                cons_str = "add_scan_enables {} {}".format(se_item[1], se_item[0])
                insert_constraints_list.append(cons_str)
        if k == "tm":
            for tm_item in atpg_p_item:
                cons_str = "add_pi_constraints {} {}".format(tm_item[1], tm_item[0])
                insert_constraints_list.append(cons_str)

    tmax_report_log_path = "${out_folder_path}/${top_name}/${top_name}_tmax_report.log" \
        .replace("${out_folder_path}", script_params_obj["out_folder_path"]) \
        .replace("${top_name}", script_params_obj["top_name"])

    insert_constraints_str = "\n".join(insert_constraints_list)
    tmax_script_str = """\
read_netlist ${netlist_file_path}
read_netlist ${lib_path}
run_build_model ${top_name}
${insert_constraints}
run_drc
add_faults -all
set_patterns -external ${out_folder_path}/${top_name}/${top_name}.stil -sensitive
run_fault_sim -ndetects 1
write_faults ${tmax_report_log_path} -summary -replace
exit
"""
    for netlist_path in script_params_obj["netlist_file_path"]:
        t_netlist_path = netlist_path.replace("${case_dir}", script_params_obj["case_dir"])\
            .replace("${top_name}", script_params_obj["top_name"])
        if os.path.exists(t_netlist_path):
            tmax_script_str = tmax_script_str.replace("${netlist_file_path}", t_netlist_path)
            break

    tmax_script_str = tmax_script_str.replace("${insert_constraints}", insert_constraints_str) \
        .replace("${lib_path}", script_params_obj["lib_path"]) \
        .replace("${case_dir}", script_params_obj["case_dir"]) \
        .replace("${out_folder_path}", script_params_obj["out_folder_path"]) \
        .replace("${top_name}", script_params_obj["top_name"]) \
        .replace("${tmax_report_log_path}", tmax_report_log_path)
    return [tmax_script_str, tmax_report_log_path]


def compare_compacted_pat_with_ori_pat(script_path, ori_pat_log_path, compacted_pat_log_path, script_params_obj):
    script_fd = open(script_path, "w")
    script_fd.writelines(get_final_replaced_script_str(get_sim_test_script(), script_params_obj)
                         .replace(".pat", "_compacted.pat"))
    print_log("write {} done".format(script_path))
    script_fd.close()
    cmd_line = "{} -e {} -o {}".format(exe_path, script_path, compacted_pat_log_path)
    print_log(cmd_line)
    os.popen(cmd_line)

    log_fd = open(ori_pat_log_path)
    log_data = log_fd.readlines()
    print_log("Ori pattern fault coverage:")
    for line in log_data:
        if line.find("Pattern Nums") != -1 or line.find("fault coverage") != -1:
            print_log(line, False)
    log_fd.close()
    print_log("Compacted pattern fault coverage:")
    log_fd = open(compacted_pat_log_path)
    log_data = log_fd.readlines()
    for line in log_data:
        if line.find("Pattern Nums") != -1 or line.find("fault coverage") != -1:
            print_log(line, False)
    log_fd.close()


def tmax_coverage_test(script_params_obj, script_path, log_path):
    script_fd = open(script_path, "w")
    # tmax coverage test
    script_fd.writelines(get_final_replaced_script_str(get_atpg_test_script(), script_params_obj))
    print_log("write {} done".format(script_path))
    script_fd.close()

    cmd_line = "{} -e {} -o {}".format(exe_path, script_path, log_path)
    print_log(cmd_line)
    os.popen(cmd_line)

    tmax_tcl_path = tmax_path_exa.replace("${script_folder_path}", script_folder_path) \
        .replace("${top_name}", script_params_obj["top_name"])
    tmax_script_fd = open(tmax_tcl_path, "w")
    [tmax_script_str, tmax_report_log_path] = get_tmax_atpg_test_script(script_params_obj)
    tmax_script_fd.writelines(tmax_script_str)
    tmax_script_fd.close()
    print_log("write {} done".format(tmax_tcl_path))
    cmd_line = "tmax -s {}".format(tmax_tcl_path)
    print_log(cmd_line)
    os.popen(cmd_line)
    print_log("tmax faults report: {}".format(tmax_report_log_path))

    tmax_report_fd = open(tmax_report_log_path)
    tmax_report_data = tmax_report_fd.readlines()
    print_log ("TMAX faults report:\n{}".format("".join(tmax_report_data)))
    tmax_report_fd.close()
    ictest_report_fd = open(log_path)
    ictest_report_data = ictest_report_fd.readlines()
    line_idx = 0
    for line in ictest_report_data:
        if line.find("test coverage") != -1:
            print_log ("ICTEST faults report:\n{}".format("".join(ictest_report_data[line_idx - 13: line_idx + 2])))
        line_idx = line_idx + 1
    ictest_report_fd.close()


def write_tcl_and_run_ictest(tcl_path, log_path, script_str):
    script_fd = open(tcl_path, "w")
    script_fd.writelines(script_str)
    print_log("write {} done".format(tcl_path))
    script_fd.close()
    cmd_line = "{} -e {} -o {}".format(exe_path, tcl_path, log_path)
    print_log(cmd_line)
    os.popen(cmd_line)


def all_test(script_params_obj):
    for cir_name in script_params_obj["cir_names"]:
        script_params_obj["top_name"] = cir_name
        print_log("----------------------------run {}----------------------------".format(cir_name))
        log_path = log_path_exa.replace("${out_folder_path}", script_params_obj["out_folder_path"]) \
            .replace("${top_name}", script_params_obj["top_name"])
        script_path = script_path_exa.replace("${script_folder_path}", script_folder_path) \
            .replace("${top_name}", script_params_obj["top_name"])

        print_log("----------------------------ATPG Test----------------------------")
        print_log("running  [set_fault --collapsed true]             test")
        print_log("running  [run_learning -r]                        test")
        print_log("running  [comb_loop_check]                        test")
        print_log("running  [netlist_levelize --report_levelize]     test")
        print_log("running  [run_atpg --report_ffr]                  test")
        print_log("running  [dump_scoap]                             test")
        print_log("running  [run_atpg --report_spop]                 test")
        print_log("running  [run_atpg]                               test")
        tmp_script_path = script_path.replace(".tcl", "_atpg.tcl")
        tmp_log_path = log_path.replace(".log", "_atpg.log")
        write_tcl_and_run_ictest(tmp_script_path,
                                 tmp_log_path,
                                 get_final_replaced_script_str(get_atpg_test_script(), script_params_obj))

        print_log("")
        print_log("running  [run_learning -s]                        test")
        print_log("running  [dump_scoap --COP]                       test")
        tmp_script_path = script_path.replace(".tcl", "_atpg_static_learning_dump_cop.tcl")
        tmp_log_path = log_path.replace(".log", "_atpg_static_learning_dump_cop.log")
        write_tcl_and_run_ictest(tmp_script_path,
                                 tmp_log_path,
                                 get_final_replaced_script_str(get_atpg_test_script2(), script_params_obj))

        print_log("")
        print_log("----------------------------Sim Test----------------------------")
        print_log("running  [gsim --report_event_queue]              test")
        print_log("running  [gsim --pattern_per_sim 1]               test")
        print_log("running  [fsim --pattern_per_sim 1                test")
        tmp_script_path = script_path.replace(".tcl", "_serial_sim.tcl")
        tmp_log_path = log_path.replace(".log", "_serial_sim.log")
        sim_log_path = tmp_log_path
        write_tcl_and_run_ictest(tmp_script_path,
                                 tmp_log_path,
                                 get_final_replaced_script_str(get_sim_test_script(), script_params_obj))

        print_log("")
        print_log("----------------------------Pattern Compaction Test----------------------------")
        print_log("running  [pattern_compaction]                     test")
        print_log("running  [pattern_compaction compare]             test")
        tmp_script_path = script_path.replace(".tcl", "_pattern_compaction.tcl")
        tmp_log_path = log_path.replace(".log", "_pattern_compaction.log")
        write_tcl_and_run_ictest(tmp_script_path,
                                 tmp_log_path,
                                 get_final_replaced_script_str(get_pattern_compaction_test_script(), script_params_obj))
        tmp_script_path = script_path.replace(".tcl", "_sim_compacted_pattern.tcl")
        tmp_log_path = log_path.replace(".log", "_sim_compacted_pattern.log")
        compare_compacted_pat_with_ori_pat(tmp_script_path, sim_log_path, tmp_log_path, script_params_obj)

        print_log("")
        print_log("running  [gsim --pattern_per_sim 64]              test")
        print_log("running  [fsim --pattern_per_sim 64]              test")
        tmp_script_path = script_path.replace(".tcl", "_parallel_sim.tcl")
        tmp_log_path = log_path.replace(".log", "_parallel_sim.log")
        write_tcl_and_run_ictest(tmp_script_path,
                                 tmp_log_path,
                                 get_final_replaced_script_str(get_sim_test_script2(), script_params_obj))

        print_log("")
        print_log("running  [fsim --pattern_per_sim 1 --proofs]      test")
        tmp_script_path = script_path.replace(".tcl", "_proofs_fsim.tcl")
        tmp_log_path = log_path.replace(".log", "_proofs_fsim.log")
        write_tcl_and_run_ictest(tmp_script_path,
                                 tmp_log_path,
                                 get_final_replaced_script_str(get_sim_test_script3(), script_params_obj))
        print_log("")
        print_log("running  [fsim --thread_nums 2]                   test")
        tmp_script_path = script_path.replace(".tcl", "_multi_thread_fsim.tcl")
        tmp_log_path = log_path.replace(".log", "_multi_thread_fsim.log")
        write_tcl_and_run_ictest(tmp_script_path,
                                 tmp_log_path,
                                 get_final_replaced_script_str(get_sim_test_script4(), script_params_obj))
        print_log("")
        print_log("running  [fsim --pattern_per_sim 64 --ffr]        test")
        tmp_script_path = script_path.replace(".tcl", "_ffr_fsim.tcl")
        tmp_log_path = log_path.replace(".log", "_ffr_fsim.log")
        write_tcl_and_run_ictest(tmp_script_path,
                                 tmp_log_path,
                                 get_final_replaced_script_str(get_sim_test_script5(), script_params_obj))

        # print_log("")
        # print_log("----------------------------TMAX Test----------------------------")
        # tmax_coverage_test(script_params_obj, script_path, log_path)

        print_log("----------------------------run {} done----------------------------".format(cir_name))
        print_log("")


def gen_all_alg_log_sum(script_params_obj, s_log_path):
    print_log("Start to read all logs and generate summary")
    log_path = log_path_exa.replace("${out_folder_path}", script_params_obj["out_folder_path"]) \
        .replace("${top_name}", "*")

    if not os.path.exists(s_log_path):
        os.popen("touch {}".format(s_log_path))
    script_log_fd = open(s_log_path, "w")
    script_log_fd.close()
    tmp_log_path = log_path.replace(".log", "_atpg.log")
    os.popen("echo \"----------------------------1. netlist levelize ----------------------------\" >> {}".format(s_log_path))
    cmd_line = " grep -A 3 \"Start netlist levelize\" {} >> {}".format(tmp_log_path, s_log_path)
    os.popen(cmd_line)

    os.popen("echo \"----------------------------2. run learning -r ----------------------------\" >> {}".format(s_log_path))
    cmd_line = " grep -A 3 \"Begin run learning\" {} >> {}".format(tmp_log_path, s_log_path)
    os.popen(cmd_line)

    os.popen("echo \"----------------------------3. comb loop check ----------------------------\" >> {}".format(s_log_path))
    cmd_line = " grep -A 3 \"Begin comb loop check\" {} >> {}".format(tmp_log_path, s_log_path)
    os.popen(cmd_line)

    os.popen("echo \"---------------------------4. eqv faults ----------------------------\" >> {}".format(s_log_path))
    cmd_line = " grep -A 5 \"Start Generate Eqv SAFs\" {} >> {}".format(tmp_log_path, s_log_path)
    os.popen(cmd_line)

    os.popen("echo \"---------------------------5. ATPG FFRs ----------------------------\" >> {}".format(s_log_path))
    cmd_line = " grep -A 3 \"Start Find Free Fanout Region\" {} >> {}".format(tmp_log_path, s_log_path)
    os.popen(cmd_line)

    os.popen("echo \"---------------------------6. ATPG SPOP ----------------------------\" >> {}".format(s_log_path))
    script_log_fd = open(s_log_path, "a")
    for cir_name in script_params_obj["cir_names"]:
        script_log_fd.write(cir_name + ": \n")
        stmp_log_path = tmp_log_path.replace("*", cir_name)
        stmp_log_fd = open(stmp_log_path)
        line_data = stmp_log_fd.readlines()
        found = False
        for line in line_data:
            if line.find("SPOP REPORT:") != -1:
                found = True
            if found:
                script_log_fd.writelines(line)
            if line.find("ATPG End ...") != -1:
                found = False
        stmp_log_fd.close()
    script_log_fd.close()

    tmp_log_path = log_path.replace(".log", "_atpg_static_learning_dump_cop.log")
    os.popen("echo \"----------------------------7. run learning -s ----------------------------\" >> {}".format(script_log_path))
    cmd_line = " grep -A 3 \"Begin run learning\" {} >> {}".format(tmp_log_path, s_log_path)
    os.popen(cmd_line)

    tmp_log_path = log_path.replace(".log", "_pattern_compaction.log")
    os.popen("echo \"----------------------------8. pattern compaction ----------------------------\" >> {}".format(script_log_path))
    cmd_line = " grep -A 3 \"Begin pattern compaction\" {} >> {}".format(tmp_log_path, s_log_path)
    os.popen(cmd_line)
    tmp_log_path = log_path.replace(".log", "_serial_sim.log")
    cmd_line = "echo \"Ori pattern fault coverage: \\n\" >> {}".format(s_log_path)
    os.popen(cmd_line)
    cmd_line = " grep \"fault coverage\" {} >> {}".format(tmp_log_path, s_log_path)
    os.popen(cmd_line)
    tmp_log_path = log_path.replace(".log", "_sim_compacted_pattern.log")
    cmd_line = "echo \"Compacted pattern fault coverage: \\n\" >> {}".format(s_log_path)
    os.popen(cmd_line)
    cmd_line = " grep \"fault coverage\" {} >> {}".format(tmp_log_path, s_log_path)
    os.popen(cmd_line)

    tmp_log_path = log_path.replace(".log", "_serial_sim.log")
    os.popen("echo \"----------------------------9. serial fault sim ----------------------------\" >> {}".format(script_log_path))
    cmd_line = " grep -A 13 \"fault class\" {} >> {}".format(tmp_log_path, s_log_path)
    os.popen(cmd_line)

    tmp_log_path = log_path.replace(".log", "_parallel_sim.log")
    os.popen("echo \"----------------------------10. parallel fault sim ----------------------------\" >> {}".format(script_log_path))
    cmd_line = " grep -A 13 \"fault class\" {} >> {}".format(tmp_log_path, s_log_path)
    os.popen(cmd_line)

    tmp_log_path = log_path.replace(".log", "_proofs_fsim.log")
    os.popen("echo \"----------------------------11. proofs fault sim ----------------------------\" >> {}".format(script_log_path))
    cmd_line = " grep -A 13 \"fault class\" {} >> {}".format(tmp_log_path, s_log_path)
    os.popen(cmd_line)

    tmp_log_path = log_path.replace(".log", "_multi_thread_fsim.log")
    os.popen("echo \"----------------------------12. multi thread fault sim ----------------------------\" >> {}".format(script_log_path))
    cmd_line = " grep -A 13 \"fault class\" {} >> {}".format(tmp_log_path, s_log_path)
    os.popen(cmd_line)

    tmp_log_path = log_path.replace(".log", "_ffr_fsim.log")
    os.popen("echo \"----------------------------12. ffr fault sim ----------------------------\" >> {}".format(script_log_path))
    cmd_line = " grep -A 13 \"fault class\" {} >> {}".format(tmp_log_path, s_log_path)
    os.popen(cmd_line)
    print_log("Finish generate summary, path: {}".format(s_log_path))


def print_log(line, default_enter=True):
    if default_enter:
        if global_log_fd:
            global_log_fd.write(line)
            global_log_fd.write("\n")
        print(line)
    else:
        if global_log_fd:
            global_log_fd.write(line)
        print line,


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("-o", "--output_log", help="log file path")
    args = parser.parse_args()
    global_log_path = args.output_log
    global_log_fd = None
    if global_log_path:
        global_log_fd = open(global_log_path, "w")
    all_test(new_case_script_obj)
    script_log_path = "./TestShell_alg_sum.log"
    # gen_all_alg_log_sum(new_case_script_obj, script_log_path)
    if global_log_fd:
        global_log_fd.close()

