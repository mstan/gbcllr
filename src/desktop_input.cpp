#include "desktop_input.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <string>

static_assert(SDL_NUM_SCANCODES<=RI_MAX_KEYS,"SDL scancodes must fit the shared key snapshot");
static_assert(SDL_CONTROLLER_BUTTON_MAX<=32,"SDL standard buttons must fit the shared button mask");
static_assert(DesktopInput::action_count<=RI_MAX_ACTIONS,"desktop actions exceed the shared action mask");

namespace {
// The existing profile encoding is the core's encoding. Values the previous
// host treated as never held (out-of-range buttons, axes or combo bits) stay
// unbound rather than invalidating the whole record.
uint32_t pad_code(int code) {
    if(code<=0)return 0;
    if(code>=1000) {
        const auto mask=unsigned(code-1000);
        return mask&&!(mask>>SDL_CONTROLLER_BUTTON_MAX)?RI_BUTTON_COMBO(mask):0;
    }
    if(code<100)return code-1<SDL_CONTROLLER_BUTTON_MAX?uint32_t(code):0;
    const auto axis=unsigned(code-100)/2;
    return axis<unsigned(SDL_CONTROLLER_AXIS_MAX)&&axis<RI_MAX_AXES?uint32_t(code):0;
}
uint16_t key_code(int key) {return key>0&&key<SDL_NUM_SCANCODES?uint16_t(key):0;}
// Preserve the desktop's exact axis rule: the larger of its 8000 release band
// and the percentage threshold, compared strictly.
unsigned axis_threshold(int deadzone) {return unsigned(std::max(8000,std::clamp(deadzone,0,100)*32767/100));}
void copy_text(char* out,size_t size,const std::string& text) {std::snprintf(out,size,"%s",text.size()<size?text.c_str():"");}
}

DesktopInput::DesktopInput(const DesktopConfig& c,bool partner):context_(ri_create(players,action_count,nullptr,nullptr),ri_destroy) {
    if(!context_)throw std::runtime_error("shared input context allocation failed");
    std::array<ri_player,players> seats{};
    {
        auto& p=seats[main_player];
        const bool pad=c.source>=2;
        p.sources=RI_SOURCE_KEYBOARD|(pad?RI_SOURCE_GAMEPAD:0u);
        p.deadzone_pct=unsigned(std::clamp(c.deadzone,0,100));p.deadzone_raw=axis_threshold(c.deadzone);
        for(unsigned i=0;i<10;++i) {
            if(c.source==1)p.key_binding[game+i]=key_code(c.keys[i]);
            if(pad)p.pad_binding[game+i]=pad_code(c.pads[i]);
        }
        if(c.legacy_preferences)for(unsigned i=0;i<8;++i) {
            if(c.source==1)p.key_binding[alternate+i]=key_code(c.alternate_keys[i]);
            if(pad)p.pad_binding[alternate+i]=pad_code(c.alternate_pads[i]);
        }
        // Host assists keep their keyboard binding with every source; their
        // controller bindings apply to the selected controller.
        p.key_binding[turbo]=key_code(c.turbo_key);
        if(pad)p.pad_binding[turbo]=pad_code(c.turbo_pad);
        if(c.legacy_preferences) {
            p.key_binding[turbo_alternate]=key_code(c.turbo_alternate_key);
            if(pad)p.pad_binding[turbo_alternate]=pad_code(c.turbo_alternate_pad);
        }
        p.key_binding[rewind_key]=key_code(c.shortcut_keys[1]);
        if(pad) {
            const unsigned count=c.legacy_preferences?7u:4u;
            for(unsigned i=0;i<count;++i) {
                p.pad_binding[shortcut+i]=pad_code(c.shortcut_pads[i]);
                needs_modifier_[i]=!c.legacy_preferences&&c.shortcut_pads[i]>0&&c.shortcut_pads[i]<1000;
            }
            if(!c.legacy_preferences)p.pad_binding[shortcut_modifier]=RI_BUTTON(SDL_CONTROLLER_BUTTON_BACK);
            copy_text(p.guid,sizeof p.guid,c.gamepad_guid);
        }
    }
    if(partner) {
        auto& p=seats[partner_player];
        const bool pad=c.partner_source>=2;
        p.sources=(c.partner_source==1?RI_SOURCE_KEYBOARD:0u)|(pad?RI_SOURCE_GAMEPAD:0u);
        p.deadzone_pct=unsigned(std::clamp(c.partner_deadzone,0,100));p.deadzone_raw=axis_threshold(c.partner_deadzone);
        for(unsigned i=0;i<10;++i) {
            if(c.partner_source==1)p.key_binding[game+i]=key_code(c.partner_keys[i]);
            if(pad)p.pad_binding[game+i]=pad_code(c.partner_pads[i]);
        }
        if(pad)copy_text(p.guid,sizeof p.guid,c.partner_guid);
    }
    for(unsigned i=0;i<players;++i)sources_[i]=seats[i].sources;
    if(!ri_restore(context_.get(),seats.data(),seats.size()))throw std::runtime_error("controller profile cannot be represented by the shared input core");
    rescan();rescan_=false;
    size_t count=0;poll_devices(count);
    ri_update(context_.get(),snapshot_.data(),count,nullptr,0);
    // The launcher reports its live instance as id + 1 from its own SDL
    // session; only a model-consistent match selects that physical device.
    const auto prefer=[&](unsigned player,uint32_t wanted,const std::string& guid) {
        if(!(sources_[player]&RI_SOURCE_GAMEPAD)||!wanted)return;
        for(size_t i=0;i<count;++i) {
            const auto& device=snapshot_[i];
            if(device.id+1!=wanted||(!guid.empty()&&guid!=device.guid)||claimed_by_other(player,device.id))continue;
            if(!ri_assign(context_.get(),player,sources_[player],device.id))throw std::runtime_error("shared input core refused the selected controller");
            return;
        }
    };
    prefer(main_player,c.gamepad_instance,c.gamepad_guid);
    if(partner)prefer(partner_player,c.partner_instance,c.partner_guid);
    for(unsigned i=0;i<players;++i)adopt_unique(i);
}
DesktopInput::~DesktopInput() {
    for(auto& slot:slots_)if(slot.handle)SDL_GameControllerClose(slot.handle);
}
void DesktopInput::event(const SDL_Event& e) {
    if(e.type==SDL_CONTROLLERDEVICEADDED||e.type==SDL_CONTROLLERDEVICEREMOVED)rescan_=true;
}
void DesktopInput::rescan() {
    for(auto& slot:slots_)if(slot.handle&&!SDL_GameControllerGetAttached(slot.handle)){SDL_GameControllerClose(slot.handle);slot=Slot{};}
    for(int index=0;index<SDL_NumJoysticks();++index) {
        if(!SDL_IsGameController(index))continue;
        const auto instance=SDL_JoystickGetDeviceInstanceID(index);
        if(std::any_of(slots_.begin(),slots_.end(),[&](const Slot& s){return s.handle&&s.record.id==uint32_t(instance);}))continue;
        auto free_slot=std::find_if(slots_.begin(),slots_.end(),[](const Slot& s){return !s.handle;});
        if(free_slot==slots_.end())break;
        auto* handle=SDL_GameControllerOpen(index);
        if(!handle)continue;
        Slot slot;slot.handle=handle;
        auto* joystick=SDL_GameControllerGetJoystick(handle);
        slot.record.id=uint32_t(SDL_JoystickInstanceID(joystick));
        const char* name=SDL_GameControllerName(handle);
        std::snprintf(slot.record.name,sizeof slot.record.name,"%s",name?name:"");
        SDL_JoystickGetGUIDString(SDL_JoystickGetGUID(joystick),slot.record.guid,sizeof slot.record.guid);
        const char* serial=SDL_GameControllerGetSerial(handle);
        if(serial&&*serial)std::snprintf(slot.record.physical_key,sizeof slot.record.physical_key,"%s:%s",slot.record.guid,serial);
        *free_slot=slot;
    }
}
void DesktopInput::poll_devices(size_t& count) {
    count=0;
    for(const auto& slot:slots_) {
        if(!slot.handle)continue;
        auto& device=snapshot_[count++];device=slot.record;
        for(int b=0;b<SDL_CONTROLLER_BUTTON_MAX;++b)
            if(SDL_GameControllerGetButton(slot.handle,SDL_GameControllerButton(b)))device.buttons|=1u<<b;
        for(int a=0;a<RI_MAX_AXES&&a<SDL_CONTROLLER_AXIS_MAX;++a)device.axes[a]=SDL_GameControllerGetAxis(slot.handle,SDL_GameControllerAxis(a));
    }
}
bool DesktopInput::claimed_by_other(unsigned player,uint32_t id) const {
    for(unsigned other=0;other<players;++other) {
        uint32_t live=0;
        if(other!=player&&ri_player_device_id(context_.get(),other,&live)&&live==id)return true;
    }
    return false;
}
// A profile without a saved model keeps the previous behavior: the only
// available unclaimed controller is used. More than one remains unselected.
void DesktopInput::adopt_unique(unsigned player) {
    if(!(sources_[player]&RI_SOURCE_GAMEPAD))return;
    uint32_t live=0;ri_player settings{};
    if(ri_player_device_id(context_.get(),player,&live)||!ri_get_player(context_.get(),player,&settings))return;
    if(settings.guid[0]||settings.physical_key[0])return;
    std::array<ri_device,RI_MAX_DEVICES> devices{};
    const auto count=ri_devices(context_.get(),devices.data(),devices.size());
    const ri_device* found=nullptr;unsigned matches=0;
    for(size_t i=0;i<count;++i)if(!claimed_by_other(player,devices[i].id)){found=&devices[i];++matches;}
    if(matches==1&&!ri_assign(context_.get(),player,sources_[player],found->id))
        throw std::runtime_error("shared input core refused the only available controller");
}
void DesktopInput::update(const uint8_t* keys) {
    const bool rescanned=rescan_;
    if(rescan_){rescan();rescan_=false;}
    size_t count=0;poll_devices(count);
    ri_update(context_.get(),snapshot_.data(),count,keys,keys?size_t(SDL_NUM_SCANCODES):0u);
    if(rescanned)for(unsigned i=0;i<players;++i)adopt_unique(i);
    for(unsigned i=0;i<players;++i)masks_[i]=ri_sample(context_.get(),i);
}
uint32_t DesktopInput::sample(unsigned player) const {return player<players?masks_[player]:0u;}
bool DesktopInput::shortcut_held(unsigned index) const {
    if(index>=needs_modifier_.size())return false;
    return held(main_player,Action(shortcut+index))&&(!needs_modifier_[index]||held(main_player,shortcut_modifier));
}
bool DesktopInput::device(unsigned player,SDL_JoystickID& id) const {
    uint32_t live=0;
    if(!ri_player_device_id(context_.get(),player,&live))return false;
    id=SDL_JoystickID(live);return true;
}
