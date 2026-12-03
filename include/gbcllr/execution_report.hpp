#pragma once
#include <gbcllr/machine.hpp>
#include <iomanip>
#include <iostream>
#include <locale>
#include <sstream>
#include <string_view>
#include <utility>

namespace gbcllr {
// App-owned exit accounting, including exceptions and return-to-launcher.
// Count retired guest instructions, not dispatch attempts, cycles or host work.
// The current generated path specializes opcodes; this is not game-level HLE.
template<class Snapshot> class ExecutionExitReport {
    std::string_view context_;
    Snapshot snapshot_;
    bool enabled_;
public:
    ExecutionExitReport(std::string_view context,Snapshot snapshot,bool enabled=true)
        :context_(context),snapshot_(std::move(snapshot)),enabled_(enabled) {
        if(enabled_)std::clog<<"Execution backend: opcode-specialization with interpreted fallback ("<<context_<<")\n";
    }
    ExecutionExitReport(const ExecutionExitReport&)=delete;
    ~ExecutionExitReport() noexcept {
        if(!enabled_)return;
        try {
            uint64_t native=0,interpreted=0;
            for(const auto& stats:snapshot_()) {
                native+=stats.instructions_native;
                interpreted+=stats.instructions_fallback;
            }
            const long double total=static_cast<long double>(native)+interpreted;
            std::ostringstream line;line.imbue(std::locale::classic());
            line<<"Execution share ("<<context_<<"): native="<<native
                <<" interpreted="<<interpreted<<" total="<<std::fixed<<std::setprecision(0)<<total
                <<" native_share="<<std::setprecision(2)<<(total?100.0L*native/total:0.0L)
                <<"% implementation=opcode-specialization\n";
            std::clog<<line.str();
        } catch(...) {
            std::clog<<"Execution share ("<<context_<<"): unavailable\n";
        }
    }
};
}
