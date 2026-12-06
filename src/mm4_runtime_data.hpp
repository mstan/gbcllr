#pragma once
#include "native_data.hpp"
namespace gbcllr::mm34_dx {
struct TablesMm4 {
 NativeDataArray<uint8_t> mm4_fade_banks;
 NativeDataArray<uint8_t> mm4_stage_attributes;
 NativeDataArray<uint16_t> mm4_stage_layouts;
 NativeDataArray<uint16_t> mm4_resource_layouts;
 NativeDataArray<uint8_t> mm4_menu_boot_vram;
 NativeDataArray<uint8_t> mm4_menu_font;
 NativeDataArray<uint16_t> mm4_menu_bottom;
 NativeDataArray<uint16_t> mm4_menu_top;
 NativeDataArray<uint8_t> mm4_menu_labels;
 NativeDataArray<uint8_t> mm4_menu_lower;
 NativeDataArray<uint8_t> mm4_menu_energy;
 NativeDataArray<uint8_t> mm4_hud_original_art;
 NativeDataArray<uint8_t> mm4_hud_color_art;
 NativeDataArray<uint8_t> mm4_hud_attributes;
 NativeDataArray<uint8_t> mm4_title_original_vram;
 NativeDataArray<uint8_t> mm4_title_color_vram;
 NativeDataArray<uint8_t> mm4_title_vram1;
 NativeDataArray<uint8_t> mm4_title_map;
 NativeDataArray<uint16_t> mm4_title_palettes;
 NativeDataArray<uint8_t> mm4_title_extra_oam;
 NativeDataArray<uint8_t> mm4_ending_original;
 NativeDataArray<uint8_t> mm4_ending_art;
 NativeDataArray<uint8_t> mm4_ending_attrs;
 NativeDataArray<uint16_t> mm4_ending_palettes;
 NativeDataArray<uint8_t> mm4_ending_actor_native;
 NativeDataArray<uint8_t> mm4_ending_actor_map;
 NativeDataArray<uint8_t> mm4_iv_charge_palette_lows;
 NativeDataArray<uint8_t> mm4_iv_portrait_attributes;
 NativeDataArray<uint16_t> mm4_iv_cast_palettes;
 NativeDataArray<uint16_t> mm4_iv_style_addresses;
 NativeDataArray<uint8_t> mm4_iv_award_map_original;
 NativeDataArray<uint8_t> mm4_iv_award_map_art;
 NativeDataArray<uint16_t> mm4_iv_award_object_palettes;
 NativeDataArray<uint16_t> mm4_iv_style_palettes;
 NativeDataArray<uint8_t> mm4_iv_style_attributes;
 NativeDataArray<uint32_t> mm4_iv_style_texture_records;
 NativeDataArray<uint8_t> mm4_iv_style_textures;
 NativeDataArray<uint16_t> mm4_palette_pointers;
 NativeDataArray<uint8_t> mm4_palette_banks;
 NativeDataArray<uint16_t> mm4_palette_words;
 NativeDataArray<uint8_t> mm4_object_banks;
 NativeDataArray<uint8_t> mm4_object_attributes;
 NativeDataArray<uint16_t> mm4_body_addresses;
 NativeDataArray<uint16_t> mm4_body_offsets;
 NativeDataArray<uint8_t> mm4_body_records;
 NativeDataArray<uint8_t> mm4_body_original_art;
 NativeDataArray<uint8_t> mm4_body_color_art;
 NativeDataArray<uint32_t> mm4_actor_art_offsets;
 NativeDataArray<uint8_t> mm4_actor_art_counts;
 NativeDataArray<uint8_t> mm4_actor_art;
 NativeDataArray<uint32_t> mm4_actor_pose_keys;
 NativeDataArray<uint16_t> mm4_actor_pose_addresses;
 NativeDataArray<uint32_t> mm4_actor_pose_offsets;
 NativeDataArray<uint8_t> mm4_actor_pose_records;
 NativeDataArray<uint16_t> mm4_background_extra_keys;
 NativeDataArray<uint8_t> mm4_background_extra_art;
 NativeDataArray<uint8_t> mm4_resource_native_counts;
 NativeDataArray<uint32_t> mm4_background_records;
 NativeDataArray<uint8_t> mm4_background_original;
 NativeDataArray<uint8_t> mm4_background_art;
 NativeDataArray<uint32_t> mm4_metatile_records;
 NativeDataArray<uint8_t> mm4_metatile_original;
 NativeDataArray<uint8_t> mm4_metatile_art;
};
inline TablesMm4 tablesMm4;
inline auto& mm4_fade_banks=tablesMm4.mm4_fade_banks;
inline auto& mm4_stage_attributes=tablesMm4.mm4_stage_attributes;
inline auto& mm4_stage_layouts=tablesMm4.mm4_stage_layouts;
inline auto& mm4_resource_layouts=tablesMm4.mm4_resource_layouts;
inline auto& mm4_menu_boot_vram=tablesMm4.mm4_menu_boot_vram;
inline auto& mm4_menu_font=tablesMm4.mm4_menu_font;
inline auto& mm4_menu_bottom=tablesMm4.mm4_menu_bottom;
inline auto& mm4_menu_top=tablesMm4.mm4_menu_top;
inline auto& mm4_menu_labels=tablesMm4.mm4_menu_labels;
inline auto& mm4_menu_lower=tablesMm4.mm4_menu_lower;
inline auto& mm4_menu_energy=tablesMm4.mm4_menu_energy;
inline auto& mm4_hud_original_art=tablesMm4.mm4_hud_original_art;
inline auto& mm4_hud_color_art=tablesMm4.mm4_hud_color_art;
inline auto& mm4_hud_attributes=tablesMm4.mm4_hud_attributes;
inline auto& mm4_title_original_vram=tablesMm4.mm4_title_original_vram;
inline auto& mm4_title_color_vram=tablesMm4.mm4_title_color_vram;
inline auto& mm4_title_vram1=tablesMm4.mm4_title_vram1;
inline auto& mm4_title_map=tablesMm4.mm4_title_map;
inline auto& mm4_title_palettes=tablesMm4.mm4_title_palettes;
inline auto& mm4_title_extra_oam=tablesMm4.mm4_title_extra_oam;
inline auto& mm4_ending_original=tablesMm4.mm4_ending_original;
inline auto& mm4_ending_art=tablesMm4.mm4_ending_art;
inline auto& mm4_ending_attrs=tablesMm4.mm4_ending_attrs;
inline auto& mm4_ending_palettes=tablesMm4.mm4_ending_palettes;
inline auto& mm4_ending_actor_native=tablesMm4.mm4_ending_actor_native;
inline auto& mm4_ending_actor_map=tablesMm4.mm4_ending_actor_map;
inline auto& mm4_iv_charge_palette_lows=tablesMm4.mm4_iv_charge_palette_lows;
inline auto& mm4_iv_portrait_attributes=tablesMm4.mm4_iv_portrait_attributes;
inline auto& mm4_iv_cast_palettes=tablesMm4.mm4_iv_cast_palettes;
inline auto& mm4_iv_style_addresses=tablesMm4.mm4_iv_style_addresses;
inline auto& mm4_iv_award_map_original=tablesMm4.mm4_iv_award_map_original;
inline auto& mm4_iv_award_map_art=tablesMm4.mm4_iv_award_map_art;
inline auto& mm4_iv_award_object_palettes=tablesMm4.mm4_iv_award_object_palettes;
inline auto& mm4_iv_style_palettes=tablesMm4.mm4_iv_style_palettes;
inline auto& mm4_iv_style_attributes=tablesMm4.mm4_iv_style_attributes;
inline auto& mm4_iv_style_texture_records=tablesMm4.mm4_iv_style_texture_records;
inline auto& mm4_iv_style_textures=tablesMm4.mm4_iv_style_textures;
inline auto& mm4_palette_pointers=tablesMm4.mm4_palette_pointers;
inline auto& mm4_palette_banks=tablesMm4.mm4_palette_banks;
inline auto& mm4_palette_words=tablesMm4.mm4_palette_words;
inline auto& mm4_object_banks=tablesMm4.mm4_object_banks;
inline auto& mm4_object_attributes=tablesMm4.mm4_object_attributes;
inline auto& mm4_body_addresses=tablesMm4.mm4_body_addresses;
inline auto& mm4_body_offsets=tablesMm4.mm4_body_offsets;
inline auto& mm4_body_records=tablesMm4.mm4_body_records;
inline auto& mm4_body_original_art=tablesMm4.mm4_body_original_art;
inline auto& mm4_body_color_art=tablesMm4.mm4_body_color_art;
inline auto& mm4_actor_art_offsets=tablesMm4.mm4_actor_art_offsets;
inline auto& mm4_actor_art_counts=tablesMm4.mm4_actor_art_counts;
inline auto& mm4_actor_art=tablesMm4.mm4_actor_art;
inline auto& mm4_actor_pose_keys=tablesMm4.mm4_actor_pose_keys;
inline auto& mm4_actor_pose_addresses=tablesMm4.mm4_actor_pose_addresses;
inline auto& mm4_actor_pose_offsets=tablesMm4.mm4_actor_pose_offsets;
inline auto& mm4_actor_pose_records=tablesMm4.mm4_actor_pose_records;
inline auto& mm4_background_extra_keys=tablesMm4.mm4_background_extra_keys;
inline auto& mm4_background_extra_art=tablesMm4.mm4_background_extra_art;
inline auto& mm4_resource_native_counts=tablesMm4.mm4_resource_native_counts;
inline auto& mm4_background_records=tablesMm4.mm4_background_records;
inline auto& mm4_background_original=tablesMm4.mm4_background_original;
inline auto& mm4_background_art=tablesMm4.mm4_background_art;
inline auto& mm4_metatile_records=tablesMm4.mm4_metatile_records;
inline auto& mm4_metatile_original=tablesMm4.mm4_metatile_original;
inline auto& mm4_metatile_art=tablesMm4.mm4_metatile_art;
inline constexpr std::string_view checksumMm4="f5444a0e3171402164d5b16de248f360a432af0f56fada75004134b0ce221f54";
inline void bindMm4(const NativeData& data) {
 if(data.checksum()!=checksumMm4)throw std::runtime_error("Native presentation content differs");
 TablesMm4 next{
  data.array<uint8_t>("mm4_fade_banks",256),
  data.array<uint8_t>("mm4_stage_attributes",5888),
  data.array<uint16_t>("mm4_stage_layouts",368),
  data.array<uint16_t>("mm4_resource_layouts",2048),
  data.array<uint8_t>("mm4_menu_boot_vram",8192),
  data.array<uint8_t>("mm4_menu_font",496),
  data.array<uint16_t>("mm4_menu_bottom",14),
  data.array<uint16_t>("mm4_menu_top",14),
  data.array<uint8_t>("mm4_menu_labels",56),
  data.array<uint8_t>("mm4_menu_lower",28),
  data.array<uint8_t>("mm4_menu_energy",5),
  data.array<uint8_t>("mm4_hud_original_art",224),
  data.array<uint8_t>("mm4_hud_color_art",224),
  data.array<uint8_t>("mm4_hud_attributes",40),
  data.array<uint8_t>("mm4_title_original_vram",8192),
  data.array<uint8_t>("mm4_title_color_vram",8192),
  data.array<uint8_t>("mm4_title_vram1",8192),
  data.array<uint8_t>("mm4_title_map",1024),
  data.array<uint16_t>("mm4_title_palettes",16),
  data.array<uint8_t>("mm4_title_extra_oam",44),
  data.array<uint8_t>("mm4_ending_original",8192),
  data.array<uint8_t>("mm4_ending_art",8192),
  data.array<uint8_t>("mm4_ending_attrs",8192),
  data.array<uint16_t>("mm4_ending_palettes",16),
  data.array<uint8_t>("mm4_ending_actor_native",53),
  data.array<uint8_t>("mm4_ending_actor_map",57),
  data.array<uint8_t>("mm4_iv_charge_palette_lows",8),
  data.array<uint8_t>("mm4_iv_portrait_attributes",30),
  data.array<uint16_t>("mm4_iv_cast_palettes",8),
  data.array<uint16_t>("mm4_iv_style_addresses",33),
  data.array<uint8_t>("mm4_iv_award_map_original",380),
  data.array<uint8_t>("mm4_iv_award_map_art",380),
  data.array<uint16_t>("mm4_iv_award_object_palettes",20),
  data.array<uint16_t>("mm4_iv_style_palettes",528),
  data.array<uint8_t>("mm4_iv_style_attributes",67584),
  data.array<uint32_t>("mm4_iv_style_texture_records",168),
  data.array<uint8_t>("mm4_iv_style_textures",3712),
  data.array<uint16_t>("mm4_palette_pointers",383),
  data.array<uint8_t>("mm4_palette_banks",11),
  data.array<uint16_t>("mm4_palette_words",16852),
  data.array<uint8_t>("mm4_object_banks",15),
  data.array<uint8_t>("mm4_object_attributes",245760),
  data.array<uint16_t>("mm4_body_addresses",29),
  data.array<uint16_t>("mm4_body_offsets",29),
  data.array<uint8_t>("mm4_body_records",520),
  data.array<uint8_t>("mm4_body_original_art",1728),
  data.array<uint8_t>("mm4_body_color_art",1728),
  data.array<uint32_t>("mm4_actor_art_offsets",114),
  data.array<uint8_t>("mm4_actor_art_counts",114),
  data.array<uint8_t>("mm4_actor_art",51456),
  data.array<uint32_t>("mm4_actor_pose_keys",552),
  data.array<uint16_t>("mm4_actor_pose_addresses",552),
  data.array<uint32_t>("mm4_actor_pose_offsets",552),
  data.array<uint8_t>("mm4_actor_pose_records",12480),
  data.array<uint16_t>("mm4_background_extra_keys",3),
  data.array<uint8_t>("mm4_background_extra_art",48),
  data.array<uint8_t>("mm4_resource_native_counts",114),
  data.array<uint32_t>("mm4_background_records",544),
  data.array<uint8_t>("mm4_background_original",76080),
  data.array<uint8_t>("mm4_background_art",76080),
  data.array<uint32_t>("mm4_metatile_records",80),
  data.array<uint8_t>("mm4_metatile_original",6540),
  data.array<uint8_t>("mm4_metatile_art",6540),
 };
 tablesMm4=next;
}
}
