#include "../src/native_mods.hpp"
#include "../src/sml2_native_mods.hpp"
#include <algorithm>
#include <cstring>
#include <iostream>
#include <stdexcept>
static void check(bool v,const char* m){if(!v)throw std::runtime_error(m);}
template<class F>static void rejects(F f,const char* m){bool caught=false;try{f();}catch(const std::exception&){caught=true;}check(caught,m);}
int main(int argc,char**argv){try{
 using namespace gbcllr;check(argc==2,"SML2 package fixture required");
 const std::string sha="5450dce1bd0c073964c374b5b5b5729dce8d00f2e807892c34af32b8bce1392e"; // Original English V1.0.
 check(detail::sml2_window_address(0x1c00,-1,-1)==0x1fff&&detail::sml2_window_address(0x1800,256,256)==0x1800&&detail::sml2_window_address(0x1c00,4096,399)==0x1e20,"SML2 window did not wrap both32-tile coordinates");
 auto package=read_mod_package(argv[1],sha);check(package.default_enabled&&package.feature.view_width==-1&&package.feature.colorization,"SML2 fresh Fit/default contract");
 std::array feature{package.feature};feature[0].colorization=false;
 rejects([&]{NativeMods m(std::string(64,'0'),feature,false);},"wrong SML2 target accepted");
 rejects([&]{NativeMods m(sha,feature,true);},"unqualified CGB model accepted");
 auto bad=feature;bad[0].abi=2;rejects([&]{NativeMods m(sha,bad,false);},"wrong SML2 ABI accepted");
 NativeMods a(sha,feature,false),b(sha,feature,false),disabled(sha,{});
 check(!a.observes_scanlines()&&!disabled.observes_scanlines(),"SML2 monochrome/disabled profile requested raster observation");
 std::vector<uint8_t> rom(0x80000),wram(0x8000),vram(0x4000),eram(0x2000);
 std::array<uint8_t,160> oam{};std::array<uint8_t,127> hram{};
 std::array<uint8_t,64> colors{};std::array<uint32_t,32> bg{},obj{};bg[1]=0xff123456;obj[1]=0xff77ff88;
 ModPpu ppu{176,184,0xe3,7,136,colors.data(),colors.data(),bg.data(),obj.data()};
 ModContext c{rom.data(),wram.data(),vram.data(),eram.data(),oam.data(),hram.data(),rom.size(),eram.size(),0,0,0,0,0,0,0,1,&ppu};
 hram[0x1b]=4;hram[0x49]=hram[0x4b]=hram[0x3b]=1;
 std::fill_n(eram.data()+0x600,4,1);std::fill_n(vram.data()+0x1800,1024,1);
 for(int y=0;y<8;y++)vram[16+y*2]=vram[0x1010+y*2]=0xff;
 std::array<uint32_t,160*144> native{};native.fill(bg[1]);native[136*160]=0xffaabbcc;native[136*160+159]=0xffddeeff;
 a.viewport(1280,720);a.scanline(c,0);auto before=a.snapshot();auto wide=a.render(c,native);
 // Actual castle shaft right-edge camera4016 publishes aligned SCX96.
 // The visible strip ends at4095; an extra off-screen tile must not drop Fit.
 {NativeMods edge(sha,feature,false);edge.viewport(1280,720);auto old_x=hram[0x4a],old_hi=hram[0x4b],old_scx=ppu.scx;
  hram[0x4a]=0xb0;hram[0x4b]=15;ppu.scx=96;edge.scanline(c,0);
  check(edge.render(c,native).expanded,"SML2 aligned right-edge source lost real margins");
  hram[0x4a]=0xb1;ppu.scx=97;edge.scanline(c,0);
  check(!edge.render(c,native).expanded,"SML2 accepted actual visible pixels outside the world");
  hram[0x4a]=old_x;hram[0x4b]=old_hi;ppu.scx=old_scx;}
 std::array dx_feature{package.feature};
 rejects([&]{NativeMods missing(sha,dx_feature,false);},"missing runtime colour data was accepted");
 auto wrong_input=feature;wrong_input[0].asset_input=std::string(64,'0');rejects([&]{NativeMods bad_input(sha,wrong_input,false);},"wrong presentation input accepted");
 check(wide.expanded&&wide.width==256,"SML2 world did not expand");
 check(wide.pixels[0]==bg[1]&&wide.pixels[255]==bg[1],"SML2 margins did not use real world pixels");
 check(wide.pixels[136*256]==native[136*160]&&wide.pixels[136*256+255]==native[136*160+159],"SML2 HUD did not follow the view edges");
 check(a.snapshot()==before,"SML2 render changed simulation state");
 check(disabled.render(c,native).pixels.data()==native.data(),"disabled SML2 adapter altered native output");
 c.rom_bank=2;c.instruction_pc=0x3caa;c.pc=0x3cab;
 check(a.read(c,0xaf0b,0x60)==0x90,"SML2 activation rectangle was not widened");
 c.instruction_pc=0;check(a.read(c,0xaf0b,0x60)==0x60,"SML2 data read received an unrelated override");
 // ROM0 remains fixed while the MBC-selected bank changes. Only the
 // horizontal CP operand may extend a live projectile's world boundary.
 rom[0x327e]=0xfe;rom[0x327f]=0xc0;c.rom_bank=3;c.instruction_pc=0x327e;c.pc=0x3280;c.hl=0xa885;eram[0x880]=1;
 auto fire_x=[&](int x){eram[0x883]=uint8_t(x);eram[0x884]=uint8_t(x>>8);eram[0x25f]=uint8_t(x);};
 fire_x(368);check(a.read(c,0x327f,0xc0)==0xd0,"SML2 projectile died inside the wide view");
 check(a.read(c,0x327e,0xfe)==0xfe,"SML2 projectile hook changed an opcode fetch");
 check(a.read(c,0x3293,0xc0)==0xc0,"SML2 projectile hook changed the vertical boundary");
 c.hl=0xa886;check(a.read(c,0x327f,0xc0)==0xc0,"SML2 projectile accepted an unrelated slot");c.hl=0xa885;
 rom[0x327e]=0;check(a.read(c,0x327f,0xc0)==0xc0,"SML2 projectile accepted an unqualified instruction");rom[0x327e]=0xfe;
 fire_x(wide.left+wide.width+32);check(a.read(c,0x327f,0xc0)==uint8_t((eram[0x25f]+80)&0xf0),"SML2 projectile survived its expanded boundary");
 fire_x(700);a.viewport(160,144);check(a.read(c,0x327f,0xc0)==uint8_t((eram[0x25f]+80)&0xf0),"SML2 narrow resize retained an extended projectile");a.viewport(1280,720);
 fire_x(368);eram[0x881]=eram[0x25d]=144;eram[0x882]=1;eram[0x885]=eram[0x212]=1;a.read(c,0x327f,0xc0);
 eram[0x2b0]=184;eram[0x2b1]=176;eram[0xd00]=1;eram[0xd01]=104;eram[0xd03]=1;eram[0xd04]=140;
 eram[0xd13]=243;eram[0xd14]=253;eram[0xd15]=250;eram[0xd16]=6;
 rom[0x300b]=rom[0x3030]=0x7e;rom[0x302b]=0x2a;
 c.instruction_pc=0x302b;c.pc=0x302c;check(a.read(c,0xad09,136)==228,"SML2 projectile collision retained a culled actor Y");
 c.instruction_pc=0x3030;c.pc=0x3031;check(a.read(c,0xad0a,184)==192,"SML2 projectile collision retained a culled actor X");
 auto projectile_state=a.snapshot();a.restore(projectile_state);check(a.read(c,0xad0a,184)==192,"SML2 current state lost its projectile collision cursor");
 c.instruction_pc=0x300b;c.pc=0x300c;check(a.read(c,0xad12,0x4e)==0x4e,"SML2 real world collision changed actor vulnerability");
 eram[0xd00]=2;check(a.read(c,0xad12,0x4e)==0,"SML2 projectile hit an actor a full page away");eram[0xd00]=1;
 c.instruction_pc=0x302f;check(a.read(c,0xad0a,184)==184,"SML2 actor correction changed an unrelated read");
 c.instruction_pc=0x3030;a.viewport(160,144);check(a.read(c,0xad0a,184)==184,"SML2 native width changed original actor collision");a.viewport(1280,720);
 eram[0x880]=0;
 c.instruction_pc=0x408a;c.pc=0x408d;a.read(c,0xaf12,1);
 c.instruction_pc=0x4090;c.pc=0x4093;check(a.read(c,0xaf13,0x70)==0x70,"SML2 initial spawn edge skipped the vanilla scan");
 c.rom_bank=3;c.instruction_pc=0x4019;c.pc=0x401b;
 hram[0x50]=1;hram[0x51]=100;hram[0x53]=0;hram[0x54]=200;
 auto r=rom.data()+3*0x4000; r[0xb1]=0;r[0xb2]=0x50;r[0x1002]=1;r[0x1004]=0x80;
 check(a.read(c,0x4019,0xf0)==0xf0,"SML2 actor hook changed an opcode fetch");
 a.read(c,0xffe2,0);a.scanline(c,0);wide=a.render(c,native);
 check(wide.sprites==1&&wide.pixels[16*256+228]==obj[1],"SML2 margin entity was not drawn in world space");
 c.instruction_pc=0x409b;c.pc=0x409e;check(a.read(c,0xa2b1,0)!=0,"SML2 wide actor can alias into native OAM");
 // The emitter may run in VBlank before the next line0 snapshot. It must
 // anchor newly emitted pieces to the live uploaded scroll, not last frame.
 ppu.scx=184;hram[0x4a]=8;hram[0x4b]=1;hram[0x45]=184;hram[0x44]=64;
 auto er=rom.data()+0x4000;er[0]=0;er[1]=0x50;er[0x1002]=1;er[0x1004]=0x80;
 c.rom_bank=1;c.instruction_pc=0x52b8;c.pc=0x52ba;a.read(c,0xffc5,184);a.scanline(c,0);wide=a.render(c,native);
 check(wide.pixels[48*256+224]==obj[1]&&wide.pixels[48*256+216]==bg[1],"SML2 emitter used a stale camera origin");
 hram[0x3b]=0;a.read(c,0xffc5,184);a.scanline(c,0);wide=a.render(c,native);
 check(wide.pixels[48*256+224]==bg[1],"SML2 pipe priority drew Mario over opaque background");
 hram[0x3b]=1;a.read(c,0xffc5,184);a.scanline(c,0);wide=a.render(c,native);
 check(wide.pixels[48*256+224]==obj[1],"SML2 pipe exit retained behind-background priority");
 eram[0x880]=1;eram[0x883]=30;eram[0x884]=0;eram[0x881]=10;eram[0x882]=1;
 hram[0x46]=0xb0;hram[0x45]=102;hram[0x44]=80;er[0x12b5]=0xf0;er[0x12b6]=0xc4;
 c.instruction_pc=0x52b5;c.pc=0x52b7;check(a.read(c,0xffc4,80)==0xf0,"SML2 wrapped projectile leaked a hardware ghost");
 hram[0x46]=0;check(a.read(c,0xffc4,80)==80,"SML2 ghost guard changed another emitter client");
 hram[0x46]=0xb0;c.instruction_pc=0x52b4;check(a.read(c,0xffc4,80)==80,"SML2 ghost guard changed an unrelated read");
 eram[0x880]=0;
 a.viewport(1280,400);check(a.render(c,native).width==461,"SML2 Fit did not follow the viewport");
 a.restore(before);check(a.snapshot()==before&&b.snapshot()!=before,"SML2 per-instance state roundtrip/isolation failed");
 auto invalid=before;uint32_t width=4097;std::memcpy(invalid.data()+8,&width,4);
 rejects([&]{a.restore(invalid);},"SML2 invalid state accepted");check(a.snapshot()==before,"SML2 rejected state changed live state");
 hram[0x1b]=12;a.scanline(c,0);wide=a.render(c,native);
 check(!wide.expanded&&wide.pixels[48]==native[0],"SML2 scene transition did not retain native frame");

 std::cout<<"SML2 target/model/package, real margins/entities/HUD, operand guards, spawn ramp, Fit and state passed\n";return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
