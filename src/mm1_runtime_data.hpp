#pragma once
#include "native_data.hpp"
namespace gbcllr::mm12_dx {
struct TablesMm1 {
 NativeDataArray<uint32_t> mm1_records;
 NativeDataArray<uint8_t> mm1_original;
 NativeDataArray<uint8_t> mm1_colored;
 NativeDataArray<uint8_t> mm1_background_palettes;
 NativeDataArray<uint8_t> mm1_object_palettes;
 NativeDataArray<uint8_t> mm1_stage_attributes;
 NativeDataArray<uint8_t> mm1_object_attributes;
 NativeDataArray<uint8_t> mm1_face_index;
 NativeDataArray<uint8_t> mm1_face_records;
 NativeDataArray<uint8_t> mm1_weapon_palettes;
 NativeDataArray<uint8_t> mm1_extra_art;
 NativeDataArray<uint16_t> mm1_boss_style_records;
 NativeDataArray<uint8_t> mm1_boss_style_data;
 NativeDataArray<uint8_t> mm1_boss_fade_modes;
 NativeDataArray<uint8_t> mm1_boss_fixed_background_palettes;
 NativeDataArray<uint8_t> mm1_stage_animation_delays;
 NativeDataArray<uint8_t> mm1_stage_animation_palettes;
 NativeDataArray<uint8_t> mm1_weapon6_color_offsets;
 NativeDataArray<uint8_t> mm1_weapon6_colors;
 NativeDataArray<uint16_t> mm1_resource_records;
 NativeDataArray<uint8_t> mm1_resource_attributes;
 NativeDataArray<uint8_t> mm1_hud_weapon_palettes;
 NativeDataArray<uint8_t> mm1_hud_icons;
 NativeDataArray<uint8_t> mm1_credits_background_palettes;
 NativeDataArray<uint8_t> mm1_credits_fade_modes;
 NativeDataArray<uint8_t> mm1_credits_background_attributes;
 NativeDataArray<uint8_t> mm1_credits_object_palettes;
 NativeDataArray<uint8_t> mm1_credits_object_modes;
 NativeDataArray<uint8_t> mm1_credits_object_attributes;
 NativeDataArray<uint8_t> mm1_credits_face_index;
 NativeDataArray<uint8_t> mm1_credits_face_records;
 NativeDataArray<uint8_t> mm1_ship_background_palettes;
 NativeDataArray<uint8_t> mm1_ship_fade_modes;
 NativeDataArray<uint8_t> mm1_ship_background_attributes;
 NativeDataArray<uint8_t> mm1_ship_object_palettes;
 NativeDataArray<uint8_t> mm1_ship_object_attributes;
 NativeDataArray<uint8_t> mm1_getweapon_background_palettes;
 NativeDataArray<uint8_t> mm1_getweapon_background_attributes;
 NativeDataArray<uint8_t> mm1_title_original_map;
 NativeDataArray<uint8_t> mm1_title_map;
 NativeDataArray<uint8_t> mm1_title_attributes;
 NativeDataArray<uint8_t> mm1_title_palettes;
 NativeDataArray<uint8_t> mm1_title_object_palettes;
 NativeDataArray<uint8_t> mm1_select_background_fades;
 NativeDataArray<uint8_t> mm1_fortress_background_palettes;
 NativeDataArray<uint8_t> mm1_first_castle_object_palettes;
 NativeDataArray<uint8_t> mm1_fortress_object_palettes;
 NativeDataArray<uint8_t> mm1_fortress_background_attributes;
 NativeDataArray<uint8_t> mm1_select_original_map;
 NativeDataArray<uint8_t> mm1_select_map;
 NativeDataArray<uint8_t> mm1_select_attributes;
 NativeDataArray<uint8_t> mm1_select_palettes;
 NativeDataArray<uint8_t> mm1_select_object_palettes;
 NativeDataArray<uint8_t> mm1_select_object_attributes;
 NativeDataArray<uint8_t> mm1_select_face_index;
 NativeDataArray<uint8_t> mm1_select_face_records;
 NativeDataArray<uint8_t> mm1_password_original_map;
 NativeDataArray<uint8_t> mm1_password_map;
};
inline TablesMm1 tablesMm1;
inline auto& mm1_records=tablesMm1.mm1_records;
inline auto& mm1_original=tablesMm1.mm1_original;
inline auto& mm1_colored=tablesMm1.mm1_colored;
inline auto& mm1_background_palettes=tablesMm1.mm1_background_palettes;
inline auto& mm1_object_palettes=tablesMm1.mm1_object_palettes;
inline auto& mm1_stage_attributes=tablesMm1.mm1_stage_attributes;
inline auto& mm1_object_attributes=tablesMm1.mm1_object_attributes;
inline auto& mm1_face_index=tablesMm1.mm1_face_index;
inline auto& mm1_face_records=tablesMm1.mm1_face_records;
inline auto& mm1_weapon_palettes=tablesMm1.mm1_weapon_palettes;
inline auto& mm1_extra_art=tablesMm1.mm1_extra_art;
inline auto& mm1_boss_style_records=tablesMm1.mm1_boss_style_records;
inline auto& mm1_boss_style_data=tablesMm1.mm1_boss_style_data;
inline auto& mm1_boss_fade_modes=tablesMm1.mm1_boss_fade_modes;
inline auto& mm1_boss_fixed_background_palettes=tablesMm1.mm1_boss_fixed_background_palettes;
inline auto& mm1_stage_animation_delays=tablesMm1.mm1_stage_animation_delays;
inline auto& mm1_stage_animation_palettes=tablesMm1.mm1_stage_animation_palettes;
inline auto& mm1_weapon6_color_offsets=tablesMm1.mm1_weapon6_color_offsets;
inline auto& mm1_weapon6_colors=tablesMm1.mm1_weapon6_colors;
inline auto& mm1_resource_records=tablesMm1.mm1_resource_records;
inline auto& mm1_resource_attributes=tablesMm1.mm1_resource_attributes;
inline auto& mm1_hud_weapon_palettes=tablesMm1.mm1_hud_weapon_palettes;
inline auto& mm1_hud_icons=tablesMm1.mm1_hud_icons;
inline auto& mm1_credits_background_palettes=tablesMm1.mm1_credits_background_palettes;
inline auto& mm1_credits_fade_modes=tablesMm1.mm1_credits_fade_modes;
inline auto& mm1_credits_background_attributes=tablesMm1.mm1_credits_background_attributes;
inline auto& mm1_credits_object_palettes=tablesMm1.mm1_credits_object_palettes;
inline auto& mm1_credits_object_modes=tablesMm1.mm1_credits_object_modes;
inline auto& mm1_credits_object_attributes=tablesMm1.mm1_credits_object_attributes;
inline auto& mm1_credits_face_index=tablesMm1.mm1_credits_face_index;
inline auto& mm1_credits_face_records=tablesMm1.mm1_credits_face_records;
inline auto& mm1_ship_background_palettes=tablesMm1.mm1_ship_background_palettes;
inline auto& mm1_ship_fade_modes=tablesMm1.mm1_ship_fade_modes;
inline auto& mm1_ship_background_attributes=tablesMm1.mm1_ship_background_attributes;
inline auto& mm1_ship_object_palettes=tablesMm1.mm1_ship_object_palettes;
inline auto& mm1_ship_object_attributes=tablesMm1.mm1_ship_object_attributes;
inline auto& mm1_getweapon_background_palettes=tablesMm1.mm1_getweapon_background_palettes;
inline auto& mm1_getweapon_background_attributes=tablesMm1.mm1_getweapon_background_attributes;
inline auto& mm1_title_original_map=tablesMm1.mm1_title_original_map;
inline auto& mm1_title_map=tablesMm1.mm1_title_map;
inline auto& mm1_title_attributes=tablesMm1.mm1_title_attributes;
inline auto& mm1_title_palettes=tablesMm1.mm1_title_palettes;
inline auto& mm1_title_object_palettes=tablesMm1.mm1_title_object_palettes;
inline auto& mm1_select_background_fades=tablesMm1.mm1_select_background_fades;
inline auto& mm1_fortress_background_palettes=tablesMm1.mm1_fortress_background_palettes;
inline auto& mm1_first_castle_object_palettes=tablesMm1.mm1_first_castle_object_palettes;
inline auto& mm1_fortress_object_palettes=tablesMm1.mm1_fortress_object_palettes;
inline auto& mm1_fortress_background_attributes=tablesMm1.mm1_fortress_background_attributes;
inline auto& mm1_select_original_map=tablesMm1.mm1_select_original_map;
inline auto& mm1_select_map=tablesMm1.mm1_select_map;
inline auto& mm1_select_attributes=tablesMm1.mm1_select_attributes;
inline auto& mm1_select_palettes=tablesMm1.mm1_select_palettes;
inline auto& mm1_select_object_palettes=tablesMm1.mm1_select_object_palettes;
inline auto& mm1_select_object_attributes=tablesMm1.mm1_select_object_attributes;
inline auto& mm1_select_face_index=tablesMm1.mm1_select_face_index;
inline auto& mm1_select_face_records=tablesMm1.mm1_select_face_records;
inline auto& mm1_password_original_map=tablesMm1.mm1_password_original_map;
inline auto& mm1_password_map=tablesMm1.mm1_password_map;
inline constexpr std::string_view checksumMm1="58180af66e33ccd415b8c6bbe7fdbe97b0a2e2c85a84756c07cb6dac3ec72756";
inline void bindMm1(const NativeData& data) {
 if(data.checksum()!=checksumMm1)throw std::runtime_error("Native presentation content differs");
 TablesMm1 next{
  data.array<uint32_t>("mm1_records",1044),
  data.array<uint8_t>("mm1_original",51824),
  data.array<uint8_t>("mm1_colored",51824),
  data.array<uint8_t>("mm1_background_palettes",832),
  data.array<uint8_t>("mm1_object_palettes",832),
  data.array<uint8_t>("mm1_stage_attributes",3328),
  data.array<uint8_t>("mm1_object_attributes",512),
  data.array<uint8_t>("mm1_face_index",256),
  data.array<uint8_t>("mm1_face_records",256),
  data.array<uint8_t>("mm1_weapon_palettes",88),
  data.array<uint8_t>("mm1_extra_art",6144),
  data.array<uint16_t>("mm1_boss_style_records",240),
  data.array<uint8_t>("mm1_boss_style_data",3326),
  data.array<uint8_t>("mm1_boss_fade_modes",512),
  data.array<uint8_t>("mm1_boss_fixed_background_palettes",192),
  data.array<uint8_t>("mm1_stage_animation_delays",13),
  data.array<uint8_t>("mm1_stage_animation_palettes",1664),
  data.array<uint8_t>("mm1_weapon6_color_offsets",256),
  data.array<uint8_t>("mm1_weapon6_colors",258),
  data.array<uint16_t>("mm1_resource_records",510),
  data.array<uint8_t>("mm1_resource_attributes",1828),
  data.array<uint8_t>("mm1_hud_weapon_palettes",88),
  data.array<uint8_t>("mm1_hud_icons",66),
  data.array<uint8_t>("mm1_credits_background_palettes",448),
  data.array<uint8_t>("mm1_credits_fade_modes",256),
  data.array<uint8_t>("mm1_credits_background_attributes",256),
  data.array<uint8_t>("mm1_credits_object_palettes",64),
  data.array<uint8_t>("mm1_credits_object_modes",512),
  data.array<uint8_t>("mm1_credits_object_attributes",256),
  data.array<uint8_t>("mm1_credits_face_index",256),
  data.array<uint8_t>("mm1_credits_face_records",256),
  data.array<uint8_t>("mm1_ship_background_palettes",384),
  data.array<uint8_t>("mm1_ship_fade_modes",256),
  data.array<uint8_t>("mm1_ship_background_attributes",768),
  data.array<uint8_t>("mm1_ship_object_palettes",64),
  data.array<uint8_t>("mm1_ship_object_attributes",512),
  data.array<uint8_t>("mm1_getweapon_background_palettes",64),
  data.array<uint8_t>("mm1_getweapon_background_attributes",768),
  data.array<uint8_t>("mm1_title_original_map",1024),
  data.array<uint8_t>("mm1_title_map",1024),
  data.array<uint8_t>("mm1_title_attributes",1024),
  data.array<uint8_t>("mm1_title_palettes",64),
  data.array<uint8_t>("mm1_title_object_palettes",64),
  data.array<uint8_t>("mm1_select_background_fades",384),
  data.array<uint8_t>("mm1_fortress_background_palettes",384),
  data.array<uint8_t>("mm1_first_castle_object_palettes",64),
  data.array<uint8_t>("mm1_fortress_object_palettes",64),
  data.array<uint8_t>("mm1_fortress_background_attributes",768),
  data.array<uint8_t>("mm1_select_original_map",2048),
  data.array<uint8_t>("mm1_select_map",2048),
  data.array<uint8_t>("mm1_select_attributes",256),
  data.array<uint8_t>("mm1_select_palettes",64),
  data.array<uint8_t>("mm1_select_object_palettes",64),
  data.array<uint8_t>("mm1_select_object_attributes",512),
  data.array<uint8_t>("mm1_select_face_index",256),
  data.array<uint8_t>("mm1_select_face_records",256),
  data.array<uint8_t>("mm1_password_original_map",1024),
  data.array<uint8_t>("mm1_password_map",1024),
 };
 tablesMm1=next;
}
}
