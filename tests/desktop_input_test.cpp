// Desktop input adapter over recomp-input-core, driven by SDL virtual game
// controllers and composed key snapshots. No window, audio, owner profile or
// physical device is used.
#ifndef SDL_MAIN_HANDLED
#define SDL_MAIN_HANDLED
#endif
#include "../src/desktop_input.hpp"
#include <SDL.h>
#include <array>
#include <iostream>
#include <stdexcept>
#include <string>

static void check(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}

namespace {
struct Pad {
    SDL_Joystick* joystick=nullptr;int index=-1;
    Pad() {
        index=SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER,SDL_CONTROLLER_AXIS_MAX,SDL_CONTROLLER_BUTTON_MAX,0);
        check(index>=0&&SDL_IsGameController(index),"virtual game controller unavailable");
        joystick=SDL_JoystickOpen(index);check(joystick,"virtual joystick open failed");
    }
    ~Pad(){detach();}
    void detach(){if(joystick){SDL_JoystickID id=instance();SDL_JoystickClose(joystick);joystick=nullptr;
        for(int i=0;i<SDL_NumJoysticks();++i)if(SDL_JoystickGetDeviceInstanceID(i)==id){SDL_JoystickDetachVirtual(i);break;}}}
    SDL_JoystickID instance() const {return SDL_JoystickInstanceID(joystick);}
    std::string guid() const {char text[64]{};SDL_JoystickGetGUIDString(SDL_JoystickGetGUID(joystick),text,sizeof text);return text;}
    void button(SDL_GameControllerButton b,bool down){check(!SDL_JoystickSetVirtualButton(joystick,b,down?1:0),"virtual button failed");}
    void axis(SDL_GameControllerAxis a,int16_t value){check(!SDL_JoystickSetVirtualAxis(joystick,a,value),"virtual axis failed");}
};
std::array<uint8_t,SDL_NUM_SCANCODES> keys{};
void step(DesktopInput& input){SDL_JoystickUpdate();SDL_GameControllerUpdate();input.update(keys.data());}
void device_event(DesktopInput& input,Uint32 type){SDL_Event e{};e.type=type;input.event(e);}
bool held(DesktopInput& input,unsigned player,unsigned action){return input.held(player,DesktopInput::Action(action));}
DesktopConfig modern() {DesktopConfig c;c.legacy_preferences=false;return c;}
}

static void keyboard_profile() {
    auto c=modern();c.source=1;keys.fill(0);
    DesktopInput input(c,false);
    keys[c.keys[4]]=1;keys[c.keys[8]]=1;keys[c.turbo_key]=1;keys[c.shortcut_keys[1]]=1;step(input);
    check(held(input,0,DesktopInput::game+4)&&held(input,0,DesktopInput::game+8),"keyboard A / Virtual L not sampled");
    check(held(input,0,DesktopInput::turbo)&&held(input,0,DesktopInput::rewind_key),"keyboard turbo / rewind not sampled");
    check(!held(input,0,DesktopInput::game+5),"unpressed keyboard button sampled");
    keys.fill(0);step(input);check(!input.sample(0),"released keyboard remained held");
    std::cout<<"PASS keyboard bindings, Virtual L, turbo and rewind keys\n";
}
static void gamepad_profile() {
    Pad pad;auto c=modern();c.source=2;c.deadzone=15;keys.fill(0);
    c.pads[2]=int(100+2*SDL_CONTROLLER_AXIS_LEFTX);       // Left on the stick's negative half
    c.shortcut_pads[2]=SDL_CONTROLLER_BUTTON_X+1;          // Save state: Back + X
    DesktopInput input(c,false);step(input);
    SDL_JoystickID live=0;check(input.device(0,live)&&live==pad.instance(),"the only controller was not selected for an unsaved model");
    keys[c.keys[4]]=1;step(input);check(!held(input,0,DesktopInput::game+4),"keyboard gameplay key leaked into a gamepad-only seat");
    keys[c.turbo_key]=1;step(input);check(held(input,0,DesktopInput::turbo),"keyboard turbo lost with gamepad source");keys.fill(0);
    pad.button(SDL_CONTROLLER_BUTTON_A,true);step(input);check(held(input,0,DesktopInput::game+4),"gamepad A not sampled");
    pad.button(SDL_CONTROLLER_BUTTON_A,false);
    pad.axis(SDL_CONTROLLER_AXIS_LEFTX,-8000);step(input);check(!held(input,0,DesktopInput::game+2),"axis at the 8000 band counted as held");
    pad.axis(SDL_CONTROLLER_AXIS_LEFTX,-8001);step(input);check(held(input,0,DesktopInput::game+2),"axis beyond the 8000 band not held");
    pad.axis(SDL_CONTROLLER_AXIS_LEFTX,0);
    pad.button(SDL_CONTROLLER_BUTTON_X,true);step(input);check(!input.shortcut_held(2),"single-button shortcut fired without Back");
    pad.button(SDL_CONTROLLER_BUTTON_BACK,true);step(input);check(input.shortcut_held(2),"Back + X shortcut not held");
    check(!input.shortcut_held(0),"Start+Back menu combo fired without Start");
    pad.button(SDL_CONTROLLER_BUTTON_START,true);step(input);check(input.shortcut_held(0),"Start+Back menu combo not held");
    for(auto b:{SDL_CONTROLLER_BUTTON_X,SDL_CONTROLLER_BUTTON_BACK,SDL_CONTROLLER_BUTTON_START})pad.button(b,false);
    step(input);check(!input.sample(0),"released controller remained held");
    std::cout<<"PASS gamepad buttons, exact axis band, Back-modifier and combo shortcuts, source isolation\n";
    {
        auto wide=c;wide.deadzone=50;DesktopInput strict(wide,false);
        pad.axis(SDL_CONTROLLER_AXIS_LEFTX,-16383);step(strict);check(!held(strict,0,DesktopInput::game+2),"percentage threshold not applied");
        pad.axis(SDL_CONTROLLER_AXIS_LEFTX,-16384);step(strict);check(held(strict,0,DesktopInput::game+2),"percentage threshold too strict");
        pad.axis(SDL_CONTROLLER_AXIS_LEFTX,0);
    }
    std::cout<<"PASS percentage deadzone above the release band\n";
}
static void identical_pads_and_partner() {
    Pad first,second;keys.fill(0);
    auto c=modern();c.source=c.partner_source=2;
    c.gamepad_guid=second.guid();c.gamepad_instance=uint32_t(second.instance())+1;
    c.partner_guid=first.guid();c.partner_instance=uint32_t(first.instance())+1;
    DesktopInput input(c,true);step(input);
    SDL_JoystickID main_id=0,partner_id=0;
    check(input.device(0,main_id)&&main_id==second.instance(),"launcher instance did not select the identical second controller");
    check(input.device(1,partner_id)&&partner_id==first.instance(),"partner did not keep its own identical controller");
    second.button(SDL_CONTROLLER_BUTTON_A,true);step(input);
    check(held(input,0,DesktopInput::game+4)&&!held(input,1,DesktopInput::game+4),"main controller input crossed seats");
    second.button(SDL_CONTROLLER_BUTTON_A,false);first.button(SDL_CONTROLLER_BUTTON_DPAD_RIGHT,true);step(input);
    check(held(input,1,DesktopInput::game+3)&&!held(input,0,DesktopInput::game+3),"partner controller input crossed seats");
    first.button(SDL_CONTROLLER_BUTTON_DPAD_RIGHT,false);
    std::cout<<"PASS two identical controllers keep launcher seats and isolated input\n";
}
static void reconnect() {
    keys.fill(0);
    auto replacement=std::make_unique<Pad>();auto c=modern();c.source=2;c.gamepad_guid=replacement->guid();
    DesktopInput input(c,false);step(input);
    SDL_JoystickID live=0;check(input.device(0,live),"saved controller model not selected");
    replacement->detach();device_event(input,SDL_CONTROLLERDEVICEREMOVED);step(input);
    check(!input.device(0,live),"detached controller still selected");
    replacement=std::make_unique<Pad>();device_event(input,SDL_CONTROLLERDEVICEADDED);step(input);
    check(input.device(0,live)&&live==replacement->instance(),"reconnected controller of the saved model not selected");
    replacement->button(SDL_CONTROLLER_BUTTON_START,true);step(input);check(held(input,0,DesktopInput::game+6),"reconnected controller input missing");
    std::cout<<"PASS disconnect and reconnect of the saved controller model\n";
}
static void legacy_profile() {
    Pad pad;keys.fill(0);DesktopConfig c;c.legacy_preferences=true;c.source=2;
    c.alternate_pads[0]=int(100+2*SDL_CONTROLLER_AXIS_LEFTY);      // Up (alternate) on the stick
    c.shortcut_pads[0]=1000+(1<<SDL_CONTROLLER_BUTTON_LEFTSTICK);  // Menu
    c.shortcut_pads[5]=SDL_CONTROLLER_BUTTON_Y+1;                  // Save (alternate): title data, no Back modifier
    c.turbo_alternate_pad=int(101+2*SDL_CONTROLLER_AXIS_TRIGGERRIGHT);
    DesktopInput input(c,false);step(input);
    pad.axis(SDL_CONTROLLER_AXIS_LEFTY,-20000);step(input);check(held(input,0,DesktopInput::alternate+0),"legacy alternate binding not sampled");
    pad.axis(SDL_CONTROLLER_AXIS_LEFTY,0);
    pad.button(SDL_CONTROLLER_BUTTON_Y,true);step(input);check(input.shortcut_held(5),"legacy shortcut required a Back modifier");
    pad.button(SDL_CONTROLLER_BUTTON_Y,false);
    pad.button(SDL_CONTROLLER_BUTTON_LEFTSTICK,true);step(input);check(input.shortcut_held(0),"legacy menu combo not held");
    pad.button(SDL_CONTROLLER_BUTTON_LEFTSTICK,false);
    pad.axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT,30000);step(input);check(held(input,0,DesktopInput::turbo_alternate),"legacy alternate turbo trigger not sampled");
    pad.axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT,0);
    auto modern_profile=modern();modern_profile.source=2;modern_profile.alternate_pads=c.alternate_pads;
    DesktopInput plain(modern_profile,false);pad.axis(SDL_CONTROLLER_AXIS_LEFTY,-20000);step(plain);
    check(!held(plain,0,DesktopInput::alternate+0),"alternate bindings active without title data");
    pad.axis(SDL_CONTROLLER_AXIS_LEFTY,0);
    std::cout<<"PASS legacy alternates, unmodified title-data shortcuts and alternate turbo\n";
}

int main() {
    try {
        SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS,"1");
        check(!SDL_Init(SDL_INIT_GAMECONTROLLER),"SDL controller setup failed");
        struct Quit{~Quit(){SDL_Quit();}} quit;
        keyboard_profile();gamepad_profile();identical_pads_and_partner();reconnect();legacy_profile();
        return 0;
    } catch(const std::exception& e) {std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
