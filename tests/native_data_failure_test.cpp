// Optional prepared game data: a failed preparation never ends the start path
// or stock play; a selected mod that needs the data is refused with its text.
#include "../src/desktop_mods.hpp"
#include "../src/native_data.hpp"
#include <gbcllr/title.hpp>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace {
// This executable has no native-data helper beside it, so preparing this
// variant fails exactly as a package whose helper is missing or blocked.
gbcllr::TitleVariant variants[1];
const gbcllr::TitleDefinition definition{"native-data-failure","Native data failure","dx",variants};
void check(bool v,const std::string& message){if(!v)throw std::runtime_error(message);}
}
namespace gbcllr { // Link seam: replaces the library's empty compiled title.
const TitleDefinition& title_definition(){return definition;}
const TitleVariant* title_variant(std::string_view sha256){return sha256==variants[0].sha256?&variants[0]:nullptr;}
}
int main(int argc,char** argv){try{
 using namespace gbcllr;
 check(argc==2,"usage: native-data-failure-test MODS");
 const auto root=std::filesystem::temp_directory_path()/("gbcllr-native-data-failure-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 const auto logs=root/"diagnostics",profile=root/"profile",cartridge=root/"cartridge.gb";
 std::filesystem::create_directories(root);
#ifdef _WIN32
 _putenv_s("GBCLLR_DIAGNOSTICS_DIR",logs.string().c_str());
#else
 setenv("GBCLLR_DIAGNOSTICS_DIR",logs.string().c_str(),1);
#endif
 std::vector<uint8_t> image(0x8000);image[0x100]=0x18;image[0x101]=0xfe; // Stock DMG cartridge, no services.
 write_file_atomic(cartridge,image);
 const auto identity=sha256(image);
 variants[0].key="dx";variants[0].title="Native data failure";variants[0].sha256=identity;
 variants[0].native_data="sml2-dx";variants[0].native_data_revision="contract";

 // Start path with no data-dependent mod: continues to stock play.
 DesktopConfig c;Options options;options.native=false;
 std::filesystem::path rom=cartridge,boot,save;bool started=false;
 try{started=desktop_prepare(c,rom,boot,save,profile,false,false,false,options);}
 catch(const std::exception& e){throw std::runtime_error(std::string("start path ended by a preparation failure: ")+e.what());}
 check(started&&options.mods.empty(),"stock start did not continue without mods");
 std::string failure;
 try{prepare_native_data(cartridge,profile);}catch(const std::exception& e){failure=e.what();}
 check(!failure.empty(),"missing helper did not fail preparation");

 // Launcher Play: an unrelated selection plays; DX is refused with the cause.
 c.package=read_mod_package(std::filesystem::path(argv[1])/"sml2-adaptive.gbmod","5450dce1bd0c073964c374b5b5b5729dce8d00f2e807892c34af32b8bce1392e");
 c.package_identity=identity;c.adaptive=true;c.colorization=false;
 auto provider=desktop_mod_provider(c);
 check(provider.commit(provider.ctx,cartridge.string().c_str())==1,std::string("Play refused without a data-dependent mod: ")+provider.last_error(provider.ctx));
 c.colorization=true;c.session_mods=false; // As left by a stock network session.
 check(provider.commit(provider.ctx,cartridge.string().c_str())==0,"DX Play accepted without its prepared data");
 check(!c.session_mods,"refused Play changed the session's mod plan");
 const std::string refusal=provider.last_error(provider.ctx);
 check(refusal.find(failure)!=std::string::npos,"refusal does not carry the preparation failure: "+refusal);
 // The progress dialog reports the failure, never "Game data ready".
 std::string progress;
 provider.prepare_with_progress(provider.ctx,cartridge.string().c_str(),[](void* out,float,const char* text){*static_cast<std::string*>(out)=text?text:"";return 1;},&progress);
 check(progress.rfind("Game data could not be prepared: ",0)==0&&progress.find(failure)!=std::string::npos,"progress text after a failed preparation: "+progress);
 std::cout<<"progress: "<<progress<<'\n';
 c.colorization=false;
 check(provider.commit(provider.ctx,cartridge.string().c_str())==1,"turning DX off did not allow Play");

 // Diagnostics: the failure is written once for this run, not per call.
 unsigned logged=0;
 if(std::filesystem::is_directory(logs))for(const auto& entry:std::filesystem::recursive_directory_iterator(logs)){
  if(!entry.is_regular_file())continue;std::ifstream in(entry.path(),std::ios::binary);
  std::string text((std::istreambuf_iterator<char>(in)),{});logged+=text.find("Game data preparation failed")!=std::string::npos;
 }
 check(logged==1,"preparation failure logged "+std::to_string(logged)+" times");
 std::error_code ignored;std::filesystem::remove_all(root,ignored);
 std::cout<<"PASS stock start and unrelated mods continue; DX refused with: "<<refusal<<'\n';return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
