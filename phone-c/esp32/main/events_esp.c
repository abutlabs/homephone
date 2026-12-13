/* Events from the worker tasks to the main task, through a FreeRTOS queue
 * (the Linux build uses a pipe). */
#include <stdlib.h>
#include <string.h>

#include "events.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

static QueueHandle_t q;

int events_init(void) {
  q = xQueueCreate(32, sizeof(hp_event));
  return q ? 0 : -1;
}

int events_fd(void) { return -1; }

void events_post(ev_type type, int a, const char *s1, const char *s2) {
  hp_event ev = {type, a, s1 ? strdup(s1) : NULL, s2 ? strdup(s2) : NULL};
  if (xQueueSend(q, &ev, 0) != pdTRUE) {
    free(ev.s1);
    free(ev.s2);
  }
}

int events_take(hp_event *ev) { return xQueueReceive(q, ev, 0) == pdTRUE; }
