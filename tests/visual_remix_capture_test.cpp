// Visual Remix adapter against a real machine, with a recording core defined
// here. No cartridge is needed: the scenes are written into the authored
// contract image, and the color mode scene is a hand made video state.
#include "gbc_remix.hpp"
#include "native_contract_rom.hpp"
#include "visual_remix_spy.hpp"
#include <chrono>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace gbcllr;

namespace {
void check(bool ok,const std::string& message){if(!ok)throw std::runtime_error(message);}
std::filesystem::path log_path;
unsigned log_lines() {
    std::fflush(stderr);std::ifstream in(log_path);std::string line;unsigned count=0;
    while(std::getline(in,line))if(line.find("[gbc_remix]")!=std::string::npos)++count;
    return count;
}
bool log_has(const std::string& text) {
    std::fflush(stderr);std::ifstream in(log_path);std::string line;
    while(std::getline(in,line))if(line==text)return true;
    return false;
}

// Tile 1 is solid color 3. Tile 2 has no symmetry and uses colors 1 to 3.
// Tile 3 is a two-color checker. Tile 4 is solid color 1.
constexpr uint8_t art[8]={0x80,0xc0,0xe0,0x90,0x88,0x84,0x82,0xff};
unsigned art_color(unsigned row,unsigned column) {
    unsigned low=(art[row]>>(7-column))&1,high=((row<4?art[row]:uint8_t(art[row]>>1))>>(7-column))&1;
    return low|high<<1;
}
struct Object {uint8_t y,x,tile,flags;};
struct Fixture {
    std::vector<uint8_t> image;
    std::unique_ptr<Machine> machine;
    bool color;
    // `cgb` runs the same image on color hardware in its compatibility mode.
    explicit Fixture(bool cgb):image(native_contract_rom()),color(cgb) {
        Options options;options.model=color?Model::cgb:Model::dmg;
        machine=std::make_unique<Machine>(image,options);
        native_contract_entry(*machine,0x1c0); // An idle loop.
        machine->run_frame();
        poke(0xff40,0); // LCD off: video memory is writable.
        std::vector<uint8_t> tiles(16*5);
        for(unsigned i=0;i<16;++i)tiles[16+i]=0xff;
        for(unsigned row=0;row<8;++row){tiles[32+row*2]=art[row];tiles[33+row*2]=row<4?art[row]:uint8_t(art[row]>>1);}
        for(unsigned row=0;row<8;++row){tiles[48+row*2]=row&1?0x55:0xaa;tiles[49+row*2]=0;}
        for(unsigned row=0;row<8;++row){tiles[64+row*2]=0xff;tiles[65+row*2]=0;}
        machine->debug_write(0x8000,tiles);
        std::vector<uint8_t> map(0x800);
        for(unsigned i=0;i<0x400;++i)map[i]=(i%32+i/32)%5==0?3:0; // 9800: sparse checker tiles.
        for(unsigned i=0;i<0x400;++i)map[0x400+i]=4;               // 9c00: solid window.
        machine->debug_write(0x9800,map);
        std::vector<uint8_t> hidden(160);machine->debug_write(0xfe00,hidden);
        poke(0xff47,0xe4);poke(0xff48,0xe4);poke(0xff49,0x1b);poke(0xff42,0);poke(0xff43,0);poke(0xff4a,0);poke(0xff4b,0);
    }
    void poke(uint16_t address,uint8_t value){machine->debug_write(address,{&value,1});}
    void objects(const std::vector<Object>& list) {
        std::vector<uint8_t> oam(160);
        for(size_t i=0;i<list.size();++i){oam[i*4]=list[i].y;oam[i*4+1]=list[i].x;oam[i*4+2]=list[i].tile;oam[i*4+3]=list[i].flags;}
        poke(0xff40,0);machine->debug_write(0xfe00,oam);
    }
    void show(uint8_t lcdc){poke(0xff40,lcdc);for(unsigned i=0;i<4;++i)machine->run_frame();}
};

uint64_t pixel_hash(unsigned height,const std::vector<unsigned>& colors) {
    uint64_t hash=14695981039346656037ull;
    hash=(hash^8u)*1099511628211ull;hash=(hash^uint64_t(height))*1099511628211ull;
    for(auto color:colors)hash=(hash^uint64_t(color+1))*1099511628211ull;
    return hash;
}
const SpriteRecord* sprite_at(int x,int y) {
    for(const auto& record:core.sprites)if(record.sprite.x==x&&record.sprite.y==y)return &record;
    return nullptr;
}
// Every opaque sprite pixel is what the real picture shows there.
void sprite_matches_picture(const SpriteRecord& record,std::span<const uint32_t> picture,const char* what) {
    for(int row=0;row<record.sprite.h;++row)for(int column=0;column<8;++column) {
        int x=record.sprite.x+column,y=record.sprite.y+row;uint32_t pixel=record.pixels[size_t(row)*8+column];
        if(!pixel||x<0||y<0||x>=160||y>=144)continue;
        check(picture[size_t(y)*160+x]==pixel,std::string(what)+": sprite pixels differ from the real picture");
    }
}
// Background, then window, then objects reproduces the real picture.
void layers_rebuild_picture(std::span<const uint32_t> picture,const char* what) {
    check(core.layers.size()==3,std::string(what)+": expected three layers");
    check(core.layers[0].layer.layer_id==0&&core.layers[0].layer.z_plane==0&&core.layers[1].layer.layer_id==1&&core.layers[1].layer.z_plane==1&&
        core.layers[2].layer.layer_id==4&&core.layers[2].layer.z_plane==3,std::string(what)+": layer ids or depth");
    for(const auto& record:core.layers)check(record.layer.width==160&&record.layer.height==144&&record.layer.stride_pixels==160&&!record.layer.tile_grid,std::string(what)+": layer shape");
    for(size_t i=0;i<160*144;++i) {
        uint32_t pixel=core.layers[2].pixels[i]?core.layers[2].pixels[i]:core.layers[1].pixels[i]?core.layers[1].pixels[i]:core.layers[0].pixels[i];
        check(pixel==picture[i],std::string(what)+": layers do not rebuild the real picture at "+std::to_string(i));
    }
}
remix::Output present(remix::Remix& remix,Machine& machine) {
    auto video=machine.video_state();
    return remix.present(machine.pixels(),160,144,&video);
}

// Color mode: banked tiles, attributes and the eight color palettes. The
// state is made by hand and the expected picture is painted here with the
// plain hardware rules, so the adapter is checked against a second drawing.
struct ColorScene {
    std::vector<uint8_t> vram=std::vector<uint8_t>(0x4000),oam=std::vector<uint8_t>(160);
    std::vector<uint32_t> background=std::vector<uint32_t>(32),object=std::vector<uint32_t>(32);
    uint8_t lcdc=0x93,scx=5;
    ColorScene() {
        for(unsigned i=0;i<16;++i)vram[16+i]=0xff;
        for(unsigned row=0;row<8;++row) {
            vram[32+row*2]=art[row];vram[33+row*2]=row<4?art[row]:uint8_t(art[row]>>1);
            vram[0x2000+32+row*2]=uint8_t(~vram[32+row*2]);vram[0x2000+33+row*2]=uint8_t(~vram[33+row*2]);
            vram[48+row*2]=row&1?0x55:0xaa;
        }
        for(unsigned i=0;i<0x400;++i) {
            vram[0x1800+i]=(i%32+i/32)%5==0?3:i%9==0?2:0;
            vram[0x3800+i]=uint8_t((i%7)|(i%11==0?0x20:0)|(i%13==0?0x40:0)|(i%9==0?0x08:0)|(i%10==0?0x80:0));
        }
        for(unsigned i=0;i<32;++i){background[i]=0x00101010u+i*0x00030507u;object[i]=0x00f0e0d0u-i*0x00070503u;}
        const Object list[]={{56,28,2,0x03},{90,70,2,0x2d},{120,140,1,0x86},{40,90,3,0x41}};
        for(unsigned i=0;i<4;++i){oam[i*4]=list[i].y;oam[i*4+1]=list[i].x;oam[i*4+2]=list[i].tile;oam[i*4+3]=list[i].flags;}
    }
    VideoState state() const {
        VideoState v;v.vram=vram;v.oam=oam;v.background_colors=background;v.object_colors=object;
        v.lcdc=lcdc;v.scx=scx;v.color_hardware=v.color_mode=true;return v;
    }
    unsigned texel(unsigned tile,bool bank,unsigned row,unsigned column) const {
        const uint8_t* data=vram.data()+(bank?0x2000:0)+tile*16+row*2;
        return unsigned((data[0]>>(7-column))&1)|unsigned(((data[1]>>(7-column))&1)<<1);
    }
    std::vector<uint32_t> paint() const {
        std::vector<uint32_t> out(160*144);
        for(unsigned y=0;y<144;++y)for(unsigned x=0;x<160;++x) {
            unsigned px=(x+scx)&255,cell=(y/8)*32+px/8,attributes=vram[0x3800+cell];
            unsigned color=texel(vram[0x1800+cell],attributes&8,attributes&0x40?7-(y&7):y&7,attributes&0x20?7-(px&7):px&7);
            uint32_t pixel=0xff000000u|background[(attributes&7)*4+color];
            for(unsigned i=0;i<4;++i) { // The four objects never share a dot.
                int left=int(oam[i*4+1])-8,top=int(oam[i*4])-16;unsigned flags=oam[i*4+3];
                if(int(x)<left||int(x)>=left+8||int(y)<top||int(y)>=top+8)continue;
                unsigned row=unsigned(int(y)-top),column=unsigned(int(x)-left);
                unsigned dot=texel(oam[i*4+2],flags&8,flags&0x40?7-row:row,flags&0x20?7-column:column);
                if(!dot)continue;
                bool behind=(lcdc&1)&&color&&((flags&0x80)||(attributes&0x80));
                if(!behind)pixel=0xff000000u|object[(flags&7)*4+dot];
            }
            out[y*160+x]=pixel;
        }
        return out;
    }
};
void color_mode_scene(remix::Remix& remix,const std::vector<unsigned>& colors) {
    ColorScene scene;auto picture=scene.paint();auto video=scene.state();
    check(remix.present(picture,160,144,&video).pixels.empty(),"color frame replaced");
    check(core.sprites.size()==4,"color sprite count "+std::to_string(core.sprites.size()));
    auto first=sprite_at(20,40),banked=sprite_at(62,74),behind=sprite_at(132,104),other=sprite_at(82,24);
    check(first&&banked&&behind&&other,"color sprite positions");
    check(first->sprite.palette_id==3&&first->sprite.tile_id==2&&banked->sprite.palette_id==5&&banked->sprite.tile_id==0x102&&banked->sprite.hflip&&
        behind->sprite.priority==1&&behind->sprite.palette_id==6&&other->sprite.vflip&&other->sprite.palette_id==1&&other->sprite.priority==0,"color sprite description");
    check(first->sprite.hash64==pixel_hash(8,colors)&&banked->sprite.hash64!=first->sprite.hash64,"color sprite hash");
    for(unsigned row=0;row<8;++row)for(unsigned column=0;column<8;++column) {
        unsigned color=art_color(row,column),inverse=3-color;
        check(first->pixels[row*8+column]==(color?0xff000000u|scene.object[12+color]:0),"color sprite pixels");
        check(banked->pixels[row*8+7-column]==(inverse?0xff000000u|scene.object[20+inverse]:0),"banked sprite pixels");
    }
    // Some objects are behind the background here, so the planes are only counted.
    check(core.layers.size()==3&&core.layers[0].layer.scroll_x==5,"color layers");
    // With LCDC bit 0 clear in color mode, objects are always in front.
    scene.lcdc=0x92;picture=scene.paint();video=scene.state();
    remix.present(picture,160,144,&video);
    check(core.sprites.size()==4,"color master priority sprites");layers_rebuild_picture(picture,"color master priority");
    // One wrong dot under a sprite: that sprite and the layers are not listed.
    picture[size_t(41)*160+21]^=0x00010000u;
    remix.present(picture,160,144,&video);
    check(core.sprites.size()==3&&!sprite_at(20,40)&&sprite_at(62,74)&&core.layers.empty()&&core.layers_null,"a sprite the picture does not show was listed");
}

// A picture whose scroll, colors and sprites change on the way down, as games
// do with a status bar. The present-time state is already another picture.
void split_scene(remix::Remix& remix) {
    ColorScene top,bottom,later;
    top.scx=5;bottom.scx=77;later.scx=130;
    bottom.background[9]^=0x00333333u;
    // The first entry is used again below the split.
    bottom.oam[0]=110;bottom.oam[1]=40;
    for(auto& byte:later.oam)byte=0;
    top.lcdc=bottom.lcdc=0x92; // Objects always in front.
    const unsigned split=60;
    auto picture=top.paint();const auto low=bottom.paint();
    std::copy(low.begin()+split*160,low.end(),picture.begin()+split*160);
    std::vector<VideoState> lines;
    // Entry N is the start of line N. The game writes after line 59 began.
    for(unsigned line=0;line<=144;++line)lines.push_back(line<split?top.state():bottom.state());
    const auto now=later.state();
    remix.present(picture,160,144,&now);
    check(core.sprites.empty()&&core.layers.empty(),"a split picture was described from the present state");
    remix.present(picture,160,144,&now,lines);
    check(core.sprites.size()==5,"split sprite count "+std::to_string(core.sprites.size()));
    check(sprite_at(20,40)&&sprite_at(32,94)&&sprite_at(62,74)&&sprite_at(132,104)&&sprite_at(82,24),"split sprite positions");
    for(const auto& record:core.sprites)sprite_matches_picture(record,picture,"split");
    layers_rebuild_picture(picture,"split");
    check(core.layers[0].layer.scroll_x==5,"split scroll");
    // A sprite across the split whose entry differs on its two halves.
    top.oam[4]=uint8_t(split+16-4);top.oam[5]=70;bottom.oam[4]=top.oam[4];bottom.oam[5]=71;
    picture=top.paint();const auto moved=bottom.paint();
    std::copy(moved.begin()+split*160,moved.end(),picture.begin()+split*160);
    lines.clear();for(unsigned line=0;line<=144;++line)lines.push_back(line<split?top.state():bottom.state());
    remix.present(picture,160,144,&now,lines);
    check(core.sprites.size()==4&&!sprite_at(62,56)&&!sprite_at(63,56),"half a sprite was listed as a whole one");
    layers_rebuild_picture(picture,"torn sprite");
    // The same sprite in another slot on the two halves is one sprite.
    bottom.oam[5]=70;for(unsigned i=0;i<4;++i)std::swap(bottom.oam[4+i],bottom.oam[20+i]);
    picture=top.paint();{ColorScene plain=bottom;for(unsigned i=0;i<4;++i)std::swap(plain.oam[4+i],plain.oam[20+i]);const auto same=plain.paint();
        std::copy(same.begin()+split*160,same.end(),picture.begin()+split*160);}
    lines.clear();for(unsigned line=0;line<=144;++line)lines.push_back(line<split?top.state():bottom.state());
    remix.present(picture,160,144,&now,lines);
    check(core.sprites.size()==5&&sprite_at(62,56),"a sprite in another slot was dropped");
    // Lines not reached yet have no state; the present one is used.
    std::vector<VideoState> none(145);auto whole=later.paint();
    remix.present(whole,160,144,&now,none);
    check(core.sprites.empty()&&core.layers.size()==3,"empty line states");
}
}

int main(){try{
    log_path=std::filesystem::temp_directory_path()/("gbcllr-remix-capture-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".log");
    check(std::freopen(log_path.string().c_str(),"w",stderr)!=nullptr,"cannot capture the log");

    // A refused package fails closed with one line and no context.
    core.create_status=RRMX_STATUS_PACKAGE_INVALID;std::string error;
    check(!remix::Remix::create("some/package","game","Game",&error)&&error=="spy refused the package","refused package produced an adapter");
    check(core.created==0&&core.destroyed==0&&log_lines()==1&&log_has("[gbc_remix] package disabled: spy refused the package"),"refused package log");
    core.create_status=RRMX_STATUS_OK;

    Fixture dmg(false);
    auto remix=remix::Remix::create("some/package","the-game-id","The Game",&error);
    check(remix&&remix->active()&&error.empty()&&core.created==1,"adapter not created");
    check(core.mode==RECOMP_REMIX_MODE_2D&&core.engine=="gbcllr"&&core.platform=="gbc"&&core.game_id=="the-game-id"&&core.package_root=="some/package","create description");
    check(log_lines()==1,"creating an adapter logged");

    // Plain sprites: normal, both flips with the other palette, off screen.
    dmg.objects({{56,28,2,0x00},{80,100,2,0x70},{0,0,2,0},{56,60,0,0}});
    dmg.show(0x93);
    const auto before=dmg.machine->snapshot();
    auto picture=dmg.machine->pixels();std::vector<uint32_t> kept(picture.begin(),picture.end());
    auto out=present(*remix,*dmg.machine);
    check(out.pixels.empty()&&core.frames==1,"an untouched frame was replaced");
    check(dmg.machine->snapshot()==before,"presenting changed the machine");
    check(std::equal(kept.begin(),kept.end(),dmg.machine->pixels().begin()),"presenting changed the picture");
    check(core.sprites.size()==2,"sprite count "+std::to_string(core.sprites.size()));
    auto plain=sprite_at(20,40),flipped=sprite_at(92,64);
    check(plain&&flipped,"sprite positions");
    check(plain->sprite.w==8&&plain->sprite.h==8&&plain->sprite.tile_id==2&&plain->sprite.palette_id==0&&plain->sprite.priority==0&&
        !plain->sprite.hflip&&!plain->sprite.vflip&&!plain->sprite.is_hud,"plain sprite description");
    check(flipped->sprite.hflip&&flipped->sprite.vflip&&flipped->sprite.palette_id==1&&!flipped->sprite.is_hud,"flipped sprite description");
    std::vector<unsigned> colors;for(unsigned row=0;row<8;++row)for(unsigned column=0;column<8;++column)colors.push_back(art_color(row,column));
    check(plain->sprite.hash64==pixel_hash(8,colors),"sprite hash is not the pixel-only unflipped hash");
    check(flipped->sprite.hash64==plain->sprite.hash64,"flip or palette changed the hash");
    auto video=dmg.machine->video_state();
    for(unsigned row=0;row<8;++row)for(unsigned column=0;column<8;++column) {
        unsigned color=art_color(row,column);
        uint32_t normal=color?video.object_colors[(0xe4>>(color*2))&3]:0,other=color?video.object_colors[4+((0x1b>>(color*2))&3)]:0;
        check(plain->pixels[row*8+column]==normal,"plain sprite pixels");
        check(flipped->pixels[(7-row)*8+(7-column)]==other,"flipped sprite pixels are not oriented");
    }
    sprite_matches_picture(*plain,picture,"plain");sprite_matches_picture(*flipped,picture,"flipped");
    layers_rebuild_picture(picture,"dmg sprites");
    check(core.layers[0].layer.scroll_x==0&&core.layers[0].layer.scroll_y==0,"background scroll");

    // Scrolled background, window and tall sprites.
    dmg.objects({{50,30,2,0x00},{90,120,2,0x40}});
    dmg.poke(0xff42,13);dmg.poke(0xff43,37);dmg.poke(0xff4a,100);dmg.poke(0xff4b,7+88);
    dmg.show(0xf7);
    picture=dmg.machine->pixels();present(*remix,*dmg.machine);
    check(core.sprites.size()==2&&sprite_at(22,34)&&sprite_at(112,74),"tall sprites");
    check(sprite_at(22,34)->sprite.h==16&&sprite_at(22,34)->sprite.tile_id==2&&sprite_at(112,74)->sprite.vflip,"tall sprite description");
    sprite_matches_picture(*sprite_at(22,34),picture,"tall");sprite_matches_picture(*sprite_at(112,74),picture,"tall flipped");
    layers_rebuild_picture(picture,"window");
    check(core.layers[0].layer.scroll_x==37&&core.layers[0].layer.scroll_y==13,"scrolled background");
    bool window_seen=false,window_outside=false;
    for(unsigned y=0;y<144;++y)for(unsigned x=0;x<160;++x){bool inside=y>=100&&x>=88;if(core.layers[1].pixels[y*160+x]){window_seen=true;window_outside|=!inside;}else check(!inside,"window plane has a hole");}
    check(window_seen&&!window_outside,"window plane area");
    dmg.poke(0xff42,0);dmg.poke(0xff43,0);

    // More than ten on one line: the renderer drops the rest and so does the list.
    std::vector<Object> row;for(unsigned i=0;i<12;++i)row.push_back({uint8_t(16+20),uint8_t(8+i*12),2,0});
    row.push_back({uint8_t(16+60),uint8_t(8+40),1,0x80}); // Behind the background.
    dmg.objects(row);dmg.show(0x93);
    picture=dmg.machine->pixels();present(*remix,*dmg.machine);
    check(core.sprites.size()==11&&core.layers.size()==3,"line limit: "+std::to_string(core.sprites.size())+" sprites, "+std::to_string(core.layers.size())+" layers");
    check(sprite_at(9*12,20)&&!sprite_at(10*12,20)&&!sprite_at(11*12,20),"line limit kept the wrong sprites");
    check(sprite_at(40,60)&&sprite_at(40,60)->sprite.priority==1&&sprite_at(0,20)->sprite.priority==0,"priority is not the hardware flag");
    for(const auto& record:core.sprites)check(!record.sprite.is_hud,"a sprite was guessed to be a HUD");

    // State that no longer matches the picture is not described.
    dmg.poke(0xff43,3);
    present(*remix,*dmg.machine);
    check(core.layers.empty()&&core.layers_null,"layers listed for a picture the state does not reproduce");
    check(!core.sprites.empty()&&core.sprites.size()<11,"stale scroll: "+std::to_string(core.sprites.size())+" sprites");
    dmg.poke(0xff43,0);
    present(*remix,*dmg.machine);
    check(core.sprites.size()==11&&core.layers.size()==3,"state restored");
    uint8_t moved=8+90;dmg.machine->debug_write(0xfe01,{&moved,1});
    const auto after_move=dmg.machine->video_state();
    if(after_move.oam[1]==moved) {
        present(*remix,*dmg.machine);
        check(!sprite_at(90,20)&&!sprite_at(0,20)&&core.layers.empty(),"a moved sprite was listed before the picture showed it");
    }

    // With the lines kept, a state that moved on does not matter: the picture
    // is described from what it was drawn with. The machine runs the same.
    {
        Fixture plain(false),keeping(false);
        for(auto* fixture:{&plain,&keeping}) {
            if(fixture==&keeping)fixture->machine->keep_video_lines(true);
            fixture->objects({{56,28,2,0x00},{80,100,2,0x70},{159,60,2,0}});
            fixture->poke(0xff4a,100);fixture->poke(0xff4b,7+88);fixture->show(0xb3|0x40);
        }
        check(plain.machine->video_lines().empty()&&keeping.machine->video_lines().size()==145,"line states kept without being asked");
        check(plain.machine->snapshot()==keeping.machine->snapshot()&&plain.machine->digest()==keeping.machine->digest(),"keeping line states changed the machine");
        const auto shown=keeping.machine->pixels();const std::vector<uint32_t> was(shown.begin(),shown.end());
        check(std::equal(was.begin(),was.end(),plain.machine->pixels().begin()),"keeping line states changed the picture");
        std::vector<uint8_t> gone(160);
        keeping.poke(0xff43,9);keeping.poke(0xff47,0x1b);keeping.poke(0xff40,0);keeping.machine->debug_write(0xfe00,gone);
        auto now=keeping.machine->video_state();
        remix->present(was,160,144,&now,keeping.machine->video_lines());
        check(core.sprites.size()==3&&sprite_at(20,40)&&sprite_at(92,64)&&sprite_at(52,143),"kept lines: "+std::to_string(core.sprites.size())+" sprites");
        for(const auto& record:core.sprites)sprite_matches_picture(record,was,"kept lines");
        layers_rebuild_picture(was,"kept lines");
        keeping.machine->keep_video_lines(false);
        check(keeping.machine->video_lines().empty(),"line states kept after being turned off");
        keeping.machine->run_frame();
    }

    // Other picture sizes and pictures the machine did not draw get no list.
    std::vector<uint32_t> wide(320*144,0xff102030u);
    remix->present(wide,320,144,&video);
    check(core.sprites.empty()&&core.sprites_null&&core.layers.empty()&&core.layers_null,"a widened picture kept a stale list");
    present(*remix,*dmg.machine);
    remix->present(dmg.machine->pixels(),160,144,nullptr);
    check(core.sprites.empty()&&core.sprites_null&&core.layers.empty()&&core.layers_null,"a foreign picture kept a stale list");
    const unsigned frames=core.frames;
    check(remix->present(wide,320,143,nullptr).pixels.empty()&&core.frames==frames,"a malformed picture reached the core");

    // Color hardware running the same image in its compatibility mode.
    Fixture cgb(true);
    cgb.objects({{56,28,2,0x00},{90,70,2,0x30}});
    cgb.poke(0xff43,5);cgb.show(0x93);
    picture=cgb.machine->pixels();present(*remix,*cgb.machine);
    check(cgb.machine->video_state().color_hardware&&!cgb.machine->video_state().color_mode,"compatibility mode state");
    check(core.sprites.size()==2&&sprite_at(20,40)&&sprite_at(62,74),"compatibility sprite positions");
    check(sprite_at(20,40)->sprite.palette_id==0&&sprite_at(62,74)->sprite.palette_id==1&&sprite_at(62,74)->sprite.hflip&&
        sprite_at(20,40)->sprite.hash64==pixel_hash(8,colors),"compatibility sprite description");
    sprite_matches_picture(*sprite_at(20,40),picture,"compatibility");sprite_matches_picture(*sprite_at(62,74),picture,"compatibility flipped");
    layers_rebuild_picture(picture,"compatibility");
    check(core.layers[0].layer.scroll_x==5,"compatibility scroll");

    color_mode_scene(*remix,colors);
    split_scene(*remix);
    picture=cgb.machine->pixels();present(*remix,*cgb.machine);

    // An existing frame observer keeps its binding and its calls.
    struct Watch {unsigned calls=0;static void frame(void* p,const Machine&,const FrameObservation&,bool) noexcept{++static_cast<Watch*>(p)->calls;}} watch;
    cgb.machine->frame_observer({&watch,Watch::frame,nullptr});
    present(*remix,*cgb.machine);cgb.machine->run_frame();present(*remix,*cgb.machine);
    check(watch.calls==2,"the machine's frame observer was displaced");
    cgb.machine->frame_observer({});

    // The input picture is never modified, whatever the core does.
    kept.assign(picture.begin(),picture.end());
    core.scribble=true;out=present(*remix,*cgb.machine);
    check(out.width==160&&out.height==144&&out.pixels.size()==160*144&&out.pixels[0]==(kept[0]^0x00ffffffu),"in-place result not returned");
    check(std::equal(kept.begin(),kept.end(),cgb.machine->pixels().begin()),"the core changed the machine's picture");
    core.scribble=false;core.upscale=true;out=present(*remix,*cgb.machine);
    check(out.width==320&&out.height==288&&out.pixels.size()==320*288&&out.pixels[321]==kept[0]&&out.pixels.data()==core.output.data(),"core output not returned");
    core.upscale=false;core.refuse=true;
    check(present(*remix,*cgb.machine).pixels.empty()&&remix->active(),"a declined frame dropped the remix");
    core.refuse=false;

    // Device loss: one line, context destroyed, play continues.
    check(log_lines()==1&&core.destroyed==0,"log or context before loss");
    core.lose_device=true;const unsigned at_loss=core.frames;
    check(present(*remix,*cgb.machine).pixels.empty()&&!remix->active(),"device loss kept the remix");
    check(core.destroyed==1&&log_lines()==2&&log_has("[gbc_remix] Visual Remix disabled after GPU device loss. Running normally."),"device loss log");
    check(present(*remix,*cgb.machine).pixels.empty()&&core.frames==at_loss+1&&log_lines()==2,"a lost remix was used again");
    cgb.machine->run_frame();check(cgb.machine->pixels().size()==160*144,"play stopped after device loss");
    remix.reset();check(core.destroyed==1,"context destroyed twice");
    core.lose_device=false;

    // Destruction order: the context goes before the adapter's buffers.
    remix=remix::Remix::create("some/package","the-game-id","The Game");
    present(*remix,*cgb.machine);remix.reset();
    check(core.created==2&&core.destroyed==2,"context lifetime");

    char text[64]="untouched";
    check(std::string(remix::format_build_version("1.2.3",text,sizeof text))=="1.2.3+spy-core","version tag with a core");
    std::cout<<"visual remix capture: sprites, layers, limits, stale state, line states, sizes, color, observer, input, device loss pass\n";
    return 0;
}catch(const std::exception& e){std::cout<<"FAIL "<<e.what()<<'\n';return 1;}}
