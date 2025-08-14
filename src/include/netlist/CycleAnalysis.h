// SPDX-FileCopyrightText: 2023-2025 CASTest Corporation Limited
// SPDX-FileCopyrightText: 2023-2025 Institute of Computing Technology, Chinese Academy of Sciences
// SPDX-License-Identifier: LGPL-v3
#ifndef ICTEST_CYCLEANALYSIS_H
#define ICTEST_CYCLEANALYSIS_H
#include "stack"
#include "vector"
namespace ictest {
    constexpr int32_t INVALID_IDX = std::numeric_limits<int32_t>::max();
    class CycleAnalysis {
    public:
        std::vector<int32_t> dfn_;
        std::vector<int32_t> low_dfn_;
        std::vector<int32_t> node_stk_;
        //  std::vector<int> size;
        std::vector<int32_t> node_id2scc_id_;
        std::vector<std::vector<int32_t>> succ_;
        //  std::vector<ictest::small_vector<int, 4>> pre;
        std::vector<std::vector<int32_t>> scc_ids_;
        std::vector<uint8_t> in_stk_;
        std::vector<int32_t> params_;
        std::vector<int32_t> node_func_;
        int32_t node_size_;
        int32_t time_{0};
        int32_t scc_id_{0};

        explicit CycleAnalysis(int32_t node_size) {
            node_size_ = node_size + 1;
            dfn_.resize(node_size_);
            low_dfn_.resize(node_size_);
            in_stk_.resize(node_size_);
            //    size.resize(node_size_);
            //    scc.resize(node_size_);
            succ_.resize(node_size_);
            //    if(node_size>300000){
            params_.reserve(node_size / 4);
            node_func_.reserve(node_size / 4);
            node_stk_.reserve(node_size / 4);
            //    }
            //    pre.resize(node_size_);
        }
        void Connect(int32_t from, int32_t to) {
            //    pre[to].emplace_back(from);
            succ_[from].emplace_back(to);
        }
        void Tarjan(int32_t u) {
            ++time_;
            dfn_[u] = low_dfn_[u] = time_;
            node_stk_.emplace_back(u);
            in_stk_[u] = 1;
            for (auto& v: succ_[u]) {
                if (!dfn_[v]) {
                    Tarjan(v);
                    low_dfn_[u] = std::min(low_dfn_[v], low_dfn_[u]);

                } else if (in_stk_[v]) {
                    low_dfn_[u] = std::min(low_dfn_[u], low_dfn_[v]);// y还在栈中
                }
            }
            if (dfn_[u] == low_dfn_[u]) {// u是scc的根
                bool stop_pop = false;
                scc_id_++;
                std::vector<int32_t> s;
                while (!stop_pop) {// may be do while is better
                    int32_t top = node_stk_.back();
                    node_stk_.pop_back();
                    s.emplace_back(top);
                    in_stk_[top] = 0;
                    //        scc[top] = scc_id;
                    //        ++size[scc_id];
                    if (u == top) {
                        stop_pop = true;
                    }
                }
                if (s.size() > 1) {
                    scc_ids_.emplace_back(s);
                }
            }
        }

        void TarjanNRE(int32_t v) {
            begin_visit(v);
            while (!node_func_.empty()) {
                int32_t curr_node = node_func_.back();
                if (params_.back() == succ_[curr_node].size()) {//离开
                    finish_visit(curr_node);                    //回到父节点，放到这里是需要父节点信息，所以在退栈时记录子
                    if (!node_func_.empty()) {
                        back_from_child(curr_node, node_func_.back());
                    }
                    //        else {
                    //          //退出函数v节点 end of all
                    //        }
                    continue;
                }
                //去子空间
                int32_t succ_nid = succ_[curr_node][params_.back()];
                params_.back()++;
                if (!dfn_[succ_nid]) {
                    begin_visit(succ_nid);
                    continue;
                } else if (in_stk_[succ_nid]) {
                    low_dfn_[curr_node] = std::min(low_dfn_[succ_nid], low_dfn_[curr_node]);
                }
            }
        }
        //
        void FindAllSimpleCycle(PrimNetlist* pnlist) {
            //alloc mem
            m_is_deleted_.resize(node_size_, false);
            curr_node_blocked_nodes_.resize(node_size_);
            m_is_current_blocked_.resize(node_size_, false);
            SetSCCID();
            for(auto node_id=0;node_id<node_size_-1;++node_id){
                if(node_id2scc_id_[node_id]!=INVALID_IDX){// && pnlist->GetPrimNetlist()[node_id]->GetGType()==GType::G_DFF
                    Findcycles(pnlist,node_id,node_id);
                    assert(path_stack_.empty());
                    assert(!seq_ele_num);
                    m_is_deleted_[node_id]=true;
                }
            }
        }

        auto GetAllSimpleCycles() {
            return all_cycles_;
        }
    private:
        // u.d 压栈
        void begin_visit(int32_t v) {
            ++time_;
            dfn_[v] = low_dfn_[v] = time_;
            node_stk_.emplace_back(v);
            in_stk_[v] = 1;
            params_.emplace_back(0);
            node_func_.emplace_back(v);
        }

        //离开一个节点 回到另一个节点
        // u.f 退栈
        void finish_visit(int32_t node) {
            if (dfn_[node] == low_dfn_[node]) {// node是scc的根
                bool stop_pop = false;
                scc_id_++;
                std::vector<int32_t> s;
                while (!stop_pop) {// may be do while is better
                    int32_t top = node_stk_.back();
                    node_stk_.pop_back();

                    in_stk_[top] = 0;
                    //        scc[top] = scc_id;
                    //        ++size[scc_id];
                    if (node == top) {
                        stop_pop = true;
                    }
                    if (!stop_pop || !s.empty()) {// avoid scc size=1 but malloc;//todo
                                                  // find node == top idx first
                        s.emplace_back(top);
                    }
                }
                if (!s.empty()) {
                    //        assert(s.size() > 1);
                    scc_ids_.emplace_back(s);
                }
            }
            params_.pop_back();
            node_func_.pop_back();
        }

        void back_from_child(int32_t child, int32_t fa) {//处理信息
            low_dfn_[fa] = std::min(low_dfn_[child], low_dfn_[fa]);
        }

        void unblocked(int32_t node_id){
            m_is_current_blocked_[node_id]= false;
            if(!curr_node_blocked_nodes_[node_id].empty()){
                for(int32_t be_blocked_node_id: curr_node_blocked_nodes_[node_id]){
                    if(m_is_current_blocked_[be_blocked_node_id]) {
                        unblocked(be_blocked_node_id);
                    }
                }
                curr_node_blocked_nodes_[node_id].clear();
            }
        }
        int32_t firs_dff_id{INVALID_IDX};
        bool Findcycles(PrimNetlist* pnlist,int32_t start, int32_t cur) {//has bug
//            int32_t curr_scc_id=node_id2scc_id_[start];
            bool find_cycle = false;
//            bool has_same_graph=false;
//            path_stack_.emplace_back(cur);
//            if(pnlist->GetPrimNetlist()[cur]->GetGType()==GType::G_DFF || pnlist->GetPrimNetlist()[cur]->GetGType()==GType::G_DLAT){
//                seq_ele_num++;
//                firs_dff_id=cur;
//            }
//            m_is_current_blocked_[cur] = true;
//            for (auto next_node: succ_[cur]) {
//                if (!is_in_sub_graph(curr_scc_id,next_node)) {
//                    continue;
//                }
//                has_same_graph=true;
//                if (next_node == start) {
//                    all_cycles_.push_back(path_stack_);
//                    all_cycles_.back().emplace_back(next_node);
//                    find_cycle = true;
//                } else if (!m_is_current_blocked_[next_node]) {
//                    auto logic_type=pnlist->GetPrimNetlist()[next_node]->GetGType();
//                    if(seq_ele_num){
//                        if(logic_type==GType::G_DFF || logic_type==GType::G_DLAT){
//                            m_is_current_blocked_[next_node]=true;
//                            seq_blocked.emplace_back(next_node);
////                            curr_node_blocked_nodes_[firs_dff_id].emplace_back(next_node);
//                            continue;
//                        }
//                    }
//                    bool flag=Findcycles(pnlist,start,next_node);
//                    find_cycle = flag || find_cycle;
//                }
//            }
//            if (find_cycle) {
//                unblocked(cur);
//            } else if(has_same_graph){
//                for (auto node_id: succ_[cur]) {
//                    if (is_in_sub_graph(curr_scc_id,node_id)) {
////                        assert(m_is_current_blocked_[node_id]);
//                        curr_node_blocked_nodes_[node_id].push_back(cur);
//                    }
//                }
//            }
//            path_stack_.pop_back();
//            if(cur==firs_dff_id){
//                seq_ele_num--;
//                firs_dff_id=INVALID_IDX;
////                unblocked(cur);
//                for(auto dff:seq_blocked){
//                    m_is_current_blocked_[dff]=false;
//                }
//            }
            return find_cycle;
        }

        void SetSCCID(){
            int32_t scc_id=0;
            node_id2scc_id_.resize(node_size_, INVALID_IDX);
            for(auto& scc:scc_ids_){
                for(auto node:scc){
                    node_id2scc_id_[node]=scc_id;
                }
                scc_id++;
            }
        }
        auto is_in_sub_graph(int32_t curr_scc_id,int32_t node_id)->bool{
          if (m_is_deleted_[node_id] || node_id2scc_id_[node_id] != curr_scc_id) {
              return false;
          }
          return true;
        };
    private:
        std::vector<int32_t> seq_blocked;
        std::vector<int32_t> path_stack_;
        std::vector<bool> m_is_current_blocked_;
        std::vector<bool> m_is_deleted_;
        std::vector<std::vector<int32_t>> curr_node_blocked_nodes_;
        std::vector<std::vector<int32_t>> all_cycles_;
        int32_t seq_ele_num=0;
    };
}// namespace ictest
#endif// ICTEST_CYCLEANALYSIS_H
