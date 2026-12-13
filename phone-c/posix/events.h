/* Events from the worker threads (hook, audio, WebRTC) to the main loop.
 * The phone core only ever runs on the main thread. */
#ifndef HP_EVENTS_H
#define HP_EVENTS_H

typedef enum {
  EV_HOOK = 1,     /* a = off_hook */
  EV_DIGIT,        /* a = digit */
  EV_LOCAL_SDP,    /* s1 = "offer"/"answer", s2 = sdp */
  EV_MEDIA_FAILED,
  EV_MEDIA_CONNECTED,
} ev_type;

typedef struct {
  ev_type type;
  int a;
  char *s1, *s2; /* heap strings, freed by the receiver */
} hp_event;

int events_init(void);
int events_fd(void); /* readable when an event is waiting */
void events_post(ev_type type, int a, const char *s1, const char *s2);
int events_take(hp_event *ev); /* 1 if one was read */

#endif
