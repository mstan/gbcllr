#pragma once
#include "native_data.hpp"
namespace gbcllr::mm12_dx {
struct TablesMm2 {
 NativeDataArray<uint32_t> mm2_records;
 NativeDataArray<uint8_t> mm2_original;
 NativeDataArray<uint8_t> mm2_colored;
 NativeDataArray<uint8_t> mm2_profiles;
 NativeDataArray<uint8_t> mm2_background_palettes;
 NativeDataArray<uint8_t> mm2_object_palettes;
 NativeDataArray<uint8_t> mm2_stage_attributes;
 NativeDataArray<uint8_t> mm2_object_attributes;
 NativeDataArray<uint8_t> mm2_face_index;
 NativeDataArray<uint8_t> mm2_face_records;
 NativeDataArray<uint16_t> mm2_resource_keys;
 NativeDataArray<uint8_t> mm2_resource_attributes;
 NativeDataArray<uint8_t> mm2_resource_palettes;
 NativeDataArray<uint16_t> mm2_boss_resource_keys;
 NativeDataArray<uint8_t> mm2_boss_resource_attributes;
 NativeDataArray<uint8_t> mm2_boss_resource_palette_starts;
 NativeDataArray<uint8_t> mm2_boss_resource_palettes;
 NativeDataArray<uint8_t> mm2_boss_resource_faces;
 NativeDataArray<uint8_t> mm2_boss_resource_record_loads;
 NativeDataArray<uint8_t> mm2_boss_resource_records;
 NativeDataArray<uint8_t> mm2_weapon_palettes;
 NativeDataArray<uint8_t> mm2_extra_art;
 NativeDataArray<uint8_t> mm2_remix_score;
 NativeDataArray<uint8_t> mm2_hud_icons;
 NativeDataArray<uint8_t> mm2_menu_attributes;
 NativeDataArray<uint8_t> mm2_menu_slot_steps;
 NativeDataArray<uint8_t> mm2_menu_palettes;
 NativeDataArray<uint8_t> mm2_menu_original_cells;
 NativeDataArray<uint8_t> mm2_menu_cells;
 NativeDataArray<uint8_t> mm2_title_original_map;
 NativeDataArray<uint8_t> mm2_title_map;
 NativeDataArray<uint8_t> mm2_title_palettes;
 NativeDataArray<uint8_t> mm2_title_object_palettes;
 NativeDataArray<uint8_t> mm2_title_flash_palettes;
 NativeDataArray<uint8_t> mm2_title_attributes;
 NativeDataArray<uint8_t> mm2_title_music_labels;
 NativeDataArray<uint8_t> mm2_select_original_map;
 NativeDataArray<uint8_t> mm2_select_map;
 NativeDataArray<uint8_t> mm2_select_palettes;
 NativeDataArray<uint8_t> mm2_select_object_palettes;
 NativeDataArray<uint8_t> mm2_select_flash_palettes;
 NativeDataArray<uint8_t> mm2_select_attributes;
 NativeDataArray<uint8_t> mm2_space_background_palettes;
 NativeDataArray<uint8_t> mm2_space_object_palettes;
 NativeDataArray<uint8_t> mm2_space_background_attributes;
 NativeDataArray<uint8_t> mm2_space_object_attributes;
 NativeDataArray<uint8_t> mm2_space_face_records;
 NativeDataArray<uint8_t> mm2_credits_original_map;
 NativeDataArray<uint8_t> mm2_credits_map;
 NativeDataArray<uint8_t> mm2_getweapon_original_map;
 NativeDataArray<uint8_t> mm2_getweapon_map;
 NativeDataArray<uint8_t> mm2_getweapon_palettes;
 NativeDataArray<uint8_t> mm2_getweapon_object_palettes;
 NativeDataArray<uint8_t> mm2_getweapon_attributes;
 NativeDataArray<uint8_t> mm2_castle_original_map;
 NativeDataArray<uint8_t> mm2_castle_map;
 NativeDataArray<uint8_t> mm2_castle_palettes;
 NativeDataArray<uint8_t> mm2_castle_object_palettes;
 NativeDataArray<uint8_t> mm2_castle_attributes;
 NativeDataArray<uint8_t> mm2_castle_object_attributes;
 NativeDataArray<uint8_t> mm2_station_original_map;
 NativeDataArray<uint8_t> mm2_station_map;
 NativeDataArray<uint8_t> mm2_station_palettes;
 NativeDataArray<uint8_t> mm2_station_attributes;
 NativeDataArray<uint8_t> mm2_original_blocks;
 NativeDataArray<uint8_t> mm2_blocks;
 NativeDataArray<uint8_t> mm2_stage_effect_palettes;
 NativeDataArray<uint8_t> mm2_stage_effect_tiles;
 NativeDataArray<uint8_t> mm2_crash_room_colors;
 NativeDataArray<uint8_t> mm2_wily_object_attributes;
 NativeDataArray<uint8_t> mm2_wily_object_palettes;
 NativeDataArray<uint8_t> mm2_wily_face_records;
 NativeDataArray<uint8_t> mm2_wily_fade_colors;
 NativeDataArray<uint8_t> mm2_wily_background_palettes;
 NativeDataArray<uint8_t> mm2_wily_background_attributes;
 NativeDataArray<uint8_t> mm2_quint_object_attributes;
 NativeDataArray<uint8_t> mm2_quint_object_palettes;
 NativeDataArray<uint8_t> mm2_quint_face_indices;
 NativeDataArray<uint8_t> mm2_password_original_map;
 NativeDataArray<uint8_t> mm2_password_map;
 NativeDataArray<uint8_t> mm2_password_original_cursor;
 NativeDataArray<uint8_t> mm2_password_cursor;
};
inline TablesMm2 tablesMm2;
inline auto& mm2_records=tablesMm2.mm2_records;
inline auto& mm2_original=tablesMm2.mm2_original;
inline auto& mm2_colored=tablesMm2.mm2_colored;
inline auto& mm2_profiles=tablesMm2.mm2_profiles;
inline auto& mm2_background_palettes=tablesMm2.mm2_background_palettes;
inline auto& mm2_object_palettes=tablesMm2.mm2_object_palettes;
inline auto& mm2_stage_attributes=tablesMm2.mm2_stage_attributes;
inline auto& mm2_object_attributes=tablesMm2.mm2_object_attributes;
inline auto& mm2_face_index=tablesMm2.mm2_face_index;
inline auto& mm2_face_records=tablesMm2.mm2_face_records;
inline auto& mm2_resource_keys=tablesMm2.mm2_resource_keys;
inline auto& mm2_resource_attributes=tablesMm2.mm2_resource_attributes;
inline auto& mm2_resource_palettes=tablesMm2.mm2_resource_palettes;
inline auto& mm2_boss_resource_keys=tablesMm2.mm2_boss_resource_keys;
inline auto& mm2_boss_resource_attributes=tablesMm2.mm2_boss_resource_attributes;
inline auto& mm2_boss_resource_palette_starts=tablesMm2.mm2_boss_resource_palette_starts;
inline auto& mm2_boss_resource_palettes=tablesMm2.mm2_boss_resource_palettes;
inline auto& mm2_boss_resource_faces=tablesMm2.mm2_boss_resource_faces;
inline auto& mm2_boss_resource_record_loads=tablesMm2.mm2_boss_resource_record_loads;
inline auto& mm2_boss_resource_records=tablesMm2.mm2_boss_resource_records;
inline auto& mm2_weapon_palettes=tablesMm2.mm2_weapon_palettes;
inline auto& mm2_extra_art=tablesMm2.mm2_extra_art;
inline auto& mm2_remix_score=tablesMm2.mm2_remix_score;
inline auto& mm2_hud_icons=tablesMm2.mm2_hud_icons;
inline auto& mm2_menu_attributes=tablesMm2.mm2_menu_attributes;
inline auto& mm2_menu_slot_steps=tablesMm2.mm2_menu_slot_steps;
inline auto& mm2_menu_palettes=tablesMm2.mm2_menu_palettes;
inline auto& mm2_menu_original_cells=tablesMm2.mm2_menu_original_cells;
inline auto& mm2_menu_cells=tablesMm2.mm2_menu_cells;
inline auto& mm2_title_original_map=tablesMm2.mm2_title_original_map;
inline auto& mm2_title_map=tablesMm2.mm2_title_map;
inline auto& mm2_title_palettes=tablesMm2.mm2_title_palettes;
inline auto& mm2_title_object_palettes=tablesMm2.mm2_title_object_palettes;
inline auto& mm2_title_flash_palettes=tablesMm2.mm2_title_flash_palettes;
inline auto& mm2_title_attributes=tablesMm2.mm2_title_attributes;
inline auto& mm2_title_music_labels=tablesMm2.mm2_title_music_labels;
inline auto& mm2_select_original_map=tablesMm2.mm2_select_original_map;
inline auto& mm2_select_map=tablesMm2.mm2_select_map;
inline auto& mm2_select_palettes=tablesMm2.mm2_select_palettes;
inline auto& mm2_select_object_palettes=tablesMm2.mm2_select_object_palettes;
inline auto& mm2_select_flash_palettes=tablesMm2.mm2_select_flash_palettes;
inline auto& mm2_select_attributes=tablesMm2.mm2_select_attributes;
inline auto& mm2_space_background_palettes=tablesMm2.mm2_space_background_palettes;
inline auto& mm2_space_object_palettes=tablesMm2.mm2_space_object_palettes;
inline auto& mm2_space_background_attributes=tablesMm2.mm2_space_background_attributes;
inline auto& mm2_space_object_attributes=tablesMm2.mm2_space_object_attributes;
inline auto& mm2_space_face_records=tablesMm2.mm2_space_face_records;
inline auto& mm2_credits_original_map=tablesMm2.mm2_credits_original_map;
inline auto& mm2_credits_map=tablesMm2.mm2_credits_map;
inline auto& mm2_getweapon_original_map=tablesMm2.mm2_getweapon_original_map;
inline auto& mm2_getweapon_map=tablesMm2.mm2_getweapon_map;
inline auto& mm2_getweapon_palettes=tablesMm2.mm2_getweapon_palettes;
inline auto& mm2_getweapon_object_palettes=tablesMm2.mm2_getweapon_object_palettes;
inline auto& mm2_getweapon_attributes=tablesMm2.mm2_getweapon_attributes;
inline auto& mm2_castle_original_map=tablesMm2.mm2_castle_original_map;
inline auto& mm2_castle_map=tablesMm2.mm2_castle_map;
inline auto& mm2_castle_palettes=tablesMm2.mm2_castle_palettes;
inline auto& mm2_castle_object_palettes=tablesMm2.mm2_castle_object_palettes;
inline auto& mm2_castle_attributes=tablesMm2.mm2_castle_attributes;
inline auto& mm2_castle_object_attributes=tablesMm2.mm2_castle_object_attributes;
inline auto& mm2_station_original_map=tablesMm2.mm2_station_original_map;
inline auto& mm2_station_map=tablesMm2.mm2_station_map;
inline auto& mm2_station_palettes=tablesMm2.mm2_station_palettes;
inline auto& mm2_station_attributes=tablesMm2.mm2_station_attributes;
inline auto& mm2_original_blocks=tablesMm2.mm2_original_blocks;
inline auto& mm2_blocks=tablesMm2.mm2_blocks;
inline auto& mm2_stage_effect_palettes=tablesMm2.mm2_stage_effect_palettes;
inline auto& mm2_stage_effect_tiles=tablesMm2.mm2_stage_effect_tiles;
inline auto& mm2_crash_room_colors=tablesMm2.mm2_crash_room_colors;
inline auto& mm2_wily_object_attributes=tablesMm2.mm2_wily_object_attributes;
inline auto& mm2_wily_object_palettes=tablesMm2.mm2_wily_object_palettes;
inline auto& mm2_wily_face_records=tablesMm2.mm2_wily_face_records;
inline auto& mm2_wily_fade_colors=tablesMm2.mm2_wily_fade_colors;
inline auto& mm2_wily_background_palettes=tablesMm2.mm2_wily_background_palettes;
inline auto& mm2_wily_background_attributes=tablesMm2.mm2_wily_background_attributes;
inline auto& mm2_quint_object_attributes=tablesMm2.mm2_quint_object_attributes;
inline auto& mm2_quint_object_palettes=tablesMm2.mm2_quint_object_palettes;
inline auto& mm2_quint_face_indices=tablesMm2.mm2_quint_face_indices;
inline auto& mm2_password_original_map=tablesMm2.mm2_password_original_map;
inline auto& mm2_password_map=tablesMm2.mm2_password_map;
inline auto& mm2_password_original_cursor=tablesMm2.mm2_password_original_cursor;
inline auto& mm2_password_cursor=tablesMm2.mm2_password_cursor;
inline constexpr std::string_view checksumMm2="1e4d211c5f0ea79fbb1014edcc14c8bb39c9fd02227b6c811c37250e3ec0094b";
inline void bindMm2(const NativeData& data) {
 if(data.checksum()!=checksumMm2)throw std::runtime_error("Native presentation content differs");
 TablesMm2 next{
  data.array<uint32_t>("mm2_records",20),
  data.array<uint8_t>("mm2_original",81920),
  data.array<uint8_t>("mm2_colored",81920),
  data.array<uint8_t>("mm2_profiles",10),
  data.array<uint8_t>("mm2_background_palettes",704),
  data.array<uint8_t>("mm2_object_palettes",704),
  data.array<uint8_t>("mm2_stage_attributes",2816),
  data.array<uint8_t>("mm2_object_attributes",512),
  data.array<uint8_t>("mm2_face_index",256),
  data.array<uint8_t>("mm2_face_records",256),
  data.array<uint16_t>("mm2_resource_keys",9),
  data.array<uint8_t>("mm2_resource_attributes",1152),
  data.array<uint8_t>("mm2_resource_palettes",432),
  data.array<uint16_t>("mm2_boss_resource_keys",8),
  data.array<uint8_t>("mm2_boss_resource_attributes",1024),
  data.array<uint8_t>("mm2_boss_resource_palette_starts",8),
  data.array<uint8_t>("mm2_boss_resource_palettes",512),
  data.array<uint8_t>("mm2_boss_resource_faces",2048),
  data.array<uint8_t>("mm2_boss_resource_record_loads",8),
  data.array<uint8_t>("mm2_boss_resource_records",512),
  data.array<uint8_t>("mm2_weapon_palettes",208),
  data.array<uint8_t>("mm2_extra_art",6144),
  data.array<uint8_t>("mm2_remix_score",15141),
  data.array<uint8_t>("mm2_hud_icons",14),
  data.array<uint8_t>("mm2_menu_attributes",20),
  data.array<uint8_t>("mm2_menu_slot_steps",14),
  data.array<uint8_t>("mm2_menu_palettes",224),
  data.array<uint8_t>("mm2_menu_original_cells",56),
  data.array<uint8_t>("mm2_menu_cells",56),
  data.array<uint8_t>("mm2_title_original_map",1024),
  data.array<uint8_t>("mm2_title_map",1024),
  data.array<uint8_t>("mm2_title_palettes",64),
  data.array<uint8_t>("mm2_title_object_palettes",64),
  data.array<uint8_t>("mm2_title_flash_palettes",64),
  data.array<uint8_t>("mm2_title_attributes",256),
  data.array<uint8_t>("mm2_title_music_labels",8),
  data.array<uint8_t>("mm2_select_original_map",2048),
  data.array<uint8_t>("mm2_select_map",2048),
  data.array<uint8_t>("mm2_select_palettes",64),
  data.array<uint8_t>("mm2_select_object_palettes",64),
  data.array<uint8_t>("mm2_select_flash_palettes",64),
  data.array<uint8_t>("mm2_select_attributes",256),
  data.array<uint8_t>("mm2_space_background_palettes",64),
  data.array<uint8_t>("mm2_space_object_palettes",64),
  data.array<uint8_t>("mm2_space_background_attributes",256),
  data.array<uint8_t>("mm2_space_object_attributes",256),
  data.array<uint8_t>("mm2_space_face_records",24),
  data.array<uint8_t>("mm2_credits_original_map",57),
  data.array<uint8_t>("mm2_credits_map",57),
  data.array<uint8_t>("mm2_getweapon_original_map",1024),
  data.array<uint8_t>("mm2_getweapon_map",1024),
  data.array<uint8_t>("mm2_getweapon_palettes",64),
  data.array<uint8_t>("mm2_getweapon_object_palettes",64),
  data.array<uint8_t>("mm2_getweapon_attributes",256),
  data.array<uint8_t>("mm2_castle_original_map",1024),
  data.array<uint8_t>("mm2_castle_map",1024),
  data.array<uint8_t>("mm2_castle_palettes",128),
  data.array<uint8_t>("mm2_castle_object_palettes",64),
  data.array<uint8_t>("mm2_castle_attributes",256),
  data.array<uint8_t>("mm2_castle_object_attributes",128),
  data.array<uint8_t>("mm2_station_original_map",1024),
  data.array<uint8_t>("mm2_station_map",1024),
  data.array<uint8_t>("mm2_station_palettes",64),
  data.array<uint8_t>("mm2_station_attributes",256),
  data.array<uint8_t>("mm2_original_blocks",2560),
  data.array<uint8_t>("mm2_blocks",2560),
  data.array<uint8_t>("mm2_stage_effect_palettes",256),
  data.array<uint8_t>("mm2_stage_effect_tiles",128),
  data.array<uint8_t>("mm2_crash_room_colors",64),
  data.array<uint8_t>("mm2_wily_object_attributes",128),
  data.array<uint8_t>("mm2_wily_object_palettes",48),
  data.array<uint8_t>("mm2_wily_face_records",16),
  data.array<uint8_t>("mm2_wily_fade_colors",64),
  data.array<uint8_t>("mm2_wily_background_palettes",40),
  data.array<uint8_t>("mm2_wily_background_attributes",256),
  data.array<uint8_t>("mm2_quint_object_attributes",128),
  data.array<uint8_t>("mm2_quint_object_palettes",48),
  data.array<uint8_t>("mm2_quint_face_indices",128),
  data.array<uint8_t>("mm2_password_original_map",1024),
  data.array<uint8_t>("mm2_password_map",1024),
  data.array<uint8_t>("mm2_password_original_cursor",16),
  data.array<uint8_t>("mm2_password_cursor",16),
 };
 tablesMm2=next;
}
}
