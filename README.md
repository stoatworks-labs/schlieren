# schlieren

> **AI-assisted project.** This codebase was created with [Claude](https://claude.com/claude-code)
> (Anthropic), directed and reviewed by a human author. Its behaviour is measured rather
> than asserted: an offline harness drives the plugin's own class in a headless GL context
> and checks each claim. The pulse fronts sit at a + c t to under a pixel. The beam's
> projection of every pulse matches a brute-force line-of-sight integral to 2e-6 of its
> peak (2e-4 right at a Blast's shock front). Shocks form where weak-shock theory says, and
> the steepened waveforms agree with an independent Godunov solver and with closed forms.
> Every optic obeys its law pixel by pixel, and a rigid wall mirrors the field bit for bit.
> 23 negative controls and 16 one-character mutants prove the checks can fail. In
> Resolume on macOS it's only been driven through Arena's REST API: v0.1.1 loads in Arena
> 7.29, and its six presets are listed, recalled exactly and drawn there as stills on a test
> picture, never watched moving. No host has played it any music.
> On Windows v0.1.0 loads, registers and renders in Resolume Arena 7.27.1 on a machine with
> software rendering and no GPU or sound device, with every control as declared; how much of
> the rest that run could see is in Status. v0.1.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 9 checks and failed none (1 skipped).
> The full rundown is under [Status](#status), and there's a
> [user guide](docs/USER-GUIDE.md).

Pressure waves on the beat, seen through a schlieren camera, as an FFGL effect for
[Resolume](https://resolume.com) Arena and Avenue.

The [project page](https://stoatworks-labs.com/software/schlieren/) has the downloads and the [user guide](https://stoatworks-labs.com/software/schlieren/guide/).

![Concentric rings spreading from the middle of a blue kaleidoscopic clip: each ring is a band of light on one side and shadow on the other, the clip's lines bend where the rings cross them, and the newest ring is a bright knot at the centre](docs/hero.png)

<sub>One frame, rendered by `sztest`, the offline harness, not captured from Resolume.
Resolume's bundled `IntoTheGlow_02` on the defaults at 120 BPM, 2.8 seconds in: five
beats' worth of pulses in flight, the oldest nearly at the frame's edge.</sub>

<!-- downloads:start -->

## Download

**[v0.1.0](https://github.com/stoatworks-labs/schlieren/releases/tag/v0.1.0)** — prebuilt for macOS and Windows. Pick your platform:

<details>
<summary><b>macOS</b> — Universal (Apple Silicon + Intel)</summary>

| Build | Download | Size |
| --- | --- | --- |
| Universal (Apple Silicon + Intel) · .dmg disk image | [`schlieren-0.1.0-macos-universal.dmg`](https://github.com/stoatworks-labs/schlieren/releases/download/v0.1.0/schlieren-0.1.0-macos-universal.dmg) | 260 KB |
| Universal (Apple Silicon + Intel) · .zip archive | [`schlieren-macos-universal.zip`](https://github.com/stoatworks-labs/schlieren/releases/latest/download/schlieren-macos-universal.zip) | 219 KB |

</details>

<details>
<summary><b>Windows</b> — x64</summary>

| Build | Download | Size |
| --- | --- | --- |
| x64 · .exe installer | [`schlieren-0.1.0-windows-x86_64-setup.exe`](https://github.com/stoatworks-labs/schlieren/releases/download/v0.1.0/schlieren-0.1.0-windows-x86_64-setup.exe) | 240 KB |
| x64 · .zip archive | [`schlieren-windows-x86_64.zip`](https://github.com/stoatworks-labs/schlieren/releases/latest/download/schlieren-windows-x86_64.zip) | 135 KB |

</details>

All builds, checksums and release notes: [github.com/stoatworks-labs/schlieren/releases](https://github.com/stoatworks-labs/schlieren/releases).

macOS builds are signed and notarised and open normally. The Windows builds are unsigned, so SmartScreen warns once.

<!-- downloads:end -->

## The one idea

**A loudspeaker fires a pulse into the air on every beat, and you watch the clip
through that air.**

You can't see sound, but you can see what it does to light. A pressure wave squeezes
the air, squeezed air is denser, denser air has a slightly higher refractive index, and
light crossing it bends towards the dense side, by a few millionths of a radian. In 1864
August Toepler worked out that if you focus the light and put a knife edge where the
focus would be, those tiny bends turn into light and shade. That's a schlieren
photograph, and it's still how people take pictures of shock waves and gunshots.

So the plugin is the speaker, the air and the camera:

- **the speaker** is a 20 cm sphere firing a short pulse (a Pop, a Kick or a Blast) at
  the beat of Resolume's clock, or on onsets in the audio, or when you press Fire;
- **the air** carries it as a spherical sound wave, fading as 1/r. If it's loud, it
  steepens as it goes, because compressions travel slightly faster than sound and catch
  up with what's in front of them, until they become shocks;
- **the beam** sees the pressure integrated along its path, and is bent by its gradient
  in proportion to the Gladstone–Dale constant of air;
- **the optics** turn the bending into a picture: a knife edge, a colour filter, a
  shadow on a screen some distance away, or the clip seen as a backdrop through the air.

## What falls out

None of this is drawn. Each is the air or the optics doing what it does.

- **Rings on the beat.** Each one leaves the speaker at the moment the beat fell, placed
  inside the frame rather than snapped to it, and spreads at the speed of sound (slowed
  by the camera).
- **Light on one side, dark on the other.** A knife edge only catches bends towards it,
  so every ring is a raised band on one side and a trench on the other. Turn the knife
  and the lighting turns with it.
- **The way they fade.** A spherical pulse thins out as 1/r, but the beam crosses the
  whole shell, so on screen a ring fades as one over the square root of its radius.
- **Loud hits crack.** Push Loudness up, or shorten the pulse, and the fronts sharpen
  into shocks: a Pop becomes the N-wave you get from a gunshot, a Kick grows a sawtooth.
  With Accent and some audio, a hard hit is sharper than a soft one.
- **Echoes.** With Walls on Floor or Box, the frame's edges reflect. Each ring comes
  back off them, and the reflections cross each other.
- **Caustics.** With the Shadowgraph a screen's distance beyond, the bent light piles
  up into bright lines and leaves dark gaps, as light under a swimming pool does.

## Controls

| Group | |
| --- | --- |
| **Beat** | Fire On (Beat, Half Beat, 2 Beats, Bar, Onset, Off), Fire (a pulse now), Audio (Resolume's audio input), Threshold (how hard an onset must hit), Accent (0–30 dB: how much quieter the softest hit is than the hardest). |
| **Speaker** | Loudness (peak, 120–190 dB SPL at 1 m), Pulse (Pop, Kick, Blast), Length (0.05–20 ms, peak to trough), Speaker X, Speaker Y. |
| **Air** | Field Width (the frame, 0.5–50 m), Slow Motion (30–30 000×: the camera at 1 800 to 1 800 000 fps), Walls (Open, Floor, Box), Reflection (the walls' pressure reflection, 0–1), Clear (let every pulse go). |
| **Optics** | Optics (Knife Edge, Colour, Shadowgraph, Background), Knife Angle (0–360°), Sensitivity (the bend that doubles the light through the knife, or bent the other way cuts it to black, 50″ down to 0.05″), Distance (where the camera is focused, the screen is or the backdrop stands: 0, then 10 m to 100 km), Grey Field (mix in the bare schlieren field, so dark clips show rings too). |
| **Output** | View (Picture, Pressure, Deflection: the air on its own), Mix. |

The defaults are a starting pistol's crack, half a millisecond long at 165 dB, fired on
every beat from the middle of a 6 m stretch of air and filmed at 400×, through a knife
edge set to double the light at 12 arcseconds of bend and focused 150 m beyond the air.

Yes, 150 metres, and Distance goes to 100 km. Sound bends light by a few arcseconds,
so a pixel of warp needs a backdrop a long way off. Real background-oriented schlieren
uses distant hills, and NASA has photographed supersonic shocks against the desert
floor from a plane flying above them. The numbers in this plugin are what it takes,
not a dial turned up for effect.

## Presets in Resolume's preset menu

From v0.1.1, Resolume's own preset menu (the dropdown at the top of the effect's
panel) has six presets for SW Schlieren. Schlieren has no Preset control, so all six
are Arena-only:

- **Gunshot N-Wave**: a short Pop (0.2 ms) at 180 dB in open air, through the knife
  edge at twice the default sensitivity (6″), focused 150 m beyond. The fronts crack
  into the N-wave of a gunshot.
- **Colour Schlieren**: a 0.5 ms Pop at 170 dB in open air, through the colour wheel
  (6″) focused 150 m beyond, with Grey Field at 0.5 so the colours show on dark parts
  of the clip too.
- **Lab Photograph**: the classic grey plate. The same pulse through the knife edge
  (6″) with Grey Field at 1: the rings and none of the clip.
- **Pool Caustics**: the shadowgraph, its screen 1 km off, and a 0.5 ms Pop at 175 dB
  in open air. Bright lines and dark gaps.
- **Desert-Floor BOS**: background-oriented schlieren, the clip a backdrop 20 km behind
  the air, and a 2 ms Blast at 180 dB in open air. The backdrop ripples through the
  shocks.
- **Echo Chamber**: a box of rigid walls (Reflection 1) round a 3 m field, a pulse on
  the half beat, and the default 0.5 ms Pop at 165 dB through the default knife edge.
  The rings come back off all four edges and cross.

All six film at the default 400×, and all but Echo Chamber show the default 6 m of air.
They all fire on the beat (Echo Chamber on the half beat), so they move without any
sound; Accent and Threshold only matter once audio arrives. Recalling one sets Fire On,
so set it back to Onset afterwards if that's what you were using. On Shadowgraph and
Background how strong a given Distance looks scales with the output resolution, so Pool
Caustics and Desert-Floor BOS may want Distance nudged for your composition.
`presets/arena.json` has the exact names and values, and the
[user guide](docs/USER-GUIDE.md) says what each control does.

There's nothing to install: the first time Arena or Avenue loads Schlieren, it writes
them into `Documents/Resolume Arena/Presets/Video Effects/SW Schlieren/` (Avenue's own
folders in Avenue) before Resolume reads that folder. Loaded anywhere but Resolume, it
writes nothing. No preset touches Audio, Threshold or Accent (they're tuned to your
audio input), Speaker X or Speaker Y (that's your framing), View (a diagnostic), Mix or
Arena's own Opacity; Fire and Clear are presses, never stored. Any other control a
preset doesn't name goes back to its default. Schlieren only replaces a preset it wrote
and you haven't changed: edit one and yours stays, delete one and it stays gone. Delete
the `SW Schlieren` folder to get them all back, or set `STOATWORKS_ARENA_PRESETS=off` to
stop it writing anything.

## Status

**v0.1.1, and still early days.** v0.1.0, the first release, came out on 14 October
2026. v0.1.1 adds the presets above, and:

- **Accent and Threshold work the way Resolume draws.** Resolume draws every frame two
  or three times, for its preview, its output and its thumbnails, and each extra draw
  used to reset the audio follower. Every hit counted as the loudest, so Accent did
  nothing; the onset floor collapsed, so Threshold barely mattered and hi-hats fired
  pulses. The preview and the output could also fire on different frames. Now only the
  first draw of a moment moves anything. That's proven by the harness drawing every
  frame three times; nobody has played it music in Resolume yet.
- **Lighter on the GPU in Resolume.** A repeat draw reuses the pressure field the first
  draw built, so a box full of echoes at 4K, drawn three times a frame, takes about 4 ms
  of GPU time instead of about 10.
- **Keyed and soft-edged clips keep their colour at the edges**, and Grey Field over a
  transparent part of the clip is the grey at that opacity, no brighter than the opacity
  allows. Opaque clips come out exactly as before, to the bit.
- **It no longer leaves Resolume's drawing state changed**, when it loads and unloads as
  well as on every frame.
- **The log is written even if your home folder's name has an apostrophe in it**, and
  loading the plugin no longer runs a shell command.
- **No frame of air or beat is lost** in the first moments after it loads, while it works
  out whether the host counts time in seconds or milliseconds.

**macOS, v0.1.1 in Resolume Arena 7.29**: Resolume has only driven it through its REST
API. It loads, and every one of the six presets is listed under SW Schlieren and recalls
exactly the values `presets/arena.json` asks for, read back through the API. Each was
drawn there as a still on a test picture; none was watched moving, so the fixes above
are proven by the harness, not in Resolume.

### Measured offline, on macOS

`tools/verify.sh` passes on this machine (Apple Silicon, macOS 26) against a fresh
universal Release build. It runs every picture check at **two rasters**, 1280×720 and
320×180, and again on **Apple's software renderer** at 320×180 (all but `--instant`; see
Not established). From v0.1.1 it also runs them at 320×180 with **every frame drawn three
times** at one host time, as Resolume draws. What it establishes:

| check | result |
| --- | --- |
| `--air` | c = 343.2 m/s against √(γRT/M) = 343.23; ρ = 1.2040 against pM/RT = 1.2041; n − 1 = Kρ = 2.721e-4 against Edlén's standard air at 20 °C, 2.723e-4; 140 dB SPL = 200 Pa |
| `--steepen` | a Pop's shock forms between 0.95 s* and 1.1 s* of s* = 1/(κ P_a max f₀′); a top hat's shock within a cell of −L + √(2kLs) and its triangle within a cell's shift; an N-wave's length within a cell of L√(1 + 2ks/L); Pop, Kick and Blast within Godunov's own error of a 2400-cell Godunov solve |
| `--beat` | Beat, Half Beat, 2 Beats and Bar on the host's clock and the plugin's own: every pulse leaves within **6e-14 s** of its beat |
| `--abel` | Pop, Kick, Blast, a shocked Pop at 185 dB and a top hat: **0 of 2048** table texels outside their bound against a brute-force Gauss–Legendre line of sight (worst 2e-6 of the peak, 2e-4 at a Blast's shock front); the top hat's flat top is acosh to 3e-14 |
| `--field` | open air and a box of six images, both rasters: **0 of 14 651** sampled pixels outside their bound (worst 1.8e-5 of the peak) |
| `--speed` | at 0.69, 1.26 and 1.84 m the front lies between the last pixel that moved and the first that didn't, both rasters |
| `--spreading` | the steepest gradient at 2.8, 5.6 and 11.2 m falls as R^−0.522 (theory −0.5, tolerance 2w/R = 0.1) |
| `--knife` | knife at 0°, 90° and 210°, both rasters: **0 of 6180** pixels outside clamp(1 + ε·k/ε_c, 0, 2), hundreds of them at the clamp |
| `--colour` | the wheel passes the clear middle's light on average, opposite deflections are complementary and a 120° turn cycles the channels, at every sampled pixel |
| `--shadow` | the first-order law I/I₀ − 1 = −L∇·ε within its second-order bound everywhere; a screen that bends by a fifth keeps the frame's light to **1.000001** |
| `--background` | the backdrop seen displaced by L ε at 20 km, up to 76 px, within its bound at every sampled pixel (worst 0.18 px) |
| `--walls` | a rigid floor: the field either side of the edge **bit-identical**; a box's four walls to 5e-4 of 350 Pa m |
| `--audio` | six kicks, six pulses, each on its kick's frame, none from the cold start; Accent puts soft hits 12 dB under hard ones; with no audio every pulse is at Loudness; from v0.1.1, five frames with no time in them release nothing (v0.1.0's follower jumped to full scale and dropped the latched kick to nothing) |
| `--resize` | a new raster is the same air (**0 bytes** differ) |
| `--state` | a host state that is none of the defaults (textures on units 0–3 with unit 3 active, its own program, vertex array and array buffer, blend, depth, scissor, culling and a colour mask, pack and unpack buffers, odd row lengths and skips, a clear colour and a read framebuffer) comes back **unchanged** from every draw, and from v0.1.1 from InitGL and DeInitGL too, and **0** floats of the picture differ from a clean host's. v0.1.0 handed it back changed on 6 of 6 draws and from InitGL, and a bound unpack buffer spoilt 220 125 of 230 400 floats of its picture |
| `--instant` | from v0.1.1: every frame drawn three times at one host time is every frame drawn once, **0** of 230 400 floats different, the same pulses at the same levels and the same onsets, in three scenes (Onset on the harness's music with Accent at 30 dB, the beat with music, Half Beat in a box with Fire and Clear pressed), and the field is built once an instant; a control or the raster changed between two draws builds it again (**0** of 300 draws differ from building it on every draw); 12 draws on a stopped clock move nothing, and past 8 the draws count again. v0.1.0 on Onset: 28 063 floats differed and 20 pulses fired against 19. GPU only |
| `--clock` | from v0.1.1: milliseconds from 88 113.55 s (as Arena 7.29 on the Mac sends them) and seconds from 0, the unit not declared, every instant drawn three times: the vote settles on the right unit, the three draws never disagree about the air, every frame moves it by exactly one host frame, the frame the unit is settled on included (worst 1.5e-9 of a frame), and the pulses leave within 2e-14 air seconds of a declared clock's. v0.1.0: 8 disagreements and 4 frames that lost a whole frame of air |
| `--keyed` | from v0.1.1: premultiplied in and out. A clip at half coverage comes out exactly half the opaque one, rings and all, through all four optics (worst **0** levels; v0.1.0 up to 5.8), and a transparent clip under Grey Field 0.1, 0.5 and 1 is the bare field at that coverage, exactly (v0.1.0: 28 levels too bright at 0.5); both rasters |
| `--construct` | from v0.1.1: 50 constructions, the first in 15 µs (bound 1 ms), none of them making the log folder; InitGL makes it through a path with a quote and a space in it and writes the log (v0.1.0 wrote no log under that path) |
| `--names` | every control's name unique, within FFGL's 16 characters and distinct as Arena addresses them; from v0.1.1 also none called Opacity, which Arena takes, by name, for its own fader |
| three times a frame | every GL check above but `--construct` passes again at 320×180 with `--repeat 3`, and three films (Onset on music with Accent, Half Beat on music, a box on the shadowgraph), 120 frames each, are **byte for byte** the same drawn three times a frame as drawn once |
| `--negative` | **23** deliberately wrong models, **23** caught |
| mutation | **16** one-character mutants of the shipped GLSL and C++, **16** caught |
| `tools/sweep.py` | all **21** controls it can move measurably change the picture; the 22nd, Audio, is the input Threshold and Accent are swept through |
| shaders | all 4 compile through `glslc`, not merely through Apple's driver |
| the bundle | universal (`x86_64 arm64`), exports `plugMain`, ad-hoc signs; `oxbow` reports `SW Schlieren` / `SZ01` / `effect` and renders 120 frames through `plugMain` |
| Arena presets | from v0.1.1: the preset XML compiled in is what `presets/arena.json` says (the preset kit's `build . --check`) |

Render cost, GPU time by `GL_TIME_ELAPSED`, median of 120 frames after a warm-up, on a
GPU shared with other work, so the small numbers wobble from run to run: at the defaults
(120 BPM, about eleven pulses in flight), **0.43 ms** at 720p, **0.54 ms** at 1080p and
**1.91 ms** at 4K. Half Beat in a box of rigid walls with the shadowgraph, up to 107
images in flight: **0.60**, **1.10** and **4.04 ms**. That's one draw a frame.

Resolume draws each frame two or three times. Drawn three times at one host time
(`--bench --repeat 3`, two runs each), v0.1.1 builds the field once and reuses it: at
the defaults **0.27–0.30**, **0.54** and **1.97–2.01 ms** (v0.1.0: 0.69–0.70, 1.13–1.22
and 3.68–3.84), and in the box **0.58–0.61**, **1.14** and **4.16–4.26 ms** (v0.1.0:
1.63–1.75, 2.85–3.27 and 9.88–9.93). macOS figures only.

### Not established

**In Resolume on macOS it's only been driven through Arena's REST API** (above): it
loads, and its presets list, recall and draw as stills. Everything in the table was
compiled, rendered and measured offline against the plugin's own class in a headless
CGL context, plus an `oxbow` load. On a Mac, I haven't seen how the 22 controls read in
Arena's inspector, how Fire On follows Arena's transport or how the rings move in Arena's
own window. No host anywhere has played it any music, so how Accent and Threshold behave
on Resolume's own FFT is untested; v0.1.1's fix for them is proven by the harness drawing
every frame three times, not in Resolume.

Apple's software renderer doesn't always draw an instance's first frame, or its first
after a raster change, the same way twice: in 3 of 6 runs 1 or 2 of 300 draws differed,
with v0.1.0's code too, and this Mac's GPU never did (20 runs of 20). So `--instant`,
which compares two instances bit for bit, runs on the GPU only.

On Windows, v0.1.0's x64 build loads, registers and renders in Resolume Arena 7.27.1 on the
fleet's Windows machine, which has software rendering (Mesa llvmpipe), no GPU and no
sound device. It passed all 9 of the fleet's Arena checks that can run there (the audio
one is skipped): every control as declared, by name, order, type, range and default, and
nothing in Arena's log. Eight controls measurably changed the picture there in one run (Loudness,
Field Width, Sensitivity, Distance, Grey Field, View, Mix and Arena's own Opacity), and nine
in the formal run on the build being released, where Pulse joined them. The rest that act
on the rings (Fire On, Length, the speaker's position, Slow Motion, Walls, Reflection,
Optics and Knife Angle, and Pulse in the first run) came back too close to call rather than
dead: with a pulse on every beat the air never sits still between two of the gate's
grabs, so it can't tell a control's change from the rings moving. Threshold, Accent and
the Audio input need sound, which that machine hasn't got. v0.1.1 on Windows:
Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 9 checks and failed none (1 skipped).

Weak-shock theory is honest up to about a third of an atmosphere at the speaker's
surface. That's about 165 dB at 1 m, which is where the default sits; past roughly
170 dB (over half an atmosphere at the surface) it's a good look rather than a
prediction. Reflections are superposed linearly, so shocks meeting their own echoes do
nothing clever. AGENTS.md lists every approximation.

There's a [user guide](docs/USER-GUIDE.md). No OpenFX port, and no Preset control: the
six presets are only in Resolume's own menu. The browser demo is below.

## Build

macOS (universal: Apple Silicon and Intel):

```bash
git clone --recurse-submodules https://github.com/stoatworks-labs/schlieren
```

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
```

```bash
cmake --build build
```

```bash
cmake --install build
```

The last one copies `Schlieren.bundle` into `~/Documents/Resolume Arena/Extra Effects`.
Restart Arena and it's under Effects as **SW Schlieren**.

Windows needs Visual Studio 2022 and vcpkg (for GLEW); see `.github/workflows/ci.yml`.

## Building and testing

```bash
tools/verify.sh
```

That's the whole lot: a fresh universal build, every check at two rasters and on the
software renderer, every check again with each frame drawn three times, the constructor
and the log folder, the negative controls, the mutants, the sweep for dead controls, the
bundle's architecture and plist, an ad-hoc signature, a host's view of it through
`oxbow`, the Arena presets and the render cost. `CLAUDE.md` lists the checks one by one.

The presets in Resolume's menu are written by hand in `presets/arena.json`.
`arena_presets.py build .`, from the fleet's preset kit
(stoatworks-backend/resolume-presets), turns that into the XML under `presets/arena/`,
which is committed and compiled into the plugin, and `tools/verify.sh` checks it is
current.

Render a frame of your own:

```bash
./build/sztest --out /tmp/schlieren.png --set "Optics=Colour" --set "Grey Field=1"
```

## Browser demo

**<https://schlieren-demo.stoatworks-labs.com/>** runs the plugin itself, not a port of it:
`source/Schlieren.cpp` and everything it calls (the air, the acoustics, the audio analyser,
the parameter table), with the FFGL SDK classes it uses, compiled unmodified to WebAssembly
by `demo/tools/build-wasm.sh` (emscripten) and drawing with its own GLSL in WebGL2. The
one piece left out is the preset installer, which has no Resolume folder to write to
there; a stub that does nothing stands in for it. The
panel is read back from the plugin's own declarations. The page is the host, and a thin
one: its tempo is a BPM clock it keeps itself (a Host BPM field, 120 to start with), handed
to the plugin as Resolume hands over its transport; there's no audio, so Fire On Onset
never fires and Accent does nothing, as in Resolume with nothing routed; Fire and Clear
are buttons; the clock is the browser's; the clip is generated in the page; and five GL
entry points are translated for WebGL2 (`demo/wasm/gl_shim.cpp`). It needs
`EXT_color_buffer_float`, because the pressure is a float texture the plugin renders into.

`tools/verify.sh` fails if `demo/shaders.js` or any input of the `.wasm` has drifted from
`source/`. `demo/tools/crosscheck/crosscheck.mjs` renders five schedules through the page's
WebAssembly in headless Chrome and through `sztest`, and compares the frames. On
28 October 2026, against an `sztest` built with `-ffp-contract=off` (WebAssembly has no
fused multiply-add), every frame agreed to within a level in 255 on this Mac's GPU and two
on SwiftShader, with the same pulses and images in flight. Against the default Apple
Silicon build, which fuses them, a Blast's shock fronts land a pixel apart and 2.9% of that
frame differs by more than 8 levels, which is exactly how far the plugin's own Apple
Silicon build is from its own build without fusing. On 29 November 2026, for v0.1.1, it
was run against the default build only: four of the five schedules agreed within two
levels and the Blast differed as before (2.88% of pixels by
more than 8 levels). The strict build wasn't run again, so that isn't a pass. It's a demo,
not the plugin; the page lists everything it doesn't reproduce.

## License

MIT. See [LICENSE](LICENSE) and [ATTRIBUTIONS.md](ATTRIBUTIONS.md).

<!-- attributions:start -->
This project is built on other people's work — see [ATTRIBUTIONS.md](ATTRIBUTIONS.md).
<!-- attributions:end -->
