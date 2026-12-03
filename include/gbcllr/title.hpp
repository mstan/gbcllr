#pragma once
#include <span>
#include <string_view>

namespace gbcllr {
struct TitleVariant {
    std::string_view key,title,sha256,boxart,mod_package;
    bool color=false;
};
struct TitleDefinition {
    std::string_view id,name,default_key;
    std::span<const TitleVariant> variants;
    std::span<const std::string_view> legacy_saves;
};
const TitleDefinition& title_definition();
const TitleVariant* title_variant(std::string_view sha256);
}
