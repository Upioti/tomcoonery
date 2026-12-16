#!/bin/bash
# End-to-end smoke test of Tomcoonery.app on a real Mac: launches it, drives it
# with synthetic mouse and key events, and checks what the window server,
# his settings file, launchd and the audio device see.
cd "$(dirname "$0")/../.."
J=.github/smoke/mac.js
BIN="$PWD/Tomcoonery.app/Contents/MacOS/Tomcoonery"
INI="$HOME/Library/Application Support/Tomcoonery/raccoon.ini"
AGENT="$HOME/Library/LaunchAgents/io.github.dani-uiu.tomcoonery.plist"
PASSED=(); FAILED=()

drive() { osascript -l JavaScript "$J" "$@" 2>&1; }
count() { drive list | jq "[.[] | select(.layer == $1)] | length" 2>/dev/null || echo 0; }
has() { [ "$(count "$1")" -gt 0 ]; }
gone() { [ "$(count "$1")" -eq 0 ]; }
ini() { grep "^$1=" "$INI" 2>/dev/null | cut -d= -f2; }
check() { local name=$1; shift; if "$@"; then PASSED+=("$name"); echo "PASS $name"; else FAILED+=("$name"); echo "::error::FAIL $name (his windows then: $(drive list | tr -d '"'))"; fi; }
within() { local t=$1; shift; for _ in $(seq 1 $((t * 4))); do "$@" && return 0; sleep 0.25; done; return 1; }   # within <secs> <test...>
alive() { kill -0 "$PID" 2>/dev/null; }
dead() { ! kill -0 "$PID" 2>/dev/null; }
eq() { [ "$1" = "$2" ]; }
launch() { "$BIN" > "run$1.log" 2>&1 & PID=$!; }
menu() { for f in 0.75 0.6 0.5 0.85; do drive him right $f > /dev/null; within 2 has 101 && return 0; done; return 1; }   # some points on him are see-through
snap() { screencapture -x "screen-$1.png" 2>/dev/null || true; }
note() { echo "  $*"; }

sw_vers; system_profiler SPDisplaysDataType 2>/dev/null | grep -i resolution
lipo -info "$BIN"
check "code signature is valid" codesign --verify "$PWD/Tomcoonery.app"
swiftc -O .github/smoke/audio.swift -o audiowatch 2>/dev/null || echo "audio watcher did not build"
swiftc -O .github/smoke/ledge.swift -o ledgewin 2>/dev/null || echo "window helper did not build"
rm -rf "$HOME/Library/Application Support/Tomcoonery" "$AGENT"

# ---- first launch: he shows you around the burrow ----------------------------
launch 1
check "first launch opens the burrow by itself" within 10 has 0
check "first launch is still running" alive
check "settings are saved, with the burrow seen" eq "$(ini burrow)" 1
echo "::notice::macOS $(sw_vers -productVersion) $(uname -m), menu bar windows: $(drive bar | jq -c '[.[] | "\(.owner) \(.layer) \(.x),\(.y) \(.w)x\(.h)"]' | tr -d '"')"
note "ours: $(drive list)"
snap 1-burrow
check "menu bar icon is there" within 2 eval '[ "$(drive status find)" != missing ]'

note "hat: $(drive den 55 62)"
check "clicking the straw hat puts it on him" within 2 eval '[ "$(ini hat)" = 2 ]'
note "fur: $(drive den 122 200)"
check "clicking a fur jar changes his fur" within 2 eval '[ "$(ini fur)" = 2 ]'
note "at login: $(drive den 270 234)"
check "'At login' writes a launch agent" within 2 test -f "$AGENT"
check "the launch agent is a valid plist" plutil -lint "$AGENT"
note "$(plutil -p "$AGENT" 2>&1 | tr '\n' ' ')"
note "rename: $(drive den 50 16)"; sleep 0.5
drive key 51 51 51 8 0 11 36 > /dev/null                # three backspaces, "cab", Return
check "renaming him from the keyboard" within 2 eval '[ "$(ini name)" = cab ]'
snap 2-dressed
drive key 53 > /dev/null                                # Esc
check "Esc closes the burrow" within 3 gone 0
check "he comes back out when the burrow closes" within 8 has 3

# ---- out on the desktop ------------------------------------------------------
sleep 2
note "boop at $(drive him click)"
check "still running after a boop" alive
check "right-clicking him opens his menu" menu
snap 3-menu
drive key 53 > /dev/null
check "Esc closes his menu (it has the keyboard)" within 3 gone 101
menu; drive click 30 400 > /dev/null
check "clicking elsewhere closes his menu" within 3 gone 101
menu; sleep 0.5                                          # let it become the key window
drive key 125 125 36 > /dev/null                        # Down, Down, Return: the strawberry
check "tossing a strawberry from the menu" within 3 eval '[ "$(count 3)" -ge 2 ]'
snap 4-snack
sleep 9
if [ -x ./audiowatch ]; then
  ./audiowatch 5 > audio.txt & AW=$!; sleep 0.3
  for f in 0.6 0.75 0.5; do drive him click $f > /dev/null; sleep 0.8; done   # some points on him are see-through
  wait $AW; HEARD=$(cat audio.txt)
  note "audio after a boop: $HEARD"
  case $HEARD in heard) check "a boop makes a sound" true ;; no-device) echo "::warning::No audio output device on this runner; sound not checked" ;; *) check "a boop makes a sound" false ;; esac
fi
pos() { drive list | jq -c '[.[] | select(.layer == 3)] | max_by(.w * .h) | [.x, .y]'; }
MOVED=no
for f in 0.6 0.75 0.5; do
  BEFORE=$(pos); D=$(drive drag $f); sleep 0.25; AFTER=$(pos)
  note "fling $D: he was at $BEFORE, now $AFTER"
  [ "$(jq -n "($AFTER[0] - $BEFORE[0]) > 100" 2>/dev/null)" = true ] && { MOVED=yes; break; }
  sleep 3
done
check "dragging and flinging moves him" eq $MOVED yes
snap 5-thrown
check "still running after being thrown" alive
# ---- standing on a window, riding it, falling off ------------------------------
# A window from another app at (250, 300), 600 x 300. Its top edge is a ledge.
if [ -x ./ledgewin ]; then
  rm -f ledge.in; mkfifo ledge.in
  ./ledgewin 250 300 600 300 < ledge.in > /dev/null 2>&1 & LW=$!
  exec 7> ledge.in; sleep 3
  feet() { drive list | jq '[.[] | select(.layer == 3)] | max_by(.w * .h) | .y + .h'; }
  midx() { drive list | jq '[.[] | select(.layer == 3)] | max_by(.w * .h) | .x + .w / 2'; }
  him() { drive list | jq -c '[.[] | select(.layer == 3)] | max_by(.w * .h)'; }
  # on the edge: his feet on it, or (fishing, say) his picture straddling it with something hanging below
  near() { [ "$(him | jq --argjson t "$1" '(.y + .h) as $b | (($b - $t) | fabs) <= 14 or (.y < $t - 20 and $b > $t + 20 and $b < $t + 160)' 2>/dev/null)" = true ]; }
  below() { [ "$(him | jq --argjson t "$1" '.y > $t' 2>/dev/null)" = true ]; }
  LANDED=no
  for t in 1 2 3; do                                    # he may wriggle off or be busy: try a few times
    note "carry: $(drive carry 550 180)"
    within 5 near 300 && { LANDED=yes; break; }
    sleep 2
  done
  check "dropped over a window, he lands on its top" eq $LANDED yes
  note "feet at $(feet), window top at 300; middle at $(midx)"
  snap 6-on-window
  X0=$(midx); echo "slide 80 100 1.5" >&7               # gently: a sudden jerk throws him, on purpose
  check "he rides the window when it moves" within 4 near 400
  note "feet at $(feet), window top at 400; middle from $X0 to $(midx)"
  snap 7-riding
  echo "mini" >&7
  check "he falls off when the window is minimised" within 6 eval '! near 400'   # not on that edge any more
  note "feet at $(feet) after minimising"
  echo "quit" >&7; exec 7>&-; wait $LW 2>/dev/null
else
  check "the window helper built" false
fi
sleep 3
note "status click at $(drive status click)"
check "clicking the menu bar icon opens the burrow" within 3 has 0
drive den 11 120 > /dev/null; drive key 53 > /dev/null; within 3 gone 0   # a click on the earth gives it the keyboard
note "status right-click at $(drive status right)"
check "right-clicking the menu bar icon opens his menu" within 3 has 101
drive key 53 > /dev/null; within 3 gone 101
"$BIN" > run-second.log 2>&1 & P2=$!
check "a second copy exits by itself" within 5 eval '! kill -0 '$P2' 2>/dev/null'
check "a second copy opens the burrow in the first" within 3 has 0
drive den 11 120 > /dev/null; drive key 53 > /dev/null; within 3 gone 0; sleep 4

# ---- goodbye -----------------------------------------------------------------
within 15 has 3; sleep 2                                # he climbs back out of his hole first
menu; sleep 0.5
drive key 126 36 > /dev/null                            # Up from nothing lands on Goodbye
check "Goodbye quits the app" within 10 dead
check "his settings survive quitting" eq "$(ini name)" cab

# ---- starting at login, through launchd ------------------------------------------
/System/Library/Frameworks/CoreServices.framework/Frameworks/LaunchServices.framework/Support/lsregister -f "$PWD/Tomcoonery.app"
launchctl bootstrap gui/$(id -u) "$AGENT" 2>&1 | head -3
check "launchd starts him from the launch agent" within 15 eval 'pgrep -x Tomcoonery > /dev/null'
PID=$(pgrep -x Tomcoonery | head -1)
check "started at login, he comes out" within 10 has 3
launchctl bootout gui/$(id -u) "$AGENT" 2>/dev/null
open -b io.github.dani-uiu.tomcoonery; within 4 has 0       # what a second launch from Finder does
note "at login off: $(drive den 270 234)"
check "turning 'At login' off removes the launch agent" within 2 eval '! test -f "$AGENT"'
drive den 11 120 > /dev/null; drive key 53 > /dev/null; sleep 2
kill "$PID" 2>/dev/null

for f in run*.log; do [ -s "$f" ] && echo "::warning::$f: $(head -c 300 "$f" | tr '\n' ' ')"; done
{ echo "### macOS smoke test ($(sw_vers -productVersion), $(uname -m))"; for p in "${PASSED[@]}"; do echo "- ✅ $p"; done; for f in "${FAILED[@]}"; do echo "- ❌ $f"; done; } >> "${GITHUB_STEP_SUMMARY:-/dev/null}"
echo "::notice::macOS $(sw_vers -productVersion) $(uname -m): ${#PASSED[@]} passed, ${#FAILED[@]} failed. Passed: $(IFS='|'; echo "${PASSED[*]}")"
[ ${#FAILED[@]} -eq 0 ]
