#!/bin/sh
# Usage: ./run.sh [soundfont.sf2]
# Builds the tests and runs them one after the other; the output also goes to report.txt.
# DANGER: playing MIDI may freeze Haiku (seen with one processor). Save your work first.
# Some tests crash on purpose: close the crash window, or wait, the script kills it.
cd "$(dirname "$0")" || exit 1
L=/boot/system/lib
SF=
if [ -n "$1" ]; then SF=$(cd "$(dirname "$1")" && pwd)/$(basename "$1"); [ -f "$SF" ] || { echo "no such file: $1"; exit 1; }; fi

echo "building..."
g++ midi_probe.cpp -o midi_probe $L/libSDL2-2.0.so.0 $L/libSDL2_mixer-2.0.so.0 || exit 1
g++ wav_probe.cpp -o wav_probe $L/libSDL2-2.0.so.0 $L/libSDL2_mixer-2.0.so.0 || exit 1
g++ midikit_probe.cpp -o midikit_probe -lbe -lmidi || exit 1
g++ fluid_probe.cpp -o fluid_probe || exit 1
g++ fluid_probe.cpp -o fluid_probe_libmidi -Wl,--no-as-needed -lmidi || exit 1
g++ threads.cpp -o threads || exit 1
g++ libs.cpp -o libs || exit 1

crashes() { grep -ac "debug_server: Thread" /var/log/syslog; }

# run NAME DESCRIPTION COMMAND...: runs the command, samples the threads while it plays,
# then shows its exit status, its output and the crash it left in the system log.
run() {
  name=$1; echo; echo "=============== $name: $2"; shift 2
  before=$(crashes)
  sync
  "$@" > "$name.log" 2>&1 &
  pid=$!
  # a crashed program is held by Haiku's debugger window: kill it after 40 s
  ( sleep 40; kill -9 $pid ) >/dev/null 2>&1 &
  dog=$!
  sleep 5
  if kill -0 $pid 2>/dev/null; then echo "-- threads (MIDI, audio and busy ones, 3 s sample)"; ./threads | grep -vE "midi_server|multi_audio|Audio Mixer|devices watcher"; fi
  wait $pid
  status=$?
  kill $dog 2>/dev/null
  echo "-- exit status: $status"
  echo "-- output"; cat "$name.log"
  if [ "$(crashes)" != "$before" ]; then
    echo "-- CRASH (system log)"
    n=$(grep -an "debug_server: Thread" /var/log/syslog | tail -1 | cut -d: -f1)
    tail -n +"$n" /var/log/syslog | grep -a "^KERN" | head -12
  fi
  sync
}

{
  echo "=============== system"
  uname -a; sysinfo -cpu 2>/dev/null | head -1; echo "SDL_AUDIODRIVER=${SDL_AUDIODRIVER:-(default)}"
  pkgman search -i -D sdl2_mixer 2>/dev/null; pkgman search -i -D fluidsynth 2>/dev/null
  echo; echo "=============== libraries and formats"; ./libs
  echo; echo "=============== fluid_* functions exported"
  for l in libmidi.so libfluidsynth.so.2; do
    echo "$l: $(nm -D --defined-only $L/$l 2>/dev/null | grep -cE ' T _?(new_|delete_)?fluid_')"
  done
  echo "libSDL2_mixer needs: $(readelf -d $L/libSDL2_mixer-2.0.so.0 | grep NEEDED | sed 's/.*\[//;s/\]//' | tr '\n' ' ')"

  run T1_wav "control: SDL2_mixer plays a WAV file" ./wav_probe
  unset SDL_SOUNDFONTS
  run T2_sdl_midi_open "SDL2_mixer, audio opened, no MIDI" ./midi_probe 1
  run T3_sdl_midi_load "SDL2_mixer, MIDI loaded, not played, no soundfont" ./midi_probe 2
  run T4_sdl_midi_play "SDL2_mixer, MIDI played, no soundfont" ./midi_probe 3
  run T5_midikit "Haiku MIDI Kit alone, no SDL" ./midikit_probe /tmp/t.mid
  run T6_fluid "libfluidsynth alone, no soundfont" ./fluid_probe
  run T7_fluid_libmidi "libfluidsynth with libmidi.so linked, no soundfont" ./fluid_probe_libmidi
  if [ -n "$SF" ]; then
    run T8_fluid_sf "libfluidsynth alone, soundfont" ./fluid_probe "$SF"
    run T9_fluid_libmidi_sf "libfluidsynth with libmidi.so linked, soundfont" ./fluid_probe_libmidi "$SF"
    export SDL_SOUNDFONTS="$SF"
    run T10_sdl_midi_sf "SDL2_mixer, MIDI played, soundfont" ./midi_probe 3
  else
    echo; echo "(no soundfont given: T8 to T10 skipped)"
  fi
} 2>&1 | tee report.txt
sync
