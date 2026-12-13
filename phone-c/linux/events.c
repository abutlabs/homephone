#include "events.h"

#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int fds[2] = {-1, -1};

int events_init(void) {
  if (pipe(fds) != 0) return -1;
  fcntl(fds[0], F_SETFL, O_NONBLOCK);
  return 0;
}

int events_fd(void) { return fds[0]; }

void events_post(ev_type type, int a, const char *s1, const char *s2) {
  hp_event ev = {type, a, s1 ? strdup(s1) : NULL, s2 ? strdup(s2) : NULL};
  /* A pipe write of this size is atomic, so threads can share it. */
  if (write(fds[1], &ev, sizeof ev) != sizeof ev) {
    free(ev.s1);
    free(ev.s2);
  }
}

int events_take(hp_event *ev) {
  return read(fds[0], ev, sizeof *ev) == sizeof *ev;
}
