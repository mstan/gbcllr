#include "desktop_ui.hpp"
#include "identity.h"
#include "native_mods.hpp"
#include "megaman_titles.hpp"
#include <gbcllr/title.hpp>
#include "native_data.hpp"
#include <recomp_persistence/atomic_file.h>
#include <SDL.h>
#include <algorithm>
#include <cstdlib>
#include <charconv>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#ifdef RECOMP_LAUNCHER
#include "recomp_launcher.h"
#include "launcher_profile.h"
#include "desktop_mods.hpp"
#ifdef GBCLLR_NETPLAY
#include "desktop_net.hpp"
#endif
#endif

DesktopConfig::DesktopConfig() {
    turbo_key=SDL_SCANCODE_TAB;
    keys={SDL_SCANCODE_UP,SDL_SCANCODE_DOWN,SDL_SCANCODE_LEFT,SDL_SCANCODE_RIGHT,
        SDL_SCANCODE_Z,SDL_SCANCODE_X,SDL_SCANCODE_RETURN,SDL_SCANCODE_RSHIFT,SDL_SCANCODE_Q,SDL_SCANCODE_E};
    const int buttons[]={SDL_CONTROLLER_BUTTON_DPAD_UP,SDL_CONTROLLER_BUTTON_DPAD_DOWN,
        SDL_CONTROLLER_BUTTON_DPAD_LEFT,SDL_CONTROLLER_BUTTON_DPAD_RIGHT,
        SDL_CONTROLLER_BUTTON_A,SDL_CONTROLLER_BUTTON_B,SDL_CONTROLLER_BUTTON_START,SDL_CONTROLLER_BUTTON_BACK,
        SDL_CONTROLLER_BUTTON_LEFTSHOULDER,SDL_CONTROLLER_BUTTON_RIGHTSHOULDER};
    for(unsigned i=0;i<10;++i)pads[i]=buttons[i]+1;
    shortcut_keys={SDL_SCANCODE_ESCAPE,SDL_SCANCODE_BACKSPACE,SDL_SCANCODE_F5,SDL_SCANCODE_F8};
    partner_keys={SDL_SCANCODE_W,SDL_SCANCODE_S,SDL_SCANCODE_A,SDL_SCANCODE_D,
        SDL_SCANCODE_G,SDL_SCANCODE_H,SDL_SCANCODE_T,SDL_SCANCODE_Y,SDL_SCANCODE_U,SDL_SCANCODE_O};
    partner_pads=pads;
    shortcut_pads[0]=1000+(1<<SDL_CONTROLLER_BUTTON_START)+(1<<SDL_CONTROLLER_BUTTON_BACK);
    legacy_preferences=gbcllr::title_definition().legacy_preferences;
    if(legacy_preferences) {
        turbo_pad=101+2*SDL_CONTROLLER_AXIS_TRIGGERRIGHT;
        presentation.palette=1; // The old host's default DMG palette.
        keys[7]=SDL_SCANCODE_BACKSPACE;
        alternate_keys={SDL_SCANCODE_W,SDL_SCANCODE_S,SDL_SCANCODE_A,SDL_SCANCODE_D,
            SDL_SCANCODE_J,SDL_SCANCODE_K,0,SDL_SCANCODE_RSHIFT};
        pads[4]=SDL_CONTROLLER_BUTTON_B+1;pads[5]=SDL_CONTROLLER_BUTTON_A+1;
        alternate_pads={100+2*SDL_CONTROLLER_AXIS_LEFTY,101+2*SDL_CONTROLLER_AXIS_LEFTY,
            100+2*SDL_CONTROLLER_AXIS_LEFTX,101+2*SDL_CONTROLLER_AXIS_LEFTX,
            SDL_CONTROLLER_BUTTON_RIGHTSHOULDER+1,SDL_CONTROLLER_BUTTON_LEFTSHOULDER+1,0,0};
        // Backspace remains Select; assigning it to rewind would consume input.
        shortcut_keys={SDL_SCANCODE_F10,0,SDL_SCANCODE_F5,SDL_SCANCODE_F8,0,0,0};
        shortcut_pads={1000+(1<<SDL_CONTROLLER_BUTTON_LEFTSTICK),0,
            1000+(1<<SDL_CONTROLLER_BUTTON_X),1000+(1<<SDL_CONTROLLER_BUTTON_Y),
            1000+(1<<SDL_CONTROLLER_BUTTON_RIGHTSTICK),0,0};
    }
}
void DesktopConfig::import_legacy_preferences(bool turbo_only) {
    std::error_code error;
    if(!legacy_preferences||(!turbo_only&&(std::filesystem::exists(profile/"desktop.cfg",error)||error)))return;
    // SDL_GetBasePath returns NULL on Android; no adjacent desktop preferences
    // are imported there. This is not an Android preference-directory lookup.
    char* base=SDL_GetBasePath();if(!base)return;
    const auto path=std::filesystem::u8path(base)/"runtime_prefs.ini";SDL_free(base);
    std::ifstream file(path);std::string line;
    const auto trim=[](std::string_view text) {
        const auto first=text.find_first_not_of(" \t\r\n");
        return first==text.npos?std::string_view{}:text.substr(first,text.find_last_not_of(" \t\r\n")-first+1);
    };
    const auto number=[](std::string_view text)->std::optional<int> {
        if(text.empty())return {};
        int value=0;auto [end,error]=std::from_chars(text.data(),text.data()+text.size(),value);
        if(error!=std::errc{}||end!=text.data()+text.size())return {};return value;
    };
    bool enabled=audio,muted=false;
    while(std::getline(file,line)) {
        auto text=trim(line);if(text.empty()||text.front()=='#')continue;
        const auto equal=text.find('=');if(equal==text.npos)continue;
        const auto key=trim(text.substr(0,equal)),value=trim(text.substr(equal+1));
        if(turbo_only&&!key.starts_with("keyboard.fast_forward.")&&!key.starts_with("controller.fast_forward."))continue;
        const auto n=number(value);
        if(n) {
            if(key=="audio.enabled")enabled=*n!=0;
            else if(key=="audio.muted")muted=*n!=0;
            else if(key=="audio.volume_percent")volume=std::clamp(*n,0,100);
            else if(key=="window.scale")scale=std::clamp(*n,1,8);
            else if(key=="video.fullscreen")fullscreen=std::clamp(*n,0,2);
            else if(key=="video.linear_filter")linear=*n!=0;
            else if(key=="video.palette"&&*n>=0&&*n<=4)presentation.palette=*n+1;
            else if(key=="sgb.colors")sgb_colors=*n!=0;
            else if(key=="sgb.cart_border")sgb_border=*n!=0;
            else if(key=="savestate.slot")state_slot=std::clamp(*n,0,9)+1;
        }
        const bool keyboard=key.starts_with("keyboard."),controller=key.starts_with("controller.");
        if(!keyboard&&!controller)continue;
        const auto field=key.substr(keyboard?9:11);const auto dot=field.rfind('.');
        if(dot==field.npos)continue;
        const auto slot=number(field.substr(dot+1));if(!slot||*slot<0||*slot>1)continue;
        const auto action=field.substr(0,dot);
        constexpr std::string_view actions[]={"up","down","left","right","a","b","start","select"};
        int button=-1,shortcut=-1;
        for(unsigned i=0;i<8;++i)if(action==actions[i])button=int(i);
        if(action=="toggle_menu")shortcut=*slot?4:0;
        else if(action=="save_state")shortcut=*slot?5:2;
        else if(action=="load_state")shortcut=*slot?6:3;
        const bool turbo=action=="fast_forward";
        if(button<0&&shortcut<0&&!turbo)continue;
        std::optional<int> binding;
        if(value=="none")binding=0;
        else if(keyboard&&value.starts_with("key:")) {
            auto code=number(value.substr(4));if(code&&*code>=0&&*code<SDL_NUM_SCANCODES)binding=*code;
        } else if(controller&&value.starts_with("button:")) {
            auto code=number(value.substr(7));if(code&&*code>=0&&*code<SDL_CONTROLLER_BUTTON_MAX)
                binding=shortcut>=0?1000+(1<<*code):*code+1;
        } else if(controller&&value.starts_with("axis:")) {
            const auto colon=value.find(':',5);
            if(colon!=value.npos) {
                auto axis=number(value.substr(5,colon-5));const auto sign=value.substr(colon+1);
                if(axis&&*axis>=0&&*axis<SDL_CONTROLLER_AXIS_MAX&&(sign=="+"||sign=="-"))
                    binding=100+2*(*axis)+(sign=="+"?1:0);
            }
        }
        if(!binding)continue;
        if(turbo) {
            if(*slot)(keyboard?turbo_alternate_key:turbo_alternate_pad)=*binding;
            else (keyboard?turbo_key:turbo_pad)=*binding;
        }
        else if(shortcut>=0)(keyboard?shortcut_keys:shortcut_pads)[shortcut]=*binding;
        else if(*slot)(keyboard?alternate_keys:alternate_pads)[button]=*binding;
        else (keyboard?keys:pads)[button]=*binding;
    }
    if(!turbo_only)audio=enabled&&!muted;
}
void DesktopConfig::load() {
    import_legacy_preferences();
    std::ifstream file(profile/"desktop.cfg");std::string line;
    const bool existing=file.is_open();bool turbo_key_saved=false,turbo_pad_saved=false,turbo_saved=false;
    while(std::getline(file,line)) {
        std::istringstream in(line);std::string key;int n;
        if(!(in>>key))continue;
        if(key=="rom")in>>std::quoted(rom);
        else if(key=="content_image"){
            std::string id,path;if(in>>id>>std::quoted(path)){
                content_images[id]=path;
                try{gbcllr::add_native_data_source(std::filesystem::u8path(path),id);}catch(const std::exception&){} // The picker can repair a moved source.
            }
        }
        else if(key=="boot")in>>std::quoted(boot);
        else if(key=="sgb_boot")in>>std::quoted(sgb_boot);
        else if(key=="link_rom")in>>std::quoted(link_rom);
        else if(key=="link_boot")in>>std::quoted(link_boot);
        else if(key=="link_save")in>>std::quoted(link_save);
        else if(key=="link_state")in>>std::quoted(link_state);
        else if(key=="controller_guid")in>>std::quoted(gamepad_guid);
        else if(key=="partner_guid")in>>std::quoted(partner_guid);
        else if(key=="partner_keys"||key=="partner_pads") {auto& a=key=="partner_keys"?partner_keys:partner_pads;for(auto& v:a)if(in>>n)v=std::max(0,n);}
        else if(key=="keys"||key=="pads") {auto& a=key=="keys"?keys:pads;for(auto& v:a)if(in>>n)v=std::max(0,n);}
        else if(key=="alternate_keys"||key=="alternate_pads") {auto& a=key=="alternate_keys"?alternate_keys:alternate_pads;for(auto& v:a)if(in>>n)v=std::max(0,n);}
        else if(key=="shortcut_keys"||key=="shortcut_pads") {auto& a=key=="shortcut_keys"?shortcut_keys:shortcut_pads;for(auto& v:a)if(in>>n)v=std::max(0,n);}
        else if(in>>n) {
            if(key=="scale")scale=std::clamp(n,1,8);
            else if(key=="fullscreen")fullscreen=std::clamp(n,0,2);
            else if(key=="volume")volume=std::clamp(n,0,100);
            else if(key=="source")source=std::clamp(n,0,2);
            else if(key=="partner_source")partner_source=std::clamp(n,0,2);
            else if(key=="partner_deadzone")partner_deadzone=std::clamp(n,0,100);
            else if(key=="coop_first"){coop_first=unsigned(std::clamp(n,0,1));coop_first_saved=true;}
            else if(key=="coop_view")coop_view=unsigned(std::clamp(n,0,2));
            else if(key=="coop_enabled"){coop_enabled=n!=0;coop_enabled_saved=true;}
            else if(key=="coop_shared")coop_shared=n!=0;
            else if(key=="deadzone")deadzone=std::clamp(n,0,100);
            else if(key=="state_slot")state_slot=std::clamp(n,1,10);
            else if(key=="turbo_key"){turbo_key=n>=0&&n<SDL_NUM_SCANCODES?n:0;turbo_key_saved=turbo_saved=true;}
            else if(key=="turbo_pad"){turbo_pad=std::max(0,n);turbo_pad_saved=turbo_saved=true;}
            else if(key=="turbo_alternate_key"){turbo_alternate_key=n>=0&&n<SDL_NUM_SCANCODES?n:0;turbo_saved=true;}
            else if(key=="turbo_alternate_pad"){turbo_alternate_pad=std::max(0,n);turbo_saved=true;}
            else if(key=="audio")audio=n!=0;
            else if(key=="linear")linear=n!=0;
            else if(key=="integer_scale")integer_scale=n!=0;
            else if(key=="sgb_requested")sgb_requested=n!=0;
            else if(key=="sgb_colors")sgb_colors=n!=0;
            else if(key=="sgb_border")sgb_border=n!=0;
            else if(key.starts_with("presentation_"))gbcllr::presentation_set(presentation,linear,key.substr(13),n);
            else if(key=="skip_launcher")skip_launcher=n!=0;
            else if(key=="shortcuts")shortcuts=n!=0;
            else if(key=="diagnostics")diagnostics=n!=0;
            else if(key=="visual_remix"){visual_remix=n!=0;visual_remix_saved=true;}
            else if(key=="adaptive_view"){adaptive=n!=0;mod_enabled_saved=true;}
            else if(key=="colorization"){colorization=n!=0;mod_color_saved=true;}
            else if(key=="weapon_cycle"){weapon_cycle=n!=0;mod_weapon_cycle_saved=true;}
            else if(key=="smooth_gameplay"){smooth_gameplay=n!=0;mod_smooth_saved=true;}
            else if(key=="no_flicker"){no_flicker=n!=0;mod_no_flicker_saved=true;}
            else if(key=="hide_closed_rooms")hide_closed_rooms=n!=0;
            else if(key=="gift_enabled")gift_enabled=n!=0;
            else if(key=="extended_content")extended_content=n!=0;
            else if(key=="expanded_encounters")expanded_encounters=n!=0;
            else if(key=="gift_choice"&&n>=1&&n<=74)gift_choice=n;
            else if(key=="view_width"&&(n==-1||(n>=160&&n<=4096))){view_width=n;mod_width_saved=true;}
        }
    }
    const bool migrate_turbo=existing&&legacy_preferences&&!turbo_saved;
    if(migrate_turbo)import_legacy_preferences(true);
    for(auto& key:keys)if(key>=SDL_NUM_SCANCODES)key=0;
    for(auto& key:partner_keys)if(key>=SDL_NUM_SCANCODES)key=0;
    for(auto& key:alternate_keys)if(key>=SDL_NUM_SCANCODES)key=0;
    for(auto& key:shortcut_keys)if(key>=SDL_NUM_SCANCODES)key=0;
    // A profile saved before turbo existed keeps its own use of the default
    // turbo key/button; turbo then starts unbound and is set in Settings.
    const auto bound=[&](int code,const auto& gameplay,const auto& alternate,const auto& partner,const auto& shortcut,bool controller=false) {
        const auto has=[code,controller](auto first,auto last){return std::any_of(first,last,[=](int value){
            return value==code||(controller&&code>0&&code<=SDL_CONTROLLER_BUTTON_MAX&&value==1000+(1<<(code-1)));
        });};
        return has(gameplay.begin(),gameplay.end())||(legacy_preferences&&has(alternate.begin(),alternate.end()))||
            has(partner.begin(),partner.end())||has(shortcut.begin(),shortcut.begin()+(legacy_preferences?shortcut.size():4u));
    };
    if(existing&&!turbo_key_saved&&turbo_key>0&&bound(turbo_key,keys,alternate_keys,partner_keys,shortcut_keys))turbo_key=0;
    if(existing&&!turbo_pad_saved&&turbo_pad>0&&bound(turbo_pad,pads,alternate_pads,partner_pads,shortcut_pads,true))turbo_pad=0;
    if(migrate_turbo&&turbo_alternate_key>0&&bound(turbo_alternate_key,keys,alternate_keys,partner_keys,shortcut_keys))turbo_alternate_key=0;
    if(migrate_turbo&&turbo_alternate_pad>0&&bound(turbo_alternate_pad,pads,alternate_pads,partner_pads,shortcut_pads,true))turbo_alternate_pad=0;
}
void DesktopConfig::persist() const {
    std::ostringstream out;
    out<<"gbcllr-desktop 1\nscale "<<scale<<"\nfullscreen "<<fullscreen<<"\nvolume "<<volume
       <<"\nsource "<<source<<"\ndeadzone "<<deadzone<<"\nstate_slot "<<state_slot<<"\naudio "<<audio<<"\nlinear "<<linear<<"\ninteger_scale "<<integer_scale
       <<"\nskip_launcher "<<skip_launcher<<"\nshortcuts "<<shortcuts<<"\ndiagnostics "<<diagnostics
       <<"\nrom "<<std::quoted(rom)<<"\nboot "<<std::quoted(boot)<<"\ncontroller_guid "<<std::quoted(gamepad_guid)<<'\n';
    out<<"sgb_requested "<<sgb_requested<<"\nsgb_colors "<<sgb_colors<<"\nsgb_border "<<sgb_border<<"\nsgb_boot "<<std::quoted(sgb_boot)<<'\n';
    out<<"presentation_enabled "<<presentation.enabled<<"\npresentation_palette "<<presentation.palette
       <<"\npresentation_correction "<<presentation.correction<<"\npresentation_effect "<<presentation.effect
       <<"\npresentation_border "<<presentation.border<<"\npresentation_fps "<<presentation.fps<<'\n';
    out<<"link_rom "<<std::quoted(link_rom)<<"\nlink_boot "<<std::quoted(link_boot)
       <<"\nlink_save "<<std::quoted(link_save)<<"\nlink_state "<<std::quoted(link_state)<<'\n';
    for(const auto& [id,path]:content_images)out<<"content_image "<<id<<' '<<std::quoted(path)<<'\n';
    auto bindings=[&](const char* name,const auto& values){out<<name;for(auto v:values)out<<' '<<v;out<<'\n';};
    bindings("keys",keys);bindings("pads",pads);bindings("shortcut_keys",shortcut_keys);bindings("shortcut_pads",shortcut_pads);
    bindings("alternate_keys",alternate_keys);bindings("alternate_pads",alternate_pads);
    out<<"turbo_key "<<turbo_key<<"\nturbo_pad "<<turbo_pad<<'\n';
    out<<"turbo_alternate_key "<<turbo_alternate_key<<"\nturbo_alternate_pad "<<turbo_alternate_pad<<'\n';
    bindings("partner_keys",partner_keys);bindings("partner_pads",partner_pads);
    out<<"partner_source "<<partner_source<<"\npartner_deadzone "<<partner_deadzone<<"\npartner_guid "<<std::quoted(partner_guid)<<'\n';
    if(package&&(package->feature.plugin=="gbcllr.xtreme2.coop"||package->feature.plugin=="gbcllr.xtreme2.adaptive-view"))
        out<<"coop_first "<<coop_first<<'\n'<<"coop_view "<<coop_view<<'\n'<<"coop_enabled "<<coop_enabled<<'\n'<<"coop_shared "<<coop_shared<<'\n';
    if(package)out<<"adaptive_view "<<adaptive<<"\nview_width "<<view_width<<"\ncolorization "<<colorization
        <<"\ngift_enabled "<<gift_enabled<<"\ngift_choice "<<gift_choice
        <<"\nextended_content "<<extended_content<<"\nexpanded_encounters "<<expanded_encounters
        <<"\nhide_closed_rooms "<<hide_closed_rooms<<"\nsmooth_gameplay "<<smooth_gameplay<<"\nweapon_cycle "<<weapon_cycle<<"\nno_flicker "<<no_flicker<<'\n';
    if(remix_package)out<<"visual_remix "<<visual_remix<<'\n'; // The Mods toggle of an installed package only.
    auto text=out.str();gbcllr::write_file_atomic(profile/"desktop.cfg",{reinterpret_cast<const uint8_t*>(text.data()),text.size()});
}
std::string desktop_title(const std::string& sha) {
    if(auto title=gbcllr::title_variant(sha))return std::string(title->title);
    return std::string(gbcllr::title_definition().name);
}
void desktop_import_legacy_save(DesktopConfig& c,gbcllr::Machine& machine,
    const std::filesystem::path& rom,const std::filesystem::path& save,std::span<const uint8_t> image) {
    const auto* title=gbcllr::title_variant(machine.rom_identity());
    if(!title||title->legacy_save.empty()||(c.save_override&&!c.save_override->empty()))return;
    const auto ram_size=machine.cartridge_ram().size();
    if(!ram_size||machine.battery().empty())return;
    const auto ordinary=c.profile/"native.sav";
    const bool extended=save==c.profile/"extended-native.sav"&&!title->legacy_extended_save.empty();
    const bool dx=save==c.profile/"dx-native.sav"&&!title->legacy_dx_save.empty();
    const auto target=(extended||dx)?save:ordinary;
    // The old-save scan runs at most once per profile (each cartridge identity
    // has its own), so a later Clear starts fresh instead of adopting again.
    const auto adopted=c.profile/(extended?"legacy-extended-save-adopted":dx?"legacy-dx-save-adopted":"legacy-save-adopted");
    std::error_code error;
    // The shared creation transaction stages, synchronizes and publishes a
    // complete file in the profile without replacing any existing target.
    const auto create=[](const std::filesystem::path& path,std::span<const uint8_t> bytes) {
        auto utf8=path.u8string();
        return recomp_atomic_file_create(reinterpret_cast<const char*>(utf8.c_str()),bytes.data(),bytes.size())!=0;
    };
    const bool unscanned=!std::filesystem::exists(adopted,error)&&!error;
    bool record=false;
    error.clear();
    if(unscanned&&std::filesystem::exists(target,error)&&!error)record=true;
    else if(unscanned&&!error) {
        const auto cartridge_folder=std::filesystem::absolute(rom,error).parent_path();
        if(error)return;
        std::filesystem::path program_folder;
        if(char* base=SDL_GetBasePath()) {
            program_folder=std::filesystem::u8path(base).lexically_normal();SDL_free(base);
            // SDL includes a trailing separator; strip it before taking parent.
            if(program_folder.filename().empty())program_folder=program_folder.parent_path();
        }
        const auto siblings=[](const std::filesystem::path& folder) {
            std::vector<std::filesystem::path> result;
            if(folder.empty())return result;
            std::error_code ec;
            std::filesystem::directory_iterator i(folder.parent_path(),std::filesystem::directory_options::skip_permission_denied,ec),end;
            while(!ec&&i!=end) {
                std::error_code type_error;
                if(i->is_directory(type_error)&&!type_error&&i->path()!=folder)result.push_back(i->path());
                i.increment(ec);
            }
            return result;
        };
        const std::vector<std::vector<std::filesystem::path>> tiers{
            {cartridge_folder},program_folder.empty()?std::vector<std::filesystem::path>{}:std::vector{program_folder},
            siblings(program_folder),siblings(cartridge_folder)};
        // gb_context_get_rom_title's printable prefix of the original 16-byte
        // header, with the same UNKNOWN_GAME fallback.
        std::string header;
        if(image.size()>0x143)for(unsigned i=0;i<16;++i) {
            unsigned ch=image[0x134+i];if(ch<32||ch>126)break;header+=char(ch);
        }
        if(header.empty())header="UNKNOWN_GAME";
        std::vector<std::filesystem::path> names;
        if(extended)names.emplace_back(std::string(title->legacy_extended_save)+".sav");
        if(dx)names.emplace_back(std::string(title->legacy_dx_save)+".sav");
        names.emplace_back(std::string(title->legacy_save)+".sav");names.emplace_back(header+".sav");
        bool found=false;
        for(const auto& folders:tiers) {
            // Preserve old save-id/header-title priority. For the same name
            // within one tier, use the newest valid readable candidate.
            for(const auto& name:names) {
                std::vector<std::pair<std::filesystem::file_time_type,std::filesystem::path>> candidates;
                for(const auto& folder:folders) {
                    auto source=folder/name;error.clear();
                    if(!std::filesystem::is_regular_file(source,error)||error||
                       std::filesystem::file_size(source,error)!=ram_size||error)continue;
                    auto time=std::filesystem::last_write_time(source,error);
                    if(!error)candidates.emplace_back(time,std::move(source));
                }
                std::sort(candidates.rbegin(),candidates.rend());
                for(const auto& candidate:candidates)try {
                    auto bytes=gbcllr::read_file(candidate.second);std::string why;
                    if(extended&&candidate.second.filename()==std::filesystem::path(std::string(title->legacy_extended_save)+".sav"))
                        bytes=gbcllr::prepare_legacy_battery(machine.rom_identity(),bytes,image);
                    if(bytes.size()!=ram_size||!machine.load_battery(bytes,why))continue;
                    std::filesystem::create_directories(c.profile,error);
                    if(!error&&create(target,bytes))
                        c.startup_notice="Copied your previous in-game save. The original is unchanged.";
                    else if(!std::filesystem::exists(target,error))
                        c.startup_notice="Loaded your previous in-game save. It could not yet be saved here; the original is unchanged.";
                    found=true;break;
                }catch(const std::exception&) {
                    // Unreadable source: continue without modifying it.
                }
                if(found)break;
            }
            if(found)break;
        }
        // A save loaded but not yet written here is looked for again next Play.
        error.clear();
        record=!found||(std::filesystem::exists(target,error)&&!error);
    }
    if(record)try {
        std::error_code ignored;std::filesystem::create_directories(c.profile,ignored);
        create(adopted,{});
    }catch(const std::exception&){} // A missing marker only repeats the scan.
    // Content selection precedes machine creation. Seed its separate progress
    // from the ordinary save, using the same nonthrowing atomic creation path.
    error.clear();
    if((save==c.profile/"extended-native.sav"||dx)&&!std::filesystem::exists(save,error)&&!error&&
       std::filesystem::exists(ordinary,error)&&!error)try {
        create(save,gbcllr::read_file(ordinary));
    }catch(const std::exception&){} // Ordinary progress remains intact.
}
namespace {
std::filesystem::path profile_path(const std::filesystem::path& supplied,std::string_view identity) {
    if(!supplied.empty())return std::filesystem::absolute(supplied);
#ifdef _WIN32
    // Honor process-local application-data isolation, with the same layout as
    // SDL's normal Windows preference path. Never change machine settings.
    if(const wchar_t* appdata=_wgetenv(L"APPDATA");appdata&&*appdata) {
        auto root=std::filesystem::path(appdata);
        if(root.is_absolute())return root/"RetroPortingToolKit"/"gbcllr"/identity;
    }
#endif
    char* base=SDL_GetPrefPath("RetroPortingToolKit","gbcllr");
    if(!base)throw std::runtime_error(SDL_GetError());
    auto result=std::filesystem::u8path(base)/identity;SDL_free(base);return result;
}
void bind_package(DesktopConfig& c,const std::string& identity) {
    c.package_profile=profile_path(c.profile_override,identity);
    char* executable_base=SDL_GetBasePath();std::filesystem::path assets=std::filesystem::u8path(executable_base?executable_base:".");SDL_free(executable_base);
    const auto* megaman=gbcllr::megaman_title_for_rom(identity);
    const auto* declared_title=gbcllr::title_variant(identity);
    c.bundled_package=declared_title&&!declared_title->mod_package.empty()
        ?assets/declared_title->mod_package:std::filesystem::path{};
    c.package.reset();c.dx_package.reset();c.remix_package.reset();
    if(auto remix=c.package_profile/desktop_remix_folder/desktop_remix_manifest;std::filesystem::exists(remix)) {
        auto package=gbcllr::read_mod_package(remix,identity);
        if(package.feature.plugin!=desktop_remix_plugin)throw std::runtime_error("The installed Visual Remix package names another plugin.");
        if(!c.visual_remix_saved)c.visual_remix=package.default_enabled;
        c.remix_package=std::move(package);
    }
    if((declared_title&&!declared_title->dx_mod_package.empty())||megaman) {
        auto dx_path=c.package_profile/"native-dx-package.gbmod";
        if(!std::filesystem::exists(dx_path))dx_path=declared_title&&!declared_title->dx_mod_package.empty()
            ?assets/declared_title->dx_mod_package:assets/("assets/mods/"+std::string(megaman->key)+"-dx.gbmod");
        if(std::filesystem::exists(dx_path))c.dx_package=gbcllr::read_mod_package(dx_path,identity);
    }
    auto installed=c.package_profile/"native-package.gbmod";
    auto package_path=!c.package_override.empty()?c.package_override:std::filesystem::exists(installed)?installed:c.bundled_package;
    if(!c.package_override.empty()||(!package_path.empty()&&std::filesystem::exists(package_path))) {
        c.package=gbcllr::read_mod_package(package_path,identity);
        if(c.package->feature.plugin=="gbcllr.xtreme2.coop"&&!c.coop_first_saved)c.coop_first=c.package->feature.player1_character;
        if(c.package->feature.plugin=="gbcllr.xtreme2.coop"&&!c.coop_enabled_saved)
            c.coop_enabled=c.mod_enabled_saved?c.adaptive:c.package->default_enabled;
        if(!c.mod_enabled_saved)c.adaptive=c.package->feature.plugin=="gbcllr.xtreme2.coop"||c.package->default_enabled;
        if(!c.mod_width_saved)c.view_width=c.package->feature.view_width;
        if(!c.mod_color_saved)c.colorization=c.package->feature.colorization;
        if(!c.mod_weapon_cycle_saved)c.weapon_cycle=c.package->feature.weapon_cycle;
        if(!c.mod_smooth_saved)c.smooth_gameplay=c.package->feature.smooth_gameplay;
        if(!c.mod_no_flicker_saved)c.no_flicker=c.package->feature.no_flicker;
        if(megaman&&!c.mod_color_saved)c.colorization=c.dx_package&&c.dx_package->default_enabled;
    }
    c.package_identity=identity;
}
bool extended_save_selected(const DesktopConfig& c,bool package_supports_extended) {
    return package_supports_extended&&c.session_mods&&c.extended_content;
}
std::vector<gbcllr::NativeFeature> selected_features(const DesktopConfig& c) {
    if(!c.package||!c.session_mods)return {};
    auto f=c.package->feature;
    if(auto title=gbcllr::megaman_title_for_plugin(f.plugin)) {
        std::vector<gbcllr::NativeFeature> selected;
        if(c.adaptive||c.weapon_cycle||c.smooth_gameplay||c.no_flicker) {
            f.plugin=title->adaptive;f.colorization=false;f.asset_input.clear();
            f.view_width=c.adaptive?c.view_width:160;
            f.weapon_cycle=c.weapon_cycle;f.smooth_gameplay=c.smooth_gameplay;f.no_flicker=c.no_flicker;
            selected.push_back(std::move(f));
        }
        if(c.colorization&&c.dx_package)selected.push_back(c.dx_package->feature);
        return selected;
    }
    const bool gen2=f.plugin=="gbcllr.gen2.adaptive-view";
    const bool extended=f.plugin=="gbcllr.gen1.extended";
    const bool sml2=f.plugin=="gbcllr.sml2.adaptive-view";
    const bool xtreme2=f.plugin=="gbcllr.xtreme2.adaptive-view"||f.plugin=="gbcllr.xtreme2.coop";
    if(c.sgb_requested&&gen2)return {}; // Preserve the Color-session choice; DMG adapter is unqualified.
    if(!c.adaptive&&!(gen2&&c.gift_enabled)&&!(extended&&c.extended_content)&&!(sml2&&c.colorization)&&!(xtreme2&&(c.weapon_cycle||c.smooth_gameplay||c.coop_enabled)))return {};
    f.weapon_cycle=xtreme2&&c.weapon_cycle;f.smooth_gameplay=xtreme2&&c.smooth_gameplay;
    if(xtreme2){f.plugin=c.coop_enabled?"gbcllr.xtreme2.coop":"gbcllr.xtreme2.adaptive-view";f.player1_character=c.coop_enabled?c.coop_first:0;}
    f.view_width=c.adaptive?c.view_width:160;
    if(extended) {
        if(c.extended_content)f.expanded_encounters=c.expanded_encounters;
        else {
            f.plugin="gbcllr.gen1.adaptive-view";f.asset_input.clear();f.expanded_encounters=false;
        }
    }
    if(f.plugin=="gbcllr.sml2.adaptive-view")f.colorization=c.colorization;
    if(gen2)f.gift=c.gift_enabled?uint32_t(c.gift_choice):0;
    return {f};
}
bool dx_save_selected(const DesktopConfig& c,bool supported) {
    if(!supported)return false;
    const auto features=selected_features(c);
    return std::any_of(features.begin(),features.end(),[](const auto& feature){return feature.colorization;});
}
}
void desktop_stage_cartridge(DesktopConfig& c,const std::filesystem::path& path,bool prepare_data) {
    if(path.empty())throw std::runtime_error("Choose the cartridge before starting.");
    const auto image=gbcllr::read_file(path);
    const auto identity=gbcllr::sha256(image);
    bool compiled=false;
    for(unsigned i=0;i<GBCLLR_PROGRAM_COUNT;++i)compiled|=identity==gbcllr_program_sha256[i];
    if(c.require_compiled&&!compiled)throw std::runtime_error("Not available in this app.");
    if(c.package_identity!=identity) {
        // Resolve packages against the destination profile, transactionally.
        // Keep staged controls/mod choices and the live lobby in this launcher.
        auto selected=c;
        bind_package(selected,identity);
        c.package=std::move(selected.package);c.dx_package=std::move(selected.dx_package);
        c.remix_package=std::move(selected.remix_package);c.visual_remix=selected.visual_remix;
        c.bundled_package=std::move(selected.bundled_package);c.package_identity=identity;
        c.package_profile=std::move(selected.package_profile);
    }
    c.sgb_supported=image.size()>0x146&&image[0x146]==3;
    if(prepare_data)try {gbcllr::prepare_native_data(path,c.package_profile);}
    catch(const std::exception&){} // Recorded; Play checks desktop_require_native_data.
    c.rom=desktop_path_utf8(std::filesystem::absolute(path));
}
std::filesystem::path desktop_visual_remix_root(const DesktopConfig& c) {
    return c.remix_package&&c.visual_remix?c.package_profile/desktop_remix_folder:std::filesystem::path{};
}
void desktop_require_native_data(const DesktopConfig& c) {
#if !GBCLLR_VISUAL_REMIX
    // An enabled package is refused, never silently ignored.
    if(!desktop_visual_remix_root(c).empty())
        throw std::runtime_error("This application does not include Visual Remix. Turn the mod off to play.");
#endif
    gbcllr::require_native_data(c.package_identity,selected_features(c));
}
gbcllr::Model desktop_boot_model(const DesktopBootContext& context,std::string_view identity,
    uint8_t color_flag,std::string_view boot_sha) {
    using gbcllr::Model;
    auto explicit_model=context.config.sgb_requested?std::optional<Model>{Model::dmg}:context.explicit_model;
    std::optional<Model> boot;
    if(!boot_sha.empty()) {
        if(boot_sha=="cf053eccb4ccafff9e67339d4e78e98dce7d1ed59be819d2a1ba2232c6fce1c7")boot=Model::dmg;
        else if(boot_sha=="b4f2e416a35eef52cba161b159c7c8523a92594facb924b3ede0d722867c50c7")boot=Model::cgb;
        else throw std::runtime_error("Choose a qualified DMG or CGB boot ROM.");
    }
    if(boot&&explicit_model&&boot!=explicit_model)
        throw std::runtime_error("Boot ROM does not match the explicit hardware model.");
    auto features=selected_features(context.config);
    auto validate=[&](Model model) {
        if(!features.empty()) {
            gbcllr::NativeMods checked(identity,features,model==Model::cgb);
        }
    };
    auto model=explicit_model.value_or(boot.value_or((color_flag&0x80)?Model::cgb:Model::dmg));
    if(color_flag==0xc0&&model==Model::dmg)
        throw std::runtime_error("This cartridge requires Game Boy Color hardware mode.");
    try {validate(model);}
    catch(const std::exception&) {
        if(color_flag==0xc0)throw;
        auto alternative=model==Model::cgb?Model::dmg:Model::cgb;
        // Consult the actual adapter, rather than duplicating its supported
        // model/profile table. Stock-only carts retain both supported models.
        validate(alternative);
        if(!boot&&!explicit_model)model=alternative;
        else throw std::runtime_error(alternative==Model::dmg?
            "Enabled native enhancements require Game Boy hardware mode.":
            "Enabled native enhancements require Game Boy Color hardware mode.");
    }
    return model;
}
#ifdef RECOMP_LAUNCHER
namespace {
int persist_setup(void* ctx,const char* rom,const char* boot) {
    try {auto& c=*static_cast<DesktopConfig*>(ctx);desktop_stage_cartridge(c,std::filesystem::u8path(rom?rom:""),false);if(c.sgb_requested)c.sgb_boot=boot?boot:"";else c.boot=boot?boot:"";c.persist();return 0;}
    catch(...){return 1;}
}
const char* native_save_path(void* ctx,const char* rom) {
    auto& c=*static_cast<DesktopConfig*>(ctx);
    try {
        if(!rom||!*rom)return nullptr;
        const auto image=std::filesystem::absolute(std::filesystem::u8path(rom));
        const auto size=std::filesystem::file_size(image);
        const auto modified=std::filesystem::last_write_time(image);
        if(!c.native_save_lookup||c.native_save_lookup->image!=image||
           c.native_save_lookup->size!=size||c.native_save_lookup->modified!=modified) {
            auto selected=c;desktop_stage_cartridge(selected,image,false);
            c.native_save_lookup=DesktopSaveLookup{image,selected.package_profile,size,modified,
                selected.package_identity,selected.package&&selected.package->feature.plugin=="gbcllr.gen1.extended",
                gbcllr::title_variant(selected.package_identity)&&!gbcllr::title_variant(selected.package_identity)->legacy_dx_save.empty()};
        }
        const auto& lookup=*c.native_save_lookup;
        auto target=lookup.profile/"native.sav";
        const bool extended=c.package_identity==lookup.identity?
            c.package&&c.package->feature.plugin=="gbcllr.gen1.extended":lookup.extended;
        if(c.save_override&&!c.save_override->empty())target=std::filesystem::absolute(*c.save_override);
        else if(extended_save_selected(c,extended))target=lookup.profile/"extended-native.sav";
        else if(dx_save_selected(c,lookup.dx))target=lookup.profile/"dx-native.sav";
        if(c.native_save_cache!=desktop_path_utf8(target)) {
            c.native_save_cache=desktop_path_utf8(target);
        }
        return c.native_save_cache.c_str();
    }catch(...){c.native_save_lookup.reset();c.native_save_cache.clear();return nullptr;}
}
}
#endif
bool desktop_prepare(DesktopConfig& c,std::filesystem::path& rom,std::filesystem::path& boot,
    std::filesystem::path& save,const std::filesystem::path& profile,bool show,bool force,
    bool model_explicit,gbcllr::Options& options) {
    c.profile_override=profile;c.require_compiled=options.native&&GBCLLR_PROGRAM_COUNT;
    if(!c.save_override)c.save_override=save;
    save=*c.save_override; // A previously resolved default is not a CLI override.
    const bool explicit_save=!save.empty();
    auto select_other_rom=[&](const std::filesystem::path& selected,bool show_again) {
        const auto selected_path=selected; // The caller may pass c.rom, which reset destroys.
        const auto original_save=*c.save_override;
        const bool launcher_used=c.launcher_used;
        const auto package_override=c.package_override;
        const bool link_lobby=c.link_lobby_requested;
        const auto lobby=c.net_lobby;
        const auto controller=c.gamepad_instance,partner=c.partner_instance;
        const bool model_consumed=c.sgb_cli_consumed;
        const auto explicit_model=c.original_explicit_model;
        c=DesktopConfig{};c.package_override=package_override;c.link_lobby_requested=link_lobby;
        c.launcher_used=launcher_used;
        c.net_lobby=lobby;c.gamepad_instance=controller;c.partner_instance=partner;
        c.sgb_cli_consumed=model_consumed;c.original_explicit_model=explicit_model;
        rom=selected_path;save=original_save;
        return desktop_prepare(c,rom,boot,save,profile,show_again,force,model_explicit,options);
    };
    std::string identity;
#ifdef RECOMP_LAUNCHER
    const bool repair_in_launcher=show||c.launcher_used;
#else
    const bool repair_in_launcher=false; // No launcher to reopen: report the error.
#endif
    try {
        if(!rom.empty())identity=gbcllr::sha256(gbcllr::read_file(rom));
        else if(GBCLLR_PROGRAM_COUNT)identity=gbcllr_program_sha256[0];
        else throw std::runtime_error("--rom is required for a ROM-free desktop build");
    }catch(const std::exception&) {
        if(!repair_in_launcher||!GBCLLR_PROGRAM_COUNT)throw;
        identity=gbcllr_program_sha256[0];show=force=true;
    }
    if(options.native&&GBCLLR_PROGRAM_COUNT) {
        bool compiled=false;for(unsigned i=0;i<GBCLLR_PROGRAM_COUNT;++i)compiled|=identity==gbcllr_program_sha256[i];
        if(!compiled) {
            if(!repair_in_launcher)throw std::runtime_error("Not available in this app.");
            // Keep the selected path for the launcher's cartridge verdict. A
            // post-Play file change must reopen setup, never close the app.
            identity=gbcllr_program_sha256[0];show=force=true;
        }
    }
    c.profile=profile_path(profile,identity);
    std::filesystem::create_directories(c.profile);c.load();
    if(rom.empty()&&!c.rom.empty()&&std::filesystem::is_regular_file(std::filesystem::u8path(c.rom))) {
        const auto cached=gbcllr::sha256(gbcllr::read_file(std::filesystem::u8path(c.rom)));
        bool compiled=false;
        for(unsigned i=0;i<GBCLLR_PROGRAM_COUNT;++i)compiled|=cached==gbcllr_program_sha256[i];
        if(cached!=identity&&compiled)return select_other_rom(std::filesystem::u8path(c.rom),show);
        if(cached!=identity&&!compiled)c.rom.clear(); // Let setup repair an unsupported cached input.
    }
    if(!c.sgb_cli_consumed){
        if(options.sgb_service)c.sgb_requested=true;
        c.original_explicit_model=model_explicit?std::optional(options.model):std::nullopt;
        c.sgb_cli_consumed=true;
    }
    std::vector<uint8_t> profile_image;
    try {if(!rom.empty())profile_image=gbcllr::read_file(rom);else if(std::filesystem::is_regular_file(std::filesystem::u8path(c.rom)))profile_image=gbcllr::read_file(std::filesystem::u8path(c.rom));}
    catch(const std::exception&) {if(!repair_in_launcher)throw;}
    c.sgb_supported=profile_image.size()>0x146&&profile_image[0x146]==3;
    c.net_start.reset();c.link_retry=false;
    bind_package(c,identity);
    const auto* declared_title=gbcllr::title_variant(identity);
    if(!rom.empty())c.rom=desktop_path_utf8(std::filesystem::absolute(rom));
    if(!(show&&(force||!c.skip_launcher))&&!c.rom.empty()&&std::filesystem::is_regular_file(std::filesystem::u8path(c.rom))) {
        // A failure never keeps the launcher closed: open it so the player can
        // turn off a selected mod that needs the data, or play without it.
        try {gbcllr::prepare_native_data(std::filesystem::u8path(c.rom),c.package_profile);}catch(const std::exception&){}
        try {desktop_require_native_data(c);}catch(const std::exception&){if(repair_in_launcher)show=force=true;}
    }
    if(!boot.empty()){if(options.sgb_service)c.sgb_boot=desktop_path_utf8(std::filesystem::absolute(boot));else c.boot=desktop_path_utf8(std::filesystem::absolute(boot));}
    DesktopBootContext boot_context{c,c.original_explicit_model};
    {
        try {
            if(!c.rom.empty()) {
                auto image=gbcllr::read_file(std::filesystem::u8path(c.rom));
                options.model=desktop_boot_model(boot_context,identity,image.size()>0x143?image[0x143]:0,
                    (c.sgb_requested?c.sgb_boot:c.boot).empty()?std::string{}:gbcllr::sha256(gbcllr::read_file(c.sgb_requested?c.sgb_boot:c.boot)));
            }
        }catch(const std::exception&){} // The setup wizard can repair moved inputs.
    }
    c.color=options.model==gbcllr::Model::cgb;
    if(save.empty())save=c.profile/"native.sav";else save=std::filesystem::absolute(save);
#ifdef RECOMP_LAUNCHER
    if(show&&(force||!c.skip_launcher)) {
        c.launcher_used=true;
        RecompLauncherCSettings s{};s.window_scale=c.scale;s.fullscreen=c.fullscreen;s.volume=c.volume;
        s.enable_audio=c.audio;s.audio_freq=48000;s.linear_filter=c.linear;s.player_src[0]=c.source;
        s.deadzone[0]=c.deadzone;s.skip_launcher=c.skip_launcher;s.assist_tools=c.shortcuts;
        std::copy(c.keys.begin(),c.keys.end(),s.player_key_bind[0]);std::copy(c.pads.begin(),c.pads.end(),s.player_pad_bind[0]);
        if(c.legacy_preferences) {
            std::copy(c.alternate_keys.begin(),c.alternate_keys.end(),s.player_key_bind[0]+10);
            std::copy(c.alternate_pads.begin(),c.alternate_pads.end(),s.player_pad_bind[0]+10);
        }
        s.player_src[1]=c.partner_source;s.deadzone[1]=c.partner_deadzone;
        std::copy(c.partner_keys.begin(),c.partner_keys.end(),s.player_key_bind[1]);std::copy(c.partner_pads.begin(),c.partner_pads.end(),s.player_pad_bind[1]);
        std::snprintf(s.player_gamepad_guid[1],sizeof s.player_gamepad_guid[1],"%s",c.partner_guid.c_str());
        std::copy(c.shortcut_keys.begin(),c.shortcut_keys.end(),s.assist_key_bind);std::copy(c.shortcut_pads.begin(),c.shortcut_pads.end(),s.assist_pad_bind);
        const unsigned turbo_binding=c.legacy_preferences?7:4;
        s.assist_key_bind[turbo_binding]=c.turbo_key;s.assist_pad_bind[turbo_binding]=c.turbo_pad;
        if(c.legacy_preferences){s.assist_key_bind[8]=c.turbo_alternate_key;s.assist_pad_bind[8]=c.turbo_alternate_pad;}
        s.assist_fast_forward_multiplier=DesktopConfig::turbo_multiplier;
        const bool launcher_sgb=c.sgb_requested;const auto launcher_boot=c.sgb_requested?c.sgb_boot:c.boot;
        std::snprintf(s.bios_path,sizeof s.bios_path,"%s",launcher_boot.c_str());
        std::snprintf(s.player_gamepad_guid[0],sizeof s.player_gamepad_guid[0],"%s",c.gamepad_guid.c_str());
        auto defaults=s;DesktopConfig fresh;defaults.window_scale=fresh.scale;defaults.fullscreen=0;defaults.volume=100;
        defaults.enable_audio=1;defaults.linear_filter=0;defaults.skip_launcher=0;defaults.player_src[0]=1;
        defaults.deadzone[0]=fresh.deadzone;defaults.assist_tools=1;defaults.player_gamepad_guid[0][0]=0;defaults.player_gamepad_instance[0]=0;
        std::copy(fresh.keys.begin(),fresh.keys.end(),defaults.player_key_bind[0]);std::copy(fresh.pads.begin(),fresh.pads.end(),defaults.player_pad_bind[0]);
        if(c.legacy_preferences) {
            std::copy(fresh.alternate_keys.begin(),fresh.alternate_keys.end(),defaults.player_key_bind[0]+10);
            std::copy(fresh.alternate_pads.begin(),fresh.alternate_pads.end(),defaults.player_pad_bind[0]+10);
        }
        defaults.player_src[1]=fresh.partner_source;defaults.deadzone[1]=fresh.partner_deadzone;
        std::copy(fresh.partner_keys.begin(),fresh.partner_keys.end(),defaults.player_key_bind[1]);std::copy(fresh.partner_pads.begin(),fresh.partner_pads.end(),defaults.player_pad_bind[1]);
        defaults.player_gamepad_guid[1][0]=0;defaults.player_gamepad_instance[1]=0;
        std::copy(fresh.shortcut_keys.begin(),fresh.shortcut_keys.end(),defaults.assist_key_bind);std::copy(fresh.shortcut_pads.begin(),fresh.shortcut_pads.end(),defaults.assist_pad_bind);
        defaults.assist_key_bind[turbo_binding]=fresh.turbo_key;defaults.assist_pad_bind[turbo_binding]=fresh.turbo_pad;
        if(c.legacy_preferences){defaults.assist_key_bind[8]=fresh.turbo_alternate_key;defaults.assist_pad_bind[8]=fresh.turbo_alternate_pad;}
        defaults.assist_fast_forward_multiplier=DesktopConfig::turbo_multiplier;
        auto title=desktop_title(identity),config=desktop_path_utf8(c.profile/"desktop.cfg"),cache=desktop_path_utf8(c.profile/"rom.cfg");
        RecompLauncherCGameInfo gi{};launcher_profile_apply(options.model==gbcllr::Model::cgb?"gbc":"gb",&gi);
        c.presentation_filter_selected=false;
        auto mod_provider=desktop_mod_provider(c);gi.mods=&mod_provider;
        DesktopSourcePickers source_pickers(c,mod_provider);
        gi.name=title.c_str();gi.has_screen_kind=0;gi.has_bios=1;
        if(declared_title)gi.boxart_path=declared_title->boxart.data();
#if GBCLLR_HLE_ONLY
        gi.has_bios=0;
#endif
        if(c.package&&(c.package->feature.plugin=="gbcllr.xtreme2.coop"||c.package->feature.plugin=="gbcllr.xtreme2.adaptive-view"))gi.native_player_count=gi.num_players=2;
        gi.bios_verify_for_rom=desktop_verify_boot_for_rom;gi.bios_verify_ctx=&boot_context;
        gi.native_save_path=native_save_path;gi.native_save_path_ctx=&c;
        if(c.package&&c.package->feature.plugin=="gbcllr.oracle.adaptive-view")gi.camera_zoom_feature="adaptive-view";
        gi.config_path=config.c_str();gi.rom_cache_path=cache.c_str();gi.default_settings=&defaults;
        gi.settings_bindings=1;
        const char* virtual_labels[]={"Virtual L","Virtual R","Up (alternate)","Down (alternate)","Left (alternate)","Right (alternate)",
            "A (alternate)","B (alternate)","Start (alternate)","Select (alternate)"};
        gi.virtual_button_labels=virtual_labels;gi.virtual_button_count=c.legacy_preferences?10:2;
        const char* labels[]={"Menu","Rewind","Save state","Load state","Turbo (hold)"};
        const char* legacy_labels[]={"Menu","Rewind","Save state","Load state","Menu (alternate)","Save state (alternate)","Load state (alternate)","Turbo (hold)","Turbo (alternate)"};
        gi.assist_binding_labels=c.legacy_preferences?legacy_labels:labels;gi.assist_binding_count=c.legacy_preferences?9:5;
        gi.assist_fast_forward_min=gi.assist_fast_forward_max=DesktopConfig::turbo_multiplier;
        std::vector<RecompLauncherCRomRevision> revisions;
        for(const auto& variant:gbcllr::title_definition().variants) {
            bool included=false;
            for(unsigned i=0;i<GBCLLR_PROGRAM_COUNT;++i)included|=variant.sha256==gbcllr_program_sha256[i];
            revisions.push_back({variant.title.data(),variant.sha256.data(),nullptr,nullptr,included?1:0,
                included?nullptr:"Not available in this app."});
        }
        if(revisions.empty())revisions.push_back({title.c_str(),identity.c_str(),nullptr,nullptr,1,nullptr});
        gi.rom_revisions=revisions.data();gi.num_rom_revisions=int(revisions.size());gi.needs_setup=0;
        gi.persist_setup=persist_setup;gi.persist_setup_ctx=&c;
#ifdef GBCLLR_NETPLAY
        if(c.link_lobby_requested||c.coop_enabled)desktop_net_lobby(c,gi);
#endif
        char selected[4096]{};char* base=SDL_GetBasePath();std::string assets=base?base:".";SDL_free(base);
        auto caller_directory=std::filesystem::current_path();
        int result=recomp_launcher_run_window(title.c_str(),&s,&gi,assets.c_str(),c.rom.c_str(),selected,sizeof selected);
        std::filesystem::current_path(caller_directory);
        c.scale=s.window_scale;c.fullscreen=s.fullscreen;c.volume=s.volume;c.audio=s.enable_audio!=0;if(!c.presentation_filter_selected)c.linear=s.linear_filter!=0;
        c.source=s.player_src[0];c.deadzone=s.deadzone[0];c.skip_launcher=s.skip_launcher!=0;c.shortcuts=s.assist_tools!=0;
        c.gamepad_instance=s.player_gamepad_instance[0];c.gamepad_guid=s.player_gamepad_guid[0];
        c.partner_source=s.player_src[1];c.partner_deadzone=s.deadzone[1];
        c.partner_instance=s.player_gamepad_instance[1];c.partner_guid=s.player_gamepad_guid[1];
        std::copy_n(s.player_key_bind[1],10,c.partner_keys.begin());std::copy_n(s.player_pad_bind[1],10,c.partner_pads.begin());
        if(c.sgb_requested==launcher_sgb||std::string(s.bios_path)!=launcher_boot){if(c.sgb_requested)c.sgb_boot=s.bios_path;else c.boot=s.bios_path;}
        std::copy_n(s.player_key_bind[0],10,c.keys.begin());std::copy_n(s.player_pad_bind[0],10,c.pads.begin());
        if(c.legacy_preferences) {
            std::copy_n(s.player_key_bind[0]+10,8,c.alternate_keys.begin());
            std::copy_n(s.player_pad_bind[0]+10,8,c.alternate_pads.begin());
        }
        const auto shortcut_count=c.legacy_preferences?c.shortcut_keys.size():4u;
        std::copy_n(s.assist_key_bind,shortcut_count,c.shortcut_keys.begin());
        std::copy_n(s.assist_pad_bind,shortcut_count,c.shortcut_pads.begin());
        c.turbo_key=s.assist_key_bind[turbo_binding];c.turbo_pad=s.assist_pad_bind[turbo_binding];
        if(c.legacy_preferences){c.turbo_alternate_key=s.assist_key_bind[8];c.turbo_alternate_pad=s.assist_pad_bind[8];}
        if(result!=0){c.persist();return false;}
        c.rom=selected;
        std::string selected_identity;
        try {selected_identity=gbcllr::sha256(gbcllr::read_file(std::filesystem::u8path(c.rom)));}
        catch(const std::exception&) {return select_other_rom(std::filesystem::u8path(c.rom),true);}
        const bool changed_variant=selected_identity!=identity;
        if(changed_variant) {
            // Carry this launcher's choices to the selected cartridge. Native
            // progress is a different file and is never copied or overwritten.
            c.profile=profile_path(profile,selected_identity);
            std::filesystem::create_directories(c.profile);c.persist();
            if(!select_other_rom(std::filesystem::u8path(c.rom),false))return false;
        } else c.persist();
#ifdef GBCLLR_NETPLAY
        if(s.netplay_launch.enabled) {
            try {desktop_net_launch(c,s.netplay_launch,options,save);c.link_error.clear();}
            catch(const std::exception& error) {c.link_error=error.what();c.link_retry=true;c.link_lobby_requested=true;return true;}
        }
#endif
        c.link_lobby_requested=false;
        if(changed_variant)return true; // The selected profile has already resolved its services/mods/save.
    }
#else
    (void)show;(void)force;
#endif
    rom=std::filesystem::u8path(c.rom);boot=std::filesystem::u8path(c.sgb_requested?c.sgb_boot:c.boot);
    if(rom.empty())throw std::runtime_error("choose the cartridge before starting");
    std::vector<uint8_t> image;
    try {image=gbcllr::read_file(rom);}
    catch(const std::exception&) {if(repair_in_launcher)return select_other_rom(rom,true);throw;}
    if(gbcllr::sha256(image)!=identity) {
        if(repair_in_launcher)return select_other_rom(rom,true);
        throw std::runtime_error("desktop profile cartridge identity differs");
    }
    desktop_require_native_data(c); // Starts without the launcher report the real cause.
    options.model=desktop_boot_model(boot_context,identity,image.size()>0x143?image[0x143]:0,
        boot.empty()?std::string{}:gbcllr::sha256(gbcllr::read_file(boot)));
#if GBCLLR_HLE_ONLY
    boot.clear(); // Native post-boot provider; preserve the saved external BIOS preference.
#endif
    options.sgb_service=c.sgb_requested;c.sgb_current=options.sgb_service;
    if(options.sgb_service&&!c.sgb_supported)throw std::runtime_error("This cartridge does not advertise SGB features.");
    c.color=options.model==gbcllr::Model::cgb;
    if(!explicit_save&&extended_save_selected(c,c.package&&c.package->feature.plugin=="gbcllr.gen1.extended")){
        // Resolve the ordinary save and final launcher selection first. Keep
        // its progress intact; initialize the Extended save only once.
        auto extended_save=c.profile/"extended-native.sav";
        if(!std::filesystem::exists(extended_save)&&std::filesystem::exists(save))
            std::filesystem::copy_file(save,extended_save,std::filesystem::copy_options::skip_existing);
        save=std::move(extended_save);
    }
    if(!explicit_save) {
        const auto* title=gbcllr::title_variant(identity);
        if(dx_save_selected(c,title&&!title->legacy_dx_save.empty()))save=c.profile/"dx-native.sav";
    }
    if(auto selected=selected_features(c);!selected.empty()) {
        const bool gen2=selected.front().plugin=="gbcllr.gen2.adaptive-view";
        options.mods.insert(options.mods.end(),std::make_move_iterator(selected.begin()),std::make_move_iterator(selected.end()));
        // The UI action queues a single delivery for this execution. The
        // serialized module owns waiting/consumed status from here; future
        // launches do not silently repeat an inventory gift.
        if(gen2&&c.gift_enabled){c.gift_enabled=false;c.persist();}
    }
    return true;
}
