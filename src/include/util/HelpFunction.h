// SPDX-FileCopyrightText: 2023-2025 CASTest Corporation Limited
// SPDX-FileCopyrightText: 2023-2025 Institute of Computing Technology, Chinese Academy of Sciences
// SPDX-License-Identifier: LGPL-v3
#ifndef ICTEST_HELPFUNCTION_H
#define ICTEST_HELPFUNCTION_H

#include <functional>
#include <filesystem>
#include <string>
#include <fstream>
#include <ios>
#include "json_fwd.hpp"
namespace ictest {
    template<class FuncSig>
    struct DFTFunction {
        static_assert(!std::is_same_v<FuncSig, FuncSig>, "Not a func sig");
    };
    //just try to know how much cost with function dynamic polymorphism
    template<class RET, class ...Args>
    struct DFTFunction<RET(Args...)> {
        DFTFunction() = default;

        RET operator()(Args&&... args) const {
          return base_func_->Call(std::forward<Args>(args)...);
        }

        template<class Func, class = std::enable_if_t<std::is_invocable_r_v<RET, Func &, Args...>>>
                DFTFunction(Func f):base_func_(std::make_unique<FuncImpl<Func>>(std::move(f))) {};//explicit may make lambda not work
    private:
        struct FuncBase {
            virtual  ~FuncBase() = default;

            virtual RET Call(Args&& ...argc) = 0;
        };

        template<class FuncIns>
        struct FuncImpl : FuncBase {
            explicit FuncImpl(FuncIns f) : func_ins_{std::move(f)} {}

            FuncIns func_ins_;

            RET Call(Args&& ...argc) override {
//              return std::invoke(func_ins_,std::forward<Args>(argc)...);
              return func_ins_(std::forward<Args>(argc)...);
            }
        };
    private:
        std::unique_ptr<FuncBase> base_func_;
    };
    bool OpenAndWrite(
            const std::filesystem::path &file_path,
            const std::function<bool(std::ostream &os)> &writter,
            std::_Ios_Openmode write_mode = std::ios_base::out | std::ios_base::trunc)noexcept;

    void FlattenJson(const nlohmann::ordered_json &source, std::string &result, const std::string &joint);
}
#endif //ICTEST_HELPFUNCTION_H
