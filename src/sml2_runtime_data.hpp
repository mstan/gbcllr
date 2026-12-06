#pragma once
#include "native_data.hpp"
namespace gbcllr::sml2_color_data {
struct Tables {
 NativeDataArray<uint8_t> bg_attributes;
 NativeDataArray<uint8_t> bg_palettes;
 NativeDataArray<uint8_t> obj_palettes;
 NativeDataArray<uint8_t> block_tiles;
 NativeDataArray<uint8_t> hud_attributes;
 NativeDataArray<uint16_t> geometry_rows;
 NativeDataArray<uint8_t> geometry_cells;
 NativeDataArray<uint16_t> original_tiles;
 NativeDataArray<uint16_t> color_tiles;
 NativeDataArray<uint16_t> fire_tiles;
 NativeDataArray<uint16_t> presentation_index;
 NativeDataArray<uint16_t> bonus_presentation_index;
 NativeDataArray<uint16_t> presentation_offset;
 NativeDataArray<uint8_t> presentation_length;
 NativeDataArray<uint8_t> piece_bytes;
 NativeDataArray<uint8_t> paid_bonus_tiles;
 NativeDataArray<uint8_t> fixed_modes;
 NativeDataArray<uint8_t> fixed_submode_bytes;
 NativeDataArray<uint8_t> fixed_bosses;
 NativeDataArray<uint8_t> fixed_stages;
 NativeDataArray<uint8_t> fixed_phase_bytes;
 NativeDataArray<uint8_t> fixed_old_ppu;
 NativeDataArray<uint8_t> fixed_color_ppu;
 NativeDataArray<uint8_t> fixed_old_map;
 NativeDataArray<uint8_t> fixed_color_map;
 NativeDataArray<uint8_t> fixed_attributes;
 NativeDataArray<uint8_t> fixed_bg_palettes;
 NativeDataArray<uint8_t> fixed_obj_palettes;
 NativeDataArray<uint16_t> fixed_original_tiles;
 NativeDataArray<uint16_t> fixed_color_tiles;
 NativeDataArray<uint16_t> fixed_variant_offsets;
 NativeDataArray<uint16_t> fixed_variant_records;
 NativeDataArray<uint8_t> world_old_map;
 NativeDataArray<uint8_t> world_color_map;
 NativeDataArray<uint8_t> world_attributes;
 NativeDataArray<uint8_t> world_animation_original;
 NativeDataArray<uint8_t> world_animation_color;
 NativeDataArray<uint8_t> castle_flash_palette;
 NativeDataArray<uint8_t> boss_geometry_original;
 NativeDataArray<uint8_t> boss_geometry_color;
 NativeDataArray<uint8_t> boss_blocks_original;
 NativeDataArray<uint8_t> boss_blocks_color;
 NativeDataArray<uint8_t> world_object_attributes;
 NativeDataArray<uint8_t> castle_object_attributes;
 NativeDataArray<uint8_t> fixed_object_attributes;
 NativeDataArray<uint8_t> texture_patterns;
};
inline Tables tables;
inline auto& bg_attributes=tables.bg_attributes;
inline auto& bg_palettes=tables.bg_palettes;
inline auto& obj_palettes=tables.obj_palettes;
inline auto& block_tiles=tables.block_tiles;
inline auto& hud_attributes=tables.hud_attributes;
inline auto& geometry_rows=tables.geometry_rows;
inline auto& geometry_cells=tables.geometry_cells;
inline auto& original_tiles=tables.original_tiles;
inline auto& color_tiles=tables.color_tiles;
inline auto& fire_tiles=tables.fire_tiles;
inline auto& presentation_index=tables.presentation_index;
inline auto& bonus_presentation_index=tables.bonus_presentation_index;
inline auto& presentation_offset=tables.presentation_offset;
inline auto& presentation_length=tables.presentation_length;
inline auto& piece_bytes=tables.piece_bytes;
inline auto& paid_bonus_tiles=tables.paid_bonus_tiles;
inline auto& fixed_modes=tables.fixed_modes;
inline auto& fixed_submode_bytes=tables.fixed_submode_bytes;
inline auto& fixed_bosses=tables.fixed_bosses;
inline auto& fixed_stages=tables.fixed_stages;
inline auto& fixed_phase_bytes=tables.fixed_phase_bytes;
inline auto& fixed_old_ppu=tables.fixed_old_ppu;
inline auto& fixed_color_ppu=tables.fixed_color_ppu;
inline auto& fixed_old_map=tables.fixed_old_map;
inline auto& fixed_color_map=tables.fixed_color_map;
inline auto& fixed_attributes=tables.fixed_attributes;
inline auto& fixed_bg_palettes=tables.fixed_bg_palettes;
inline auto& fixed_obj_palettes=tables.fixed_obj_palettes;
inline auto& fixed_original_tiles=tables.fixed_original_tiles;
inline auto& fixed_color_tiles=tables.fixed_color_tiles;
inline auto& fixed_variant_offsets=tables.fixed_variant_offsets;
inline auto& fixed_variant_records=tables.fixed_variant_records;
inline auto& world_old_map=tables.world_old_map;
inline auto& world_color_map=tables.world_color_map;
inline auto& world_attributes=tables.world_attributes;
inline auto& world_animation_original=tables.world_animation_original;
inline auto& world_animation_color=tables.world_animation_color;
inline auto& castle_flash_palette=tables.castle_flash_palette;
inline auto& boss_geometry_original=tables.boss_geometry_original;
inline auto& boss_geometry_color=tables.boss_geometry_color;
inline auto& boss_blocks_original=tables.boss_blocks_original;
inline auto& boss_blocks_color=tables.boss_blocks_color;
inline auto& world_object_attributes=tables.world_object_attributes;
inline auto& castle_object_attributes=tables.castle_object_attributes;
inline auto& fixed_object_attributes=tables.fixed_object_attributes;
inline auto& texture_patterns=tables.texture_patterns;
inline constexpr std::string_view checksum="611be4b2ba4ded7e03626e279aea443aa38b7ecc51f3aa9d44ceff2adda22b5f";
inline void bind(const NativeData& data) {
 if(data.checksum()!=checksum)throw std::runtime_error("Native presentation content differs");
 Tables next{
  data.array<uint8_t>("bg_attributes",8192),
  data.array<uint8_t>("bg_palettes",2048),
  data.array<uint8_t>("obj_palettes",2048),
  data.array<uint8_t>("block_tiles",16384),
  data.array<uint8_t>("hud_attributes",1024),
  data.array<uint16_t>("geometry_rows",3072),
  data.array<uint8_t>("geometry_cells",476160),
  data.array<uint16_t>("original_tiles",24576),
  data.array<uint16_t>("color_tiles",49152),
  data.array<uint16_t>("fire_tiles",64),
  data.array<uint16_t>("presentation_index",2048),
  data.array<uint16_t>("bonus_presentation_index",49),
  data.array<uint16_t>("presentation_offset",751),
  data.array<uint8_t>("presentation_length",751),
  data.array<uint8_t>("piece_bytes",22620),
  data.array<uint8_t>("paid_bonus_tiles",912),
  data.array<uint8_t>("fixed_modes",39),
  data.array<uint8_t>("fixed_submode_bytes",39),
  data.array<uint8_t>("fixed_bosses",39),
  data.array<uint8_t>("fixed_stages",39),
  data.array<uint8_t>("fixed_phase_bytes",39),
  data.array<uint8_t>("fixed_old_ppu",624),
  data.array<uint8_t>("fixed_color_ppu",624),
  data.array<uint8_t>("fixed_old_map",79872),
  data.array<uint8_t>("fixed_color_map",79872),
  data.array<uint8_t>("fixed_attributes",79872),
  data.array<uint8_t>("fixed_bg_palettes",2496),
  data.array<uint8_t>("fixed_obj_palettes",2496),
  data.array<uint16_t>("fixed_original_tiles",14976),
  data.array<uint16_t>("fixed_color_tiles",29952),
  data.array<uint16_t>("fixed_variant_offsets",40),
  data.array<uint16_t>("fixed_variant_records",96),
  data.array<uint8_t>("world_old_map",4096),
  data.array<uint8_t>("world_color_map",4096),
  data.array<uint8_t>("world_attributes",256),
  data.array<uint8_t>("world_animation_original",128),
  data.array<uint8_t>("world_animation_color",128),
  data.array<uint8_t>("castle_flash_palette",64),
  data.array<uint8_t>("boss_geometry_original",12288),
  data.array<uint8_t>("boss_geometry_color",12288),
  data.array<uint8_t>("boss_blocks_original",3584),
  data.array<uint8_t>("boss_blocks_color",3584),
  data.array<uint8_t>("world_object_attributes",256),
  data.array<uint8_t>("castle_object_attributes",1024),
  data.array<uint8_t>("fixed_object_attributes",9984),
  data.array<uint8_t>("texture_patterns",171360),
 };
 tables=next;
}
}
