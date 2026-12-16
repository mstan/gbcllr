#pragma once
// Host controller selection, remapping and held-state policy are owned by the
// pinned recomp-input-core. This adapter owns only SDL handle lifetime and the
// translation of the existing desktop profile fields into the core's records;
// the Game Boy joypad matrix stays in the desktop loop.
#include "desktop_ui.hpp"
#include <recomp_input.h>
#include <SDL.h>
#include <array>
#include <cstdint>
#include <memory>

class DesktopInput {
public:
    // Logical actions shared by both seats. Unused slots stay unbound.
    enum Action : unsigned {
        game=0,               // Up Down Left Right A B Start Select, Virtual L, Virtual R (DesktopConfig::keys order)
        alternate=10,         // Title-data alternate bindings for the eight joypad buttons
        turbo=18,
        turbo_alternate=19,
        shortcut=20,          // Seven assist shortcuts in DesktopConfig::shortcut_* order
        shortcut_modifier=27, // Back: held with a single controller shortcut unless title data says otherwise
        rewind_key=28,
        action_count=29
    };
    static constexpr unsigned main_player=0,partner_player=1,players=2;
    // partner selects the second local seat (co-op). Throws when the shared
    // context cannot be created or the profile cannot be represented.
    DesktopInput(const DesktopConfig&,bool partner);
    ~DesktopInput();
    DesktopInput(const DesktopInput&)=delete;
    DesktopInput& operator=(const DesktopInput&)=delete;
    // Device add/remove events schedule a handle rescan for the next update.
    void event(const SDL_Event&);
    // Publishes one snapshot: the caller's composed SDL_NUM_SCANCODES key
    // array and the current state of every open standard controller.
    void update(const uint8_t* keys);
    uint32_t sample(unsigned player) const;
    bool held(unsigned player,Action action) const {return (sample(player)>>action)&1u;}
    // A configured controller shortcut, including the engine's Back modifier rule.
    bool shortcut_held(unsigned index) const;
    // Live backend instance of a seat's selected controller, for menu navigation.
    bool device(unsigned player,SDL_JoystickID& id) const;
private:
    struct Slot {SDL_GameController* handle=nullptr;ri_device record{};};
    std::unique_ptr<ri_context,decltype(&ri_destroy)> context_;
    std::array<Slot,RI_MAX_DEVICES> slots_{};
    std::array<ri_device,RI_MAX_DEVICES> snapshot_{};
    std::array<bool,7> needs_modifier_{};
    std::array<uint32_t,players> sources_{},masks_{};
    bool rescan_=true;
    void rescan();
    void poll_devices(size_t& count);
    void adopt_unique(unsigned player);
    bool claimed_by_other(unsigned player,uint32_t id) const;
};
