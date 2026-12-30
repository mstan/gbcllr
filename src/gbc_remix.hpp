// Optional Visual Remix presentation adapter (recomp-remix-api).
//
// Built only with GBCLLR_VISUAL_REMIX; a build without it contains none of
// this code. Presentation only, read-only inputs. An adapter exists only while
// the player has enabled an installed data-only .gbmod package that names the
// trusted plugin "gbcllr.visual_remix". There is no runtime library loading,
// no search path, no environment variable and no startup probe. With no remix
// package enabled nothing is created or logged and the present-time hook in
// the desktop host is one null check.
#pragma once
#include <gbcllr/machine.hpp>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <span>
#include <string>
#include <string_view>

namespace gbcllr::remix {
inline constexpr char plugin_id[]="gbcllr.visual_remix";

// A remixed picture. The pixels stay valid until the next present() or the
// adapter is destroyed. An empty span means "show the ordinary picture".
struct Output {
    std::span<const uint32_t> pixels;
    unsigned width=0,height=0;
};

class Remix {
public:
    // Bind the core to an enabled package root. Fails closed: on any error
    // one line is logged, `error` (when given) receives the reason and null
    // is returned, so the game runs normally.
    static std::unique_ptr<Remix> create(const std::filesystem::path& package_root,
        std::string_view game_id,std::string_view display_name,std::string* error=nullptr);
    ~Remix(); // Destroys the remix context first, then the buffers it borrowed.
    Remix(const Remix&)=delete;
    Remix& operator=(const Remix&)=delete;
    // One finished ARGB8888 picture at present time. The input is never
    // modified. `video` is the machine's read-only video state, or null when
    // the picture was not drawn by that machine. `lines` is its
    // Machine::video_lines(), when kept: each line is then redrawn from the
    // state it was drawn with, not from the one at present time. Sprites and layers are listed
    // only for a native 160x144 picture, and only the parts the adapter can
    // reproduce exactly from that state; everything else is a plain frame.
    Output present(std::span<const uint32_t> pixels,unsigned width,unsigned height,const VideoState* video,
        std::span<const VideoState> lines={});
    // False once the core lost its GPU device. Play continues without it.
    bool active() const noexcept;
private:
    struct Impl;
    explicit Remix(std::unique_ptr<Impl>);
    std::unique_ptr<Impl> impl_;
};

// Build version text. With no core linked this returns `base` itself (the
// same pointer, null included) and leaves `out` untouched.
const char* format_build_version(const char* base,char* out,std::size_t capacity);
}
