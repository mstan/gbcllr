#pragma once
#include "sml2_runtime_data.hpp"
#include <algorithm>
#include <cstdint>
#include <string_view>

namespace gbcllr::sml2_color {
using namespace sml2_color_data;
inline bool available=false;
inline const bool& fire_available=available;
inline const bool& paid_bonus_available=available;
inline const bool& world_animation_available=available;
inline const bool& castle_flash_available=available;
inline const bool& castle_objects_available=available;
inline const bool& ending_extra_available=available;
inline constexpr unsigned stage_count=32,fixed_count=39,bonus_frame_count=49;
inline constexpr std::string_view source_identity="1dd604a91b9ee99ef381cc795da3ae28c72d04ba9de78b355df829e56ce49c46";
inline constexpr std::string_view data_identity=sml2_color_data::checksum;
struct SignedArray {
 const NativeDataArray<uint8_t>& bytes;
 int8_t operator[](size_t i)const{return int8_t(bytes[i]);}
};
inline SignedArray fixed_submodes{fixed_submode_bytes},fixed_phases{fixed_phase_bytes};
struct Piece {int8_t y,x;uint8_t tile,attr;};
struct PieceArray {
 Piece operator[](size_t i)const{return {int8_t(piece_bytes[i*4]),int8_t(piece_bytes[i*4+1]),piece_bytes[i*4+2],piece_bytes[i*4+3]};}
};
inline PieceArray pieces;
inline void bind(const NativeData& data){sml2_color_data::bind(data);available=true;}
inline const uint8_t* fixed_original(unsigned scene,unsigned address){return available&&scene<fixed_count&&address<0x1800?texture_patterns+fixed_original_tiles[scene*384+address/16]*16:nullptr;}
inline const uint8_t* fixed_texture(unsigned scene,unsigned bank,unsigned address){return available&&scene<fixed_count&&bank<2&&address<0x1800?texture_patterns+fixed_color_tiles[(scene*2+bank)*384+address/16]*16:nullptr;}
inline const uint8_t* fire_texture(unsigned bank,unsigned address){return available&&bank==0&&address<0x400?texture_patterns+fire_tiles[address/16]*16:nullptr;}
inline int block_tile(unsigned stage,unsigned power,unsigned cell,unsigned live,unsigned part){
 if(!available||stage>=stage_count||power>1||cell>=12288||part>=4)return -1;
 unsigned a=geometry_rows[(stage*2+power)*48+cell/256]*512,col=cell&255;
 if(geometry_cells[a+col]!=live)return -1;
 unsigned dx=geometry_cells[a+256+col];return dx<128?block_tiles[stage*512+dx*4+part]:-1;
}
inline int boss_index(unsigned stage){constexpr unsigned stages[]={5,13,9,19,23,16,24};auto p=std::find(std::begin(stages),std::end(stages),stage);return p==std::end(stages)?-1:int(p-std::begin(stages));}
inline int boss_block_tile(unsigned stage,unsigned cell,unsigned live,unsigned part){
 int boss=boss_index(stage);if(!available||boss<0||cell>=12288||part>=4||boss_geometry_original[cell]!=live)return -1;
 unsigned dx=boss_geometry_color[cell];return dx<128?boss_blocks_color[unsigned(boss)*512+dx*4+part]:-1;
}
inline unsigned presentation(unsigned table,unsigned frame){return available&&table<8&&frame<256?presentation_index[table*256+frame]:0;}
inline const uint8_t* texture(unsigned stage,unsigned power,unsigned bank,unsigned address){return available&&stage<stage_count&&power<2&&bank<2&&address<0x1800?texture_patterns+color_tiles[((stage*2+power)*2+bank)*384+address/16]*16:nullptr;}
inline const uint8_t* original(unsigned stage,unsigned power,unsigned address){return available&&stage<stage_count&&power<2&&address<0x1800?texture_patterns+original_tiles[(stage*2+power)*384+address/16]*16:nullptr;}
}
