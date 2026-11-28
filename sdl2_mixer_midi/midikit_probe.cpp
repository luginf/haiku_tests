// Haiku's MIDI Kit alone (BMidiSynthFile, libmidi.so): no SDL, no libfluidsynth.
// argv[1]: a MIDI file (midi_probe writes /tmp/t.mid).
#include <Application.h>
#include <Entry.h>
#include <MidiSynthFile.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#define SAY(...) do { printf(__VA_ARGS__); printf("\n"); fflush(stdout); sync(); } while (0)
int main(int argc, char **argv) {
  alarm(25);
  BApplication app("application/x-vnd.haiku-tests-midikit");
  entry_ref ref;
  status_t err = get_ref_for_path(argc > 1 ? argv[1] : "/tmp/t.mid", &ref);
  if (err != B_OK) { SAY("no file: %s", strerror(err)); return 1; }
  BMidiSynthFile song;
  err = song.LoadFile(&ref);
  SAY("LoadFile: %s", strerror(err));
  if (err != B_OK) return 1;
  song.EnableLooping(true);
  err = song.Start();
  SAY("Start: %s", strerror(err));
  sleep(12);
  song.Stop();
  SAY("done");
}
