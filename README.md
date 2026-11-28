# haiku_tests

Small test programs for Haiku, in plain C++, with no dependency beyond system
packages.

## sdl2_mixer_midi

Why does playing a MIDI file with SDL2_mixer crash or freeze Haiku?

**Warning:** some tests crash on purpose, and playing MIDI may freeze the whole
system on a machine with one processor. Save your work first, and take a
snapshot if this is a virtual machine.

### Running

64-bit Haiku, with `libsdl2`, `sdl2_mixer`, `sdl2_image`, `sdl2_ttf` and
`fluidsynth2` (`pkgman install ...`; the `*_devel` packages are not needed).

    cd sdl2_mixer_midi
    ./run.sh                       # without a soundfont (T1 to T7)
    ./run.sh /path/TimGM6mb.sf2    # with a soundfont (T1 to T10)

The output goes to `report.txt`. A crash opens Haiku's crash window: close the
program there, or wait, the script kills it after 40 seconds.

No soundfont is included. On Debian: `/usr/share/sounds/sf2/TimGM6mb.sf2`
(package `timgm6mb-soundfont`).

The audio driver of the machine is used, so you can hear whether notes play.
`SDL_AUDIODRIVER=dummy ./run.sh ...` reproduces the conditions of the reference
run (it only affects SDL audio, not Haiku's MIDI Kit).

### The tests

| test | program | what it does |
|---|---|---|
| T1 | `wav_probe` | control: SDL2_mixer plays a WAV file |
| T2 | `midi_probe 1` | SDL2_mixer opens the audio, no MIDI |
| T3 | `midi_probe 2` | loads a MIDI file, does not play it |
| T4 | `midi_probe 3` | loads and plays it, no soundfont |
| T5 | `midikit_probe` | Haiku's MIDI Kit alone (`BMidiSynthFile`), no SDL |
| T6 | `fluid_probe` | libfluidsynth alone: new synth, delete |
| T7 | `fluid_probe_libmidi` | the same code, linked with `libmidi.so` |
| T8 | `fluid_probe sf2` | T6, loading a soundfont |
| T9 | `fluid_probe_libmidi sf2` | T7, with a soundfont |
| T10 | `midi_probe 3` | T4 with `SDL_SOUNDFONTS` set |

`threads` lists the priority and CPU use of the MIDI, audio and busy threads
while a test plays. `libs` shows which SDL2 libraries load and which formats
they accept. The MIDI file is three notes, written by `midi_probe`.

### Reference results (2026-11-28)

Haiku R1 beta6+development (hrev60072+1284) x86_64 in VirtualBox on an Intel
i5-4430, 2 processors, sdl2_mixer 2.8.1-1, fluidsynth2 2.1.8-3 (library file
`libfluidsynth.so.2.3.8`), SDL audio driver `dummy`. Full output in `results/`.
CPU figures are percent of one processor and vary from run to run.

| test | result |
|---|---|
| T1 to T3 | exit normally, no `MidiRunThread` |
| T4 | exits normally; `MidiEventThread` (priority 120) and `MidiRunThread` (110) use about 18 to 37 % each; prints `fluidsynth: error: Invalid filename` |
| T5 | **the same two threads and the same message, without SDL**, about 33 % each |
| T6, T8 | no problem (in T8 the soundfont loads) |
| T7, T9 | **segmentation fault in `new_fluid_synth`** |
| T10 | segmentation fault, same stack, inside `Mix_LoadMUS` |

The libraries all load. SDL2_mixer accepts FLAC, MOD, MP3, OGG and MID, not
Opus; SDL2_image accepts JPG, PNG, TIF and WEBP.

### What this shows

**1. Symbol clash between `libmidi.so` and `libfluidsynth`.** `libmidi.so`
contains its own copy of FluidSynth and exports it (363 `fluid_*` functions,
359 in `libfluidsynth`). When both are in a process, libfluidsynth ends up
calling the other copy:

    libmidi.so         delete_fluid_synth     <- crash
    libfluidsynth.so   new_fluid_synth
    program            main

T6 against T7 is the whole case: same code, the only difference is that
`libmidi.so` is linked. No SDL is involved. SDL2_mixer links `libmidi.so` (for
its native MIDI backend) and also uses FluidSynth, so it gets both.

**2. Real time threads in the MIDI Kit.** T5 shows that Haiku's own synthesizer
starts threads at real time priorities (100 and above; a normal program runs at
10) even though it reports that it could not load a soundfont.

### What is deduced, not proven

- T4 does not crash although T7 does: SDL2_mixer probably does not create a
  FluidSynth synth when it finds no soundfont, and falls back to the MIDI Kit.
- A complete freeze (screen frozen, no kernel debugger, SSH not answering) was
  seen with **one** processor, with a game playing MIDI through Lugforth, not
  with these programs. Real time threads starving everything else would explain
  it, but two threads at 33 % do not prove it.
- Whether this CPU use is a bug, or the normal cost of the synthesizer in a
  virtual machine, is not known. Nor whether it makes any sound here.
- Only one machine, a virtual one, has been tested.

### Where it could be fixed

- Haiku (`libmidi.so`): do not export the embedded FluidSynth symbols, or use
  the system's libfluidsynth. This would address the crash.
- HaikuPorts (`sdl2_mixer`): building without the native MIDI backend would
  avoid linking `libmidi.so` (not tried).

### To note when testing on another machine

- Real or virtual, number of processors, Haiku version.
- Can you hear the three notes in T4, T5 and T1's tone?
- Does the system stay usable while T4 and T5 play?
- Keep `report.txt` as `results/<date>_<machine>.txt`.

If the machine has one processor, T4 and T5 are the risky ones.
