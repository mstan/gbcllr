#pragma once
#include "native_data.hpp"
namespace gbcllr::yellow_species_tables {
struct Tables {
 NativeDataArray<uint8_t> species;
 NativeDataArray<uint8_t> headers;
 NativeDataArray<uint8_t> names;
 NativeDataArray<uint8_t> front_expected;
 NativeDataArray<uint8_t> back_expected;
 NativeDataArray<uint8_t> sprite_bytes;
 NativeDataArray<uint8_t> dex_bytes;
 NativeDataArray<uint8_t> evolution_bytes;
 NativeDataArray<uint8_t> cry;
 NativeDataArray<uint8_t> icons;
 NativeDataArray<uint8_t> wild_encounters;
 NativeDataArray<uint32_t> pictures;
 NativeDataArray<uint32_t> dex_ranges;
 NativeDataArray<uint32_t> evo_ranges;
 NativeDataArray<uint8_t> hook_guards;
};
inline Tables tables;
inline auto& species=tables.species;
inline auto& headers=tables.headers;
inline auto& names=tables.names;
inline auto& front_expected=tables.front_expected;
inline auto& back_expected=tables.back_expected;
inline auto& sprite_bytes=tables.sprite_bytes;
inline auto& dex_bytes=tables.dex_bytes;
inline auto& evolution_bytes=tables.evolution_bytes;
inline auto& cry=tables.cry;
inline auto& icons=tables.icons;
inline auto& wild_encounters=tables.wild_encounters;
inline auto& pictures=tables.pictures;
inline auto& dex_ranges=tables.dex_ranges;
inline auto& evo_ranges=tables.evo_ranges;
inline auto& hook_guards=tables.hook_guards;
inline constexpr std::string_view checksum="e53ace9ba13dd3cbab3608181e7241f1ab091af36f9a8f42b248445caa2ddf79";
inline void bind(const NativeData& data) {
 if(data.checksum()!=checksum)throw std::runtime_error("Native presentation content differs");
 Tables next{
  data.array<uint8_t>("species",100),
  data.array<uint8_t>("headers",2800),
  data.array<uint8_t>("names",1100),
  data.array<uint8_t>("front_expected",78400),
  data.array<uint8_t>("back_expected",78400),
  data.array<uint8_t>("sprite_bytes",63243),
  data.array<uint8_t>("dex_bytes",6514),
  data.array<uint8_t>("evolution_bytes",1237),
  data.array<uint8_t>("cry",300),
  data.array<uint8_t>("icons",100),
  data.array<uint8_t>("wild_encounters",10458),
  data.array<uint32_t>("pictures",400),
  data.array<uint32_t>("dex_ranges",200),
  data.array<uint32_t>("evo_ranges",200),
  data.array<uint8_t>("hook_guards",144),
 };
 tables=next;
}
}
