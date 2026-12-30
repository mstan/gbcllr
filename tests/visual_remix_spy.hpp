// A recording remix core for the Visual Remix tests. Include from exactly one
// source file of a test that links recomp-remix-api::headers and no core.
#pragma once
#include "recomp_remix_api.h"
#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>

struct SpriteRecord {RrmxSprite2D sprite;std::vector<uint32_t> pixels;};
struct LayerRecord {RrmxLayer2D layer;std::vector<uint32_t> pixels;};
struct Core {
    RrmxStatus create_status=RRMX_STATUS_OK;
    unsigned created=0,destroyed=0,frames=0,sprite_calls=0,layer_calls=0;
    bool sprites_null=false,layers_null=false;
    std::vector<SpriteRecord> sprites;
    std::vector<LayerRecord> layers;
    bool lose_device=false,lost=false,scribble=false,upscale=false,refuse=false;
    uint32_t fill=0; // With upscale: a solid output color instead of the doubled frame.
    std::vector<uint32_t> output;int output_width=0,output_height=0;
    std::string package_root,game_id,engine,platform;uint32_t mode=0;
} core;
struct RrmxContext {int unused;};
static RrmxContext the_context;

extern "C" {
uint32_t rrmx_api_version(void){return RECOMP_REMIX_API_VERSION;}
void rrmx_api_get_build_info(RrmxBuildInfo* out){*out={};out->api_version=RECOMP_REMIX_API_VERSION;out->core_present=true;out->platform_supported=true;out->core_version="spy";out->version_tag="spy-core";out->default_backend="spy";}
bool rrmx_api_core_present(void){return true;}
bool rrmx_api_platform_supported(char*,size_t){return true;}
RrmxStatus rrmx_api_create(const RrmxCreateDesc* desc,RrmxContext** out,char* error,size_t capacity) {
    core.package_root=desc->package_root;core.game_id=desc->game_id;core.engine=desc->engine;core.platform=desc->platform;core.mode=desc->mode;
    if(core.create_status!=RRMX_STATUS_OK){*out=nullptr;std::snprintf(error,capacity,"spy refused the package");return core.create_status;}
    ++core.created;core.lost=false;*out=&the_context;return RRMX_STATUS_OK;
}
void rrmx_api_destroy(RrmxContext*){++core.destroyed;}
void rrmx_api_submit_layers_2d(RrmxContext*,const RrmxLayer2D* layers,size_t count) {
    ++core.layer_calls;core.layers_null=!layers&&!count;core.layers.clear();
    for(size_t i=0;i<count;++i)core.layers.push_back({layers[i],{layers[i].pixels_argb,layers[i].pixels_argb+size_t(layers[i].width)*layers[i].height}});
}
void rrmx_api_submit_sprites_2d(RrmxContext*,const RrmxSprite2D* sprites,size_t count) {
    ++core.sprite_calls;core.sprites_null=!sprites&&!count;core.sprites.clear();
    for(size_t i=0;i<count;++i)core.sprites.push_back({sprites[i],{sprites[i].pixels_argb,sprites[i].pixels_argb+size_t(sprites[i].w)*sprites[i].h}});
}
void rrmx_api_submit_frame_3d(RrmxContext*,const RrmxFrame3D*){throw std::logic_error("3D submission in a 2D adapter");}
bool rrmx_api_on_frame_argb(RrmxContext*,uint32_t* pixels,size_t stride,int width,int height) {
    ++core.frames;core.output.clear();
    if(core.lose_device){core.lost=true;return false;}
    if(core.refuse)return false;
    if(core.scribble)for(int i=0;i<width*height;++i)pixels[i]^=0x00ffffffu;
    if(core.upscale) {
        core.output_width=width*2;core.output_height=height*2;core.output.resize(size_t(width)*height*4);
        for(int y=0;y<height*2;++y)for(int x=0;x<width*2;++x)core.output[size_t(y)*width*2+x]=core.fill?core.fill:pixels[size_t(y/2)*stride+x/2];
    }
    return core.scribble||core.upscale;
}
bool rrmx_api_get_output_frame_argb(const RrmxContext*,const uint32_t** pixels,int* width,int* height,int* scale) {
    if(core.output.empty())return false;
    *pixels=core.output.data();*width=core.output_width;*height=core.output_height;if(scale)*scale=2;return true;
}
bool rrmx_api_has_active_overrides(const RrmxContext*){return true;}
const char* rrmx_api_active_backend_name(const RrmxContext*){return core.lost?"none":"spy";}
const char* rrmx_api_status_message(RrmxStatus){return "spy status";}
}
