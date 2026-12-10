#pragma once
// Optional local review controls. Normal launches do not poll files or change
// their input/pause behavior. All requests execute on the desktop frame thread.
#include <gbcllr/machine.hpp>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <utility>

#if GBCLLR_DEVELOPMENT || GBCLLR_DESKTOP_REVIEW
#include <diagnostics_server.h>
#include <gbcllr/net_input_profile.hpp>
class DesktopReview {
    std::filesystem::path root;
    uint64_t serial=0;
    uint32_t next_poll=0;
    std::unique_ptr<DiagServer,decltype(&diag_server_destroy)> server{nullptr,diag_server_destroy};
    std::string pending;
    std::vector<uint8_t> input_buttons;
    std::string input_identity;
    static std::string quoted(std::string_view value) {
        std::string out="\"";
        for(unsigned char ch:value) {
            if(ch=='\\'||ch=='\"'){out+='\\';out+=char(ch);}
            else if(ch<32){out+=" ";}
            else out+=char(ch);
        }
        return out+'\"';
    }
    void reply(uint32_t tick,const gbcllr::Machine& machine,bool menu,std::string_view error={}) {
        std::ostringstream text;
        text<<"{\"id\":"<<serial<<",\"ok\":"<<(error.empty()?"true":"false")
            <<",\"paused\":"<<((hold||menu)?"true":"false")<<",\"frame\":"<<tick
            <<",\"cycles\":"<<machine.stats().cycles<<",\"rom\":"<<quoted(machine.rom_identity());
        text<<",\"renderer\":"<<quoted(renderer_name?renderer_name:"")
            <<",\"lcd_gpu_draws\":"<<lcd_gpu_draws<<",\"lcd_upload_bytes\":"<<lcd_upload_bytes;
        if(!error.empty())text<<",\"error\":"<<quoted(error);
        text<<"}";auto bytes=text.str();
        diag_server_reply(server.get(),bytes.c_str());
    }
public:
    const char* renderer_name=nullptr;
    uint64_t lcd_gpu_draws=0,lcd_upload_bytes=0;
    bool hold=false,wants_play=false;
    bool input_complete=false;
    uint8_t held_buttons=0;
    std::array<uint8_t,SDL_NUM_SCANCODES> held_keys{};
    bool key_down(int code)const{return code>0&&code<int(held_keys.size())&&held_keys[code];}
    bool active()const{return !root.empty();}
    explicit DesktopReview(bool single,unsigned input_console=0,bool cable=true) {
        const char* value=std::getenv("GBCLLR_REVIEW_DIR");
        if(value&&*value){
            root=value;std::filesystem::create_directories(root);hold=single;
            server.reset(diag_server_create(0));if(!server)throw std::runtime_error("cannot create native review server");
            diag_server_register(server.get(),"review",[](void* p,DiagServer* s,const char* args){
                auto& self=*static_cast<DesktopReview*>(p);
                if(!self.pending.empty())diag_server_reply(s,"{\"ok\":false,\"error\":\"review request pending\"}");
                else self.pending=args;
            },this);
            auto endpoint=std::string("{\"host\":\"127.0.0.1\",\"port\":")+std::to_string(diag_server_port(server.get()))+"}\n";
            gbcllr::write_file_atomic(root/"endpoint.json",{reinterpret_cast<const uint8_t*>(endpoint.data()),endpoint.size()});
            if(auto path=std::getenv("GBCLLR_REVIEW_INPUTS");path&&*path) {
                if(single||!cable)throw std::runtime_error("Finite connected input profiles require a cable review session");
                auto bytes=gbcllr::read_file(path);
                std::istringstream profile(std::string(bytes.begin(),bytes.end()));
                input_buttons=gbcllr::parse_net_input_profile(profile,input_console);
                if(input_buttons.empty())throw std::runtime_error("A finite review input profile must contain frames");
                input_identity=gbcllr::sha256(bytes);
            }
        }
    }
    uint32_t input_frames() const noexcept{return uint32_t(input_buttons.size());}
    uint8_t input(uint32_t wire,uint32_t delay,uint8_t fallback) const noexcept {
        if(input_buttons.empty())return fallback;
        return wire>=delay&&uint64_t(wire-delay)<input_buttons.size()?input_buttons[wire-delay]:uint8_t(0);
    }
    template<class Capture,class Reset,class Resize> bool poll(gbcllr::Machine& machine,uint32_t& tick,
        bool& running,bool menu,Capture capture,Reset reset,Resize resize) {
        wants_play=false;
        if(root.empty()||!SDL_TICKS_PASSED(SDL_GetTicks(),next_poll))return false;
        next_poll=SDL_GetTicks()+50;
        diag_server_poll(server.get());
        std::string line=std::exchange(pending,{});
        if(line.size()>8192)return false;
        std::istringstream input(line);uint64_t id=0;std::string op,path;
        if(!(input>>id>>op)||id!=serial+1)return false;
        serial=id;bool changed=false;
        try {
            if(op=="state"){}
            else if(op=="key") {
                unsigned code=0,down=0;
                if(!(input>>code>>down)||!code||code>=held_keys.size()||down>1)
                    throw std::runtime_error("Invalid review key");
                held_keys[code]=uint8_t(down);
            }
            else if(op=="pause"){hold=true;changed=true;}
            else if(op=="play"){
                unsigned buttons=0;
                if(input>>buttons){if(buttons>255)throw std::runtime_error("Invalid review buttons");}
                held_buttons=uint8_t(buttons);hold=false;wants_play=true;changed=true;
            }
            else if(op=="quit"){hold=true;running=false;changed=true;}
            else if(op=="resize") {
                unsigned width=0,height=0;
                if(!(input>>width>>height)||width<160||height<144||width>4096||height>2160)throw std::runtime_error("Invalid review window size");
                resize(width,height);
            }
            else if(op=="step") {
                unsigned count=0,buttons=0;
                if(!(input>>count>>buttons)||!count||count>300||buttons>255)throw std::runtime_error("Invalid review step");
                hold=true;
                for(unsigned i=0;i<count;++i){machine.run_frame(uint8_t(buttons));machine.take_audio();++tick;}
                reset();changed=true;
            } else {
                if(!(input>>std::quoted(path))||path.empty())throw std::runtime_error("Missing review file");
                if(op=="loadstate") {
                    std::string error;
                    if(!machine.restore(gbcllr::read_file(path),error))throw std::runtime_error(error);
                    tick=0;hold=true;reset();changed=true;
                } else if(op=="savestate")gbcllr::write_file_atomic(path,machine.snapshot());
                else if(op=="wram")gbcllr::write_file_atomic(path,machine.debug_read(0xc000,8192));
                else if(op=="view") {
                    auto view=machine.mod_view();std::ostringstream header;header<<"P6\n"<<view.width<<' '<<view.height<<"\n255\n";
                    auto text=header.str();std::vector<uint8_t> bytes(text.begin(),text.end());
                    for(auto pixel:view.pixels){bytes.push_back(uint8_t(pixel>>16));bytes.push_back(uint8_t(pixel>>8));bytes.push_back(uint8_t(pixel));}
                    gbcllr::write_file_atomic(path,bytes);
                }
                else if(op=="screenshot")capture(std::filesystem::path(path));
                else throw std::runtime_error("Unknown review request");
            }
            reply(tick,machine,menu&&!wants_play);
        }catch(const std::exception& error){reply(tick,machine,menu,error.what());}
        return changed;
    }
    // Connected review controls never mutate a machine, rollback checkpoint or
    // negotiated timeline. They act on this desktop's local input/output only.
    template<class Capture,class Status,class Costs> void poll_connected(uint32_t tick,bool& running,
        Capture capture,Status network_status,Costs cable_costs) {
        if(root.empty()||!SDL_TICKS_PASSED(SDL_GetTicks(),next_poll))return;
        next_poll=SDL_GetTicks()+50;diag_server_poll(server.get());
        auto line=std::exchange(pending,{});if(line.size()>8192)return;
        std::istringstream input(line);uint64_t id=0;std::string op;
        if(!(input>>id>>op)||id!=serial+1)return;
        serial=id;std::string error;
        bool cost_query=false;uint64_t cost_start=0;unsigned cost_limit=256;
        try {
            if(op=="state"||op=="status"){}
            else if(op=="buttons") {
                if(!input_buttons.empty())throw std::runtime_error("The finite input profile owns this review's local buttons");
                unsigned buttons=0;
                if(!(input>>buttons)||buttons>255)throw std::runtime_error("Invalid local review buttons");
                held_buttons=uint8_t(buttons);
            } else if(op=="cable-costs") {
                if(input>>cost_start){if(!(input>>cost_limit))cost_limit=256;}
                cost_query=true;
            } else if(op=="screenshot") {
                std::string path;
                if(!(input>>std::quoted(path))||path.empty())throw std::runtime_error("Missing review file");
                capture(std::filesystem::path(path));
            } else if(op=="quit"){held_buttons=0;running=false;}
            else throw std::runtime_error("Connected review supports status, buttons, cable-costs, screenshot and quit; pause and state save/load are unavailable.");
        }catch(const std::exception& failure){error=failure.what();}
        std::ostringstream text;
        text<<"{\"id\":"<<serial<<",\"ok\":"<<(error.empty()?"true":"false")
            <<",\"paused\":false,\"connected\":true,\"frame\":"<<tick
            <<",\"capabilities\":[\"status\",\"buttons\",\"cable-costs\",\"screenshot\",\"quit\"]"
            <<",\"network_status\":"<<quoted(network_status())
            <<",\"input_profile_frames\":"<<input_buttons.size()<<",\"input_profile_sha256\":"<<quoted(input_identity)
            <<",\"input_complete\":"<<(input_complete?"true":"false");
        if(cost_query&&error.empty())text<<",\"cable_costs\":"<<cable_costs(cost_start,cost_limit);
        if(!error.empty())text<<",\"error\":"<<quoted(error);
        text<<'}';auto bytes=text.str();diag_server_reply(server.get(),bytes.c_str());
    }
};
#else
class DesktopReview {
public:
    const char* renderer_name=nullptr;
    uint64_t lcd_gpu_draws=0,lcd_upload_bytes=0;
    bool hold=false,wants_play=false;
    bool input_complete=false;
    uint8_t held_buttons=0;
    bool key_down(int)const{return false;}
    explicit DesktopReview(bool,unsigned=0,bool=true) {}
    uint32_t input_frames()const noexcept{return 0;}
    uint8_t input(uint32_t,uint32_t,uint8_t fallback)const noexcept{return fallback;}
    bool active()const{return false;}
    template<class Capture,class Reset,class Resize> bool poll(gbcllr::Machine&,uint32_t&,
        bool&,bool,Capture,Reset,Resize){return false;}
    template<class Capture,class Status,class Costs> void poll_connected(uint32_t,bool&,Capture,Status,Costs){}
};
#endif
