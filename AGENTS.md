# AGENTS.md: Schlieren

The why. `CLAUDE.md` has the commands; `README.md` the claims and the numbers.

Public at github.com/stoatworks-labs/schlieren, released at **v0.1.0** on 2026-10-14.
**v0.1.1** adds Arena-native presets (six, *Arena-native presets* below) and the fixes
under "Resolume's habits, found for v0.1.1" in the traps. On macOS Resolume has only
driven it through its REST API (the presets); v0.1.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 9 checks and failed none (1 skipped).

## The idea

Allan asked (2026-10-13) for "a new sound reactive resolume plugin, which creates
pressure waves to the beat of the music". Pressure waves are invisible; the way
anyone has ever seen one is a schlieren photograph. So the plugin is the whole
chain, with nothing drawn:

1. **The speaker** (`Acoustics.cpp`). A sphere of radius a = 0.1 m whose far
   field is a monopole's, exact in linear acoustics: p = ( a / r ) P_a f( τ ),
   τ = t − ( r − a ) / c. Three waveforms, each with zero net impulse (the
   pressure is the cone's acceleration, and a cone that comes back to rest has
   accelerated by nothing overall): Pop (a Gaussian velocity pulse), Kick (a
   decaying sine started smoothly, as the derivative of the cone's velocity) and
   Blast (Friedlander, b = 1, the one decay with zero impulse).
2. **Steepening.** Weak-shock theory for a spherical wave: along the age
   variable s = a ln( r / a ) the waveform obeys the inviscid Burgers equation.
   `Steepen()` takes its entropy solution as the Lax–Oleinik minimiser, from the
   lower convex hull of H = s W + Y²/2 over the samples. A long hull edge is a
   shock at the equal-area position; the states either side are read where the
   characteristic map crosses it.
3. **The air** (`Air.cpp`). Pulses fire on the host's beat (placed inside the
   frame), on onsets, or on Fire; each becomes a shell in radius, simplified;
   the walls are the speaker's images.
4. **The beam** (`Shaders.cpp`, abel + field). P( ρ ) = ∫ p dz, an Abel
   transform, in closed form per segment of the shell's polyline, into a table
   per pulse; then summed over images per pixel.
5. **The optics** (composite). ε = ( K / c² ) ∇P, the Gladstone–Dale constant
   over c², as a central difference over two pixels. Then a knife edge, a colour
   wheel, a shadowgraph screen at Distance, or a backdrop at Distance.

## Decisions taken without asking (the brief says decide and write it down)

- **Name and id.** `SW Schlieren`, `SZ01` (SC01, SL01 and SN01 are taken), bundle
  `com.stoatworks.ffgl.schlieren`, harness `sztest`. `stoatworks-labs/schlieren`
  did not exist on 2026-10-13.
- **The one cheat: slow motion.** Sound gets from the middle of a 6 m frame to
  its edge in 9 ms (across the whole frame in 17.5). The camera
  is a high-speed one (Slow Motion 30–30 000×, i.e. 1 800 to 1 800 000 fps played
  at 60), but the beats arrive in real time: each real beat launches a pulse that
  is then watched slowed. Physically the beats would be 1.25 ms apart in the air
  at 400×; nobody wants that.
- **Real units, honest ranges.** Loudness is peak dB SPL at 1 m (120–190). The
  deflections a real pulse makes are microradians: the default 165 dB pulse at
  2 m bends light by a few arcseconds, which is why real schlieren systems are
  sensitive to fractions of one. Sensitivity is that, in arcseconds (50″ → 0.05″).
  **Distance runs to 100 km** because a pixel of warp from a few arcseconds needs
  a backdrop kilometres away; real background-oriented schlieren uses distant
  terrain for the same reason (NASA's airborne BOS photographs shocks against the
  desert floor). Nothing is scaled to make it look better: the numbers are what
  it takes.
- **Length** is the time from the compression's peak to the rarefaction's trough
  for every shape (Pop: 2σ; Kick: half the period of its sine; Blast: 2 t+), so
  one Length is one size of ring. The Kick's own pressure peak and trough are
  0.73 Length apart (at 0.19 and 0.92), because its sine starts smoothly.
- **The defaults** were chosen by eye (fiche's first look got "try again"): a
  0.5 ms Pop at 165 dB on every beat from the middle of a 6 m field at 400×,
  through a knife edge (12″ doubles the light) focused 150 m beyond: glassy embossed
  rings with the clip bent through them, not saturated. 2000 m and 5″ were
  tried first and washed the clip out.
- **Grey Field** mixes the bare schlieren field (code 0.5) into the slide, so a
  dark clip still shows rings; 1 is a classic grey schlieren photograph.
- **Accent** only applies when audio is routed. With nothing routed, every pulse
  is at Loudness, rather than at Loudness minus 30 dB because silence is quiet.
- **Limits.** 24 pulses (the oldest go first), 128 terms (the weakest go first,
  counted in `Plan::dropped`), images to order 6, a shell to 256 vertices.
- `StoatworksAbout.h` and `ATTRIBUTIONS.md` started as hand copies from fiche,
  with `guide = ""` and so no guide button, as graticule did. Since registration
  (2026-10-14) `StoatworksAbout.h` is generated by stoatworks-backend's
  `sync-about.py`, with four buttons (User guide, Project page, Source on
  GitHub, Support the work), and `ATTRIBUTIONS.md`, `.github/FUNDING.yml` and
  the issue forms come from the backend's sync scripts. Edit them there, never
  here. The user guide is `docs/USER-GUIDE.md`.

## The traps actually hit

Ordered by how much they would have cost.

**A shock's state is not its foot vertex's.** The hull gives the shock's position
exactly, but the state either side was first taken as ( X_s − Y_v ) / s at the
hull vertex v. The true foot is where the tangent touches H, generally inside a
cell, and the error is up to a cell over s, which is most of the jump while the
steepening is only a few cells old. A barely-steepened top hat's front came out
as a jump from 1.026 to −0.026. The fix reads each state where the characteristic
map, exact and linear on each cell, crosses X_s. `--abel`'s top hat found it.

**A fan meeting a shock.** A jump in the waveform (the top hat's back edge) is
a rarefaction fan; its two samples' characteristics span it. The first version
clamped the fan's top vertex onto the shock, which made the fan too steep and the
impulse 1.73 times what it should be. Godunov did not catch it, because no
shipped shape has a fan; the closed-form top hat did. The fan is now cut where
it meets the shock.

**A simplifier must not bridge silence.** Douglas–Peucker joined the padding's
zeros to the first audible sample with one chord, within tolerance everywhere,
and so put a hair of pressure up to 2.6 mm *ahead* of the wavefront, where nothing
has arrived. `--speed` found it. The edges of silence are now always kept.

**Sample where the cone first moves.** The steepening grid started at −pad, so
θ = 0 fell between samples and the front's foot was up to a sample early. The
grid is shifted to put a sample at θ = 0.

**A shock front outruns sound.** A Blast's front is a shock and moves at c plus
half its strength (Rankine–Hugoniot), 0.07 px ahead of a + c t at 125 dB.
That is physics, not a bug: `--speed` measures c on a Pop, whose leading foot
is at zero pressure and travels at exactly c.

**A check that shares a constant with the code is blind to it.** The reference
projection first used the shell's own gain, 2 a P_a, so a wrong gain was wrong
on both sides. It now takes its pressure from the pulse's dB at 1 m. Likewise
the air's constants are checked against the ideal gas and Edlén's refractive
index (`--air`), not against themselves.

**An unbounded loop in the render thread.** `ShellAt` doubled its tolerance
until a shell fitted 256 vertices; jumps are always kept, so a shell with more
than 256 of them looped for ever. A mutant (radii reversed: every vertex a
"jump") found it. It now stops at the peak and thins evenly.

**`mutate.sh` under pipefail (FLEET-WIDE).** A mutant that times out (counted as
caught) prints no FAIL line, so the summary's `grep` exits 1 and `set -euo
pipefail` ends the script there, with no summary and no error. fiche's copy has
the same line; it never fired there because none of its mutants timed out.
Fixed here with `{ grep … || true; }`.

**Names the SDK already has.** `ParamInfo` is `CFFGLPluginManager::ParamInfo`
inside the plugin class (ours is `ControlInfo`); an option enum and a struct
can't both be `Pulse` (the enum is `PulseKind`).

**The harness's music was too clean.** Kicks on silence clear any onset
threshold, so the sweep called Threshold dead. Real music has a busy floor;
`--kicks` now has a hi-hat with a fresh level every frame.

**A pulse that leaves the frame is let go** (when its interior can no longer bend
the light by a thousandth of what would show). `--spreading` waited for a ring to
reach 11 m in a 6 m frame and waited for ever; it uses a 50 m field.

### Resolume's habits, found for v0.1.1

Each was a real defect, and each has a check that fails on v0.1.0's code (the
numbers in brackets are v0.1.0's).

**A one-pole that snaps when no time passes takes a whole release on every
repeat draw.** `Audio.cpp`'s coefficient was written `dt > 0 ? 1 − exp( −dt/τ ) : 1`.
Resolume draws each instant two or three times at one SetTime, so every extra
draw had dt = 0 and snapped: the normalising peak fell to the current level (every
hit read as full scale, so Accent did nothing), the latched kick fell to nothing,
and the onset detector's adaptive floor fell to zero (Threshold barely mattered;
the hi-hat fired pulses). Now no time is no change (0), and only the very first
frame snaps (`primed`), because it has nothing to filter from. `--audio` holds the
analyser through five frames with dt = 0 (level 0.9878 → 1.0000, latched kick
0.8948 → 0); negative control `kClockHookSnapAudio`.

**A repeat moves nothing.** The fleet's guard, in `SchlierenPlugin`: a draw whose
host time moved by less than `kRepeatSeconds` (0.0005) is a repeat of the last and
moves nothing, not the clock, the analyser, Fire, Clear, onsets or the air, for up
to `kMaxRepeats` (8) in a row; past 8 a stopped clock counts every call again (a
Fire pressed then is acted on; still no time passes). The guard keeps repeats from
the analyser, and the coefficient above is the analyser's own half, for frames
that genuinely have no time in them. `--instant` draws three scenes once and three
times an instant and requires the picture bit for bit, the same pulses at the same
levels and the same onsets (Onset on the music, Accent 30 dB: 28,063 floats
differed, 20 pulses against 19, all at 160 dB; now 0, 19 and 19, 154.5–160 dB).

**A repeat draw reuses the field, so everything the field is built from goes in
`FieldKey`.** The plan, its upload and the table and field passes are most of a
frame's GPU time, and a repeat of the instant would build the same field again. A
repeat keeps the field when `FieldKey` (raster, walls, reflection, frame width, the
smallest visible deflection, hooks) matches the draw that built it. Anything new
the field comes to depend on must go in `FieldKey`, or a control moved between two
draws of one instant shows a stale field: negative control `kClockHookStaleField`,
and `--instant`'s middle check moves Field Width, Walls, Distance and Reflection and
resizes between draws, against a reference built every draw
(`kClockHookNoFieldCache`). A box on the shadowgraph at three draws an instant: 4K
9.9 → 4.2 ms, 1080p 3.0 → 1.1.

**On the frame the clock unit is decided, the step is hostDelta × scale.** Until the
vote settles the plugin runs on the wall clock; on the frame it settles, the air
moves by the host's own frame, never 0 and never across the wall and host clocks
(their difference is the host's origin, which is anything). The old switch could
take no step, so a frame of air and any beat in it were lost, and repeats moved the
wall clock between the draws of one instant. `--clock` sends milliseconds from
88 113.55 s (Arena 7.29 on the Mac) and seconds from 0, undeclared, three draws an
instant with the wall clock 4 ms on per draw (8 disagreements, 4 wrong frame steps;
now 0, worst 1.5e-9 of a frame); negative controls `kClockHookEveryDraw` and
`kClockHookNoSwitchStep`.

**An effect's input is premultiplied: unpremultiply before `toLinear`.** The
composite took the premultiplied code as the clip's colour, so the light multiplied
the wrong thing through a key (half coverage 2.6–5.8 levels off) and a transparent
clip under Grey Field came out brighter than its alpha (28 levels at 0.5). Now
colour = rgb / a, Grey Field is weighted by coverage (cover = a + (1 − a) × Grey
Field), the light is premultiplied again by cover on the way out, and output alpha
= cover. Opaque clips are bit-identical (the same hashes on eight optic and Grey
Field settings before and after). `--keyed`; negative control `kHookStraightClip`
(128).

**Guard InitGL and DeInitGL too, not just ProcessOpenGL.** `ffglex::Scoped*`
bindings reset to 0 on exit, not to what was bound, and
`FFGLScreenQuad::Initialise` (under scoped VAO and VBO bindings) leaves the vertex
array and array buffer at 0. radar's `ScopedGLState` guarded only ProcessOpenGL,
restoring the viewport, blend, VAO, array buffer and active unit: every draw left
the program, units 0, 1 and 3 and the read framebuffer changed (6 of 6), InitGL
left the VAO, the array buffer and unit 3 at 0, a host's unpack buffer bound made
an upload fail (GL error 0x0502, 220,125 of 230,400 floats wrong) and a host's
blend and scissor reached the passes (54,175). The fleet's `HostGLState`
(`GLState.h`) now wraps InitGL, ProcessOpenGL and DeInitGL, saving on entry and
restoring on every return, and sets blend, depth, scissor and cull off, all colour
channels on, unit 0 active and no unpack buffer for the passes. InitGL's failure
paths call `releaseGL()`. `--state` dirties all of it, InitGL and DeInitGL
included, with a host VAO and array buffer bound.

**No shell at load.** The log folder was `std::system( "mkdir -p '<folder>'" )`: a
fork and exec inside the host, and a quote in the path (a home folder called
O'Brien) ended the shell's quoting, so no folder and no log, silently. Now
mkdir(2) one component at a time, on the first line logged; the constructor never
calls `diag::init`. But inside Arena or Avenue the first constructor also runs
`installBundled` (the presets), whose logger `presetLog` calls `diag::init`, so
there the constructor does touch the disk: don't write that it doesn't. `--construct`
(outside Resolume, so no installer): 50 constructions, the first 15 µs, no folder,
then InitGL makes it through a path with a quote and a space. `StoatworksAboutLinks.h`
still opens a browser through `std::system` when an About button is pressed; that's
a press, not a load, and it stays.

**Swapping old and new sources for a proof: delete the `.o` files.** Don't rely on
`touch`. A same-second touch left objects built against the other `Schlieren.h`,
and sztest crashed.

## Verified, and assumed

Verified on this Mac (numbers in README Status): everything `tools/verify.sh`
runs. In words: the constants are dry air's at 20 °C; the steepening is the
entropy solution (closed forms, Godunov, s*); the projection table is the line
of sight integral of the shell within its per-texel bound (2e-5 of its
magnitudes, plus the radius's float rounding times the slope; worst measured
2e-6 of the peak, 2e-4 at a Blast's shock front); the field is the image
sum; the front is at a + c t to the clock, sub-pixel; the projection fades as
R^−½; each optic obeys its law per pixel against the reference; a rigid wall
mirrors the field bit for bit; beats, onsets and Accent behave; a resize keeps the
air; the host's GL state comes back. From v0.1.1 also: an instant drawn three times
is the instant drawn once, bit for bit, with one field built; Resolume's millisecond
clock, undeclared and drawn three times an instant, is the same air as a declared
clock in seconds; a keyed clip is exactly its coverage of the opaque result; InitGL
and DeInitGL hand the host's state back; the constructor takes microseconds outside
Resolume and the log survives a quote in its path; and in Arena 7.29 on macOS,
through its REST API, the six presets are listed, each recalls exactly
(`arena_presets.py check`) and each was drawn as a still on a test picture
(`arena_presets.py shots`), none checked moving.

Assumed, not measured:

- **Thin-shell steepening.** A pulse is steepened at one age, at its centroid's
  radius. The error in the shift is the shell's width over r ln( r / a ) of the
  shift: a percent or two where there is any shift worth having.
- **Weak-shock theory past its range.** At 190 dB at 1 m the cone's surface sees
  about six atmospheres (63 kPa at 1 m, ten times that back in at the 0.1 m
  sphere: 632 kPa). Weak-shock theory is honest to perhaps a third of an
  atmosphere at the surface, which is about 165 dB at 1 m, the default; above
  ~170 dB (0.62 atm at the surface) it is a look, not a prediction.
- **Linear superposition of the images**, shocks and all. Exact for linear
  acoustics; for shocked pulses meeting their reflections it is not (Mach stems,
  for one, are absent).
- **The shadowgraph past a fold** is the nearest branch's light, capped at 16×:
  not conserved. Before the first caustic it is (`--shadow`).
- **The simplification**: the profile to 1e-4 of the peak, the shell to 2e-4.
  The table check bounds what reaches the GPU, not what the simplifier removed;
  `--steepen` bounds that separately.
- **Resolume's FFT bins** are unmeasured (fleet-wide), so Accent's dB per unit
  of level and the onset threshold are guesses that worked on the harness's
  music.
- **Infinite beam depth**: the line of sight runs through all of z. A real test
  section is finite; for a spherical shell smaller than it, the same thing.

## Would this hold on another rasteriser, at another raster?

- `--air`, `--steepen`, `--beat`, `--cues`, `--names`: no GL, double precision.
- `--abel`: the table is in metres and has no raster. Its bound is per texel:
  2e-5 of the magnitudes' projection (a float32 sum of ≤ 256 segments), plus the
  texel's radius rounded in float (4 ulp of R) times the local slope. No GPU's
  `log` near 1 is relied on (series).
- `--field`: per pixel, the measured interpolation error of the table at the
  pixel's two texels (from the reference), the table's own bound, and the
  pixel's distance rounded in float times the table's slope. Both rasters.
- `--speed`: a bracket between the last pixel with P ≠ 0 and the first with
  P = 0. Exact by construction (the shader returns 0 beyond R); slack 10 µm for
  float. Both rasters.
- `--spreading`: from the table (no raster). Tolerance 2 w / R, the asymptote's
  own correction.
- `--knife`, `--background`, `--shadow`: per pixel, the deflection's bound from
  the field's, through each optic's slope. The background adds 1/256 px for a
  sampler's fixed-point weights (the clip is sampled through the hardware).
  The shadowgraph's first-order law adds the second-order term computed from the
  reference's own second differences; its conservation is 1e-3 of the frame's
  light (measured ~1e-6). Both rasters.
- `--colour`: identities of the wheel (mean 1, complementary opposites, a 120°
  cycle) to 1e-4; the knife's cos/sin are computed on the CPU in double.
- `--walls`: a mirror pair of texels sums the same terms in a different order;
  bound 64 ulp × terms of the magnitude. The floor's pair is bit-identical.
- `--resize`, `--state`: byte-exact / state queries. Raster-independent.
- `--instant`: two instances of the same plugin on the same driver, bit for bit,
  at the smaller raster; the field-reuse case against an instance that builds the
  field on every draw. No tolerance, so no rasteriser enters it, but it needs a
  driver that draws the same thing twice (see below).
- `--clock`: the air's clock is CPU double; the picture against a declared clock
  within one level (measured 0), at the smaller raster.
- `--keyed`: half coverage against half the opaque result to 1e-5 in colour, 1e-6
  in alpha (measured 0); the transparent clip against the bare field to the same.
  Both rasters.
- `--construct`: a wall-clock time against 1 ms (measured 15 µs) and a `stat`; no
  raster.

All of it but `--instant` runs again on Apple's software renderer at 320×180 in
`verify.sh`, and every GL check but `--construct` runs again at 320×180 with
`--repeat 3`. **`--instant` is GPU only**, because Apple's software renderer doesn't
always draw an instance's first frame, or its first after a raster change, the
same way twice: 3 of 6 runs had 1 or 2 of 300 draws differ, v0.1.0's code too
(so it isn't the repeat guard), and the GPU never did (20 of 20). Its 2 000 draws
of a box full of echoes also take minutes there. Found, not fixed.

## The negative controls and mutants

Each check fails against a wrong model (`--negative`, 23; 16 before v0.1.1): the
shock at the feet's midpoint; Poisson's folded solution; a beat at its frame's
start; the shell without its 1/r (twice); the table read uniform in ρ; sound 2%
fast; the knife flipped; a one-sided difference; the wheel turned backwards; light
moved but not concentrated; the backdrop seen backwards; pressure-release walls;
Accent with no audio; a resize that forgets the air; every cue ramped. Added for
v0.1.1: a frame with no time in it applying a whole release (`--audio` and
`--instant`); every draw counting and the follower snapping, the old model whole
(`--instant`); a repeat draw keeping the field whatever changed
(`kClockHookStaleField`, `--instant`); every draw counting (`--clock`); the frame the
unit settles on taking no step (`--clock`); the clip's premultiplied code taken as
its colour (`--keyed`).

`tools/mutate.sh` changes one character of the shipped GLSL or C++ sixteen times
and requires the named check to fail; all sixteen are caught, none by timeout.

## The sweep's honest list

`tools/sweep.py --bare` (no per-control context): Threshold and Accent are dead
without music; Reflection is dead without walls; Walls is barely alive at the
defaults (2.5 s at 400× only just reaches the edges). Everything else acts from
the defaults.

## Not done

- **In Resolume on macOS, only driven through REST.** v0.1.1 loaded in Arena 7.29;
  all six presets listed and recalled exactly (`arena_presets.py check`) and drawn as
  stills (`shots`), never checked moving. The repeat guard, the field reuse, the
  clock switch, the alpha and `HostGLState` are proven by the harness against what
  Arena does, not watched in Arena. No host anywhere has played it any music, so
  Accent and Threshold on Resolume's own FFT are untested.
- **v0.1.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 9 checks and failed none (1 skipped).**
- **v0.1.0 on Windows: gated in Resolume Arena 7.27.1 on win-lab** (2026-10-14; MSVC x64;
  Mesa llvmpipe, no GPU, no sound device): 9 passed, 0 failed, 1 skipped (audio).
  Every control as declared. Live: Loudness, Field Width, Sensitivity, Distance,
  Grey Field, View, Mix, Opacity, and Pulse in the formal run 2 on the release build.
  Inconclusive, none dead: Fire On, Pulse (run 1 only), Length,
  Speaker X/Y, Slow Motion, Walls (held at Speaker Y 0.15), Reflection (Walls
  Box), Optics, Knife Angle (probed 0 and 0.25): on Fire On Beat the rings move
  between any two grabs, so the noise floor is ~27 levels, which is the gate's
  blind spot for pictures that never stand still (copperlist's). Fire and Clear
  are events the gate never presses. The expectation is plugin-bench
  `arena/expect/schlieren.json`.
- No video, no OpenFX port, no Preset control (the six presets are Arena-only).
  The user guide is `docs/USER-GUIDE.md`. The browser demo is below.
- **Apple's software renderer and a first frame**: it doesn't always draw an
  instance's first frame, or its first after a raster change, the same way twice
  (above). Found, not fixed; `--instant` stays off the software list.
- Open questions for Allan: a speaker silhouette (real schlieren photographs show
  the source as a shadow); a stereo pair of speakers (the image machinery makes
  it cheap); air temperature (c, ρ and n all move with it); whether the 100 km
  Distance reads as a joke or a feature in the inspector.

## The browser demo (`demo/`, schlieren-demo.stoatworks-labs.com)

Built 2026-10-28 in the demo sweep. It **runs the plugin, it does not port it**:
zoetrope's recipe. `demo/schlieren-core.wasm` is `source/Schlieren.cpp` and
everything it calls, with the FFGL SDK pieces it needs, compiled unmodified by
`demo/tools/build-wasm.sh`; `demo/wasm/glue.cpp` plays the host (constructs the
plugin, reads its declarations back through the SDK's host getters, forwards
SetFloatParameter, SetTime, SetBeatInfo and ProcessOpenGL in sztest's order).
The air's state between frames is the plugin's own pulse list, so there is
nothing for the page to keep; the GPU passes hold none. From v0.1.1 the wasm links
`demo/wasm/arena_presets_stub.cpp` in place of `source/ArenaPresets.cpp`: the page
has no Resolume preset folder, so `installBundled` does nothing there. The stub is
one of the hashed inputs.

What the page substitutes, and says so in its banner and its disclosure:

- **Tempo**: a Host BPM field (120 at first) and a bar phase accumulated from
  the page's seconds, handed to SetBeatInfo every frame as Resolume would. The
  plugin then takes its Resolume path (beats placed inside the frame), not the
  fallback clock Air.cpp keeps for hosts that never move the bar phase.
- **No audio**: the Audio buffer is shown, never written. Onset never fires,
  Threshold does nothing, and Accent does nothing, because with no signal the
  plugin fires every pulse at Loudness: the same as Resolume with nothing routed.
- **Clock**: the kit's seconds through SetTime; the plugin's own vote settles on
  seconds in four frames. Restart is a backward jump the plugin treats as no
  time passing; the air carries on.
- **Five GL entry points** in `demo/wasm/gl_shim.cpp`: glShaderSource (refuses
  any text that is not the page's checked assembly, then the kit's `port()`),
  glEnable/glDisable/glIsEnabled (GL_PROGRAM_POINT_SIZE), and **glTexImage2D**.

**The trap the shim exists for.** The FFGL SDK's `FFGLFBO::Initialise`
allocates every colour target as `glTexImage2D( ..., internal, ..., GL_RGBA,
GL_FLOAT, NULL )`. Desktop GL takes any client format with no data; WebGL2
takes exactly the one ES 3.0 pairs with the sized format, and for R32F (the
table and the pressure) that is GL_RED. With GL_RGBA the allocation fails with
INVALID_OPERATION and the passes draw into nothing. The shim passes ES's pair
for a no-data float allocation and aborts on anything else. zoetrope never met
it because RGBA16F does pair with GL_RGBA.

**A shock front is FMA-sensitive.** WebAssembly has no fused multiply-add;
Apple clang fuses on arm64 by default. On smooth pulses that changes nothing
visible, but a shock is a jump, the knife sees a jump as a deflection a pixel
wide, and a last-bit difference that moves one across a pixel boundary changes
that pixel by up to 175 levels. Measured 2026-10-28 on a Blast at 180 dB in a
box: the arm64 sztest against an `-ffp-contract=off` sztest, 2.9% of pixels
over 8 levels apart -- the plugin's own Apple Silicon and Intel slices differ
like that too. The page against the `-ffp-contract=off` sztest: within one
level everywhere, on the GPU and on SwiftShader. So `demo/tools/crosscheck`
holds the page to the strict build and only reports the native one. For v0.1.1
(2026-11-29) it was run against the default build only: four of five scenarios
within two levels, and the Blast 2.88% of pixels
over 8 levels, which is this FMA difference (its label still says
`-ffp-contract=off`; the script prints that whatever it was given). That run is not
a pass: a real one needs the strict build again.

**Verify it** (CLAUDE.md has the commands): `tools/verify.sh` runs
`demo/tools/check_shaders.py` (the GLSL copy, its assembly, and the hash of
every input of the .wasm); the crosscheck needs Chrome and a strict sztest and
is run by hand; a change to anything in `source/` needs `build-wasm.sh` again
or verify fails. That includes a comment: every `source/*.h` is hashed, so even
`Diag.h`'s header comment (which still says "six shaders"; there are four) can't
be fixed without a rebuild. `demo/plugin.js` isn't hashed. Then serve `demo/` and look at it: no console errors, a ring
per beat, and a control that moves the picture.

**Not on the page**: Resolume's transport, any audio, the host's padding of a
clip, and any claim about render cost beyond "held 60 fps on this Mac's GPU
with a box on the half beat at 960x540".

## Arena-native presets (v0.1.1)

Six presets in Resolume's own preset menu, under Video Effects, written by the fleet
kit (`~/Projects/infrastructure/stoatworks-backend/resolume-presets/`): Gunshot
N-Wave (a 0.2 ms Pop at 180 dB, knife edge at 6″), Colour Schlieren (the wheel at
6″, Grey Field 0.5), Lab Photograph (the knife at 6″, Grey Field 1: the classic grey
plate), Pool Caustics (Shadowgraph at 1 km, 175 dB), Desert-Floor BOS (Background at
20 km, a 2 ms Blast at 180 dB) and Echo Chamber (Box walls at Reflection 1, a 3 m
field, Half Beat, otherwise the defaults). All six fire on the beat (Echo Chamber on
the half beat), so each moves without sound; Accent and Threshold matter only with
sound. On Shadowgraph and Background, how strong a Distance looks scales with the
output resolution. Ledger keyed `SZ01`.

- **There is no Preset control, so every preset is Arena-only and
  `presets/arena.json` is written by hand.** Edit it, then run
  `python3 ~/Projects/infrastructure/stoatworks-backend/resolume-presets/arena_presets.py build <worktree>`,
  which writes `presets/arena/**.xml`. `cmake/ArenaPresets.cmake`
  (`arena_presets_embed(schlieren_core … SZ01)`) compiles that in, so commit both:
  the build needs nothing but CMake. verify.sh's "Arena presets" step runs the
  kit's `build . --check` and fails if the XML is stale; it is skipped loudly
  when the kit is missing (`ARENA_PRESETS_KIT` overrides the path).
- **Choices are written by option NAME** ("Half Beat", "Shadowgraph", "Box"),
  looked up in `presets/arena-schema.json`'s stored values, never by position.
- **`keep` (no preset touches them):** Audio, Threshold and Accent (tuned to the
  input), Speaker X and Speaker Y (framing), View (a diagnostic), Mix and Arena's
  Opacity. Fire and Clear are events and are never stored; the About block is text
  and buttons, never carried. Any other control a preset doesn't name goes to its
  default when it's recalled.
- **Against a running Arena:** `arena_presets.py harvest <worktree>` re-reads the
  control list into `presets/arena-schema.json` (redo it when a control changes);
  `check` and `shots` need Arena restarted on the new build, because it reads the
  preset folder once, at startup.
- **The install:** the constructor calls `installBundled` once per process, only
  inside Arena or Avenue. It replaces only a preset it wrote and the user hasn't
  edited, and never deletes one, so a renamed or dropped preset stays on users'
  disks: keep the names stable. `STOATWORKS_ARENA_PRESETS=off` stops it. Its logger
  (`presetLog`) opens the log itself, so in Resolume the first constructor touches
  the disk. `source/ArenaPresets.{h,cpp}` and `cmake/ArenaPresets.cmake` are
  vendored by the kit's `sync.sh`: fix the master, never here.
- Names are file names: Arena drops commas from a listed name, and the kit's
  `build` refuses one.
- In Arena 7.29 on macOS all six were listed, recalled exactly and drawn as
  stills, never watched moving.

