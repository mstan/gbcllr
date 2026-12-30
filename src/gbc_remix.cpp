// Optional Visual Remix presentation adapter. See gbc_remix.hpp.
//
// Rules kept here:
//   - No dlopen / LoadLibrary, no plugin search path, no environment variable.
//   - Presentation only. The machine is read through Machine::video_state();
//     nothing here writes guest memory, advances a device or is serialized.
//   - The picture's parts are listed only when they can be shown to be right:
//     the adapter redraws every line from the read-only video state with the
//     renderer's whole-line rules and lists a sprite only where that redraw
//     equals the finished picture. Layers need the whole frame to match.
#include "gbc_remix.hpp"
#include "recomp_remix_api.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <utility>
#include <vector>

static_assert(RECOMP_REMIX_API_VERSION_MAJOR==1u&&RECOMP_REMIX_API_VERSION_MINOR==0u,
    "gbc_remix.cpp requires recomp-remix-api v1.0.x");

namespace gbcllr::remix {
namespace {
constexpr unsigned screen_width=160,screen_height=144,screen_pixels=screen_width*screen_height;
constexpr unsigned object_count=40,line_objects=10;
constexpr uint8_t lcdc_bg=0x01,lcdc_objects=0x02,lcdc_tall=0x04,lcdc_bg_map=0x08,lcdc_tiles=0x10,
    lcdc_window=0x20,lcdc_window_map=0x40,lcdc_on=0x80;
constexpr uint8_t layer_background=0,layer_window=1,layer_objects=4;

struct Sprite {
    uint16_t tile=0;
    uint8_t palette=0,priority=0,height=8;
    int16_t x=0,y=0;
    bool hflip=false,vflip=false;
    uint64_t hash=0;
    size_t pixels=0; // First of 8*height oriented pixels in Scene::sprite_pixels.
};

uint32_t opaque(uint32_t color){return 0xff000000u|color;}

// Two bit planes of one tile row; `column` 0 is the leftmost pixel.
unsigned tile_pixel(const uint8_t* row,unsigned column) {
    return unsigned((row[0]>>(7-column))&1u)|unsigned(((row[1]>>(7-column))&1u)<<1);
}

// One line redrawn the way the renderer's whole-line raster does it.
struct Line {
    const VideoState* state=nullptr;
    std::array<uint32_t,screen_width> background,window,objects,shown;
    std::array<uint8_t,line_objects> kept; // OAM indexes the line limit kept.
    unsigned kept_count=0,matching=0;
};

bool usable(const VideoState& v) {
    return (v.lcdc&lcdc_on)&&v.oam.size()>=object_count*4&&v.background_colors.size()>=32&&v.object_colors.size()>=32&&
        v.vram.size()>=(v.color_hardware?0x4000u:0x2000u);
}

void draw_line(Line& out,const VideoState& v,unsigned line,std::span<const uint32_t> picture) {
    const bool banked=v.color_hardware;
    const uint8_t* vram=v.vram.data();const uint8_t* oam=v.oam.data();
    const unsigned height=v.lcdc&lcdc_tall?16:8;
    // Without color mode, LCDC bit 0 turns the background and window off.
    const bool flat=!v.color_mode&&!(v.lcdc&lcdc_bg);
    const bool window_line=!flat&&(v.lcdc&lcdc_window)&&v.wx>=7&&v.wx<=166&&v.wy<screen_height&&line>=v.wy;
    out.state=&v;out.kept_count=out.matching=0;
    out.background.fill(0);out.window.fill(0);out.objects.fill(0);

    struct Dot {uint8_t color=0,palette=0,owner=0;bool behind=false;};
    std::array<Dot,screen_width+16> dots{};
    // Objects: the first ten in OAM order that cover this line, drawn in
    // increasing X then OAM order. A dot keeps the first object that claimed
    // it, or the lowest OAM index when the hardware orders by index.
    if(v.lcdc&lcdc_objects) {
        std::array<uint8_t,line_objects> chosen{};unsigned count=0;
        for(unsigned i=0;i<object_count&&count<line_objects;++i) {
            int top=int(oam[i*4])-16;
            if(top>int(line)||top+int(height)<=int(line))continue;
            chosen[count++]=uint8_t(i);
            // Kept by the line limit and at least partly on screen.
            if(oam[i*4+1]>0&&oam[i*4+1]<168)out.kept[out.kept_count++]=uint8_t(i);
        }
        for(unsigned a=1;a<count;++a)for(unsigned b=a;b&&oam[chosen[b]*4+1]<oam[chosen[b-1]*4+1];--b)
            std::swap(chosen[b],chosen[b-1]);
        for(unsigned n=0;n<count;++n) {
            const unsigned index=chosen[n];const uint8_t* entry=oam+index*4;
            const uint8_t flags=entry[3];
            if(entry[1]>=168)continue;
            unsigned row=(line-entry[0])&(height-1);
            if(flags&0x40)row^=height-1;
            size_t address=size_t(height==16?entry[2]&0xfe:entry[2])*16+row*2;
            if(v.color_mode&&(flags&8))address+=0x2000;
            if(address+1>=v.vram.size())continue;
            for(unsigned column=0;column<8;++column) {
                unsigned color=tile_pixel(vram+address,flags&0x20?7-column:column);
                auto& dot=dots[entry[1]+column];
                if(!color||(dot.color&&!(v.index_priority&&index<dot.owner)))continue;
                dot.color=uint8_t(color);dot.owner=uint8_t(index);dot.behind=(flags&0x80)!=0;
                dot.palette=v.color_mode?flags&7:(flags>>4)&1;
            }
        }
    }
    for(unsigned x=0;x<screen_width;++x) {
        unsigned color=0,attributes=0;uint32_t shown=opaque(v.background_colors[v.color_mode?0:(v.bgp&3)]);
        if(!flat) {
            auto tile_color=[&](unsigned map,unsigned px,unsigned py) {
                const size_t cell=map+(py/8)*32+px/8;
                attributes=banked?vram[0x2000+cell]:0;
                size_t address=v.lcdc&lcdc_tiles?size_t(vram[cell])*16:size_t(0x1000+int8_t(vram[cell])*16);
                if(attributes&8)address+=0x2000;
                address+=((py&7)^(attributes&0x40?7u:0u))*2;
                color=tile_pixel(vram+address,attributes&0x20?7-(px&7):px&7);
                unsigned shade=v.color_mode?color:(v.bgp>>(color*2))&3;
                return opaque(v.background_colors[shade+(attributes&7)*4]);
            };
            // The background alone, as if no window covered it.
            shown=out.background[x]=tile_color(v.lcdc&lcdc_bg_map?0x1c00:0x1800,(x+v.scx)&255,(line+v.scy)&255);
            if(window_line&&x+7>=v.wx)
                shown=out.window[x]=tile_color(v.lcdc&lcdc_window_map?0x1c00:0x1800,x+7-v.wx,line-v.wy);
        }
        const auto& dot=dots[x+8];
        if(dot.color) {
            unsigned shade=v.color_mode?dot.color:((dot.palette?v.obp1:v.obp0)>>(dot.color*2))&3;
            out.objects[x]=opaque(v.object_colors[shade+dot.palette*4]);
            if(flat||!color||!(dot.behind||(attributes&0x80))||!(v.lcdc&lcdc_bg))shown=out.objects[x];
        }
        out.shown[x]=shown;
        out.matching+=opaque(picture[size_t(line)*screen_width+x])==shown;
    }
}

// A sprite as one line saw it.
struct Seen {std::array<uint8_t,4> entry;uint8_t index;unsigned height,line;};

// Whether this sprite is in the state's OAM, in any slot.
bool lists(const VideoState& v,const Seen& s) {
    for(unsigned i=0;i<object_count;++i)if(std::equal(s.entry.begin(),s.entry.end(),v.oam.begin()+i*4))return true;
    return false;
}

// The 8 x height oriented pixels and the pixel-only unflipped hash.
struct Art {std::array<uint32_t,8*16> pixels{};uint64_t hash=0;bool any=false;};
bool sprite_art(Art& art,const VideoState& v,const Seen& seen) {
    const uint8_t flags=seen.entry[3];
    const unsigned tile=seen.height==16?seen.entry[2]&0xfe:seen.entry[2];
    const size_t address=size_t(tile)*16+(v.color_mode&&(flags&8)?0x2000u:0u);
    if(address+seen.height*2>v.vram.size())return false;
    const unsigned palette=v.color_mode?flags&7:(flags>>4)&1;
    art=Art{};
    // FNV-1a over the unflipped picture, per recomp_remix_api.h.
    uint64_t hash=14695981039346656037ull;
    hash=(hash^uint64_t(8))*1099511628211ull;
    hash=(hash^uint64_t(seen.height))*1099511628211ull;
    for(unsigned row=0;row<seen.height;++row)for(unsigned column=0;column<8;++column) {
        unsigned color=tile_pixel(v.vram.data()+address+row*2,column);
        hash=(hash^uint64_t(color+1u))*1099511628211ull;
        if(!color)continue;
        unsigned shade=v.color_mode?color:((palette?v.obp1:v.obp0)>>(color*2))&3;
        art.pixels[(flags&0x40?seen.height-1-row:row)*8+(flags&0x20?7-column:column)]=opaque(v.object_colors[shade+palette*4]);
        art.any=true;
    }
    art.hash=hash;return true;
}

// What one native picture is made of, redrawn from the video state.
struct Scene {
    bool sprites_valid=false,layers_valid=false;
    std::vector<Sprite> sprites;
    std::vector<uint32_t> sprite_pixels;
    std::vector<uint32_t> background,window,objects;
    std::vector<Line> lines;
    Line trial;
    std::vector<Seen> seen;
    int16_t scroll_x=0,scroll_y=0;
};

// Redraw every line from the state it was drawn with and list the sprites
// whose screen area the finished picture reproduces exactly. A line's state is
// one of: the end of that line, its start, or the machine as it is now. The one
// that gives the presented line is taken.
void describe(Scene& scene,const VideoState& now,std::span<const VideoState> kept,std::span<const uint32_t> picture) {
    scene.sprites.clear();scene.sprite_pixels.clear();
    scene.sprites_valid=scene.layers_valid=false;
    scene.background.assign(screen_pixels,0);scene.window.assign(screen_pixels,0);
    scene.objects.assign(screen_pixels,0);
    scene.lines.resize(screen_height);
    bool whole=true;
    for(unsigned y=0;y<screen_height;++y) {
        auto& line=scene.lines[y];line.state=nullptr;line.kept_count=0;
        const VideoState* states[]={y+1<kept.size()?&kept[y+1]:nullptr,y<kept.size()?&kept[y]:nullptr,&now};
        for(const auto* state:states) {
            if(!state||!usable(*state))continue;
            if(!line.state) {
                draw_line(line,*state,y,picture);
            } else {
                draw_line(scene.trial,*state,y,picture);
                if(scene.trial.matching>line.matching)line=scene.trial;
            }
            if(line.matching==screen_width)break;
        }
        if(!line.state)return;
        whole=whole&&line.matching==screen_width;
        const size_t at=size_t(y)*screen_width;
        std::copy(line.background.begin(),line.background.end(),scene.background.begin()+at);
        std::copy(line.window.begin(),line.window.end(),scene.window.begin()+at);
        std::copy(line.objects.begin(),line.objects.end(),scene.objects.begin()+at);
    }
    scene.scroll_x=scene.lines[0].state->scx;scene.scroll_y=scene.lines[0].state->scy;
    scene.layers_valid=whole;
    scene.sprites_valid=true;

    // Every sprite some line kept. One OAM slot can be used twice down the
    // screen, and games move sprites to other slots from picture to picture,
    // so a sprite is its entry and not its slot.
    std::vector<Seen>& seen=scene.seen;seen.clear();
    for(unsigned y=0;y<screen_height;++y) {
        const auto& line=scene.lines[y];
        for(unsigned n=0;n<line.kept_count;++n) {
            Seen s;s.index=line.kept[n];s.line=y;s.height=line.state->lcdc&lcdc_tall?16:8;
            std::copy_n(line.state->oam.begin()+s.index*4,4,s.entry.begin());
            bool known=false;
            for(const auto& other:seen)known=known||(other.height==s.height&&other.entry==s.entry);
            if(!known)seen.push_back(s);
        }
    }
    std::stable_sort(seen.begin(),seen.end(),[](const Seen& a,const Seen& b){return a.index<b.index;});
    for(const auto& s:seen) {
        if(scene.sprites.size()>=RECOMP_REMIX_MAX_SPRITES)break;
        const VideoState& v=*scene.lines[s.line].state;
        const int x=int(s.entry[1])-8,y=int(s.entry[0])-16;
        Art art,other;
        if(!sprite_art(art,v,s)||!art.any)continue;
        // The finished picture must show exactly this sprite's lines, and all of
        // them must have been drawn with the same entry, art and colors.
        bool exact=true;const VideoState* checked=&v;
        for(int row=std::max(y,0);row<std::min(y+int(s.height),int(screen_height))&&exact;++row) {
            const auto& line=scene.lines[size_t(row)];
            if(line.state!=checked) {
                exact=(line.state->lcdc&lcdc_tall?16u:8u)==s.height&&line.state->color_mode==v.color_mode&&
                    lists(*line.state,s)&&sprite_art(other,*line.state,s)&&other.pixels==art.pixels;
                checked=line.state;
            }
            for(int column=std::max(x,0);column<std::min(x+8,int(screen_width))&&exact;++column)
                exact=opaque(picture[size_t(row)*screen_width+unsigned(column)])==line.shown[size_t(column)];
        }
        if(!exact)continue;
        const uint8_t flags=s.entry[3];
        Sprite sprite;
        sprite.tile=uint16_t((s.height==16?s.entry[2]&0xfe:s.entry[2])|(v.color_mode&&(flags&8)?1:0)<<8);
        sprite.palette=uint8_t(v.color_mode?flags&7:(flags>>4)&1);
        // Hardware priority only: 1 is behind background colors 1 to 3.
        sprite.priority=flags&0x80?1:0;
        sprite.height=uint8_t(s.height);sprite.x=int16_t(x);sprite.y=int16_t(y);
        sprite.hflip=(flags&0x20)!=0;sprite.vflip=(flags&0x40)!=0;
        sprite.pixels=scene.sprite_pixels.size();sprite.hash=art.hash;
        scene.sprite_pixels.insert(scene.sprite_pixels.end(),art.pixels.begin(),art.pixels.begin()+8*s.height);
        scene.sprites.push_back(sprite);
    }
}
}

struct Remix::Impl {
    RrmxContext* context=nullptr;
    Scene scene;
    std::vector<uint32_t> frame;
    ~Impl() {
        // The context goes first: it may still borrow the buffers above.
        if(context)rrmx_api_destroy(context);
        context=nullptr;
    }
    void submit(std::span<const uint32_t> pixels,unsigned width,unsigned height,const VideoState* video,std::span<const VideoState> lines) {
        if(video&&width==screen_width&&height==screen_height)describe(scene,*video,lines,pixels);
        else scene.sprites_valid=scene.layers_valid=false;
        if(!scene.sprites_valid) {
            // No list is better than a stale one.
            rrmx_api_submit_sprites_2d(context,nullptr,0);
            rrmx_api_submit_layers_2d(context,nullptr,0);
            return;
        }
        std::array<RrmxSprite2D,RECOMP_REMIX_MAX_SPRITES> sprites{};size_t count=0;
        for(const auto& s:scene.sprites) {
            if(count==sprites.size())break;
            auto& out=sprites[count++];
            out.tile_id=s.tile;out.palette_id=s.palette;out.priority=s.priority;
            out.x=s.x;out.y=s.y;out.w=8;out.h=s.height;out.hflip=s.hflip;out.vflip=s.vflip;
            out.is_hud=false; // Never guessed; a package says what is a HUD.
            out.hash64=s.hash;out.pixels_argb=scene.sprite_pixels.data()+s.pixels;
        }
        rrmx_api_submit_sprites_2d(context,count?sprites.data():nullptr,count);
        if(!scene.layers_valid){rrmx_api_submit_layers_2d(context,nullptr,0);return;}
        // Depth from the hardware order only: background, window, objects.
        std::array<RrmxLayer2D,3> layers{};
        const std::vector<uint32_t>* planes[]={&scene.background,&scene.window,&scene.objects};
        constexpr uint8_t ids[]={layer_background,layer_window,layer_objects},depth[]={0,1,3};
        for(unsigned i=0;i<layers.size();++i) {
            auto& out=layers[i];out.layer_id=ids[i];out.z_plane=depth[i];
            if(!i){out.scroll_x=scene.scroll_x;out.scroll_y=scene.scroll_y;}
            out.width=int(screen_width);out.height=int(screen_height);out.stride_pixels=screen_width;
            out.pixels_argb=planes[i]->data();out.tile_grid=nullptr;
        }
        rrmx_api_submit_layers_2d(context,layers.data(),layers.size());
    }
};

Remix::Remix(std::unique_ptr<Impl> impl):impl_(std::move(impl)){}
Remix::~Remix()=default;
bool Remix::active() const noexcept{return impl_->context!=nullptr;}

std::unique_ptr<Remix> Remix::create(const std::filesystem::path& package_root,
    std::string_view game_id,std::string_view display_name,std::string* error) {
    if(error)error->clear();
    auto text=package_root.u8string();
    const std::string root(text.begin(),text.end()),game(game_id),name(display_name);
    RrmxCreateDesc desc{};
    desc.api_version=RECOMP_REMIX_API_VERSION;desc.mode=RECOMP_REMIX_MODE_2D;
    desc.preferred_backend=RRMX_BACKEND_AUTO;desc.engine="gbcllr";desc.platform="gbc";
    desc.game_id=game.c_str();desc.display_name=name.c_str();
    desc.package_root=root.c_str();desc.entry_file="remix.json";
    char local[256]={0};RrmxContext* context=nullptr;
    const RrmxStatus status=root.empty()?RRMX_STATUS_INVALID_ARGUMENT:rrmx_api_create(&desc,&context,local,sizeof local);
    if(status!=RRMX_STATUS_OK||!context) {
        if(context)rrmx_api_destroy(context);
        const char* message=local[0]?local:rrmx_api_status_message(status==RRMX_STATUS_OK?RRMX_STATUS_INVALID_ARGUMENT:status);
        if(error)*error=message?message:"Visual Remix is unavailable.";
        // Reached only with a remix package enabled.
        if(status==RRMX_STATUS_PLATFORM_UNSUPPORTED||status==RRMX_STATUS_CORE_ABSENT)
            std::fprintf(stderr,"[gbc_remix] %s Running normally.\n",message?message:"");
        else std::fprintf(stderr,"[gbc_remix] package disabled: %s\n",message?message:"");
        return nullptr;
    }
    auto impl=std::make_unique<Impl>();impl->context=context;
    return std::unique_ptr<Remix>(new Remix(std::move(impl)));
}

Output Remix::present(std::span<const uint32_t> pixels,unsigned width,unsigned height,const VideoState* video,std::span<const VideoState> lines) {
    auto& m=*impl_;
    if(!m.context||!width||!height||width>unsigned(RECOMP_REMIX_MAX_OUTPUT_DIM)||
       height>unsigned(RECOMP_REMIX_MAX_OUTPUT_DIM)||pixels.size()!=size_t(width)*height)return {};
    m.submit(pixels,width,height,video,lines);
    // The core may change the base frame in place; it gets a private copy.
    m.frame.assign(pixels.begin(),pixels.end());
    if(!rrmx_api_on_frame_argb(m.context,m.frame.data(),width,int(width),int(height))) {
        if(!std::strcmp(rrmx_api_active_backend_name(m.context),"none")) {
            rrmx_api_destroy(m.context);m.context=nullptr;
            std::fprintf(stderr,"[gbc_remix] Visual Remix disabled after GPU device loss. Running normally.\n");
        }
        return {};
    }
    const uint32_t* out=nullptr;int w=0,h=0;
    if(!rrmx_api_get_output_frame_argb(m.context,&out,&w,&h,nullptr)||!out||w<=0||h<=0||
       w>RECOMP_REMIX_MAX_OUTPUT_DIM||h>RECOMP_REMIX_MAX_OUTPUT_DIM)
        return {{m.frame.data(),m.frame.size()},width,height};
    return {{out,size_t(w)*size_t(h)},unsigned(w),unsigned(h)};
}

const char* format_build_version(const char* base,char* out,std::size_t capacity) {
    RrmxBuildInfo info{};
    rrmx_api_get_build_info(&info);
    if(!info.core_present||!info.version_tag||!info.version_tag[0]||!out||!capacity)return base;
    std::snprintf(out,capacity,"%s+%s",base&&*base?base:"dev",info.version_tag);
    return out;
}
}
