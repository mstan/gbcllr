#pragma once
#include <span>
#include <string_view>

namespace gbcllr {
struct TitleVariant {
    std::string_view key,title,sha256,boxart,mod_package;
    bool color=false;
    std::string_view legacy_save{}; // Old gb-recompiled save id; empty disables import.
    std::string_view mod_author{};
};
struct TitleDefinition {
    std::string_view id,name,default_key;
    std::span<const TitleVariant> variants;
    bool legacy_preferences=false; // Old gb-recompiled controls and adjacent runtime_prefs.ini.
};
const TitleDefinition& title_definition();
const TitleVariant* title_variant(std::string_view sha256);
}
