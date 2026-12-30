# Visual Remix

Visual Remix is an optional presentation adapter for
[recomp-remix-api](https://github.com/RetroPortingToolKit/recomp-remix-api).
A remix changes the finished picture only. It is off by default twice over: the
adapter is not compiled unless a build asks for it, and a build that has it does
nothing until a player installs and enables a remix package on the Mods page.

## Building

```sh
cmake -S . -B build -DGBCLLR_VISUAL_REMIX=ON
```

The option needs the desktop host with the shared Mods page (`GBCLLR_SDL` and
`GBCLLR_RECOMP_UI`, both on by default) and the
`external/shared-cores/recomp-remix-api` submodule. No other build needs that
submodule. If it is missing, configuring stops with the command to run:

```sh
git submodule update --init external/shared-cores/recomp-remix-api
```

A build without the option contains none of the adapter and needs no extra
checkout. With the option, one of three implementations is linked at build time:

| Setting | Linked | Effect |
| --- | --- | --- |
| (default) | `recomp-remix-api::stub` | No core. An enabled remix package prints one notice and the game runs normally. |
| `GBCLLR_REMIX_SAMPLE_CORE=ON` | `recomp-remix-api::sample_core` | Small public CPU sample, for tests. |
| `RECOMP_REMIX_CORE_DIR=<path>` | the core at that path | A separately distributed core. A wrong path stops configuring. |

Configuring prints which one was chosen, for example
`gbcllr: Visual Remix linked: recomp-remix-api::stub`. There is no runtime
library loading, no search path, no environment variable and no command-line
flag. The engine's own code and the pieces it links are MIT or similarly
permissive (see `THIRD_PARTY.md`); a core linked through `RECOMP_REMIX_CORE_DIR`
keeps its own license, and whoever distributes such a build is responsible for
meeting it.

## Packages

A remix is a data-only package in the engine's usual `.gbmod` format. Because
remix data is more than one file, the package is a folder:

```text
my-remix/
  my-remix.gbmod     # the usual manifest
  remix.json         # recomp-remix-api docs/REMIX_PACKAGE_FORMAT.md
  assets/...         # optional data files named by remix.json
```

The manifest names the trusted plugin `gbcllr.visual_remix` and selects no
machine feature:

```text
gbcllr-native-package 1
id "example.visual-remix"
version "1.0.0"
target "<SHA-256 of the original cartridge>"
plugin "gbcllr.visual_remix" 1
view_width -1
default_enabled 0
author "Example Author"
```

`game_id` in `remix.json` is the same cartridge SHA-256 as `target`. The core
checks it again and fails closed on a malformed file, an unsupported version or
a path that leaves the package.

The player installs the package from the Mods page by choosing its `.gbmod`
file. The usual rules apply: the target must be the selected cartridge and the
manifest carries no code or paths. The folder must hold `remix.json`, only plain
files and folders, at most 4,096 entries and 256 MiB. It is copied into the
cartridge's profile as `native-remix-package`, beside the other installed
packages, and listed as "Visual Remix". The toggle is saved with the other Mods
choices of that cartridge and applies on the next start. Removing the package
deletes that folder.

A remix package is separate from the cartridge's native enhancement package and
does not replace it. An application built without the adapter refuses to install
a remix package, and refuses to start while one found in a shared profile is
enabled ("This application does not include Visual Remix. Turn the mod off to
play.") instead of ignoring it.

## What the adapter does

- With no remix package enabled: nothing is created, logged or observed. The
  present-time hook is one null check.
- With a package enabled: each finished picture is handed to the core just
  before the Presentation mod's palettes and screen effects, and the core's
  picture is shown instead. Palettes, color correction, the texture filter and
  the frame border still apply. The LCD grid effect is skipped for a remixed
  picture, because it is drawn per game pixel.
- For the native 160x144 picture drawn by the machine itself, the adapter also
  lists what the picture is made of. Games change scroll, palettes, sprites and
  tiles while a picture is drawn, and the engine presents a picture at a fixed
  time that is often in the middle of the next one. So while a remix is active
  the machine keeps a host copy of its video state from the start of every
  line (`Machine::keep_video_lines`, `Machine::video_lines`), and the adapter
  redraws each line with the renderer's whole-line rules from the state at that
  line's end, its start, or the present one (`Machine::video_state`), whichever
  gives the presented line. It lists only what that redraw reproduces exactly:
  - sprites (8x8 or 8x16) whose screen area matches the finished picture, each
    with its oriented pixels, palette, flips, the hardware priority flag and the
    pixel-only `hash64` the package format keys on. Sprites dropped by the ten
    per line limit and fully transparent sprites are not listed;
  - when the whole frame matches, three planes: background, window and objects,
    each drawn alone. Depth comes from the hardware order only and nothing is
    guessed to be a HUD.

  A sprite that is cut by the boundary between two pictures, or by a change in
  the middle of it, is not listed, because half of it is not that sprite. A line
  that changes in its middle gets no planes for that picture. Widescreen and other
  native enhancement views, Super Game Boy colors and borders, and any picture
  of another size are passed as a plain frame with no list.
- The renderer is not changed. The line copies use the existing line callback:
  a native enhancement keeps its own and passes the line on, and without one
  the callback is set only while a remix is active. They are host memory, never
  part of a state. The diagnostics frame observer is untouched.

## Limits and safety

- Presentation only. Nothing here writes guest memory, advances a device or is
  saved in a state. Saves, checkpoints, rewind, bug report screenshots and
  diagnostics see the unmodified picture.
- Linked play (cable sessions, Online and LAN rooms, network co-op) never
  creates the adapter: it exists only in an offline session, so a remix is never
  active in a network match.
- If the core loses its GPU device, the adapter logs
  `[gbc_remix] Visual Remix disabled after GPU device loss. Running normally.`
  once, drops the remix and keeps presenting the normal picture. The same text
  is shown as an in-game notice.
- The engine shows no build version today. `format_build_version` is ready for
  a host that does: it appends the core's tag only when a core is linked and
  otherwise returns the caller's own text.
- The Windows package notice gate (`tools/static_notices.py`) has no entry for
  recomp-remix-api yet, so packaging a build with the option is not covered.

## Tests

Built with the option and `BUILD_TESTING`:

- `visual-remix-capture-contract`: a recording core and a real `Machine`.
  Sprite list and planes against the machine's own picture on DMG hardware and
  on Color hardware in compatibility mode, a hand made color mode state checked
  against a second drawing, the line limit, state that no longer matches the
  picture, a picture that changes on the way down, kept line states against a
  machine without them, other picture sizes, an untouched machine and frame observer, device
  loss.
- `visual-remix-stub-contract`: the default link. Notice path and untouched
  version text.
- `visual-remix-sample-contract`: the public sample core with the sample pack,
  the malformed packs, a missing pack and a pack for another game.
- `visual-remix-desktop-contract`: the whole route. A package folder is
  installed through the real Mods provider, stays off, is enabled, runs in the
  real hidden desktop loop, loses its device, is disabled and removed.
- `visual-remix-core-contract`: the adapter test against `RECOMP_REMIX_CORE_DIR`
  when one is given.
