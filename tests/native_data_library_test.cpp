// Donor cartridges through the shared per-user cartridge library (recomp-ui's
// store, as the desktop app installs it): a picked donor is remembered; a
// profile without its own choice finds it by the declared SHA-256 and the
// original-image check runs on it; a profile's valid choice wins; a missing
// remembered file is reported and removed; --content-rom is not remembered.
#include "../src/native_data.hpp"
#include "recomp_cartridge_store.h"
#include <gbcllr/title.hpp>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

void desktop_use_shared_cartridge_store();

namespace {
gbcllr::TitleContentSource sources[1];
gbcllr::TitleVariant variants[1];
const gbcllr::TitleDefinition definition{"native-data-library","Native data library","main",variants};
void check(bool v,const std::string& message){if(!v)throw std::runtime_error(message);std::cout<<"ok   "<<message<<'\n';}
std::string text(const std::filesystem::path& p){auto u=p.u8string();return {u.begin(),u.end()};}
std::filesystem::path utf8(const std::string& s){return std::filesystem::path(std::u8string(s.begin(),s.end()));}
size_t entries(){return size_t(recomp_cartridge_store_list(nullptr,nullptr,nullptr));}
std::string remembered(){
    std::string path;
    recomp_cartridge_store_list(nullptr,[](void* ctx,const RecompCartridgeEntry* e){*static_cast<std::string*>(ctx)=e->path;return 1;},&path);
    return path;
}
}
namespace gbcllr { // Link seam: replaces the library's empty compiled title.
const TitleDefinition& title_definition(){return definition;}
const TitleVariant* title_variant(std::string_view sha256){return sha256==variants[0].sha256?&variants[0]:nullptr;}
}
int main(int argc,char** argv){try{
    using namespace gbcllr;
    check(argc==2,"usage: native-data-library-test WORK");
    const auto root=std::filesystem::absolute(argv[1])/std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto roms=root/utf8("Pok\xC3\xA9mon \xE6\x97\xA5");std::filesystem::create_directories(roms);
#ifdef _WIN32
    _wputenv_s(L"APPDATA",(root/"appdata").c_str()); // The per-user store of this run.
#else
    setenv("XDG_DATA_HOME",(root/"xdg").c_str(),1);
#endif
    std::vector<uint8_t> donor(0x8000),other(0x8000);
    for(size_t i=0;i<donor.size();++i){donor[i]=uint8_t(i*7+1);other[i]=uint8_t(i*5+3);}
    const auto picked=roms/utf8("Crystal \xC3\xA9.gbc"),second=roms/"Crystal copy.gbc",wrong=roms/"Other.gbc";
    write_file_atomic(picked,donor);write_file_atomic(second,donor);write_file_atomic(wrong,other);
    static const std::string identity=sha256(donor),name="Pok\xC3\xA9mon Crystal (English v1.1)";
    sources[0]={"crystal-en-1.1",name,identity};
    variants[0].key="main";variants[0].title="Native data library";variants[0].sha256="00";variants[0].content_sources=sources;
    desktop_use_shared_cartridge_store();

    // Picker: a wrong file names the expected cartridge; a valid one is remembered.
    std::string refusal;
    try{add_native_data_source(wrong,"crystal-en-1.1",NativeDataSourceOrigin::picker);}catch(const std::exception& e){refusal=e.what();}
    check(refusal=="That file is not "+name+". Choose your original "+name+" cartridge.","mismatch names the expected cartridge: "+refusal);
    check(entries()==0,"a refused file is not remembered");
    add_native_data_source(picked,"crystal-en-1.1",NativeDataSourceOrigin::picker);
    check(entries()==1&&remembered()==text(std::filesystem::absolute(picked)),"the picked donor is remembered with its UTF-8 path");

    // Another profile (no choice of its own) resolves it through the library.
    remove_native_data_source("crystal-en-1.1");
    check(native_data_source_path("crystal-en-1.1").empty(),"a fresh profile starts without a donor");
    resolve_native_data_sources();
    check(native_data_source_path("crystal-en-1.1")==text(std::filesystem::absolute(picked)),"a fresh profile finds the remembered donor");

    // A profile's own valid choice wins and does not replace the library's copy.
    remove_native_data_source("crystal-en-1.1");
    add_native_data_source(second,"crystal-en-1.1",NativeDataSourceOrigin::profile);
    resolve_native_data_sources();
    check(native_data_source_path("crystal-en-1.1")==text(std::filesystem::absolute(second)),"an explicit profile choice wins");
    check(remembered()==text(std::filesystem::absolute(picked)),"a profile choice does not replace a usable remembered copy");

    // The remembered file is deleted: reported, removed, nothing selected.
    remove_native_data_source("crystal-en-1.1");
    std::filesystem::remove(picked);
    resolve_native_data_sources();
    check(native_data_source_path("crystal-en-1.1").empty(),"a missing remembered donor is not selected");
    check(native_data_source_note("crystal-en-1.1").find("is missing")!=std::string::npos,"the missing donor is reported: "+native_data_source_note("crystal-en-1.1"));
    check(entries()==0,"the missing entry is removed from the library");

    // A profile's saved choice joins an empty library once.
    add_native_data_source(second,"crystal-en-1.1",NativeDataSourceOrigin::profile);
    check(entries()==1&&remembered()==text(std::filesystem::absolute(second)),"a profile's earlier pick joins the empty library");
    check(native_data_source_note("crystal-en-1.1").empty(),"a new choice clears the old report");

    // --content-rom is for this run only.
    std::error_code ignored;std::filesystem::remove_all(root/"appdata",ignored);std::filesystem::remove_all(root/"xdg",ignored);
    add_native_data_source(second,{},NativeDataSourceOrigin::command_line);
    check(entries()==0,"--content-rom is not remembered");

    std::filesystem::remove_all(root,ignored);
    std::cout<<"PASS shared cartridge library wiring\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
