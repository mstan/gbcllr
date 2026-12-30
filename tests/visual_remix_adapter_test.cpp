// Visual Remix adapter against a linked core: the public stub
// (RRMX_TEST_CORE=0), the public sample core (1) or a separately distributed
// core given by RECOMP_REMIX_CORE_DIR (2). No machine and no cartridge.
#include "gbc_remix.hpp"
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace gbcllr;
namespace fs=std::filesystem;

namespace {
void check(bool ok,const std::string& message){if(!ok)throw std::runtime_error(message);}
fs::path log_path;
std::vector<std::string> log_lines() {
    std::fflush(stderr);std::ifstream in(log_path);std::string line;std::vector<std::string> lines;
    while(std::getline(in,line))lines.push_back(line);
    return lines;
}
constexpr char game_id[]="example-game-us";
const fs::path examples=RRMX_TEST_EXAMPLES_DIR;
}

int main(){try{
    log_path=fs::temp_directory_path()/("gbcllr-remix-adapter-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".log");
    check(std::freopen(log_path.string().c_str(),"w",stderr)!=nullptr,"cannot capture the log");
    std::vector<uint32_t> picture(160*144);
    for(size_t i=0;i<picture.size();++i)picture[i]=0xff000000u|uint32_t(i*2654435761u>>8);
    const auto original=picture;
    char version[64]="untouched";const char* base="1.2.3";
    std::string error;

#if RRMX_TEST_CORE==0
    // No core linked: the caller's version text comes back as the same pointer.
    check(remix::format_build_version(base,version,sizeof version)==base&&std::string(version)=="untouched","stub changed the version text");
    check(remix::format_build_version(nullptr,version,sizeof version)==nullptr,"stub invented a version");
    check(log_lines().empty(),"version query logged");
    // An enabled package says so once and the game runs normally.
    auto remix=remix::Remix::create(examples/"sample-remix-pack",game_id,"Example Game",&error);
    check(!remix&&!error.empty(),"the stub produced an adapter");
    auto lines=log_lines();
    check(lines.size()==1&&lines[0].rfind("[gbc_remix] ",0)==0&&lines[0].find("Running normally.")!=std::string::npos,"stub notice: "+(lines.empty()?std::string("none"):lines[0]));
    std::cout<<"visual remix stub: notice and untouched version text pass\n";
#else
    // A core is linked: the version text gains its tag.
    const char* tagged=remix::format_build_version(base,version,sizeof version);
    check(tagged==version&&std::string(version).rfind("1.2.3+",0)==0&&std::string(version).size()>6,"version tag missing");
    check(log_lines().empty(),"version query logged");

    auto remix=remix::Remix::create(examples/"sample-remix-pack",game_id,"Example Game",&error);
    check(remix&&remix->active()&&error.empty(),"sample pack rejected: "+error);
    check(log_lines().empty(),"a good package logged");
    auto out=remix->present(picture,160,144,nullptr);
    check(picture==original,"the input picture was modified");
#if RRMX_TEST_CORE==1
    // The sample pack asks for hd_scale 2.
    check(out.width==320&&out.height==288&&out.pixels.size()==320u*288u,"sample output size");
#else
    if(!remix->active()) {
        // No usable GPU device here: one line, then normal presentation.
        check(out.pixels.empty(),"a lost device returned a picture");
        auto lost=log_lines();
        check(lost.size()==1&&lost[0]=="[gbc_remix] Visual Remix disabled after GPU device loss. Running normally.","device loss line");
    } else check(out.pixels.empty()||out.pixels.size()==size_t(out.width)*out.height,"core output shape");
#endif
    // Another picture size is a plain frame, still unmodified.
    std::vector<uint32_t> wide(256*144,0xff336699u);const auto wide_original=wide;
    out=remix->present(wide,256,144,nullptr);
    check(wide==wide_original,"the widened input was modified");
#if RRMX_TEST_CORE==1
    check(out.width==512&&out.height==288,"widened sample output size");
#endif
    remix.reset();
    const size_t quiet=log_lines().size();

    // Malformed, missing and mismatched packages fail closed, one line each.
    struct Bad {fs::path root;const char* game;const char* what;};
    const Bad bad[]={
        {examples/"malformed-remix-pack"/"bad_json",game_id,"bad json"},
        {examples/"malformed-remix-pack"/"bad_path",game_id,"unsafe path"},
        {examples/"malformed-remix-pack"/"bad_version",game_id,"unknown version"},
        {examples/"no-such-pack",game_id,"missing pack"},
        {examples/"sample-remix-pack","another-game","game mismatch"}};
    size_t expected=quiet;
    for(const auto& item:bad) {
        error.clear();
        check(!remix::Remix::create(item.root,item.game,"Example Game",&error)&&!error.empty(),std::string(item.what)+" was accepted");
        auto lines=log_lines();++expected;
        check(lines.size()==expected&&lines.back().rfind("[gbc_remix] package disabled: ",0)==0,std::string(item.what)+" did not log exactly one line");
    }
    check(!remix::Remix::create({},game_id,"Example Game",&error)&&log_lines().size()==expected+1,"empty package root");
    std::cout<<"visual remix core: sample pack, sizes, unmodified input and five refused packages pass\n";
#endif
    return 0;
}catch(const std::exception& e){std::cout<<"FAIL "<<e.what()<<'\n';return 1;}}
