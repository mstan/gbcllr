// The desktop app's donor cartridges live in the player's one shared library:
// recomp-ui's per-user cartridge store, the same file n64llr titles use. A
// Crystal chosen for Yellow in one profile is found by every other profile and
// title that declares it. Only paths and identities are stored.
#include "native_data.hpp"
#include "recomp_cartridge_store.h"
#include <string>
#include <vector>

void desktop_use_shared_cartridge_store() {
    using State=gbcllr::NativeDataSourceLibrary::State;
    gbcllr::NativeDataSourceLibrary library;
    library.find=[](const gbcllr::NativeDataSourceRequirement& requirement,std::string& path) {
        const std::string sha(requirement.sha256);std::vector<char> found(1<<16);
        const auto state=recomp_cartridge_store_lookup(nullptr,sha.c_str(),found.data(),found.size());
        path=state==RECOMP_CARTRIDGE_NONE?std::string{}:std::string(found.data());
        switch(state){
        case RECOMP_CARTRIDGE_VALID:return State::valid;
        case RECOMP_CARTRIDGE_MISSING:return State::missing;
        case RECOMP_CARTRIDGE_CHANGED:return State::changed;
        case RECOMP_CARTRIDGE_UNREACHABLE:return State::unreachable;
        default:return State::none;
        }
    };
    library.remember=[](const gbcllr::NativeDataSourceRequirement& requirement,const std::string& path) {
        const std::string sha(requirement.sha256),name(requirement.name);char error[256]{};
        return recomp_cartridge_store_remember(nullptr,path.c_str(),sha.c_str(),0,name.c_str(),error,sizeof error)==1;
    };
    library.forget_invalid=[](const gbcllr::NativeDataSourceRequirement& requirement) {
        const std::string sha(requirement.sha256);recomp_cartridge_store_forget_invalid(nullptr,sha.c_str());
    };
    gbcllr::use_native_data_source_library(std::move(library));
}
