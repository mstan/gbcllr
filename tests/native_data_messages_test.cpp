// Player-facing donor messages: a wrong file names the expected cartridge; a
// command-line start is pointed at --content-rom, the launcher at Mods; Gen 2
// does not ask for Crystal once this profile has chosen it.
#include "../src/desktop_mods.hpp"
#include "../src/native_data.hpp"
#include <gbcllr/title.hpp>
#include <chrono>
#include <iostream>
#include <stdexcept>

namespace {
constexpr const char* yellow="8cbaa499397e4f1a679c992ea9382a2dd7942ab398b48c19829c2d9529de47bf";
gbcllr::TitleContentSource sources[1];
gbcllr::TitleVariant variants[1];
const gbcllr::TitleDefinition definition{"native-data-messages","Native data messages","yellow",variants};
void check(bool v,const std::string& message){if(!v)throw std::runtime_error(message);std::cout<<"ok   "<<message<<'\n';}
std::string refusal(gbcllr::NativeDataStart start){
    gbcllr::NativeFeature feature;feature.plugin="gbcllr.gen1.extended";
    try{gbcllr::require_native_data(yellow,std::span(&feature,1),start);}catch(const std::exception& e){return e.what();}
    return {};
}
}
namespace gbcllr { // Link seam: replaces the library's empty compiled title.
const TitleDefinition& title_definition(){return definition;}
const TitleVariant* title_variant(std::string_view sha256){return sha256==variants[0].sha256?&variants[0]:nullptr;}
}
int main(int argc,char** argv){try{
    using namespace gbcllr;
    check(argc==2,"usage: native-data-messages-test MODS");
    const auto root=std::filesystem::temp_directory_path()/("gbcllr-native-data-messages-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directories(root);
    std::vector<uint8_t> donor(0x8000),other(0x8000);
    for(size_t i=0;i<donor.size();++i){donor[i]=uint8_t(i*7+1);other[i]=uint8_t(i*5+3);}
    const auto picked=root/"crystal.gbc",wrong=root/"other.gbc";write_file_atomic(picked,donor);write_file_atomic(wrong,other);
    static const std::string identity=sha256(donor),name="Pok\xC3\xA9mon Crystal (English v1.1)";
    sources[0]={"crystal-en-1.1",name,identity};
    variants[0].key="yellow";variants[0].title="Native data messages";variants[0].sha256=yellow;
    variants[0].native_data="yellow-gen2";variants[0].content_sources=sources;

    // (d) A wrong file names the cartridge the mod expects.
    std::string mismatch;
    try{add_native_data_source(wrong,"crystal-en-1.1");}catch(const std::exception& e){mismatch=e.what();}
    check(mismatch=="That file is not "+name+". Choose your original "+name+" cartridge.","mismatch: "+mismatch);
    // (e) The refusal names the control the player has.
    check(refusal(NativeDataStart::command_line)=="Give your original "+name+" cartridge with --content-rom FILE.","command line: "+refusal(NativeDataStart::command_line));
    check(refusal(NativeDataStart::launcher)=="Choose your original "+name+" cartridge in Mods, then choose Play.","launcher: "+refusal(NativeDataStart::launcher));
    // (f) Gen 2's status asks for Crystal only while this profile has none.
    DesktopConfig c;
    c.package=read_mod_package(std::filesystem::path(argv[1])/"yellow-extended.gbmod",yellow);
    c.package_identity=yellow;c.extended_content=true;
    auto provider=desktop_mod_provider(c);RecompLauncherCModFeature feature{};
    provider.feature_get(provider.ctx,1,&feature);
    check(std::string(feature.status)=="Choose Crystal with Browse","no Crystal: "+std::string(feature.status));
    add_native_data_source(picked,"crystal-en-1.1");
    provider.feature_get(provider.ctx,1,&feature);
    check(std::string(feature.status)=="Enabled","Crystal chosen: "+std::string(feature.status));
    std::error_code ignored;std::filesystem::remove_all(root,ignored);
    std::cout<<"PASS native data messages\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
