#pragma once
#include <cstdint>
#include <span>
#include <string_view>

namespace gbcllr {
struct TitleContentSource {std::string_view id,name,sha256;};
struct TitleHookSite {uint16_t bank,pc,argument=0;};
struct TitleHookGroup {std::string_view id;std::span<const TitleHookSite> sites;};
struct TitleVariant {
    std::string_view key,title,sha256,boxart,mod_package;
    bool color=false;
    std::string_view legacy_save{}; // Old gb-recompiled save id; empty disables import.
    std::string_view mod_author{};
    std::string_view native_data{},native_data_revision{},dx_mod_package{};
    std::string_view legacy_extended_save{};
    std::string_view legacy_dx_save{}; // Optional independent progress for a color-content mod.
    std::span<const TitleContentSource> content_sources{};
    std::span<const TitleHookGroup> native_hooks{};
    std::string_view native_checkpoint{};
};
struct TitleDefinition {
    std::string_view id,name,default_key;
    std::span<const TitleVariant> variants;
    bool legacy_preferences=false; // Old gb-recompiled controls and adjacent runtime_prefs.ini.
};
const TitleDefinition& title_definition();
const TitleVariant* title_variant(std::string_view sha256);
}
