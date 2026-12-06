#pragma once
#include "native_data.hpp"
namespace gbcllr::mm5_dx {
struct Tables {
 NativeDataArray<uint8_t> fade_banks;
 NativeDataArray<uint8_t> bg_attributes;
 NativeDataArray<uint16_t> scene_layouts;
 NativeDataArray<uint16_t> selector_stage_palettes;
 NativeDataArray<uint8_t> selector_resources;
 NativeDataArray<uint8_t> selector_face_lows;
 NativeDataArray<uint8_t> selector_window_attributes;
 NativeDataArray<uint16_t> absorption_flash_palettes;
 NativeDataArray<uint16_t> absorption_restore_palette;
 NativeDataArray<uint8_t> ending_window_attributes;
 NativeDataArray<uint16_t> actor_layouts;
 NativeDataArray<uint8_t> body_counts;
 NativeDataArray<uint8_t> body_pieces;
 NativeDataArray<uint8_t> hero_tiles;
 NativeDataArray<uint8_t> menu_glyphs;
 NativeDataArray<uint8_t> menu_icons;
 NativeDataArray<uint8_t> hud_tiles;
 NativeDataArray<uint8_t> hud_digit_original;
 NativeDataArray<uint8_t> hud_digits;
 NativeDataArray<uint8_t> shared_tiles;
 NativeDataArray<uint8_t> menu_item_tiles;
 NativeDataArray<uint8_t> menu_attributes;
 NativeDataArray<uint8_t> menu_normal_attributes;
 NativeDataArray<uint8_t> menu_selected_attributes;
 NativeDataArray<uint16_t> menu_cells;
 NativeDataArray<uint16_t> fixed_tiles;
 NativeDataArray<uint8_t> fixed_original;
 NativeDataArray<uint8_t> fixed_authored;
 NativeDataArray<uint16_t> fixed_map_original;
 NativeDataArray<uint16_t> fixed_map_authored;
 NativeDataArray<uint8_t> credits_objects;
 NativeDataArray<uint8_t> credits_cast_original_counts;
 NativeDataArray<uint8_t> credits_cast_counts;
 NativeDataArray<uint8_t> credits_cast_original;
 NativeDataArray<uint8_t> credits_cast_objects;
 NativeDataArray<uint16_t> credits_cast_palettes;
 NativeDataArray<uint8_t> title_obj_tiles;
 NativeDataArray<uint8_t> title_objects;
 NativeDataArray<uint16_t> stage_tiles;
 NativeDataArray<uint16_t> stage_authored_tiles;
 NativeDataArray<uint8_t> tile_original;
 NativeDataArray<uint8_t> tile_authored;
 NativeDataArray<uint32_t> metatile_keys;
 NativeDataArray<uint32_t> metatile_offsets;
 NativeDataArray<uint16_t> metatile_counts;
 NativeDataArray<uint8_t> metatile_data;
 NativeDataArray<uint64_t> room_keys;
 NativeDataArray<uint32_t> room_offsets;
 NativeDataArray<uint8_t> room_columns;
 NativeDataArray<uint8_t> room_rows;
 NativeDataArray<uint8_t> room_original;
 NativeDataArray<uint8_t> room_authored;
 NativeDataArray<uint32_t> list_keys;
 NativeDataArray<uint32_t> list_offsets;
 NativeDataArray<uint8_t> list_counts;
 NativeDataArray<uint8_t> list_data;
 NativeDataArray<uint8_t> resource_counts;
 NativeDataArray<uint32_t> resource_offsets;
 NativeDataArray<uint8_t> resource_pixels;
 NativeDataArray<uint16_t> palette_words;
};
inline Tables tables;
inline auto& fade_banks=tables.fade_banks;
inline auto& bg_attributes=tables.bg_attributes;
inline auto& scene_layouts=tables.scene_layouts;
inline auto& selector_stage_palettes=tables.selector_stage_palettes;
inline auto& selector_resources=tables.selector_resources;
inline auto& selector_face_lows=tables.selector_face_lows;
inline auto& selector_window_attributes=tables.selector_window_attributes;
inline auto& absorption_flash_palettes=tables.absorption_flash_palettes;
inline auto& absorption_restore_palette=tables.absorption_restore_palette;
inline auto& ending_window_attributes=tables.ending_window_attributes;
inline auto& actor_layouts=tables.actor_layouts;
inline auto& body_counts=tables.body_counts;
inline auto& body_pieces=tables.body_pieces;
inline auto& hero_tiles=tables.hero_tiles;
inline auto& menu_glyphs=tables.menu_glyphs;
inline auto& menu_icons=tables.menu_icons;
inline auto& hud_tiles=tables.hud_tiles;
inline auto& hud_digit_original=tables.hud_digit_original;
inline auto& hud_digits=tables.hud_digits;
inline auto& shared_tiles=tables.shared_tiles;
inline auto& menu_item_tiles=tables.menu_item_tiles;
inline auto& menu_attributes=tables.menu_attributes;
inline auto& menu_normal_attributes=tables.menu_normal_attributes;
inline auto& menu_selected_attributes=tables.menu_selected_attributes;
inline auto& menu_cells=tables.menu_cells;
inline auto& fixed_tiles=tables.fixed_tiles;
inline auto& fixed_original=tables.fixed_original;
inline auto& fixed_authored=tables.fixed_authored;
inline auto& fixed_map_original=tables.fixed_map_original;
inline auto& fixed_map_authored=tables.fixed_map_authored;
inline auto& credits_objects=tables.credits_objects;
inline auto& credits_cast_original_counts=tables.credits_cast_original_counts;
inline auto& credits_cast_counts=tables.credits_cast_counts;
inline auto& credits_cast_original=tables.credits_cast_original;
inline auto& credits_cast_objects=tables.credits_cast_objects;
inline auto& credits_cast_palettes=tables.credits_cast_palettes;
inline auto& title_obj_tiles=tables.title_obj_tiles;
inline auto& title_objects=tables.title_objects;
inline auto& stage_tiles=tables.stage_tiles;
inline auto& stage_authored_tiles=tables.stage_authored_tiles;
inline auto& tile_original=tables.tile_original;
inline auto& tile_authored=tables.tile_authored;
inline auto& metatile_keys=tables.metatile_keys;
inline auto& metatile_offsets=tables.metatile_offsets;
inline auto& metatile_counts=tables.metatile_counts;
inline auto& metatile_data=tables.metatile_data;
inline auto& room_keys=tables.room_keys;
inline auto& room_offsets=tables.room_offsets;
inline auto& room_columns=tables.room_columns;
inline auto& room_rows=tables.room_rows;
inline auto& room_original=tables.room_original;
inline auto& room_authored=tables.room_authored;
inline auto& list_keys=tables.list_keys;
inline auto& list_offsets=tables.list_offsets;
inline auto& list_counts=tables.list_counts;
inline auto& list_data=tables.list_data;
inline auto& resource_counts=tables.resource_counts;
inline auto& resource_offsets=tables.resource_offsets;
inline auto& resource_pixels=tables.resource_pixels;
inline auto& palette_words=tables.palette_words;
inline constexpr std::string_view checksum="a1ff622d08b6120fb79704a4295aff6932f305cea02efafd68f046515236f926";
inline void bind(const NativeData& data) {
 if(data.checksum()!=checksum)throw std::runtime_error("Native presentation content differs");
 Tables next{
  data.array<uint8_t>("fade_banks",256),
  data.array<uint8_t>("bg_attributes",15360),
  data.array<uint16_t>("scene_layouts",816),
  data.array<uint16_t>("selector_stage_palettes",22),
  data.array<uint8_t>("selector_resources",10),
  data.array<uint8_t>("selector_face_lows",9),
  data.array<uint8_t>("selector_window_attributes",216),
  data.array<uint16_t>("absorption_flash_palettes",9),
  data.array<uint16_t>("absorption_restore_palette",1),
  data.array<uint8_t>("ending_window_attributes",108),
  data.array<uint16_t>("actor_layouts",2320),
  data.array<uint8_t>("body_counts",47),
  data.array<uint8_t>("body_pieces",1880),
  data.array<uint8_t>("hero_tiles",1696),
  data.array<uint8_t>("menu_glyphs",496),
  data.array<uint8_t>("menu_icons",896),
  data.array<uint8_t>("hud_tiles",192),
  data.array<uint8_t>("hud_digit_original",192),
  data.array<uint8_t>("hud_digits",192),
  data.array<uint8_t>("shared_tiles",6144),
  data.array<uint8_t>("menu_item_tiles",56),
  data.array<uint8_t>("menu_attributes",360),
  data.array<uint8_t>("menu_normal_attributes",14),
  data.array<uint8_t>("menu_selected_attributes",14),
  data.array<uint16_t>("menu_cells",14),
  data.array<uint16_t>("fixed_tiles",19584),
  data.array<uint8_t>("fixed_original",18704),
  data.array<uint8_t>("fixed_authored",18704),
  data.array<uint16_t>("fixed_map_original",18360),
  data.array<uint16_t>("fixed_map_authored",18360),
  data.array<uint8_t>("credits_objects",32),
  data.array<uint8_t>("credits_cast_original_counts",10),
  data.array<uint8_t>("credits_cast_counts",10),
  data.array<uint8_t>("credits_cast_original",1200),
  data.array<uint8_t>("credits_cast_objects",1200),
  data.array<uint16_t>("credits_cast_palettes",30),
  data.array<uint8_t>("title_obj_tiles",160),
  data.array<uint8_t>("title_objects",44),
  data.array<uint16_t>("stage_tiles",4096),
  data.array<uint16_t>("stage_authored_tiles",4096),
  data.array<uint8_t>("tile_original",21696),
  data.array<uint8_t>("tile_authored",21696),
  data.array<uint32_t>("metatile_keys",23),
  data.array<uint32_t>("metatile_offsets",23),
  data.array<uint16_t>("metatile_counts",23),
  data.array<uint8_t>("metatile_data",6956),
  data.array<uint64_t>("room_keys",234),
  data.array<uint32_t>("room_offsets",234),
  data.array<uint8_t>("room_columns",234),
  data.array<uint8_t>("room_rows",234),
  data.array<uint8_t>("room_original",31260),
  data.array<uint8_t>("room_authored",31260),
  data.array<uint32_t>("list_keys",638),
  data.array<uint32_t>("list_offsets",638),
  data.array<uint8_t>("list_counts",638),
  data.array<uint8_t>("list_data",20376),
  data.array<uint8_t>("resource_counts",146),
  data.array<uint32_t>("resource_offsets",146),
  data.array<uint8_t>("resource_pixels",61632),
  data.array<uint16_t>("palette_words",49152),
 };
 tables=next;
}
}
