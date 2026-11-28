// Lists the busy or MIDI/audio threads: priority and CPU time used over 3 s
#include <OS.h>
#include <stdio.h>
#include <string.h>
#include <map>
static std::map<thread_id, bigtime_t> before;
static void scan(int print) {
  int32 tc = 0; team_info ti;
  while (get_next_team_info(&tc, &ti) == B_OK) {
    int32 c = 0; thread_info t;
    while (get_next_thread_info(ti.team, &c, &t) == B_OK) {
      bigtime_t total = t.user_time + t.kernel_time;
      if (!print) before[t.thread] = total;
      else if (strcasestr(t.name, "midi") || strcasestr(t.name, "audio") || (strncmp(t.name, "idle", 4) && total - before[t.thread] > 100000))
        printf("team %-6d prio %3d  cpu %5.1f%%  %s\n", (int) ti.team, (int) t.priority, (total - before[t.thread]) / 30000.0, t.name);
    }
  }
}
int main() { scan(0); snooze(3000000); scan(1); printf("(B_NORMAL=%d, real time from %d)\n", B_NORMAL_PRIORITY, B_REAL_TIME_DISPLAY_PRIORITY); }
