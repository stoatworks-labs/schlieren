#!/usr/bin/env bash
#
# Everything, in the order that fails fastest.
#
# The build is universal on purpose. An arm64-only bundle builds and tests
# perfectly well here and then fails to load in an Intel Resolume, and the
# build log calls it a success either way -- so the architecture is checked
# with lipo, never with the log.
#
#     tools/verify.sh [BUILD_DIR]
#
set -euo pipefail

REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD="${1:-$REPO/build-verify}"

cd "$REPO"

step() { printf '\n\033[1m== %s\033[0m\n' "$1"; }
fail() { printf '\033[31mFAIL\033[0m %s\n' "$1"; exit 1; }

#---------------------------------------------------------------------------
# GLSL reserved words, declared as identifiers.
#
# glslc catches these, but glslc is optional -- so the trap most likely to be
# walked into gets its own grep that always runs. The list is GLSL 4.10's
# keywords reserved for future use (3.6) plus the ones already bitten:
# `packed` passed Apple's compiler and glslc and failed only Mesa (atrac);
# noise1..noise4 are built-ins a user function is silently shadowed by (dice).
#---------------------------------------------------------------------------
reserved_words() {
	local words="common partition active asm class union enum typedef template this resource goto inline noinline
	             public static extern external interface long short half fixed unsigned superp input output filter
	             sizeof cast namespace using packed sample patch layout flat smooth noperspective precise
	             noise1 noise2 noise3 noise4"
	local bad=0 word
	for word in $words; do
		if grep -nE "(float|int|uint|bool|vec[234]|ivec[234]|uvec[234]|mat[234])[[:space:]]+$word[[:space:]]*[;=,)(]" \
		            source/Shaders.cpp >/dev/null 2>&1; then
			printf '   "%s" is declared as an identifier and is a GLSL reserved word\n' "$word"
			bad=$(( bad + 1 ))
		fi
	done
	[ "$bad" -eq 0 ] && printf '   none of the reserved words is used as an identifier\n'
	return "$bad"
}

step "GLSL reserved words"
reserved_words || fail "a GLSL reserved word is used as an identifier"

#---------------------------------------------------------------------------
step "GLSL: no sin, cos, tan or atan"
#---------------------------------------------------------------------------
# GLSL 4.10 promises no accuracy for them, and Apple's software renderer's
# sin widened radar's beam by 3%. Nothing here needs one: the knife's
# direction comes from the CPU and the colour wheel is three dot products.
if grep -nE '(^|[^A-Za-z_])(sin|cos|tan|atan|asin|acos)[[:space:]]*\(' source/Shaders.cpp | grep -vE '^[0-9]+:[[:space:]]*//' ; then
	fail "an unbounded trig built-in is in the GLSL"
fi
echo "   none"

#---------------------------------------------------------------------------
step "GLSL: nothing WebGL2 lacks"
#---------------------------------------------------------------------------
# The browser demo runs these shaders unedited in WebGL2 (GLSL ES 3.00), and the
# kit's port() translates spellings, never maths. These built-ins arrived in
# GLSL 4.00 / ES 3.10 and compile everywhere here but there: findMSB was in the
# panel shader until 2026-10-06.
if grep -nE '(^|[^A-Za-z_])(findMSB|findLSB|bitCount|bitfieldExtract|bitfieldInsert|bitfieldReverse|uaddCarry|usubBorrow|umulExtended|imulExtended|frexp|ldexp|fma|textureGather|textureQueryLevels|packUnorm4x8|unpackUnorm4x8)[[:space:]]*\(' source/Shaders.cpp | grep -vE '^[0-9]+:[[:space:]]*//' ; then
	fail "a built-in GLSL ES 3.00 does not have is in the GLSL"
fi
echo "   none"

#---------------------------------------------------------------------------
step "Browser demo: its shaders and its .wasm are the plugin's"
#---------------------------------------------------------------------------
# demo/ (schlieren-demo.stoatworks-labs.com) runs the plugin's own C++ as
# WebAssembly with its own GLSL. demo/shaders.js is spliced from
# source/Shaders.cpp with the order Assemble() joins the pieces in, and
# demo/schlieren-core.wasm is the plugin's C++ built by demo/tools/build-wasm.sh
# and committed (the deploy has no build step). A copy that drifts still paints
# plausible rings, so the drift has to fail here instead: rerun
# `python3 demo/tools/check_shaders.py --write` after changing a shader, and
# `demo/tools/build-wasm.sh` (emscripten) after changing anything in source/ --
# demo/wasm/inputs.sha256 records what the .wasm was built from. The pixel
# crosscheck against sztest (demo/tools/crosscheck) needs Chrome and is not run
# here; CLAUDE.md says how.
if [[ -f demo/tools/check_shaders.py ]]; then
	log="$( mktemp )"
	if python3 demo/tools/check_shaders.py >"$log" 2>&1; then
		echo "   $( tail -1 "$log" )"
	else
		grep -E '^FAIL|^ ' "$log" | sed -n '1,24p'
		tail -1 "$log"
		fail "the browser demo is not the plugin any more: its shaders or its .wasm are stale"
	fi
	rm -f "$log"
else
	echo "   skipped: no demo/"
fi

#---------------------------------------------------------------------------
step "Shaders"
#---------------------------------------------------------------------------
tools/glslc.sh || fail "a shader does not compile"

#---------------------------------------------------------------------------
step "Submodule"
#---------------------------------------------------------------------------
if [[ ! -f external/ffgl/CMakeLists.txt ]]; then
	fail "FFGL SDK missing -- run: git submodule update --init --recursive"
fi
pin="$(git -C external/ffgl rev-parse --short=7 HEAD)"
[[ "$pin" == "b1afaf9" ]] || fail "FFGL SDK at $pin, not the fleet's b1afaf9"
echo "ok   FFGL SDK pinned at $pin"

#---------------------------------------------------------------------------
step "Build (universal)"
#---------------------------------------------------------------------------
log="$( mktemp )"
cmake -B "$BUILD" -DCMAKE_BUILD_TYPE=Release >"$log" 2>&1 || { cat "$log"; fail "configure"; }
cmake --build "$BUILD" -j"$(sysctl -n hw.ncpu)" >"$log" 2>&1 || { tail -40 "$log"; fail "build"; }
# The SDK's own FFGLUtilities.cpp warns about RAND_MAX; anything else is ours.
if grep -E 'warning:' "$log" | grep -v 'external/ffgl' | grep -q .; then
	grep -E 'warning:' "$log" | grep -v 'external/ffgl' | sed 's/^/   /'
	fail "a warning in this repo's code"
fi
rm -f "$log"
echo "ok   built, no warnings outside the SDK"
SZTEST="$BUILD/sztest"

#---------------------------------------------------------------------------
step "Bundle"
#---------------------------------------------------------------------------
bundle="$BUILD/Schlieren.bundle"
binary="$bundle/Contents/MacOS/Schlieren"
[[ -f "$binary" ]] || fail "no binary at $binary"

arches="$(lipo -archs "$binary")"
[[ "$arches" == *arm64* ]]  || fail "no arm64 slice (got: $arches)"
[[ "$arches" == *x86_64* ]] || fail "no x86_64 slice (got: $arches)"

# Captured, then matched from a herestring -- never `nm ... | grep -q`: under
# pipefail the grep's early exit SIGPIPEs nm and fails the pipeline.
symbols=$( nm -gU "$binary" 2>/dev/null || true )
grep -q '_plugMain' <<<"$symbols" || fail "plugMain not exported"
echo "ok   Schlieren: $arches, plugMain exported"

plist="$bundle/Contents/Info.plist"
[[ -f "$plist" ]] || fail "no Info.plist"
read_plist() { /usr/libexec/PlistBuddy -c "Print :$1" "$plist" 2>/dev/null || true; }
declared="$( sed -n 's/^[[:space:]]*VERSION \([0-9.]*\)$/\1/p' CMakeLists.txt | head -1 )"
[[ "$( read_plist CFBundleIdentifier )" == "com.stoatworks.ffgl.schlieren" ]] || fail "bundle id is '$( read_plist CFBundleIdentifier )'"
[[ "$( read_plist CFBundleExecutable )" == "Schlieren" ]] || fail "CFBundleExecutable is wrong"
[[ "$( read_plist CFBundlePackageType )" == "BNDL" ]] || fail "CFBundlePackageType is not BNDL"
[[ "$( read_plist CFBundleVersion )" == "$declared" ]] || fail "plist version != CMakeLists $declared"
grep -q "versionFallback = \"v$declared\"" source/StoatworksAbout.h || fail "StoatworksAbout.h's versionFallback is not v$declared"
echo "ok   com.stoatworks.ffgl.schlieren, BNDL, v$declared -- plist, CMakeLists and About agree"

codesign --force --sign - --timestamp=none "$bundle" >/dev/null 2>&1 || fail "the bundle could not be ad-hoc signed"
codesign --verify --deep --strict "$bundle" >/dev/null 2>&1 || fail "the bundle's ad-hoc signature does not verify"
echo "ok   ad-hoc signed and verified"

# What a host reads: id, name, type. The FFGL name field is char[16] and not
# null-terminated, so only something reading it back as a host does notices a
# truncation.
OXBOW="${OXBOW:-$HOME/Projects/resolume/oxbow/build/oxbow}"
if [[ -x "$OXBOW" ]]; then
	probe="$( "$OXBOW" probe "$bundle" 2>&1 || true )"
	printf '%s\n' "$probe" | sed -n '1,3p' | sed 's/^/   /'
	grep -q "id:          SZ01" <<<"$probe" || fail "oxbow did not read the id SZ01"
	grep -q "name:        SW Schlieren\$" <<<"$probe" || fail "oxbow did not read the name 'SW Schlieren'"
	grep -q "type:        effect" <<<"$probe" || fail "oxbow did not read the type as effect"
	selftest="$( "$OXBOW" selftest "$bundle" 2>&1 || true )"
	grep -q "selftest:    PASS" <<<"$selftest" || { printf '%s\n' "$selftest" | tail -5; fail "oxbow selftest failed"; }
	echo "ok   a host reads SW Schlieren SZ01 effect, and oxbow selftest renders 120 frames through it"
else
	echo "   skipped: no oxbow at $OXBOW (set OXBOW=...)"
fi

#---------------------------------------------------------------------------
step "Checks (this Mac's GPU, 1280x720 and 320x180)"
#---------------------------------------------------------------------------
# Every claim the README makes, in the order the README makes them. abel and
# spreading read the projection table, which is in metres and has no raster:
# they run once, wherever they are asked to. instant, clock and keyed are the
# host's facts: Resolume draws each instant two or three times, sends SetTime
# in milliseconds from a day in, and hands an effect premultiplied alpha.
# instant is what moves per draw, compared bit for bit between two instances,
# and runs here and below but not on the software renderer: there its 2 000
# draws of a box full of echoes take minutes, and that renderer does not
# always draw an instance's first frame, or its first after a raster change,
# the same way twice (1 or 2 of 300 draws in some runs, the code before the
# repeat guard too; never on this GPU).
CHECKS="abel field speed spreading knife colour shadow background walls audio resize state clock keyed"
for check in $CHECKS instant air steepen beat cues names; do
	if out=$( "$SZTEST" --$check 2>&1 ); then
		printf '   ok   sztest --%s: %s checks\n' "$check" "$( printf '%s\n' "$out" | grep -c '^  ok' )"
	else
		printf '%s\n' "$out" | grep -E 'FAIL' | sed 's/^/      /'
		fail "sztest --$check"
	fi
done

#---------------------------------------------------------------------------
step "Checks with every frame drawn three times (as Resolume draws)"
#---------------------------------------------------------------------------
# Resolume draws each instant two or three times (its preview, its output, its
# thumbnails) with SetTime repeating the same time. Every check must hold
# drawn that way, and a film drawn three times a frame must be the film drawn
# once, byte for byte, through the path the videos render through. Until
# 2026-11-29 the analyser took a whole release on every repeat (Accent dead, Onset
# firing on the wrong frames) and these films differed.
for check in $CHECKS instant; do
	if out=$( "$SZTEST" --$check --size 320x180 --repeat 3 2>&1 ); then
		printf '   ok   sztest --%s --repeat 3: %s checks\n' "$check" "$( printf '%s\n' "$out" | grep -c '^  ok' )"
	else
		printf '%s\n' "$out" | grep -E 'FAIL' | sed 's/^/      /'
		fail "sztest --$check --size 320x180 --repeat 3"
	fi
done
repeat_film() {
	local once thrice
	once=$( "$SZTEST" --film 120 --size 160x90 --repeat 1 "$@" | shasum | cut -c1-12 )
	thrice=$( "$SZTEST" --film 120 --size 160x90 --repeat 3 "$@" | shasum | cut -c1-12 )
	[[ "$once" == "$thrice" ]] || fail "--film 120 --size 160x90 $* drawn three times a frame ($thrice) is not the film drawn once ($once)"
	printf '   ok   --film 120 %s: once = three times a frame (%s)\n' "$*" "$once"
}
repeat_film --kicks --set "Fire On=Onset" --set Accent=1
repeat_film --kicks --bpm 100 --set "Fire On=Half Beat" --set Accent=1
repeat_film --bpm 120 --set "Fire On=Half Beat" --set Walls=Box --set Optics=Shadowgraph

#---------------------------------------------------------------------------
step "Construct (what Arena's first scan of the plugin does)"
#---------------------------------------------------------------------------
# Arena 7.29 deinitialises one instance on another thread while it constructs
# the next, and a slow constructor is the crash. The constructor must take
# microseconds and touch no disk; the log folder is made in InitGL, with
# mkdir(2), and a quote in the path (a quote in $HOME broke the old
# `mkdir -p` through the shell) must not stop it.
tmp="$( mktemp -d )"
status=0
out=$( SCHLIEREN_LOG_DIR="$tmp/it's O'Brien's/logs" "$SZTEST" --construct 2>&1 ) || status=$?
rm -rf "$tmp"
if [[ "$status" -eq 0 ]]; then
	printf '%s\n' "$out" | grep -E '^  ok' | sed 's/^  ok  */   ok   /'
else
	printf '%s\n' "$out" | grep -E 'FAIL' | sed 's/^/      /'
	fail "sztest --construct"
fi

#---------------------------------------------------------------------------
step "Software renderer (CI's, at 320x180)"
#---------------------------------------------------------------------------
# The same checks on Apple's software renderer, which is what a GPU-less CI
# runner falls back to, and where a check that only holds on this GPU is found
# before CI finds it.
for check in $CHECKS; do
	if out=$( SZTEST_RENDERER=software "$SZTEST" --$check --size 320x180 2>&1 ); then
		printf '   ok   sztest --%s (software): %s checks\n' "$check" "$( printf '%s\n' "$out" | grep -c '^  ok' )"
	else
		printf '%s\n' "$out" | grep -E 'FAIL' | sed 's/^/      /'
		fail "sztest --$check on the software renderer -- run: SZTEST_RENDERER=software $SZTEST --$check --size 320x180"
	fi
done

#---------------------------------------------------------------------------
step "Offline (what CI runs)"
#---------------------------------------------------------------------------
"$SZTEST" --offline >/dev/null || fail "sztest --offline"
echo "ok   sztest --offline"

#---------------------------------------------------------------------------
step "Pipe"
#---------------------------------------------------------------------------
# The fleet's --pipe frame format, which the video renders through. Two and a
# half frames in must be exactly two out and a clean exit -- a partial frame is
# the end of the stream, never a frame -- --film N must be N frames, a cue
# naming no parameter and a --set that is not a number must be refused, and a
# reader that hangs up must end the run with exit 1, not SIGPIPE's silent 141.
frame=$(( 64 * 36 * 4 ))
raw=$( mktemp ); cues=$( mktemp ); out=$( mktemp )
head -c $(( frame * 5 / 2 )) /dev/zero > "$raw"
status=0
"$SZTEST" --pipe --size 64x36 < "$raw" > "$out" 2>/dev/null || status=$?
got=$( wc -c < "$out" | tr -d ' ' )
[[ "$status" -eq 0 && "$got" == "$(( frame * 2 ))" ]] \
	|| fail "2.5 frames in gave $got bytes out (want $(( frame * 2 ))), exit $status"
echo "ok   2.5 frames in, exactly 2 frames out, clean exit"
status=0
"$SZTEST" --film 3 --size 64x36 > "$out" 2>/dev/null || status=$?
got=$( wc -c < "$out" | tr -d ' ' )
[[ "$status" -eq 0 && "$got" == "$(( frame * 3 ))" ]] || fail "--film 3 gave $got bytes, exit $status"
echo "ok   --film 3 is exactly 3 frames, clean exit"
# Read from a file, not a pipe: a writer killed by SIGPIPE would fail the
# pipeline whatever sztest did, and the refusal would pass for the wrong reason.
printf '0 No Such Control 0.5\n' > "$cues"
status=0
"$SZTEST" --pipe --size 64x36 --script "$cues" < "$raw" >/dev/null 2>&1 || status=$?
[[ "$status" -eq 2 ]] || fail "a cue naming no parameter gave exit $status, not 2"
status=0
"$SZTEST" --film 1 --size 64x36 --set "Optics=Frozen" >/dev/null 2>&1 || status=$?
[[ "$status" -eq 2 ]] || fail "--set 'Optics=Frozen' (no such option) gave exit $status, not 2"
status=0
"$SZTEST" --film 1 --size 64x36 --set "Optics=Knife Edge" >/dev/null 2>&1 || status=$?
[[ "$status" -eq 0 ]] || fail "--set 'Optics=Knife Edge' (an option by name) gave exit $status"
echo "ok   a cue naming no parameter and an option that does not exist are refused (exit 2); an option by name is taken"
head -c $(( frame * 20 )) /dev/zero > "$raw"
set +e
"$SZTEST" --pipe --size 64x36 < "$raw" 2>/dev/null | head -c 1 >/dev/null
s1=${PIPESTATUS[0]}
"$SZTEST" --film 20 --size 64x36 2>/dev/null | head -c 1 >/dev/null
s2=${PIPESTATUS[0]}
set -e
[[ "$s1" -eq 1 && "$s2" -eq 1 ]] || fail "a closed stdout gave exit $s1 (--pipe), $s2 (--film), not 1"
echo "ok   | head -c 1: exit 1 from --pipe and --film, not SIGPIPE's 141"
rm -f "$raw" "$cues" "$out"

#---------------------------------------------------------------------------
step "Negative controls"
#---------------------------------------------------------------------------
# Every check above, against a model that is deliberately wrong, required to
# FAIL. A check that cannot fail is not a check.
if out=$( "$SZTEST" --negative 2>&1 ); then
	printf '%s\n' "$out" | grep -E '^negative controls' | sed 's/^/   /'
else
	printf '%s\n' "$out" | grep -E 'PASSED against' | sed 's/^/      /'
	fail "a negative control went undetected"
fi

#---------------------------------------------------------------------------
step "Mutants"
#---------------------------------------------------------------------------
tools/mutate.sh | grep -E '^== mutant|^   (ok|FAIL)|^mutants' || fail "a mutant survived"

#---------------------------------------------------------------------------
step "Dead controls"
#---------------------------------------------------------------------------
# The only thing that catches a uniform whose name does not match the C++.
python3 tools/sweep.py --build "$BUILD" || fail "a dead control"

#---------------------------------------------------------------------------
step "Arena presets"
#---------------------------------------------------------------------------
# The XML compiled into both plugins (presets/arena/**.xml) must be what
# presets/arena.json says, built by the fleet kit in
# stoatworks-backend/resolume-presets. The kit lives outside this repo, so a
# machine without the backend checkout skips the check.
KIT="${ARENA_PRESETS_KIT:-$HOME/Projects/infrastructure/stoatworks-backend/resolume-presets/arena_presets.py}"
if [[ ! -f "$KIT" ]]; then
	printf '   skipped: no kit at %s -- presets/arena/**.xml is UNCHECKED\n' "$KIT"
elif python3 "$KIT" build . --check >/dev/null 2>&1; then
	printf '   ok   presets/arena/**.xml agrees with presets/arena.json\n'
else
	fail "presets/arena/**.xml is stale: run $KIT build ."
fi


#---------------------------------------------------------------------------
step "Cost"
#---------------------------------------------------------------------------
"$SZTEST" --bench

printf '\n\033[32mall green\033[0m\n'
