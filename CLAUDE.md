# schlieren

Pressure waves on the beat, seen through a schlieren camera, for Resolume
Arena/Avenue, as an FFGL effect. A loudspeaker fires a spherical sound pulse on
every beat; the clip is seen through that air. C++/GLSL, CMake MODULE →
universal `.bundle` (macOS) + Windows `.dll`. MIT. ID `SZ01`, display name
`SW Schlieren`.

Read `AGENTS.md` before touching the steepening (the hull), the shell's
simplification, the projection table's mapping or the composite's stencils.

## Commands (CMake)
- Configure: `cmake -B build -DCMAKE_BUILD_TYPE=Release`
- Fast dev build: add `-DCMAKE_OSX_ARCHITECTURES=arm64`
- Build: `cmake --build build`
- Install to Resolume: `cmake --install build` (writes into Arena's Extra Effects)
- Render offline: `./build/sztest --out /tmp/frame.png` (the defaults at 120 BPM, 2.5 s in)
- List parameters: `./build/sztest --list`
- Set anything by name: `./build/sztest --set "Optics=Shadowgraph" --set "Grey Field=1"`
- Press something later: `./build/sztest --at 100 "Fire=1"`; music in the Audio buffer: `--kicks`
  (with `--out`, `--film` and `--pipe`)
- Draw every frame N times at one host time, as Resolume does: `--repeat N` (any mode, any check)
- Film: `./build/sztest --film 600 --size 1280x720 --script cues | ffmpeg -f rawvideo -pix_fmt rgba -s 1280x720 -r 60 -i - out.mp4`
- A clip through it: `ffmpeg -i in.mov -vf fps=60 -f rawvideo -pix_fmt rgba - | ./build/sztest --pipe --size WxH | ffmpeg …`

## Verify
- Everything: `tools/verify.sh` (a few minutes: fresh universal build, every
  check at 1280x720 and 320x180, again on Apple's software renderer (all but
  `--instant`), every GL check again at 320x180 with `--repeat 3` plus three films
  drawn once against three times, `--construct` with a quote in the log path, the
  negative controls, 16 mutants, the sweep, lipo, plist, ad-hoc signature,
  `oxbow probe` and `selftest`, the Arena presets, the bench)
- **The air** (no GL): `--air` (the constants from the ideal gas and Edlén),
  `--steepen` (shocks: the closed-form top hat and N-wave, Godunov, s*),
  `--beat` (a pulse leaves on the beat, placed inside its frame).
- **The beam**: `--abel` (the table against a brute-force line of sight),
  `--field` (the pressure texture, every image summed), `--speed` (a + c t),
  `--spreading` (R^-1/2 in projection).
- **The optics**: `--knife`, `--colour`, `--shadow`, `--background`; `--walls`.
- **The rest**: `--audio` (also five frames with no time in them release nothing),
  `--resize`, `--state` (a dirtied host through every draw, and through InitGL and
  DeInitGL with its own VAO and array buffer bound: every item handed back, the
  picture a clean host's), `--cues`, `--names` (unique, ≤ 16 characters, none called
  Opacity).
- **The host's habits** (v0.1.1): `--instant` (three draws an instant = one, bit for
  bit, the field built once, a control or raster change between draws builds it
  again, a stopped clock moves nothing; GPU only, Apple's software renderer doesn't
  always draw a first frame the same twice), `--clock` (ms from 88 113.55 s and
  seconds, undeclared, three draws an instant: the same air as a declared clock, one
  host frame a frame, the settling frame included), `--keyed` (premultiplied in and
  out: half coverage is exactly half; a transparent clip under Grey Field is the bare
  field at that coverage), `--construct` (the first constructor under 1 ms and no log
  folder; InitGL makes it through a path with a quote; run it alone, as the first
  thing the process constructs).
- The checks can fail: `--negative` (23 wrong models), `tools/mutate.sh` (16 mutants).
- No dead controls: `python3 tools/sweep.py` (21 swept, all live; the 22nd
  control, Audio, is driven through Threshold and Accent; `--bare` lists the four
  that need a context).
- Render cost: `./build/sztest --bench` (`--repeat 3` for Resolume's three draws a frame).
- The Arena presets are current: verify.sh's "Arena presets" step runs the kit's
  `arena_presets.py build . --check` (kit path overridable with `ARENA_PRESETS_KIT`;
  skipped loudly without the backend checkout).

## Arena presets
- SW Schlieren (`presets/arena/Video Effects/SW Schlieren/`) has six, all Arena-only
  (there is no Preset control): Gunshot N-Wave, Colour Schlieren, Lab Photograph,
  Pool Caustics, Desert-Floor BOS, Echo Chamber. Ledger `SZ01`
  (`arena_presets_embed(schlieren_core … SZ01)`).
- **`presets/arena.json` is hand-written.** Edit it, then
  `python3 ~/Projects/infrastructure/stoatworks-backend/resolume-presets/arena_presets.py build <worktree>`
  for `presets/arena/**.xml`, compiled in by `cmake/ArenaPresets.cmake`. Commit both:
  the build only embeds the XML. Choices are by option NAME, looked up in
  `presets/arena-schema.json`.
- `keep`: Audio, Threshold, Accent, Speaker X, Speaker Y, View, Mix, Opacity. Fire and
  Clear are events, never stored; the About block is never carried. A control a
  preset doesn't name goes to its default.
- `presets/arena-schema.json` is `arena_presets.py harvest <worktree>` against a
  running Arena; redo it when a control changes. `check` and `shots` need Arena
  restarted on the new build.
- `source/ArenaPresets.{h,cpp}` and `cmake/ArenaPresets.cmake` are vendored by the
  kit's `sync.sh`; edit the master. The constructor calls `installBundled`, which
  writes only inside Arena/Avenue, once per process, and never deletes: keep preset
  names stable once shipped. The demo's wasm links `demo/wasm/arena_presets_stub.cpp`
  instead.

## Notes
- **Two clocks.** Beats arrive on the host's, pulses live on the air's (host ÷
  Slow Motion). A pulse is stamped with the air time it left the cone; a beat is
  placed where it fell INSIDE its frame.
- **The shells are CPU, the light is GPU.** `Air::Build` steepens each pulse
  (cached until its age moves 0.2%), lays it out in radius, simplifies it to
  ≤ 256 vertices and picks the images worth sending (≤ 128 terms). The GPU
  does the Abel transform per pulse into a 2048-texel table, sums the terms per
  pixel, then the optics.
- **The table is uniform in q = sqrt( R − rho )**, not in rho: a shock front's
  projection goes as sqrt( R − rho ), which is then a straight line in the table.
  Read by `texelFetch` and a hand lerp, never the sampler.
- **The deflection is a central difference over two pixels** of the field
  pass's P, which carries a one-pixel margin so the frame's edge is central too.
  At Distance 0 that is the texels themselves, exactly.
- **No trig in the GLSL.** The knife's direction comes from the CPU; the colour
  wheel is three dot products; `log1p` is a series below 1 (GLSL promises `log`
  only 2^-21 absolute near 1).
- All host parameters are 0..1 and mapped in `Controls.cpp`; options hold the
  element index; Fire and Clear act on the rising edge.
- **Repeat draws:** Resolume draws every instant 2+ times at one SetTime. A draw whose
  host time moved by less than `kRepeatSeconds` (0.0005) moves nothing (clock,
  analyser, Fire, Clear, onsets, air) for up to `kMaxRepeats` (8) in a row; more is a
  stopped clock and every draw counts again. A repeat reuses the field the counted
  draw built unless `FieldKey` changed: **anything new the field is built from goes in
  `FieldKey`** (negative control `kClockHookStaleField`).
- **A one-pole must not move when no time passes.** `dt > 0 ? 1 − exp( −dt/τ ) : 1`
  takes a whole release on every repeat; `Audio.cpp`'s coefficient is 0 at dt 0 and
  only the very first frame snaps.
- **The frame the clock unit is decided on steps by hostDelta × scale**, the host's own
  frame: never 0 and never across the wall and host clocks.
- **The clip is premultiplied.** The composite unpremultiplies before `toLinear`,
  weights Grey Field by coverage and outputs alpha = coverage; opaque clips are
  bit-identical to v0.1.0.
- **`HostGLState` (`GLState.h`, the fleet's; it replaced radar's `ScopedGLState`)**
  wraps InitGL, ProcessOpenGL and DeInitGL: saved on entry, restored on every return.
  `ffglex::Scoped*` bindings reset to 0 and `FFGLScreenQuad::Initialise` leaves the
  VAO and array buffer at 0, so InitGL and DeInitGL need it as much as a draw does.
- **Never call `diag::init` from the constructor**; InitGL does, and the folder is made
  by mkdir(2), never a shell. Inside Arena/Avenue the first constructor also runs the
  preset installer, whose logger opens the log itself, so there the constructor does
  touch the disk.
- Swapping old and new sources for a proof: delete the `.o` files, don't `touch` (a
  same-second touch left objects built against the other `Schlieren.h`; sztest crashed).
- GLSL reserved words (`patch sample input output filter common active half
  layout flat packed`, `noise1`–`noise4`) must not be identifiers; `verify.sh`
  greps for them.
- Override `SetTextParameter` to return `FF_SUCCESS` for the About block, or no
  host can instantiate the plugin.
- `schlieren_core` is an OBJECT library: the plugin registers itself from a
  file-scope constructor nothing references.
- The macOS build must be universal. Check with `lipo`, never the build log.
- Public at github.com/stoatworks-labs/schlieren and registered on the website
  (https://stoatworks-labs.com/software/schlieren/, the guide at `.../guide/`).
  v0.1.0 (2026-10-14) is the first release; v0.1.1 next (the Arena presets and the
  host fixes).
- Generated, do not edit: `source/StoatworksAbout*.h` (stoatworks-backend's
  `sync-about.py`: four buttons, User guide, Project page, Source on GitHub,
  Support the work), `ATTRIBUTIONS.md`, `.github/FUNDING.yml` and the issue
  forms (the backend's sync scripts), and the README's downloads block
  (`gen-downloads.py`, after the tag). Edit the sources in the backend.

## Not done yet
- **In Resolume on macOS, only driven through REST**: v0.1.1 loaded in Arena 7.29, all
  six presets listed and recalled exactly (`arena_presets.py check`) and drawn as stills
  (`shots`), never checked moving. No host has played it any music.
- Windows: v0.1.0 gated in Arena 7.27.1 on win-lab (llvmpipe, no sound): 9 passed, audio
  skipped; 8 controls live (9 in a second run), the other ring controls inconclusive (the air never
  stands still), none dead; plugin-bench `arena/expect/schlieren.json`. v0.1.1 on
  Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 9 checks and failed none (1 skipped).
- Apple's software renderer doesn't always draw an instance's first frame (or its first
  after a raster change) the same twice, old code too; the GPU never did. So
  `--instant` is GPU only. Found, not fixed.
- No OpenFX port, no video, no Preset control (the six presets are Arena-only). The
  user guide is `docs/USER-GUIDE.md`.

## Browser demo (`demo/`)
- Live at https://schlieren-demo.stoatworks-labs.com/ (Worker `schlieren-demo`, a zone
  route plus a proxied AAAA 100:: record; `.github/workflows/deploy.yml` deploys a push
  to main). It runs the plugin's C++ as WebAssembly with its own GLSL; AGENTS.md has
  what it substitutes (tempo, no audio, five GL entry points) and why.
- After changing a shader: `python3 demo/tools/check_shaders.py --write`. After changing
  anything in `source/` (a comment in a header too: every `source/*.h` is hashed):
  `demo/tools/build-wasm.sh` (emscripten), and commit
  `demo/schlieren-core.{js,wasm}` and `demo/wasm/inputs.sha256`. `tools/verify.sh` fails
  until both are done.
- Never edit `demo/vendor/`: it is stoatworks-backend's `resolume-demo/kit`.
- Look at it: `python3 -m http.server 8722 --directory demo`, then open it; check the
  console, that a ring leaves on every beat and that a control moves the picture.
- Crosscheck against sztest (needs Chrome and a strict build, a few minutes):
  `cmake -B build-strict -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS=-ffp-contract=off`,
  `cmake --build build-strict --target sztest`, then
  `node demo/tools/crosscheck/crosscheck.mjs --sztest build-strict/sztest --native build/sztest`
  (`--gpu` for the GPU instead of SwiftShader). All five scenarios must be `ok`.

## Diagnostics

`source/Diag.{h,cpp}`: log file only, no crash handler (this runs inside Resolume).
The folder (mkdir(2), a component at a time) and the file are made on the first line
logged: InitGL's, or inside Arena/Avenue the preset installer's from the first
constructor.

    ~/Library/Logs/schlieren/schlieren.YYYY-MM-DD.log
    %LOCALAPPDATA%\schlieren\logs\schlieren.YYYY-MM-DD.log

`SCHLIEREN_LOG_DIR` overrides the folder.
