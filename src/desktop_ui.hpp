#pragma once
#include <gbcllr/machine.hpp>
#include <gbcllr/presentation.hpp>
#include <array>
#include <optional>
#include <memory>
#include <map>
inline std::string desktop_path_utf8(const std::filesystem::path& path){auto text=path.u8string();return {text.begin(),text.end()};}
struct DesktopNetStart;
struct DesktopNetLobby;
struct DesktopSaveLookup {
    std::filesystem::path image,profile;
    uintmax_t size=0;
    std::filesystem::file_time_type modified;
    std::string identity;
    bool extended=false,dx=false;
};

struct DesktopConfig {
    int scale=4,fullscreen=0,volume=100,source=1,deadzone=15,state_slot=1;
    bool audio=true,linear=false,skip_launcher=false,shortcuts=true;
    bool integer_scale=false; // Whole-pixel presentation multiples; off keeps aspect fit.
    bool diagnostics=true; // Also defaults on for profiles predating this key.
    bool color=false;
    bool sgb_requested=false,sgb_current=false,sgb_supported=false,sgb_cli_consumed=false;
    std::optional<gbcllr::Model> original_explicit_model; // CLI intent across launcher/profile loops.
    bool sgb_colors=true,sgb_border=false;
    std::string sgb_boot; // Separate DMG boot preference; native CGB boot is preserved.
    gbcllr::PresentationSettings presentation;
    bool presentation_filter_selected=false; // Current launcher transaction only.
    uint32_t gamepad_instance=0;
    std::string gamepad_guid,rom,boot;
    std::map<std::string,std::string> content_images; // Source ID -> original cartridge path (UTF-8).
    int partner_source=1,partner_deadzone=15;
    uint32_t partner_instance=0;
    std::string partner_guid;
    std::array<int,10> partner_keys{},partner_pads{};
    unsigned coop_first=0;
    unsigned coop_view=0;
    bool coop_first_saved=false;
    bool coop_enabled=false,coop_enabled_saved=false,coop_shared=true;
    std::array<int,10> keys{},pads{};
    std::array<int,8> alternate_keys{},alternate_pads{};
    std::array<int,7> shortcut_keys{},shortcut_pads{};
    static constexpr int turbo_multiplier=2;
    int turbo_key=0,turbo_pad=0;
    int turbo_alternate_key=0,turbo_alternate_pad=0;
    bool legacy_preferences=false; // Title data, never a player/backend switch.
    void import_legacy_preferences(bool turbo_only=false);
    std::filesystem::path profile;
    std::filesystem::path package_profile; // Staged cartridge; preferences can still belong to the open launcher.
    std::filesystem::path profile_override;
    bool require_compiled=true,launcher_used=false;
    std::string package_identity,native_save_cache;
    std::string startup_notice;
    std::optional<DesktopSaveLookup> native_save_lookup;
    std::optional<std::filesystem::path> save_override; // Original caller intent, retained on launcher/retry loops.
    std::filesystem::path package_override;
    std::filesystem::path bundled_package;
    std::optional<gbcllr::NativePackage> package;
    std::optional<gbcllr::NativePackage> dx_package;
    // Installed data-only Visual Remix package and the player's Mods choice.
    // Host presentation only: never a machine feature, save or net identity.
    std::optional<gbcllr::NativePackage> remix_package;
    bool visual_remix=false,visual_remix_saved=false;
    bool adaptive=true,mod_enabled_saved=false,mod_width_saved=false,session_mods=true;
    bool colorization=false,mod_color_saved=false;
    bool weapon_cycle=false,mod_weapon_cycle_saved=false;
    bool smooth_gameplay=false,mod_smooth_saved=false;
    bool no_flicker=false,mod_no_flicker_saved=false;
    bool hide_closed_rooms=false;
    bool gift_enabled=false;
    bool extended_content=false,expanded_encounters=false;
    int gift_choice=1;
    int view_width=-1;
    std::string mod_error;
    std::string link_rom,link_boot,link_save,link_state;
    bool link_lobby_requested=false;
    bool link_retry=false;
    std::string link_error;
    std::shared_ptr<DesktopNetStart> net_start;
    std::shared_ptr<DesktopNetLobby> net_lobby;
    DesktopConfig();
    void load();
    void persist() const;
};

// The launcher rechecks this context after boot and mod choices change.
// HLE uses native post-boot initialization without a boot ROM.
struct DesktopBootContext {
    DesktopConfig& config;
    std::optional<gbcllr::Model> explicit_model;
};
gbcllr::Model desktop_boot_model(const DesktopBootContext&,std::string_view rom_identity,
    uint8_t cartridge_color_flag,std::string_view boot_sha);

// Profile and native-save paths are per exact cartridge unless the caller
// explicitly supplies them. Returns false when the player quits the launcher.
bool desktop_prepare(DesktopConfig&,std::filesystem::path& rom,
    std::filesystem::path& boot,std::filesystem::path& save,
    const std::filesystem::path& profile,bool show_launcher,
    bool force_launcher,bool model_explicit,gbcllr::Options&);
std::string desktop_title(const std::string& rom_sha);
// Validate and stage the selected cartridge's own packages before Play. Errors
// are returned through the launcher's Mods provider without closing its window.
void desktop_stage_cartridge(DesktopConfig&,const std::filesystem::path&,bool prepare_data=true);
// Refuses the selected mods with the preparation failure when they need data
// that could not be prepared; stock play and other mods are never refused.
void desktop_require_native_data(const DesktopConfig&);
// Visual Remix (docs/VISUAL_REMIX.md). The package is a folder in the
// cartridge profile: its manifest plus the remix data beside it.
inline constexpr const char* desktop_remix_plugin="gbcllr.visual_remix";
inline constexpr const char* desktop_remix_feature="visual-remix";
inline constexpr const char* desktop_remix_folder="native-remix-package";
inline constexpr const char* desktop_remix_manifest="package.gbmod";
// Root of the installed remix package the player enabled, or empty. Linked
// sessions never ask: a remix is not part of a network match.
std::filesystem::path desktop_visual_remix_root(const DesktopConfig&);
// Called on the owning machine, after Play selected the final cartridge/profile.
void desktop_import_legacy_save(DesktopConfig&,gbcllr::Machine&,
    const std::filesystem::path& rom,const std::filesystem::path& save,std::span<const uint8_t> image);

// Optional owned-cartridge QA in the actual solo desktop loop. Normal callers
// have no observer; QA can supply input without activating its window.
struct DesktopFrameQa {
    void* context=nullptr;
    uint8_t (*input)(void*,uint32_t,const gbcllr::Machine&)=nullptr;
    bool (*present)(void*,uint32_t,const gbcllr::Machine&,std::span<const int16_t>)=nullptr;
    // SDL_PushEvent does not alter SDL's held-key array. Bounded event tests
    // may provide matching held-key samples without sending OS desktop input.
    const uint8_t* (*keyboard)(void*,const uint8_t*)=nullptr;
};
int desktop(gbcllr::Machine&,const std::filesystem::path&,bool,DesktopConfig&,const DesktopFrameQa&);
