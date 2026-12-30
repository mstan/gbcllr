# Third-party sources

Exact identities and imported paths are in `donors.lock.json`.

- SameBoy Core, copyright Lior Halphon and contributors, under the Expat license
  in `third_party/sameboy/LICENSE`. The original source is vendored from its
  committed revision, excluding an unrelated local APU modification.
- rbengine, under `third_party/rbengine/LICENSE`. Used for offline rewind and
  the engine-owned rollback snapshot ring.
- The optional system SHA256 service uses Windows BCrypt, a discovered
  Linux OpenSSL Crypto library, or the opt-in app-local Windows x64 OpenSSL
  service. No OpenSSL source is vendored. Qualified Linux libraries are
  OpenSSL 3.0.13 and 3.4.0; the bounded Windows package uses 3.6.0. These use
  the Apache 2.0 license; a package
  that bundles the library must include its corresponding license/notices.
  See <https://github.com/openssl/openssl/blob/openssl-3.4.0/LICENSE.txt>.
  Builds without that optional dependency retain the portable implementation.
- recomp-net, a pinned Git submodule under `third_party/recomp-net`, under its
  MIT `LICENSE`. The optional connected host uses its LAN input transport,
  capability/profile setup, rollback driver and confirmed-state protocol.
- recomp-ui, a pinned Git submodule under `third_party/recomp-ui`, under its
  MIT `LICENSE`, supplies the shared setup/settings/input launcher and runtime
  menu, bundled Dear ImGui and licensed fonts/assets. Its pin includes the
  UTF-8 byte-view correction needed by C++20 consumers, native-mod option
  controls, and Game Boy player-role and virtual-binding capabilities. These
  capabilities are on recomp-ui's default-branch history.
- recomp-input-core, recomp-audio-core and recomp-presentation-core, pinned
  Git submodules under `external/shared-cores`, under their MIT `LICENSE`
  files with the donor notices each retains (`licenses/` or `LICENSES/`).
  The desktop host uses them for controller selection, remapping and input
  policy; host audio clock bridging and resampling; and presentation
  geometry, frame pacing, SDL2 texture upload/copy and PNG capture. Game Boy
  joypad translation, APU synthesis, palettes and LCD effects stay in gbcllr.
- recomp-remix-api, a pinned Git submodule under
  `external/shared-cores/recomp-remix-api`, under its MIT `LICENSE`. Only a
  build with `GBCLLR_VISUAL_REMIX=ON` uses it: the interface header and the
  stub or sample core for the optional Visual Remix adapter
  (`docs/VISUAL_REMIX.md`). No other build needs the checkout.
- Xtreme 2's native adapter and map reader adapt Matthew Stanley's authored
  `mmx2_adaptive.c` and `mmx2_map.h` from `mstan/MegamanXtreme2Recompiled`
  revision `e4649e231cc239a0f220f8afe0ae996916e0c6cf` into per-machine C++
  state and the SameBoy bus/palette contract. These authored adapter portions
  are available under this project's MIT license. SameBoy and other donor
  components retain their separate notices.

Changes to SameBoy include instance-owned random state, guarded generated
instruction/block dispatch, and a shared instruction-end helper that preserves
device/input boundaries when chaining instructions. Serial callback timing
records the donor timer phase without changing device batching. The host
adapter implements bounded MBC3 battery parsing
and serialization to keep wall-clock access out of simulation state I/O.
Zero-length initialization of absent cartridge RAM is skipped.
Hardware access timing and opcode semantics remain donor
implementations. Generated functions specialize those semantics for known ROM
instruction sites; their output is private ROM-derived build data.

The maintained gb-recompiled fork, SNESRecomp, PSXRecomp and GBARecomp supplied
architectural references. Their full implementations are not claimed as ported.
The missing root license in the local gb-recompiled fork must be resolved before
copying its implementation files into a redistributable build.

No Nintendo ROMs, boot ROMs, native saves or generated title code are included.

## Windows package notices

`tools/package_game.py` refuses a Windows package whose notices are incomplete
(`tools/windows_notices.py`, `tools/static_notices.py`):

- Every engine licence text it copies must exist.
- Bundled DLLs and Python extensions are attributed through the toolchain's
  MSYS2 package database or a pinned redistribution identity
  (`tools/windows-redistributions.json`), including `python.exe`,
  `pythonw.exe` and native members of `python312.zip`.
- Third-party code statically inside `gbcllr-run.exe` is found from the
  program's bytes and COFF symbols against `tools/notices/static/SOURCES.json`
  (SameBoy, Dear ImGui and its stb copies, stb, tinyfiledialogs, recomp-ui,
  rbengine, recomp-net, libjuice (MPL-2.0, source at its listed URL),
  Boost.Context, the adapted gbarecomp renderer strategies and the shared
  cores). libgcc/libgcc_eh, the MinGW-w64 CRT and toolchain libraries with
  evidence are attributed to their MSYS2 packages. An unknown library, an
  unreadable program, a changed source pin or text, or a missing expected
  component refuses the package.
- Fonts and images need an entry in `tools/notices/assets.json`, a match with
  pinned recomp-ui artwork, or must be title cover art.

The package lists everything in `licenses/windows/packages.tsv` and
`licenses/windows/static-code.json`. Linux, macOS and Android packages have no
equivalent gate yet.
