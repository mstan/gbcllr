#pragma once
#include "native_data.hpp"
namespace gbcllr::mm34_dx {
struct TablesMm3 {
 NativeDataArray<uint8_t> mm3_fade_banks;
 NativeDataArray<uint8_t> mm3_stage_attributes;
 NativeDataArray<uint16_t> mm3_stage_layouts;
 NativeDataArray<uint16_t> mm3_resource_layouts;
 NativeDataArray<uint8_t> mm3_menu_boot_vram;
 NativeDataArray<uint8_t> mm3_menu_font;
 NativeDataArray<uint16_t> mm3_menu_bottom;
 NativeDataArray<uint16_t> mm3_menu_top;
 NativeDataArray<uint8_t> mm3_menu_labels;
 NativeDataArray<uint8_t> mm3_menu_lower;
 NativeDataArray<uint8_t> mm3_menu_energy;
 NativeDataArray<uint8_t> mm3_hud_original_art;
 NativeDataArray<uint8_t> mm3_hud_color_art;
 NativeDataArray<uint8_t> mm3_hud_attributes;
 NativeDataArray<uint8_t> mm3_title_original_vram;
 NativeDataArray<uint8_t> mm3_title_color_vram;
 NativeDataArray<uint8_t> mm3_title_vram1;
 NativeDataArray<uint8_t> mm3_title_map;
 NativeDataArray<uint16_t> mm3_title_palettes;
 NativeDataArray<uint8_t> mm3_title_extra_oam;
 NativeDataArray<uint8_t> mm3_select_original_art;
 NativeDataArray<uint8_t> mm3_select_color_art;
 NativeDataArray<uint8_t> mm3_select_vram1;
 NativeDataArray<uint16_t> mm3_select_palettes;
 NativeDataArray<uint16_t> mm3_select_alternate_palettes;
 NativeDataArray<uint8_t> mm3_select_completed_attributes;
 NativeDataArray<uint8_t> mm3_select_oam;
 NativeDataArray<uint16_t> mm3_select_oam_offsets;
 NativeDataArray<uint8_t> mm3_select_oam_destinations;
 NativeDataArray<uint8_t> mm3_intro_original_art;
 NativeDataArray<uint8_t> mm3_intro_color_art;
 NativeDataArray<uint8_t> mm3_intro_attributes;
 NativeDataArray<uint16_t> mm3_intro_pose_addresses;
 NativeDataArray<uint8_t> mm3_intro_overlays;
 NativeDataArray<uint16_t> mm3_intro_palettes;
 NativeDataArray<uint8_t> mm3_password_original_art;
 NativeDataArray<uint8_t> mm3_password_color_art;
 NativeDataArray<uint8_t> mm3_password_vram1;
 NativeDataArray<uint16_t> mm3_password_palettes;
 NativeDataArray<uint8_t> mm3_password_original_map;
 NativeDataArray<uint8_t> mm3_password_color_map;
 NativeDataArray<uint8_t> mm3_password_map_valid;
 NativeDataArray<uint8_t> mm3_ending_original;
 NativeDataArray<uint8_t> mm3_ending_art;
 NativeDataArray<uint8_t> mm3_ending_attrs;
 NativeDataArray<uint16_t> mm3_ending_palettes;
 NativeDataArray<uint16_t> mm3_credits_palettes;
 NativeDataArray<uint16_t> mm3_credits_map_sources;
 NativeDataArray<uint8_t> mm3_credits_map_attributes;
 NativeDataArray<uint8_t> mm3_credits_map_original;
 NativeDataArray<uint8_t> mm3_credits_map_art;
 NativeDataArray<uint8_t> mm3_story_overlay_oam;
 NativeDataArray<uint16_t> mm3_story_map_records;
 NativeDataArray<uint8_t> mm3_story_map_original;
 NativeDataArray<uint8_t> mm3_story_map_art;
 NativeDataArray<uint16_t> mm3_story_map_styles;
 NativeDataArray<uint16_t> mm3_story_style_addresses;
 NativeDataArray<uint16_t> mm3_story_style_palettes;
 NativeDataArray<uint8_t> mm3_story_style_attributes;
 NativeDataArray<uint32_t> mm3_story_style_texture_records;
 NativeDataArray<uint8_t> mm3_story_style_textures;
 NativeDataArray<uint16_t> mm3_story_award_palettes;
 NativeDataArray<uint16_t> mm3_palette_pointers;
 NativeDataArray<uint8_t> mm3_palette_banks;
 NativeDataArray<uint16_t> mm3_palette_words;
 NativeDataArray<uint8_t> mm3_object_banks;
 NativeDataArray<uint8_t> mm3_object_attributes;
 NativeDataArray<uint16_t> mm3_body_addresses;
 NativeDataArray<uint16_t> mm3_body_offsets;
 NativeDataArray<uint8_t> mm3_body_records;
 NativeDataArray<uint8_t> mm3_body_original_art;
 NativeDataArray<uint8_t> mm3_body_color_art;
 NativeDataArray<uint32_t> mm3_actor_art_offsets;
 NativeDataArray<uint8_t> mm3_actor_art_counts;
 NativeDataArray<uint8_t> mm3_actor_art;
 NativeDataArray<uint32_t> mm3_actor_pose_keys;
 NativeDataArray<uint16_t> mm3_actor_pose_addresses;
 NativeDataArray<uint32_t> mm3_actor_pose_offsets;
 NativeDataArray<uint8_t> mm3_actor_pose_records;
 NativeDataArray<uint16_t> mm3_background_extra_keys;
 NativeDataArray<uint8_t> mm3_background_extra_art;
 NativeDataArray<uint8_t> mm3_resource_native_counts;
 NativeDataArray<uint32_t> mm3_background_records;
 NativeDataArray<uint8_t> mm3_background_original;
 NativeDataArray<uint8_t> mm3_background_art;
 NativeDataArray<uint32_t> mm3_metatile_records;
 NativeDataArray<uint8_t> mm3_metatile_original;
 NativeDataArray<uint8_t> mm3_metatile_art;
};
inline TablesMm3 tablesMm3;
inline auto& mm3_fade_banks=tablesMm3.mm3_fade_banks;
inline auto& mm3_stage_attributes=tablesMm3.mm3_stage_attributes;
inline auto& mm3_stage_layouts=tablesMm3.mm3_stage_layouts;
inline auto& mm3_resource_layouts=tablesMm3.mm3_resource_layouts;
inline auto& mm3_menu_boot_vram=tablesMm3.mm3_menu_boot_vram;
inline auto& mm3_menu_font=tablesMm3.mm3_menu_font;
inline auto& mm3_menu_bottom=tablesMm3.mm3_menu_bottom;
inline auto& mm3_menu_top=tablesMm3.mm3_menu_top;
inline auto& mm3_menu_labels=tablesMm3.mm3_menu_labels;
inline auto& mm3_menu_lower=tablesMm3.mm3_menu_lower;
inline auto& mm3_menu_energy=tablesMm3.mm3_menu_energy;
inline auto& mm3_hud_original_art=tablesMm3.mm3_hud_original_art;
inline auto& mm3_hud_color_art=tablesMm3.mm3_hud_color_art;
inline auto& mm3_hud_attributes=tablesMm3.mm3_hud_attributes;
inline auto& mm3_title_original_vram=tablesMm3.mm3_title_original_vram;
inline auto& mm3_title_color_vram=tablesMm3.mm3_title_color_vram;
inline auto& mm3_title_vram1=tablesMm3.mm3_title_vram1;
inline auto& mm3_title_map=tablesMm3.mm3_title_map;
inline auto& mm3_title_palettes=tablesMm3.mm3_title_palettes;
inline auto& mm3_title_extra_oam=tablesMm3.mm3_title_extra_oam;
inline auto& mm3_select_original_art=tablesMm3.mm3_select_original_art;
inline auto& mm3_select_color_art=tablesMm3.mm3_select_color_art;
inline auto& mm3_select_vram1=tablesMm3.mm3_select_vram1;
inline auto& mm3_select_palettes=tablesMm3.mm3_select_palettes;
inline auto& mm3_select_alternate_palettes=tablesMm3.mm3_select_alternate_palettes;
inline auto& mm3_select_completed_attributes=tablesMm3.mm3_select_completed_attributes;
inline auto& mm3_select_oam=tablesMm3.mm3_select_oam;
inline auto& mm3_select_oam_offsets=tablesMm3.mm3_select_oam_offsets;
inline auto& mm3_select_oam_destinations=tablesMm3.mm3_select_oam_destinations;
inline auto& mm3_intro_original_art=tablesMm3.mm3_intro_original_art;
inline auto& mm3_intro_color_art=tablesMm3.mm3_intro_color_art;
inline auto& mm3_intro_attributes=tablesMm3.mm3_intro_attributes;
inline auto& mm3_intro_pose_addresses=tablesMm3.mm3_intro_pose_addresses;
inline auto& mm3_intro_overlays=tablesMm3.mm3_intro_overlays;
inline auto& mm3_intro_palettes=tablesMm3.mm3_intro_palettes;
inline auto& mm3_password_original_art=tablesMm3.mm3_password_original_art;
inline auto& mm3_password_color_art=tablesMm3.mm3_password_color_art;
inline auto& mm3_password_vram1=tablesMm3.mm3_password_vram1;
inline auto& mm3_password_palettes=tablesMm3.mm3_password_palettes;
inline auto& mm3_password_original_map=tablesMm3.mm3_password_original_map;
inline auto& mm3_password_color_map=tablesMm3.mm3_password_color_map;
inline auto& mm3_password_map_valid=tablesMm3.mm3_password_map_valid;
inline auto& mm3_ending_original=tablesMm3.mm3_ending_original;
inline auto& mm3_ending_art=tablesMm3.mm3_ending_art;
inline auto& mm3_ending_attrs=tablesMm3.mm3_ending_attrs;
inline auto& mm3_ending_palettes=tablesMm3.mm3_ending_palettes;
inline auto& mm3_credits_palettes=tablesMm3.mm3_credits_palettes;
inline auto& mm3_credits_map_sources=tablesMm3.mm3_credits_map_sources;
inline auto& mm3_credits_map_attributes=tablesMm3.mm3_credits_map_attributes;
inline auto& mm3_credits_map_original=tablesMm3.mm3_credits_map_original;
inline auto& mm3_credits_map_art=tablesMm3.mm3_credits_map_art;
inline auto& mm3_story_overlay_oam=tablesMm3.mm3_story_overlay_oam;
inline auto& mm3_story_map_records=tablesMm3.mm3_story_map_records;
inline auto& mm3_story_map_original=tablesMm3.mm3_story_map_original;
inline auto& mm3_story_map_art=tablesMm3.mm3_story_map_art;
inline auto& mm3_story_map_styles=tablesMm3.mm3_story_map_styles;
inline auto& mm3_story_style_addresses=tablesMm3.mm3_story_style_addresses;
inline auto& mm3_story_style_palettes=tablesMm3.mm3_story_style_palettes;
inline auto& mm3_story_style_attributes=tablesMm3.mm3_story_style_attributes;
inline auto& mm3_story_style_texture_records=tablesMm3.mm3_story_style_texture_records;
inline auto& mm3_story_style_textures=tablesMm3.mm3_story_style_textures;
inline auto& mm3_story_award_palettes=tablesMm3.mm3_story_award_palettes;
inline auto& mm3_palette_pointers=tablesMm3.mm3_palette_pointers;
inline auto& mm3_palette_banks=tablesMm3.mm3_palette_banks;
inline auto& mm3_palette_words=tablesMm3.mm3_palette_words;
inline auto& mm3_object_banks=tablesMm3.mm3_object_banks;
inline auto& mm3_object_attributes=tablesMm3.mm3_object_attributes;
inline auto& mm3_body_addresses=tablesMm3.mm3_body_addresses;
inline auto& mm3_body_offsets=tablesMm3.mm3_body_offsets;
inline auto& mm3_body_records=tablesMm3.mm3_body_records;
inline auto& mm3_body_original_art=tablesMm3.mm3_body_original_art;
inline auto& mm3_body_color_art=tablesMm3.mm3_body_color_art;
inline auto& mm3_actor_art_offsets=tablesMm3.mm3_actor_art_offsets;
inline auto& mm3_actor_art_counts=tablesMm3.mm3_actor_art_counts;
inline auto& mm3_actor_art=tablesMm3.mm3_actor_art;
inline auto& mm3_actor_pose_keys=tablesMm3.mm3_actor_pose_keys;
inline auto& mm3_actor_pose_addresses=tablesMm3.mm3_actor_pose_addresses;
inline auto& mm3_actor_pose_offsets=tablesMm3.mm3_actor_pose_offsets;
inline auto& mm3_actor_pose_records=tablesMm3.mm3_actor_pose_records;
inline auto& mm3_background_extra_keys=tablesMm3.mm3_background_extra_keys;
inline auto& mm3_background_extra_art=tablesMm3.mm3_background_extra_art;
inline auto& mm3_resource_native_counts=tablesMm3.mm3_resource_native_counts;
inline auto& mm3_background_records=tablesMm3.mm3_background_records;
inline auto& mm3_background_original=tablesMm3.mm3_background_original;
inline auto& mm3_background_art=tablesMm3.mm3_background_art;
inline auto& mm3_metatile_records=tablesMm3.mm3_metatile_records;
inline auto& mm3_metatile_original=tablesMm3.mm3_metatile_original;
inline auto& mm3_metatile_art=tablesMm3.mm3_metatile_art;
inline constexpr std::string_view checksumMm3="77d15b5beb4c0854be1a98090765c7ee47b3736a6b55b14651b9135bb86dbbe6";
inline void bindMm3(const NativeData& data) {
 if(data.checksum()!=checksumMm3)throw std::runtime_error("Native presentation content differs");
 TablesMm3 next{
  data.array<uint8_t>("mm3_fade_banks",256),
  data.array<uint8_t>("mm3_stage_attributes",3072),
  data.array<uint16_t>("mm3_stage_layouts",192),
  data.array<uint16_t>("mm3_resource_layouts",1168),
  data.array<uint8_t>("mm3_menu_boot_vram",8192),
  data.array<uint8_t>("mm3_menu_font",496),
  data.array<uint16_t>("mm3_menu_bottom",13),
  data.array<uint16_t>("mm3_menu_top",13),
  data.array<uint8_t>("mm3_menu_labels",52),
  data.array<uint8_t>("mm3_menu_lower",26),
  data.array<uint8_t>("mm3_menu_energy",5),
  data.array<uint8_t>("mm3_hud_original_art",224),
  data.array<uint8_t>("mm3_hud_color_art",224),
  data.array<uint8_t>("mm3_hud_attributes",40),
  data.array<uint8_t>("mm3_title_original_vram",8192),
  data.array<uint8_t>("mm3_title_color_vram",8192),
  data.array<uint8_t>("mm3_title_vram1",8192),
  data.array<uint8_t>("mm3_title_map",1024),
  data.array<uint16_t>("mm3_title_palettes",16),
  data.array<uint8_t>("mm3_title_extra_oam",44),
  data.array<uint8_t>("mm3_select_original_art",12288),
  data.array<uint8_t>("mm3_select_color_art",12288),
  data.array<uint8_t>("mm3_select_vram1",8192),
  data.array<uint16_t>("mm3_select_palettes",16),
  data.array<uint16_t>("mm3_select_alternate_palettes",16),
  data.array<uint8_t>("mm3_select_completed_attributes",8192),
  data.array<uint8_t>("mm3_select_oam",236),
  data.array<uint16_t>("mm3_select_oam_offsets",10),
  data.array<uint8_t>("mm3_select_oam_destinations",9),
  data.array<uint8_t>("mm3_intro_original_art",16384),
  data.array<uint8_t>("mm3_intro_color_art",16384),
  data.array<uint8_t>("mm3_intro_attributes",2048),
  data.array<uint16_t>("mm3_intro_pose_addresses",20),
  data.array<uint8_t>("mm3_intro_overlays",100),
  data.array<uint16_t>("mm3_intro_palettes",1),
  data.array<uint8_t>("mm3_password_original_art",6144),
  data.array<uint8_t>("mm3_password_color_art",6144),
  data.array<uint8_t>("mm3_password_vram1",8192),
  data.array<uint16_t>("mm3_password_palettes",16),
  data.array<uint8_t>("mm3_password_original_map",2048),
  data.array<uint8_t>("mm3_password_color_map",2048),
  data.array<uint8_t>("mm3_password_map_valid",2048),
  data.array<uint8_t>("mm3_ending_original",8192),
  data.array<uint8_t>("mm3_ending_art",8192),
  data.array<uint8_t>("mm3_ending_attrs",8192),
  data.array<uint16_t>("mm3_ending_palettes",16),
  data.array<uint16_t>("mm3_credits_palettes",80),
  data.array<uint16_t>("mm3_credits_map_sources",6),
  data.array<uint8_t>("mm3_credits_map_attributes",720),
  data.array<uint8_t>("mm3_credits_map_original",720),
  data.array<uint8_t>("mm3_credits_map_art",720),
  data.array<uint8_t>("mm3_story_overlay_oam",28),
  data.array<uint16_t>("mm3_story_map_records",8),
  data.array<uint8_t>("mm3_story_map_original",822),
  data.array<uint8_t>("mm3_story_map_art",822),
  data.array<uint16_t>("mm3_story_map_styles",16),
  data.array<uint16_t>("mm3_story_style_addresses",6),
  data.array<uint16_t>("mm3_story_style_palettes",96),
  data.array<uint8_t>("mm3_story_style_attributes",12288),
  data.array<uint32_t>("mm3_story_style_texture_records",4),
  data.array<uint8_t>("mm3_story_style_textures",112),
  data.array<uint16_t>("mm3_story_award_palettes",44),
  data.array<uint16_t>("mm3_palette_pointers",222),
  data.array<uint8_t>("mm3_palette_banks",8),
  data.array<uint16_t>("mm3_palette_words",7104),
  data.array<uint8_t>("mm3_object_banks",7),
  data.array<uint8_t>("mm3_object_attributes",114688),
  data.array<uint16_t>("mm3_body_addresses",52),
  data.array<uint16_t>("mm3_body_offsets",52),
  data.array<uint8_t>("mm3_body_records",924),
  data.array<uint8_t>("mm3_body_original_art",1824),
  data.array<uint8_t>("mm3_body_color_art",1824),
  data.array<uint32_t>("mm3_actor_art_offsets",71),
  data.array<uint8_t>("mm3_actor_art_counts",71),
  data.array<uint8_t>("mm3_actor_art",32640),
  data.array<uint32_t>("mm3_actor_pose_keys",609),
  data.array<uint16_t>("mm3_actor_pose_addresses",609),
  data.array<uint32_t>("mm3_actor_pose_offsets",609),
  data.array<uint8_t>("mm3_actor_pose_records",11189),
  data.array<uint16_t>("mm3_background_extra_keys",1),
  data.array<uint8_t>("mm3_background_extra_art",16),
  data.array<uint8_t>("mm3_resource_native_counts",71),
  data.array<uint32_t>("mm3_background_records",704),
  data.array<uint8_t>("mm3_background_original",68704),
  data.array<uint8_t>("mm3_background_art",68704),
  data.array<uint32_t>("mm3_metatile_records",44),
  data.array<uint8_t>("mm3_metatile_original",3884),
  data.array<uint8_t>("mm3_metatile_art",3884),
 };
 tablesMm3=next;
}
}
