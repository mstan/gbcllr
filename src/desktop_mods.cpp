#include "desktop_mods.hpp"
#include "native_mods.hpp"
#include "native_data.hpp"
#include "megaman_titles.hpp"
#include "gen2_gifts.hpp"
#include <gbcllr/title.hpp>
#include <charconv>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <sstream>
#include <iomanip>

namespace {
constexpr const char* presentation_package=desktop_presentation_package;
constexpr const char* presentation_feature=desktop_presentation_feature;
bool presentation_identity(const char* p,const char* f){return p&&f&&!std::strcmp(p,presentation_package)&&!std::strcmp(f,presentation_feature);}
bool sgb_identity(DesktopConfig& c,const char* p,const char* f){return c.sgb_supported&&p&&f&&!std::strcmp(p,desktop_sgb_package)&&!std::strcmp(f,desktop_sgb_feature);}
constexpr const char* feature="adaptive-view";
constexpr int widths[]={-1,256,336,512,160};
constexpr const char* labels[]={"Fit to screen","16:9","21:9","32:9","Original"};
DesktopConfig& config(void* p){return *static_cast<DesktopConfig*>(p);}
bool identity(DesktopConfig& c,const char* p,const char* f){return c.package&&p&&f&&c.package->id==p&&std::strcmp(f,feature)==0;}
bool gift_identity(DesktopConfig& c,const char* p,const char* f){return c.package&&c.package->feature.plugin=="gbcllr.gen2.adaptive-view"&&p&&f&&c.package->id==p&&!std::strcmp(f,"native-gift");}
template<size_t N> void copy(char(&dst)[N],const std::string& s){std::snprintf(dst,N,"%s",s.c_str());}
std::string value(int n){return n<0?"fit":std::to_string(n);}
bool sml2(DesktopConfig& c){return c.package&&c.package->feature.plugin=="gbcllr.sml2.adaptive-view";}
bool sml2_dx_identity(DesktopConfig& c,const char* p,const char* f){return sml2(c)&&p&&f&&c.package->id==p&&!std::strcmp(f,"dx-color");}
bool gen2(DesktopConfig& c){return c.package&&c.package->feature.plugin=="gbcllr.gen2.adaptive-view";}
bool extended(DesktopConfig& c){return c.package&&c.package->feature.plugin=="gbcllr.gen1.extended";}
bool extended_identity(DesktopConfig& c,const char* p,const char* f,const char* id){return extended(c)&&p&&f&&c.package->id==p&&!std::strcmp(f,id);}
bool oracle(DesktopConfig& c){return c.package&&c.package->feature.plugin=="gbcllr.oracle.adaptive-view";}
bool coop(DesktopConfig& c){return c.package&&c.package->feature.plugin=="gbcllr.xtreme2.coop";}
bool xtreme2(DesktopConfig& c){return coop(c)||(c.package&&c.package->feature.plugin=="gbcllr.xtreme2.adaptive-view");}
bool megaman(DesktopConfig& c){return c.package&&gbcllr::megaman_title_for_plugin(c.package->feature.plugin);}
bool dx_identity(DesktopConfig& c,const char* p,const char* f){return c.dx_package&&p&&f&&c.dx_package->id==p&&!std::strcmp(f,"dx-color");}
bool weapon_identity(DesktopConfig& c,const char* p,const char* f){return (xtreme2(c)||megaman(c))&&p&&f&&c.package->id==p&&!std::strcmp(f,"weapon-cycle");}
bool coop_identity(DesktopConfig& c,const char* p,const char* f){return xtreme2(c)&&p&&f&&c.package->id==p&&!std::strcmp(f,"coop");}
const char* author(DesktopConfig& c){
 if(c.package&&!c.package->author.empty())return c.package->author.c_str();
 const auto* title=gbcllr::title_variant(c.package_identity);
 return title&&!title->mod_author.empty()?title->mod_author.data():"gbcllr contributors";
}
const char* dx_author(DesktopConfig& c){return c.dx_package->author.empty()?"See bundled DX credits":c.dx_package->author.c_str();}
bool custom(DesktopConfig& c){for(auto n:widths)if(n==c.view_width)return false;return true;}
int game_packages(DesktopConfig& c){return int(bool(c.package))+int(bool(c.dx_package));}
int game_features(void* p){auto& c=config(p);return (c.package?(megaman(c)?4:xtreme2(c)?4:extended(c)?3:(gen2(c)||sml2(c))?2:1):0)+int(bool(c.dx_package));}
// An installed Visual Remix package is listed after the built-in entries.
bool remix_identity(DesktopConfig& c,const char* p,const char* f){return c.remix_package&&p&&f&&c.remix_package->id==p&&!std::strcmp(f,desktop_remix_feature);}
const char* remix_status(DesktopConfig& c) {
#if GBCLLR_VISUAL_REMIX
 return c.visual_remix?"Enabled on next start; offline play only":"Disabled";
#else
 return c.visual_remix?"Not included in this application; turn off to play":"Not included in this application";
#endif
}
int base_count(void* p){return game_packages(config(p))+2+config(p).sgb_supported;}
int base_feature_count(void* p){return game_features(p)+2+config(p).sgb_supported;}
int count(void* p){return base_count(p)+int(bool(config(p).remix_package));}
int feature_count(void* p){return base_feature_count(p)+int(bool(config(p).remix_package));}
int package_get(void* p,int i,RecompLauncherCModPackage* out) {
 auto& c=config(p);if(!out||i<0||i>=count(p))return 0;*out={};
 if(i==base_count(p)){
  copy(out->id,c.remix_package->id);copy(out->version,c.remix_package->version);copy(out->name,"Visual Remix");
  copy(out->author,c.remix_package->author.empty()?"Package author not stated":c.remix_package->author);
  copy(out->description,c.remix_package->description.empty()?"Data-only picture remix. Changes the finished picture only; saves and game logic are untouched.":c.remix_package->description);
  copy(out->status,remix_status(c));out->enabled=c.visual_remix;out->removable=1;return 1;
 }
 if(i==base_count(p)-1){
  copy(out->id,"gbcllr.diagnostics");copy(out->version,"1");copy(out->name,"Diagnostics and replay recording");copy(out->author,"gbcllr contributors");
  copy(out->description,"Bounded local input recordings and bug reports. Recording is enabled by default and remembered for this game.");
  copy(out->status,"Applies on next start");out->enabled=c.diagnostics;return 1;
 }
 if(i==game_packages(c)+1){
  copy(out->id,desktop_sgb_package);copy(out->version,"1");copy(out->name,"Cartridge Super Game Boy");copy(out->author,"gbcllr contributors");
  copy(out->description,"Enable a DMG/SGB session on the next start. Save in game before quitting. The cartridge supplies its own regional colors and border; display switches then apply live.");
  copy(out->status,c.sgb_current?"Active in current session":"Requires next start");out->enabled=c.sgb_requested;return 1;
 }
 if(i==game_packages(c)){
  copy(out->id,presentation_package);copy(out->version,"1");copy(out->name,"Presentation");copy(out->author,"gbcllr contributors");
  copy(out->description,"Live palettes, screen effects, frame borders and an optional FPS counter. Native preserves authentic game colors.");
  copy(out->status,"Built in; applies live in Mods");out->enabled=c.presentation.enabled;return 1;
 }
 if(c.dx_package&&i==1){
  copy(out->id,c.dx_package->id);copy(out->version,c.dx_package->version);copy(out->name,"DX color");copy(out->author,dx_author(c));
  const bool installed=std::filesystem::exists(c.package_profile/"native-dx-package.gbmod");
  copy(out->description,c.dx_package->description);copy(out->status,installed?"Installed native mod; applies on next start":"Included with the app; applies on next start");out->enabled=c.colorization;out->removable=installed;return 1;
 }
 copy(out->id,c.package->id);copy(out->version,c.package->version);copy(out->name,megaman(c)||xtreme2(c)||gen2(c)||extended(c)||sml2(c)?"Native enhancements":"Widescreen");
 copy(out->author,author(c));
 copy(out->description,extended(c)?"Choose widescreen,Extended content and optional expanded encounters.":oracle(c)?"Reveal more of large rooms and their actors. Other scenes retain the original view.":(c.package&&c.package->feature.plugin=="gbcllr.gen1.adaptive-view")?"Expand the qualified Pallet field and its native actors. Other scenes retain the original view.":gen2(c)?"Expand the qualified Cherrygrove field and its native objects. Other scenes retain the original view.":"Expand the world, enemy range and HUD to your window.");
 bool installed=std::filesystem::exists(c.package_profile/"native-package.gbmod");
 copy(out->status,installed?"Installed package":"Included with the app");out->removable=installed;out->enabled=c.adaptive||c.gift_enabled||(sml2(c)&&c.colorization)||(extended(c)&&c.extended_content)||((xtreme2(c)||megaman(c))&&(c.weapon_cycle||c.smooth_gameplay||c.no_flicker||c.coop_enabled));return 1;
}
int feature_get(void* p,int i,RecompLauncherCModFeature* out) {
 auto& c=config(p);if(!out||i<0||i>=feature_count(p))return 0;*out={};
 if(i==base_feature_count(p)){
  copy(out->id,desktop_remix_feature);copy(out->package_id,c.remix_package->id);copy(out->package_version,c.remix_package->version);
  copy(out->package_name,"Visual Remix");copy(out->name,"Visual Remix");copy(out->group,"Presentation");
  copy(out->author,c.remix_package->author.empty()?"Package author not stated":c.remix_package->author);
  copy(out->description,"Show the remixed picture from this data-only package. Presentation only; applies on next start and never in linked play.");
  copy(out->status,remix_status(c));out->enabled=c.visual_remix;out->channel=RECOMP_MOD_CHANNEL_EXPERIMENTAL;return 1;
 }
 if(i==base_feature_count(p)-1){
  copy(out->id,"recording");copy(out->package_id,"gbcllr.diagnostics");copy(out->package_version,"1");copy(out->package_name,"Diagnostics and replay recording");
  copy(out->name,"Automatic recording");copy(out->group,"Diagnostics");copy(out->author,"gbcllr contributors");
  copy(out->description,"Keep bounded local input and checkpoint history for bug reports. No files are uploaded. Applies on next start.");
  copy(out->status,c.diagnostics?"Enabled on next start":"Disabled on next start");out->enabled=c.diagnostics;return 1;
 }
 if(i==game_features(p)+1){
  copy(out->id,desktop_sgb_feature);copy(out->package_id,desktop_sgb_package);copy(out->package_version,"1");copy(out->package_name,"Cartridge Super Game Boy");
  copy(out->name,"SGB session (next start)");copy(out->group,"Super Game Boy");copy(out->author,"gbcllr contributors");
  copy(out->description,"Next start uses a DMG/SGB compatibility session with your native save. Save in game before quitting; changing this never restarts current play. Colors and cartridge border apply live after startup. Offline only.");
  copy(out->status,c.sgb_current?(c.sgb_requested?"Active; next start enabled":"Active; next start returns to native"):c.sgb_requested?"Selected for next start":"Native session");
  out->enabled=c.sgb_requested;out->option_count=2;out->channel=RECOMP_MOD_CHANNEL_EXPERIMENTAL;return 1;
 }
 if(i==game_features(p)){
  copy(out->id,presentation_feature);copy(out->package_id,presentation_package);copy(out->package_version,"1");copy(out->package_name,"Presentation");
  copy(out->name,"Display");copy(out->group,"Presentation");copy(out->author,"gbcllr contributors");
  copy(out->description,"Change palettes, color correction, screen effects, frame borders and FPS live. SGB palettes are tints; cartridge-supplied SGB borders have their own control.");
  copy(out->status,c.presentation.enabled?"Enabled":"Disabled");out->enabled=c.presentation.enabled;out->option_count=int(gbcllr::presentation_options().size());out->quick=1;return 1;
 }
 if(megaman(c)&&i==4&&c.dx_package){
  copy(out->id,"dx-color");copy(out->package_id,c.dx_package->id);copy(out->package_version,c.dx_package->version);copy(out->package_name,"DX color");
  copy(out->name,"DX color");copy(out->group,"Presentation");copy(out->author,dx_author(c));copy(out->description,c.dx_package->description);
  copy(out->status,c.colorization?"Enabled on next start":"Disabled");out->enabled=c.colorization;return 1;
 }
 if(sml2(c)&&i==1){
  copy(out->id,"dx-color");copy(out->package_id,c.package->id);copy(out->package_version,c.package->version);copy(out->package_name,"Native enhancements");
  copy(out->name,"DX color");copy(out->group,"Presentation");copy(out->author,author(c));
  copy(out->description,"Use DX artwork and color with a separate in-game save. The app prepares the artwork from your original cartridge automatically. Applies on next start.");
  copy(out->status,c.colorization?"Enabled on next start":"Original artwork and save on next start");out->enabled=c.colorization;return 1;
 }
 if(megaman(c)&&i==3){
  copy(out->id,"no-flicker");copy(out->package_id,c.package->id);copy(out->package_version,c.package->version);copy(out->package_name,"Native enhancements");
  copy(out->name,"No sprite flicker");copy(out->group,"Presentation");copy(out->author,author(c));
  copy(out->description,"Remove hardware and alternating-frame sprite flicker; damage and invincibility flashes remain. Widescreen and DX always use full sprite drawing. Turning this off restores original limits at native width with DX off. Applies on next start.");
  copy(out->status,c.no_flicker?"Enabled on next start":"Original limits at native width, DX off");out->enabled=c.no_flicker;return 1;
 }
 if(extended(c)&&i){
  copy(out->id,i==1?"extended-content":"expanded-encounters");copy(out->package_id,c.package->id);copy(out->package_version,c.package->version);
  const bool imported_species=!gbcllr::native_data_source_requirements(c.package_identity).empty();
  copy(out->package_name,"Native enhancements");copy(out->name,i==1?(imported_species?"Gen 2 Pok\u00e9mon":"Extended content"):"Expanded encounters");copy(out->group,"Optional content");copy(out->author,author(c));
  copy(out->description,i==1?(imported_species?"Add 100 Pok\u00e9mon from Crystal with Gen 1 battle rules. Uses a separate save.":"Add the Extended Pokemon and moves. Uses a separate desktop save,starting from your current game."):"Find additional Pokemon in rare wild encounters. Original species remain available.");
  if(i==1)out->option_count=int(gbcllr::native_data_source_requirements(c.package_identity).size());
  out->enabled=c.extended_content&&(i==1||c.expanded_encounters);
  const auto* title=gbcllr::title_variant(c.package_identity);
  // Prepared data, or a valid Crystal already chosen in this profile, is enough.
  const bool needs_source=imported_species&&title&&gbcllr::native_data_identity(title->native_data).empty()&&
   !gbcllr::native_data_source_selected(gbcllr::native_data_source_requirements(c.package_identity).front().id);
  copy(out->status,out->enabled?(needs_source?"Choose Crystal with Browse":"Enabled"):i==2&&!c.extended_content?"Requires Extended content":"Disabled");out->channel=RECOMP_MOD_CHANNEL_EXPERIMENTAL;return 1;
 }
 if(i==1&&(xtreme2(c)||megaman(c))){
  copy(out->id,"weapon-cycle");copy(out->package_id,c.package->id);copy(out->package_version,c.package->version);
  copy(out->package_name,"Native enhancements");copy(out->name,"Quick weapon switching");copy(out->group,"Gameplay");copy(out->author,author(c));
  copy(out->description,megaman(c)?"L/R selects previous/next acquired equipment, including empty weapons. Holding does not repeat. Map Virtual L/R in Controller settings. Applies on next start.":"Virtual L/R cycles X's acquired weapons. Zero keeps the original technique controls. Change takes effect on the next start; map Virtual L/R in Controller settings.");
  out->enabled=c.weapon_cycle;copy(out->status,c.weapon_cycle?"Enabled on next start":"Disabled");out->channel=RECOMP_MOD_CHANNEL_EXPERIMENTAL;return 1;
 }
 if((i==3&&xtreme2(c))||(i==2&&megaman(c))){
  copy(out->id,"smooth-gameplay");copy(out->package_id,c.package->id);copy(out->package_version,c.package->version);
  copy(out->package_name,"Native enhancements");copy(out->name,"Smooth gameplay");copy(out->group,"Gameplay");copy(out->author,author(c));
  copy(out->description,megaman(c)?"Give game logic extra CPU time to remove slowdown while display and audio keep normal speed. DX includes its authored CPU timing even with this setting off. Applies on next start.":"Remove sprite-limit flicker and give game logic extra CPU time while keeping normal display and audio speed. Applies on the next start; the host selects it for co-op sessions.");
  out->enabled=c.smooth_gameplay;copy(out->status,c.smooth_gameplay?"Enabled on next start":"Disabled");out->channel=RECOMP_MOD_CHANNEL_EXPERIMENTAL;return 1;
 }
 if(i==2&&xtreme2(c)){
  copy(out->id,"coop");copy(out->package_id,c.package->id);copy(out->package_version,c.package->version);
  copy(out->package_name,"Native enhancements");copy(out->name,"X + Zero co-op");copy(out->group,"Gameplay");copy(out->author,author(c));
  copy(out->description,"Play together as X and Zero with original graphics and personal menus. Only the host campaign is saved. Takes effect on the next start.");
  out->enabled=c.coop_enabled;copy(out->status,c.coop_enabled?"Enabled on next start":"Disabled");out->option_count=3;out->channel=RECOMP_MOD_CHANNEL_EXPERIMENTAL;return 1;
 }
 if(i==1){copy(out->id,"native-gift");copy(out->package_id,c.package->id);copy(out->package_version,c.package->version);
  copy(out->package_name,"Native enhancements");copy(out->name,"Queue a gift");copy(out->group,"Optional gifts");copy(out->author,author(c));
  copy(out->description,"One gift on this launch after Carrie's unlock. Collect items upstairs in a Pokémon Center. Decorations appear after Save and Continue. Existing pending gifts are preserved. Offline only.");
  copy(out->status,c.gift_enabled?"Queued for next launch":"Not queued");out->enabled=c.gift_enabled;out->option_count=1;out->channel=RECOMP_MOD_CHANNEL_EXPERIMENTAL;return 1;}
 copy(out->id,feature);copy(out->package_id,c.package->id);copy(out->package_version,c.package->version);
 copy(out->package_name,"Widescreen");copy(out->name,"Widescreen");copy(out->group,"Presentation");
 copy(out->author,author(c));
 bool sgb_gen2=gen2(c)&&(c.sgb_requested||c.sgb_current);
 copy(out->description,sgb_gen2?"DMG/SGB sessions use the original SGB view. Your widescreen choice is kept for native Color sessions.":"Fit follows the window. Unsupported scenes retain the original view.");
 copy(out->status,sgb_gen2?"Original SGB view; Color choice kept":c.adaptive?"Enabled":"Disabled");out->enabled=c.adaptive;out->option_count=oracle(c)?2:1;out->channel=RECOMP_MOD_CHANNEL_EXPERIMENTAL;return 1;
}
int option_get(void* p,const char* package,const char* f,int i,RecompLauncherCModOption* out) {
 auto& c=config(p);if(!out||i<0)return 0;*out={};
 if(extended_identity(c,package,f,"extended-content")){
  auto sources=gbcllr::native_data_source_requirements(c.package_identity);
  if(size_t(i)>=sources.size())return 0;const auto& source=sources[i];
  copy(out->id,"source-"+std::string(source.id));copy(out->label,std::string(source.name));
  copy(out->description,"Choose your original cartridge. The app prepares the added Pokemon automatically.");
  auto selected=c.content_images.find(std::string(source.id));
  if(selected!=c.content_images.end())copy(out->value,selected->second);
  out->type=RECOMP_MOD_OPTION_TEXT;return 1;
 }
 if(sgb_identity(c,package,f)){
  if(i>1)return 0;copy(out->id,i?"border":"colors");copy(out->label,i?"Cartridge border":"Cartridge colors");
  copy(out->description,i?"Original 256x224 SGB layout. Toggle live in an active SGB session once the cartridge has sent its border.":"Actual game-supplied SGB palettes and regions. Toggle live after the DMG/SGB session has started.");
  copy(out->value,(i?c.sgb_border:c.sgb_colors)?"1":"0");copy(out->default_value,i?"0":"1");out->type=RECOMP_MOD_OPTION_CHOICE;out->choice_count=2;return 1;
 }
 if(presentation_identity(package,f)){
  auto options=gbcllr::presentation_options();if(size_t(i)>=options.size())return 0;const auto& o=options[i];
  copy(out->id,o.key);copy(out->label,o.label);copy(out->description,o.description);copy(out->value,std::to_string(gbcllr::presentation_value(c.presentation,c.linear,o.key)));
  copy(out->default_value,"0");out->type=RECOMP_MOD_OPTION_CHOICE;out->choice_count=int(o.choices.size());return 1;
 }
 if(coop_identity(c,package,f)){
  if(i>2)return 0;
  copy(out->id,i==0?"player1-character":i==1?"coop-view":"shared-world");
  copy(out->label,i==0?"Player 1 character":i==1?"Co-op view":"Keep players together");
  copy(out->description,i==0?"Player 2 receives the counterpart. Takes effect on the next start.":i==1?"Local independent and split views allow free separation. Network camera rules are settled at session start.":"Catch up a partner who leaves the unified view. Independent and split play disable distance catch-up. Network games use the host's starting choice.");
  copy(out->value,std::to_string(i==0?c.coop_first:i==1?c.coop_view:unsigned(c.coop_shared)));copy(out->default_value,i==2?"1":"0");out->type=RECOMP_MOD_OPTION_CHOICE;out->choice_count=i==1?3:2;return 1;
 }
 if(i>1)return 0;
 if(gift_identity(c,package,f)){if(i)return 0;copy(out->id,"gift");copy(out->label,"Gift");copy(out->description,"Choose an original gift item or bedroom decoration.");copy(out->value,std::to_string(c.gift_choice));copy(out->default_value,"1");out->type=RECOMP_MOD_OPTION_CHOICE;out->choice_count=int(gbcllr::gen2_gifts.size());return 1;}
 if(!identity(c,package,f))return 0;
 if(i==1){
  if(oracle(c)){copy(out->id,"hide-closed-rooms");copy(out->label,"Hide closed rooms");copy(out->description,"Hide adjacent dungeon rooms until their doors open.");copy(out->value,c.hide_closed_rooms?"1":"0");copy(out->default_value,"0");out->type=RECOMP_MOD_OPTION_CHOICE;out->choice_count=2;return 1;}
  if(!sml2(c))return 0;copy(out->id,"dx-color");copy(out->label,"DX color");copy(out->description,"Use DX character art and color.");copy(out->value,c.colorization?"1":"0");copy(out->default_value,"1");out->type=RECOMP_MOD_OPTION_CHOICE;out->choice_count=2;return 1;
 }
 copy(out->id,"aspect");copy(out->label,"Aspect ratio");copy(out->description,"Fit to screen adapts when you resize the window.");
 copy(out->value,value(c.view_width));copy(out->default_value,"fit");out->type=RECOMP_MOD_OPTION_CHOICE;out->choice_count=5+custom(c);return 1;
}
int choice_get(void* p,const char* package,const char* f,const char* option,int i,RecompLauncherCModChoice* out) {
 auto& c=config(p);if(!out||!option||i<0)return 0;*out={};
 if(sgb_identity(c,package,f)){
  if((std::strcmp(option,"colors")&&std::strcmp(option,"border"))||i>1)return 0;copy(out->value,i?"1":"0");copy(out->label,i?"On":"Off");return 1;
 }
 if(presentation_identity(package,f)){
  for(const auto& o:gbcllr::presentation_options())if(!std::strcmp(option,o.key)&&size_t(i)<o.choices.size()){copy(out->value,std::to_string(i));copy(out->label,o.choices[i]);return 1;}return 0;
 }
 if(gift_identity(c,package,f)){if(std::strcmp(option,"gift")||size_t(i)>=gbcllr::gen2_gifts.size())return 0;const auto& gift=gbcllr::gen2_gifts[size_t(i)];copy(out->value,std::to_string(i+1));copy(out->label,std::string(gift.item?"Item: ":"Decoration: ")+std::string(gift.name));return 1;}
 if(coop_identity(c,package,f)){
  if(!std::strcmp(option,"coop-view")&&i<3){copy(out->value,std::to_string(i));copy(out->label,i==0?"Unified":i==1?"Independent":"Split screen");return 1;}
  if(!std::strcmp(option,"player1-character")&&i<2){copy(out->value,i?"1":"0");copy(out->label,i?"Zero":"X");return 1;}
  if(!std::strcmp(option,"shared-world")&&i<2){copy(out->value,i?"1":"0");copy(out->label,i?"On":"Off");return 1;}return 0;
 }
 if(!identity(c,package,f))return 0;
 if(!std::strcmp(option,"hide-closed-rooms")){if(!oracle(c)||i>=2)return 0;copy(out->value,i?"1":"0");copy(out->label,i?"On":"Off");return 1;}
 if(!std::strcmp(option,"dx-color")){if(!sml2(c)||i>=2)return 0;copy(out->value,i?"1":"0");copy(out->label,i?"On":"Off");return 1;}
 if(std::strcmp(option,"aspect")||i>=5+custom(c))return 0;
 copy(out->value,value(i<5?widths[i]:c.view_width));copy(out->label,i<5?labels[i]:"Custom ("+std::to_string(c.view_width)+")");return 1;
}
int enable(void* p,const char* package,const char* f,int enabled) {
 auto& c=config(p);
 if(remix_identity(c,package,f)){c.visual_remix=enabled!=0;c.visual_remix_saved=true;return 1;}
 if(package&&f&&!std::strcmp(package,"gbcllr.diagnostics")&&!std::strcmp(f,"recording")){c.diagnostics=enabled!=0;return 1;}
 if(sgb_identity(c,package,f)){c.sgb_requested=enabled!=0;return 1;}
 if(presentation_identity(package,f)){c.presentation.enabled=enabled!=0;return 1;}
 if(dx_identity(c,package,f)){c.colorization=enabled!=0;c.mod_color_saved=true;return 1;}
 if(sml2_dx_identity(c,package,f)){c.colorization=enabled!=0;c.mod_color_saved=true;return 1;}
 if(megaman(c)&&package&&f&&c.package->id==package&&!std::strcmp(f,"no-flicker")){c.no_flicker=enabled!=0;c.mod_no_flicker_saved=true;return 1;}
 if((xtreme2(c)||megaman(c))&&package&&f&&c.package->id==package&&!std::strcmp(f,"smooth-gameplay")){c.smooth_gameplay=enabled!=0;c.mod_smooth_saved=true;return 1;}
 if(weapon_identity(c,package,f)){c.weapon_cycle=enabled!=0;c.mod_weapon_cycle_saved=true;return 1;}
 if(coop_identity(c,package,f)){c.coop_enabled=enabled!=0;c.coop_enabled_saved=true;return 1;}
 if(extended_identity(c,package,f,"extended-content")){c.extended_content=enabled!=0;return 1;}
 if(extended_identity(c,package,f,"expanded-encounters")){c.expanded_encounters=enabled!=0;if(enabled)c.extended_content=true;return 1;}
 if(gift_identity(c,package,f)){c.gift_enabled=enabled!=0;return 1;}if(!identity(c,package,f))return 0;c.adaptive=enabled!=0;c.mod_enabled_saved=true;return 1;
}
int option_set(void* p,const char* package,const char* f,const char* option,const char* v) {
 auto& c=config(p);if(!option||!v)return 0;
 if(extended_identity(c,package,f,"extended-content")){
  for(const auto& source:gbcllr::native_data_source_requirements(c.package_identity)){
   if("source-"+std::string(source.id)!=option)continue;
   try {
    if(!*v){gbcllr::remove_native_data_source(source.id);c.content_images.erase(std::string(source.id));}
    else {
     gbcllr::add_native_data_source(std::filesystem::u8path(v),source.id);
     c.content_images[std::string(source.id)]=v;
    }
    c.persist();c.mod_error.clear();return 1;
   }catch(const std::exception& e){c.mod_error=e.what();return 0;}
  }
  return 0;
 }
 if(sgb_identity(c,package,f)){
  if(std::strcmp(v,"0")&&std::strcmp(v,"1"))return 0;
  if(!std::strcmp(option,"colors"))c.sgb_colors=!std::strcmp(v,"1");else if(!std::strcmp(option,"border"))c.sgb_border=!std::strcmp(v,"1");else return 0;return 1;
 }
 if(presentation_identity(package,f)){
  int n=-1;auto end=v+std::strlen(v);auto result=std::from_chars(v,end,n);
  if(result.ec!=std::errc{}||result.ptr!=end||!gbcllr::presentation_set(c.presentation,c.linear,option,n))return 0;
  if(!std::strcmp(option,"filter"))c.presentation_filter_selected=true;return 1;
 }
 if(gift_identity(c,package,f)){if(std::strcmp(option,"gift"))return 0;int choice=0;auto end=v+std::strlen(v);auto result=std::from_chars(v,end,choice);if(result.ec!=std::errc{}||result.ptr!=end||choice<1||size_t(choice)>gbcllr::gen2_gifts.size())return 0;c.gift_choice=choice;return 1;}
 if(coop_identity(c,package,f)){
  if(!std::strcmp(option,"coop-view")&&(!std::strcmp(v,"0")||!std::strcmp(v,"1")||!std::strcmp(v,"2"))){c.coop_view=unsigned(v[0]-'0');return 1;}
  if(std::strcmp(v,"0")&&std::strcmp(v,"1"))return 0;
  if(!std::strcmp(option,"player1-character")){c.coop_first=unsigned(v[0]-'0');c.coop_first_saved=true;return 1;}
  if(!std::strcmp(option,"shared-world")){c.coop_shared=v[0]=='1';return 1;}return 0;
 }
 if(!identity(c,package,f))return 0;
 if(!std::strcmp(option,"hide-closed-rooms")){if(!oracle(c)||(std::strcmp(v,"0")&&std::strcmp(v,"1")))return 0;c.hide_closed_rooms=!std::strcmp(v,"1");return 1;}
 if(!std::strcmp(option,"dx-color")){if(!sml2(c)||(std::strcmp(v,"0")&&std::strcmp(v,"1")))return 0;c.colorization=!std::strcmp(v,"1");c.mod_color_saved=true;return 1;}
 if(std::strcmp(option,"aspect"))return 0;
 int width=-1;
 if(std::strcmp(v,"fit")) {auto end=v+std::strlen(v);auto result=std::from_chars(v,end,width);if(result.ec!=std::errc{}||result.ptr!=end||width<160||width>4096)return 0;}
 c.view_width=width;c.mod_width_saved=true;return 1;
}
int commit(void* p,const char* image) {
 auto& c=config(p);const bool session_mods=c.session_mods;try {
  desktop_stage_cartridge(c,std::filesystem::u8path(image?image:""));
  c.session_mods=true;desktop_require_native_data(c); // The check reads the offline selection.
  c.persist();c.mod_error.clear();return 1;
 }catch(const std::exception& e){c.session_mods=session_mods;c.mod_error=e.what();return 0;}
}
int prepare_with_progress(void* p,const char* image,int (*report)(void*,float,const char*),void* report_ctx) {
 auto& c=config(p);try {
  if(report&&!report(report_ctx,-1,"Preparing game data..."))return 0;
  auto prepared=c;
  desktop_stage_cartridge(prepared,std::filesystem::u8path(image?image:""));
  // Say what happened: a failed or impossible preparation is not "ready".
  std::string outcome="Game data ready";
  if(auto failure=gbcllr::native_data_failure(prepared.package_identity);!failure.empty())outcome="Game data could not be prepared: "+failure;
  else try{auto check=prepared;check.session_mods=true;desktop_require_native_data(check);}catch(const std::exception& e){outcome=e.what();}
  if(report&&!report(report_ctx,1,outcome.c_str()))return 0;
  c=std::move(prepared);c.mod_error.clear();return 1;
 }catch(const std::exception& e){c.mod_error=e.what();return 0;}
}
int commit_netplay(void* p,const char* image) {auto& c=config(p);try {desktop_stage_cartridge(c,std::filesystem::u8path(image?image:""));}catch(const std::exception& e){c.mod_error=e.what();return 0;}if(c.sgb_requested){c.mod_error="SGB compatibility sessions are available in offline play only. Disable SGB for the next start before linked play.";return 0;}if(extended(c)&&c.extended_content){c.mod_error="Extended content is not yet available for linked play.";return 0;}if(c.gift_enabled){c.mod_error="Native gifts are available in offline play only. Unqueue the gift before linked play.";return 0;}c.session_mods=xtreme2(c)&&c.coop_enabled;return 1;}
// A Visual Remix package is a folder: the chosen manifest and, beside it,
// remix.json with its data files. Only plain files are copied, within the
// shared package limits, into a staging folder that is published whole.
void install_remix(DesktopConfig& c,const std::filesystem::path& manifest,gbcllr::NativePackage package) {
#if !GBCLLR_VISUAL_REMIX
 (void)c;(void)manifest;(void)package;
 throw std::runtime_error("This application does not include Visual Remix.");
#else
 namespace fs=std::filesystem;
 const auto source=fs::absolute(manifest).parent_path();
 if(!fs::is_regular_file(source/"remix.json"))throw std::runtime_error("A Visual Remix package needs remix.json beside its .gbmod file.");
 const auto target=c.package_profile/desktop_remix_folder,staging=c.package_profile/(std::string(desktop_remix_folder)+".staging");
 fs::create_directories(c.package_profile);fs::remove_all(staging);
 struct Discard{const fs::path& path;~Discard(){std::error_code ignored;fs::remove_all(path,ignored);}} discard{staging};
 fs::create_directories(staging);
 unsigned entries=0;uintmax_t bytes=0;
 for(fs::recursive_directory_iterator it(source),end;it!=end;++it) {
  const auto status=it->symlink_status();const auto relative=it->path().lexically_relative(source);
  if(++entries>4096)throw std::runtime_error("The Visual Remix package folder has too many files. Keep the package in its own folder.");
  if(fs::is_directory(status)){fs::create_directories(staging/relative);continue;}
  if(!fs::is_regular_file(status))throw std::runtime_error("A Visual Remix package may contain only plain files and folders.");
  if(it->path().extension()==".gbmod")continue; // The validated manifest is rewritten below.
  bytes+=it->file_size();
  if(bytes>256u*1024u*1024u)throw std::runtime_error("The Visual Remix package folder is too large. Keep the package in its own folder.");
  fs::copy_file(it->path(),staging/relative);
 }
 std::ostringstream text;text<<"gbcllr-native-package 1\nid "<<std::quoted(package.id)<<"\nversion "<<std::quoted(package.version)
  <<"\ntarget "<<std::quoted(package.target)<<"\nplugin "<<std::quoted(package.feature.plugin)<<' '<<package.feature.abi
  <<"\nview_width -1\ndefault_enabled "<<package.default_enabled<<'\n';
 if(!package.author.empty())text<<"author "<<std::quoted(package.author)<<'\n';
 if(!package.description.empty())text<<"description "<<std::quoted(package.description)<<'\n';
 if(!package.source.empty())text<<"source "<<std::quoted(package.source)<<'\n';
 auto data=text.str();gbcllr::write_file_atomic(staging/desktop_remix_manifest,{reinterpret_cast<const uint8_t*>(data.data()),data.size()});
 fs::remove_all(target);fs::rename(staging,target);
 // A newly installed package starts at its own default, like any other.
 c.visual_remix=package.default_enabled;c.visual_remix_saved=false;c.remix_package=std::move(package);
#endif
}
int install(void* p,const char* path) {
 auto& c=config(p);try {
  const std::string target=c.package?c.package->target:c.package_identity;
  if(target.empty()||!path)throw std::runtime_error("Choose a native package for this cartridge.");
  auto package=gbcllr::read_mod_package(path,target);
  if(package.feature.plugin==desktop_remix_plugin){install_remix(c,std::filesystem::u8path(path),std::move(package));c.mod_error.clear();return 1;}
  if(!c.package)throw std::runtime_error("Choose a native package for this cartridge.");
  std::array selected{package.feature};gbcllr::NativeMods verified(package.target,selected,c.color);
  std::ostringstream text;text<<"gbcllr-native-package 1\nid "<<std::quoted(package.id)<<"\nversion "<<std::quoted(package.version)
   <<"\ntarget "<<std::quoted(package.target)<<"\nplugin "<<std::quoted(package.feature.plugin)<<' '<<package.feature.abi
   <<"\nview_width "<<package.feature.view_width<<"\nasset_input "<<std::quoted(package.feature.asset_input)<<"\ncolorization "<<package.feature.colorization<<"\ngift "<<package.feature.gift<<"\nexpanded_encounters "<<package.feature.expanded_encounters<<"\ndefault_enabled "<<package.default_enabled<<'\n';
  if(package.feature.plugin=="gbcllr.xtreme2.coop")text<<"player1_character "<<package.feature.player1_character<<'\n';
  if(gbcllr::megaman_title_for_plugin(package.feature.plugin)||package.feature.plugin=="gbcllr.xtreme2.coop"||package.feature.plugin=="gbcllr.xtreme2.adaptive-view")text<<"weapon_cycle "<<package.feature.weapon_cycle<<"\nsmooth_gameplay "<<package.feature.smooth_gameplay<<'\n';
  if(gbcllr::megaman_title_for_plugin(package.feature.plugin))text<<"no_flicker "<<package.feature.no_flicker<<'\n';
  if(!package.author.empty())text<<"author "<<std::quoted(package.author)<<'\n';
  if(!package.description.empty())text<<"description "<<std::quoted(package.description)<<'\n';
  if(!package.source.empty())text<<"source "<<std::quoted(package.source)<<'\n';
  auto title=gbcllr::megaman_title_for_plugin(package.feature.plugin);
  const bool dx=title&&package.feature.plugin==title->dx;
  std::filesystem::create_directories(c.package_profile);
  auto data=text.str();gbcllr::write_file_atomic(c.package_profile/(dx?"native-dx-package.gbmod":"native-package.gbmod"),{reinterpret_cast<const uint8_t*>(data.data()),data.size()});
  if(dx)c.dx_package=std::move(package);else c.package=std::move(package);c.mod_error.clear();return 1;
 }catch(const std::exception& e){c.mod_error=e.what();return 0;}
}
int remove(void* p,const char* id,const char* version) {
 auto& c=config(p);try {
  if(c.remix_package&&id&&version&&c.remix_package->id==id&&c.remix_package->version==version){
   if(!std::filesystem::remove_all(c.package_profile/desktop_remix_folder))throw std::runtime_error("Only an installed package can be removed.");
   c.remix_package.reset();c.visual_remix=c.visual_remix_saved=false;c.mod_error.clear();return 1;
  }
  if(c.dx_package&&id&&version&&c.dx_package->id==id&&c.dx_package->version==version){
   const auto* title=gbcllr::megaman_title_for_plugin(c.dx_package->feature.plugin);
   auto fallback=gbcllr::read_mod_package(c.bundled_package.parent_path()/(std::string(title->key)+"-dx.gbmod"),c.dx_package->target);
   if(!std::filesystem::remove(c.package_profile/"native-dx-package.gbmod"))throw std::runtime_error("Only an installed package can be removed.");
   c.dx_package=std::move(fallback);c.mod_error.clear();return 1;
  }
  if(!c.package||!id||!version||c.package->id!=id||c.package->version!=version)
   throw std::runtime_error("Only an installed package can be removed.");
  auto fallback=gbcllr::read_mod_package(c.bundled_package,c.package->target);
  if(!std::filesystem::remove(c.package_profile/"native-package.gbmod"))throw std::runtime_error("Only an installed package can be removed.");
  c.package=std::move(fallback);c.mod_error.clear();return 1;
 }catch(const std::exception& e){c.mod_error=e.what();return 0;}
}
const char* error(void* p){return config(p).mod_error.c_str();}
}
int desktop_verify_boot_for_rom(void* p,const char* boot,const char* rom,RecompLauncherCBiosVerify* out) {
 if(!p||!out)return 0;
 *out={};std::string detail;
 try {
  auto& context=*static_cast<DesktopBootContext*>(p);
  auto path=rom&&*rom?std::filesystem::u8path(rom):std::filesystem::u8path(context.config.rom);
  if(path.empty())throw std::runtime_error("Choose the cartridge before its boot ROM.");
  auto image=gbcllr::read_file(path);
  if(image.size()<=0x143)throw std::runtime_error("Choose a valid cartridge image.");
  auto model=desktop_boot_model(context,gbcllr::sha256(image),image[0x143],
   boot&&*boot?gbcllr::sha256(gbcllr::read_file(std::filesystem::u8path(boot))):std::string{});
  if(boot&&*boot) {
   out->ok=1;detail="Boot ROM verified for the cartridge and selected enhancements.";
   context.config.color=model==gbcllr::Model::cgb;
  } else detail=model==gbcllr::Model::cgb?"Choose your Game Boy Color boot ROM.":"Choose your DMG boot ROM.";
 }catch(const std::exception& e){detail=e.what();}
 std::snprintf(out->detail,sizeof out->detail,"%s",detail.c_str());return 1;
}
RecompLauncherCModProvider desktop_mod_provider(DesktopConfig& c) {
 RecompLauncherCModProvider p{};p.ctx=&c;p.package_count=count;p.package_get=package_get;p.feature_count=feature_count;p.feature_get=feature_get;
 p.feature_option_get=option_get;p.feature_choice_get=choice_get;p.feature_enable=enable;p.feature_set_option=option_set;
 p.commit=commit;p.commit_netplay=commit_netplay;p.install_archive=install;p.remove_package=remove;p.last_error=error;
 p.prepare_with_progress=prepare_with_progress;
 p.archive_extension=".gbmod";p.archive_description="Native enhancement package";return p;
}
DesktopSourcePickers::DesktopSourcePickers(DesktopConfig& c,const RecompLauncherCModProvider& provider):provider_(&provider) {
 if(!c.package)return;
 for(const auto& source:gbcllr::native_data_source_requirements(c.package_identity)){
  RecompLauncherCModTextPathV1 metadata{};
  copy(metadata.filter_description,"Original Game Boy cartridge");metadata.pattern_count=4;
  copy(metadata.patterns[0],"*.gbc");copy(metadata.patterns[1],"*.gb");
  copy(metadata.patterns[2],"*.rom");copy(metadata.patterns[3],"*.bin");
  auto option="source-"+std::string(source.id);
  if(!recomp_launcher_register_mod_text_path_v1(provider_,c.package->id.c_str(),"extended-content",option.c_str(),&metadata)){
   recomp_launcher_unregister_mod_text_paths(provider_);
   throw std::runtime_error("Cannot prepare the content cartridge picker.");
  }
 }
}
DesktopSourcePickers::~DesktopSourcePickers(){recomp_launcher_unregister_mod_text_paths(provider_);}
