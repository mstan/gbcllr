#include <gbcllr/title.hpp>
#include "title_config.inc"

namespace gbcllr {
const TitleDefinition& title_definition(){return compiled_title;}
const TitleVariant* title_variant(std::string_view sha256) {
    for(const auto& variant:compiled_title.variants)if(variant.sha256==sha256)return &variant;
    return nullptr;
}
}
