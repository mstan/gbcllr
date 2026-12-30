// Visual Remix through the real Mods provider and the real hidden desktop
// loop, with a recording core. No cartridge and no owner profile: the authored
// contract image runs in a disposable profile.
#include "../src/desktop_mods.hpp"
#include "native_contract_rom.hpp"
#include "visual_remix_spy.hpp"
#ifndef SDL_MAIN_HANDLED
#define SDL_MAIN_HANDLED
#endif
#include <SDL.h>
#include <chrono>
#include <cstring>
#include <fstream>
#include <iostream>

using namespace gbcllr;
namespace fs=std::filesystem;

namespace {
void check(bool ok,const std::string& message){if(!ok)throw std::runtime_error(message);}
fs::path log_path;
unsigned remix_lines() {
    std::fflush(stderr);std::ifstream in(log_path);std::string line;unsigned count=0;
    while(std::getline(in,line))if(line.find("[gbc_remix]")!=std::string::npos)++count;
    return count;
}
void write(const fs::path& path,const std::string& text){std::ofstream out(path,std::ios::binary|std::ios::trunc);out<<text;check(bool(out),"cannot write "+path.string());}
std::string manifest(const std::string& target,const char* plugin="gbcllr.visual_remix",const char* extra="") {
    return "gbcllr-native-package 1\nid \"example.visual-remix\"\nversion \"1.0.0\"\ntarget \""+target+"\"\nplugin \""+plugin+
        "\" 1\nview_width -1\ndefault_enabled 0\nauthor \"Example Author\"\n"+extra;
}
int find_package(const RecompLauncherCModProvider& p,const char* id,RecompLauncherCModPackage* out) {
    for(int i=0;i<p.package_count(p.ctx);++i)if(p.package_get(p.ctx,i,out)&&!std::strcmp(out->id,id))return i;
    return -1;
}
bool find_feature(const RecompLauncherCModProvider& p,const char* id,RecompLauncherCModFeature* out) {
    for(int i=0;i<p.feature_count(p.ctx);++i)if(p.feature_get(p.ctx,i,out)&&!std::strcmp(out->id,id))return true;
    return false;
}
struct Session {
    unsigned shown=0,limit=6;uint32_t center=0;bool read=false;
    static bool present(void* p,uint32_t,const Machine&,std::span<const int16_t>) {
        auto& s=*static_cast<Session*>(p);
        if(++s.shown==s.limit&&s.read) {
            SDL_Window* window=nullptr; // The only window; its id grows with each session.
            for(Uint32 id=1;id<64&&!window;++id)window=SDL_GetWindowFromID(id);
            check(window,"desktop window missing");
            auto renderer=SDL_GetRenderer(window);int w=0,h=0;check(!SDL_GetRendererOutputSize(renderer,&w,&h),"output size");
            std::vector<uint32_t> pixels(size_t(w)*h);
            check(!SDL_RenderReadPixels(renderer,nullptr,SDL_PIXELFORMAT_ARGB8888,pixels.data(),w*4),SDL_GetError());
            s.center=pixels[size_t(h/2)*w+w/2];
        }
        return s.shown<s.limit;
    }
};
// One offline desktop session over a fresh machine, as Play starts it.
Session play(DesktopConfig& c,const std::vector<uint8_t>& image,bool read=false) {
    Options options;Machine game(image,options);
    Session session;session.read=read;
    DesktopFrameQa qa{&session,nullptr,Session::present,nullptr};
    check(!desktop(game,{},true,c,qa),"desktop loop failed");
    check(session.shown==session.limit,"desktop loop stopped early");
    return session;
}
}

int main(){try{
    const auto nonce=std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto sandbox=fs::temp_directory_path()/("gbcllr-remix-desktop-"+nonce);
    fs::create_directories(sandbox/"pack"/"assets");fs::create_directories(sandbox/"broken");
    log_path=sandbox/"stderr.log";
    check(std::freopen(log_path.string().c_str(),"w",stderr)!=nullptr,"cannot capture the log");
    SDL_setenv("GBCLLR_DIAGNOSTICS_DIR",(sandbox/"diagnostics").string().c_str(),1);
    SDL_setenv("LNG_TEST_HIDDEN","1",1);SDL_setenv("LNG_SCRIPT","[]",1);SDL_setenv("SDL_AUDIODRIVER","dummy",1);

    const auto image=native_contract_rom();
    const auto rom=sandbox/"contract.gb";
    {std::ofstream out(rom,std::ios::binary);out.write(reinterpret_cast<const char*>(image.data()),std::streamsize(image.size()));}
    const auto identity=sha256(image);
    write(sandbox/"pack"/"example.gbmod",manifest(identity));
    write(sandbox/"pack"/"remix.json","{\"schema_version\":1,\"name\":\"Example\",\"game_id\":\""+identity+"\",\"overrides\":[]}\n");
    write(sandbox/"pack"/"assets"/"note.txt","data\n");
    write(sandbox/"broken"/"example.gbmod",manifest(identity));

    auto configure=[&](DesktopConfig& c) {
        c.profile_override=sandbox/"profile";c.profile=sandbox/"profile";c.require_compiled=false;
        fs::create_directories(c.profile);c.load();
        c.scale=2;c.audio=false;c.volume=0;c.diagnostics=false;
        desktop_stage_cartridge(c,rom,false);
        check(c.package_profile==fs::absolute(sandbox/"profile"),"package profile");
    };
    const auto installed=sandbox/"profile"/desktop_remix_folder;
    RecompLauncherCModPackage package{};RecompLauncherCModFeature feature{};
    {
        DesktopConfig c;configure(c);auto provider=desktop_mod_provider(c);
        const int stock=provider.package_count(provider.ctx),stock_features=provider.feature_count(provider.ctx);
        check(!c.remix_package&&find_package(provider,"example.visual-remix",&package)<0&&desktop_visual_remix_root(c).empty(),"a fresh profile has a remix");
        // Nothing installed: nothing is created, logged or submitted.
        play(c,image);
        check(core.created==0&&core.frames==0&&core.sprite_calls==0&&remix_lines()==0,"an idle session touched the remix core");

        // Packages for another cartridge, with machine features or without data are refused.
        write(sandbox/"other.gbmod",manifest(std::string(64,'0')));
        check(!provider.install_archive(provider.ctx,(sandbox/"other.gbmod").string().c_str()),"a package for another cartridge was installed");
        write(sandbox/"pack"/"wide.gbmod",manifest(identity,"gbcllr.visual_remix","colorization 1\n"));
        check(!provider.install_archive(provider.ctx,(sandbox/"pack"/"wide.gbmod").string().c_str()),"a remix package selected a machine feature");
        fs::remove(sandbox/"pack"/"wide.gbmod");
        check(!provider.install_archive(provider.ctx,(sandbox/"broken"/"example.gbmod").string().c_str())&&
            std::string(provider.last_error(provider.ctx)).find("remix.json")!=std::string::npos,"a package without remix.json was installed");
        write(sandbox/"unknown.gbmod",manifest(identity,"gbcllr.unknown_plugin"));
        check(!provider.install_archive(provider.ctx,(sandbox/"unknown.gbmod").string().c_str()),"an unknown plugin was installed");
        check(!fs::exists(installed)&&!c.remix_package,"a refused package left files");

        // Installed, off by default: listed, and still nothing happens.
        check(provider.install_archive(provider.ctx,(sandbox/"pack"/"example.gbmod").string().c_str()),provider.last_error(provider.ctx));
        check(fs::is_regular_file(installed/desktop_remix_manifest)&&fs::is_regular_file(installed/"remix.json")&&
            fs::is_regular_file(installed/"assets"/"note.txt")&&!fs::exists(installed/"example.gbmod"),"installed package layout");
        check(provider.package_count(provider.ctx)==stock+1&&provider.feature_count(provider.ctx)==stock_features+1,"catalog size");
        check(find_package(provider,"example.visual-remix",&package)>=0&&!package.enabled&&package.removable&&!std::strcmp(package.author,"Example Author"),"package entry");
        check(find_feature(provider,desktop_remix_feature,&feature)&&!feature.enabled&&!std::strcmp(feature.package_id,"example.visual-remix"),"feature entry");
        check(find_package(provider,"gbcllr.diagnostics",&package)>=0&&find_package(provider,desktop_presentation_package,&package)>=0&&
            find_feature(provider,"recording",&feature)&&find_feature(provider,desktop_presentation_feature,&feature),"built-in entries moved");
        check(provider.commit(provider.ctx,rom.string().c_str()),provider.last_error(provider.ctx));
        check(desktop_visual_remix_root(c).empty(),"a disabled package has a root");
        play(c,image);
        check(core.created==0&&core.frames==0&&remix_lines()==0,"a disabled package reached the core");

        // The player turns it on in Mods and starts.
        check(!provider.feature_enable(provider.ctx,"example.visual-remix","other-feature",1),"an unknown feature was enabled");
        check(provider.feature_enable(provider.ctx,"example.visual-remix",desktop_remix_feature,1),"enable rejected");
        check(provider.commit(provider.ctx,rom.string().c_str()),provider.last_error(provider.ctx));
    }
    {
        // A new launch reads the choice and the package back from the profile.
        DesktopConfig c;configure(c);
        check(c.remix_package&&c.visual_remix&&desktop_visual_remix_root(c)==fs::absolute(installed),"enabled package not restored");
        core.upscale=true;core.fill=0xff20c040u;
        auto session=play(c,image,true);
        check(core.created==1&&core.destroyed==1&&core.frames>=session.limit&&core.sprite_calls==core.frames&&core.layer_calls==core.frames,"enabled session");
        check(fs::path(core.package_root)==fs::absolute(installed)&&core.game_id==identity&&core.engine=="gbcllr"&&core.mode==RECOMP_REMIX_MODE_2D,"create description");
        check(session.center==0xff20c040u,"the remixed picture was not presented");
        check(remix_lines()==0,"a working remix logged");

        // The core's device goes away in the middle of play.
        core.lose_device=true;const unsigned frames=core.frames;
        play(c,image);
        check(core.created==2&&core.destroyed==2&&core.frames==frames+1&&remix_lines()==1,"device loss in the desktop loop");
        core.lose_device=false;

        // A package the core refuses leaves the game running.
        core.create_status=RRMX_STATUS_PACKAGE_INVALID;
        play(c,image);
        check(core.created==2&&core.frames==frames+1&&remix_lines()==2,"refused package in the desktop loop");
        core.create_status=RRMX_STATUS_OK;

        // Turned off again, then removed.
        auto provider=desktop_mod_provider(c);
        check(provider.feature_enable(provider.ctx,"example.visual-remix",desktop_remix_feature,0)&&provider.commit(provider.ctx,rom.string().c_str()),"disable rejected");
        play(c,image);
        check(core.created==2&&core.frames==frames+1&&remix_lines()==2,"a disabled package stayed active");
        check(provider.feature_enable(provider.ctx,"example.visual-remix",desktop_remix_feature,1)&&provider.commit(provider.ctx,rom.string().c_str()),"enable rejected");
        check(provider.remove_package(provider.ctx,"example.visual-remix","1.0.0")&&!fs::exists(installed)&&!c.remix_package&&desktop_visual_remix_root(c).empty(),"remove failed");
        check(!provider.remove_package(provider.ctx,"example.visual-remix","1.0.0"),"a missing package was removed");
        c.persist();
    }
    {
        DesktopConfig c;configure(c);
        check(!c.remix_package&&desktop_visual_remix_root(c).empty(),"a removed package came back");
        play(c,image);
        check(core.created==2&&remix_lines()==2,"a removed package reached the core");
    }
    std::error_code ignored;std::fclose(stderr);fs::remove_all(sandbox,ignored);
    std::cout<<"visual remix desktop: install, default off, enable, present, device loss, refusal, disable, remove pass\n";
    return 0;
}catch(const std::exception& e){std::cout<<"FAIL "<<e.what()<<'\n';return 1;}}
