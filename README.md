# gbcllr

Shared Game Boy and Game Boy Color recompilation engine. Game repositories pin
an exact engine revision and keep only their own identity, hooks, art and mods.

The engine provides DMG/CGB machines, native instruction specialization,
build-selected host services, native saves, current-build checkpoints, rewind,
controller bindings, native enhancement packages and the shared recomp-ui launcher. The Presentation mod provides palettes, Sharp/Smooth/LCD screen effects, optional plain frame borders and a local FPS counter. Borders and FPS default off and remember the player's choice.
Coverage depends on the selected cartridge and qualified system profile.

The desktop host uses the pinned shared cores for host-side work:
recomp-input-core for controller selection, bindings and held-input policy;
recomp-audio-core for audio clock bridging and resampling to the output device;
and recomp-presentation-core for aspect or integer-scale geometry, frame pacing,
texture upload and PNG capture. The Game Boy joypad, APU, palettes and LCD
effects remain engine code. Integer scaling is an in-game Settings option and
defaults off.

## Source checkout

```sh
git clone --recurse-submodules https://github.com/mstan/gbcllr.git
```

The engine owns title generation, launcher, settings, input and packaging. A
title's `games.json` supplies its supported original cartridge identities and
presentation data. `mod: builtin:name` selects an engine-owned mod plan; `mod_author` supplies its displayed attribution. Explicit `copied_code` ranges declare guarded routines copied into guest RAM. Optional `features` selects existing native services (`oracle-native-data` and `oracle-owner-cache`). No title-local launcher, build script or CMake file is needed:

```sh
python gbcllr/tools/title.py --manifest games.json --rom red=/owned/red.gb --rom blue=/owned/blue.gb --build-dir build --quality optimized
```

Supply each variant declared in the manifest. These paths are build inputs;
neither the original cartridge nor its path is included in the player package.
The shared launcher's picker validates and remembers the player's cartridge.
Offline and connected HLE sessions use the native post-boot provider and need
no boot ROM. Cable sessions preserve each console's selected native picture
provider; the other cartridge's header selects its DMG or Color hardware mode.
The named LLE build retains its verified boot-ROM path. Xtreme 2 co-op uses the
existing native Color post-boot provider. Cartridge selection stays in the
normal launcher, without a setup wizard.

`--quality quick` is the default for agent-only local engineering. Windows builds
use MinGW and Ninja. `--quality optimized` selects Release and supported link-time
optimization. Both use the same installed compiler cache. Development counters,
rings exist in quick builds or an optimized `--review --review-costs` candidate;
the local review listener is also available in optimized `--review` candidates.
Enabling counters does not arm capture.
The visible Diagnostics recording mod has its own saved
choice and remains available in player builds.

The default `--execution HLE` selects native host services and generated opcode
specialization. A missing or changed entry executes the linked interpreter,
is counted and reported, and continues. This generated path is instruction
specialization, not high-level game logic. Every app exit reports native and
interpreted retired guest instructions and their comparable native percentage.
`--execution LLE` is a deliberate reference build. `--execution QA_STOP_ON_MISS`
is a quick-only investigation build; it is never a player release.

Compatible cycle-continuation cable profiles coalesce unobserved active serial
intervals and exchange handoffs by default. Normal desktop LAN uses this
profile. The generic cable API and command-line default retain their common
instruction-boundary contract, including independent mutations between calls;
that compatibility profile does not receive active serial coalescing. Native
blocks and explicitly unbatched builds also retain their supported scheduling.
CMake reports the compiled capabilities, and cable costs/network diagnostics
report their actual engagement and uncoalesced continuation yields. The two
capabilities enter both strict and qualified peer build identities. Supported
linked mod sets use the same path; guarded loaded-image and RAM writes retain
their existing validation and rollback contracts.

The queried review-cost record separates direct edge resolution from the broad
edge-resume span, which includes required guest execution. Its edge-roundtrip
counter instead sums scheduler work, continuation transitions and wire callback
work while excluding guest execution. Direct resolution is already included in
scheduler work and must not be added a second time. The finite connected input
profile is a review-only input source; completion holds both peers at input EOF.

Package from clean default-branch source with the exact committed engine pin:

```sh
python gbcllr/tools/package_game.py --manifest games.json --rom red=/owned/red.gb --rom blue=/owned/blue.gb --build-dir release-build --output dist
```

The packager builds optimized output itself and refuses quick or instrumented
release trees. It includes the app, runtime dependencies, licensed presentation
assets and mod plans, with no cartridge, firmware, saves or machine-local launch
configuration. `--review` stages an optimized candidate directory without
creating a release ZIP. `--allow-different-engine` permits a prepared engine
development review; production packages still require the exact default-history pin.

Existing consumers include:

- [Pokemon Red and Blue](https://github.com/mstan/PokemonRedAndBlueRecomp)
- [Pokemon Crystal](https://github.com/mstan/PokemonCrystalRecomp)

The engine uses CMake, Ninja and Python 3.11 or later. Desktop builds use SDL2
and a native desktop renderer. Preserve the consumer's recorded engine and dependency revisions.

Original cartridges remain read-only inputs. Generated guest code, firmware,
native saves, local QA records and captures stay outside this source repository.
Guarded loaded-cartridge and guest-RAM writes, runtime hooks and content overlays
are supported operations; native saves remain separate from disposable states.

Manifest format 2 requires a stable `id` declared in the title data, and adds
optional `name`, `hooks` (title-owned source paths), and each variant's `mod`
path to the existing `engine_revision`, `default` and
`games` fields. Each variant declares `title`, `model` (`dmg` or `cgb`), `sha256`
and `boxart`. All declared files stay within the title checkout. Metadata and
generated instruction code are emitted only into the build tree.

Titles moving from gb-recompiled may declare `legacy_preferences: true`.
This retains its keyboard/controller defaults and two binding slots for each
Game Boy button, plus alternate Menu, Save state and Load state bindings. The
extra bindings use recomp-ui's existing controller editor. Before a cartridge
has a `desktop.cfg`, the engine reads `runtime_prefs.ini` beside the executable
for these bindings and matching audio, window, palette, SGB and state-slot
settings. Existing gbcllr settings take precedence. The original preferences
file is never modified; unsupported keys are left there. This is a partial
preference importer, not compatibility with every old host feature or state.
The import works when the new build is installed into the old game folder;
it does not search elsewhere and is skipped on Android.

Hold Tab for fixed 2x turbo during local play, and release it to return to
normal speed. Its keyboard/controller binding is editable in Settings without
an extra page, speed slider or toggle mode. Audio follows the faster timeline.
Connected sessions retain their shared pacing. First-use legacy import also
preserves both fast-forward bindings, including an editable alternate row.
Profiles first saved before turbo existed import only those bindings from the
old preference file; their current settings are retained. Existing gameplay
and shortcut bindings take precedence over automatically added turbo bindings.
Clear the binding in Settings to turn turbo off. A bound turbo input works
independently of the saved shortcuts choice. Restore Defaults restores the
standard shortcut settings.

Titles declare their old save id in `legacy_save` (empty means none), such as
`Pokemon_Red_Blue` or `Megaman_Xtreme_2`. On first desktop Play with no current
save, the app automatically looks for `Pokemon_Red_Blue.sav` or
`Megaman_Xtreme_2.sav`, then the original cartridge header title plus `.sav`,
beside the selected cartridge, beside this program, in this program's immediate
sibling folders, then in the cartridge folder's immediate sibling folders.
Within a tier the old save id takes priority; the newest correctly sized,
readable candidate for that name wins. The original is kept and current saves
are never replaced. Publication uses the shared persistence core's atomic
creation transaction, so failed copies leave no partial current save.
The search runs once per profile, recorded by an empty `legacy-save-adopted`
file there: an old save is copied in at most once, clearing the save afterwards
starts fresh, and the launcher's save Import can bring a file in again.
Red and Blue each adopt the one old `Pokemon_Red_Blue.sav` on their own first
Play. Old save states are not imported. Each title's README states whether
old controls are imported or start fresh.

Optional `copied_code` cartridge data names original ROM `source`/`end` offsets
and a writable `destination`. The shared generator specializes those copied
instruction entries with opcode guards and live operand/bus reads, just like
the engine's existing copied-code coverage. No generated code is committed.

## Cartridge data and optional content

The player selects original cartridges in the normal launcher and Mods page.
Game code is compiled in the application. Extra presentation data is prepared
automatically from the selected original images, with progress shown during
Play preparation. A mod whose required data is unavailable is refused with a
clear error; turning the mod off permits stock play. The same rule applies to
starts without the launcher.

An optional build can also show data-only Visual Remix packages, which change
the finished picture only; see [docs/VISUAL_REMIX.md](docs/VISUAL_REMIX.md).

Title variants in `games.json` may declare these fields:

| Field | Meaning |
|---|---|
| `native_data` | Presentation format from the shared `tools/native_data_registry.py` registry. Readers, resources, runtime binders and checksums are declared once there. |
| `content_sources` | Optional source cartridges: a list containing `id`, friendly `name` and original-image `sha256`. Each current reader accepts one source. |
| `native_hooks` | Named lists of `[bank, address]` or `[bank, address, argument]` values supplied to a native service. These are title data; the original image stays unchanged. |
| `native_checkpoint` | Qualified checkpoint format: `frame-picture`, or `direct` (offline DMG rewind keeps whole checkpoints instead of reverse pages; Mega Man V declares it); empty uses the ordinary checkpoint path. |
| `dx_mod` | Optional independent native colour package, using the same path or `builtin:name` syntax as `mod`. |
| `legacy_extended_save` | Old Extended-content battery-save ID, imported to separate `extended-native.sav` progress. |
| `legacy_dx_save` | Old colour-content battery-save ID, imported to separate `dx-native.sav` progress. |

For noninteractive engineering runs, `--content-rom PATH` supplies an original
source cartridge declared by the title. Players use the file picker; they never
select extracted files or run a conversion script. Source-image paths are UTF-8
at launcher boundaries, and battery saves remain independent of derived caches.

Player data helpers are staged for the build's actual operating system and
architecture. Staging refuses a mismatched host interpreter. Linux packages
include the installed packages' licence texts and static-component attribution
under `licenses/linux`; SDK archives, compiler files and development Makefiles
are excluded from the converter runtime. Developer-only source-path provenance
stays in the build tree and is not included in the package.

Human review, preview and release candidates use `--quality optimized`.
`--quality quick` is available for agent-only engineering. Windows runtime
notices are checked by the `windows-runtime-notices-contract` CTest entry;
the notice tool also accepts `--program NAME` when an engine program has a
different filename. Unknown native files still refuse packaging.

## License

The engine's authored code is available under the MIT license. Third-party
components retain their own notices; see [THIRD_PARTY.md](THIRD_PARTY.md).
