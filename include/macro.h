#ifndef MACRO_H
#define MACRO_H

#include "uinput_device.h"

#include <poll.h>
#include <signal.h>
#include <stdbool.h>

typedef struct {
    UinputDevice *kb;
    int toggle_key;
    int key_a;
    int key_b;
    bool active;
} MacroState;

typedef struct {
    struct pollfd *fds;
    int count;
    int cap;
} InputListener;

bool input_listener_init(InputListener *list, int cap, const char *ignore_name);
void input_listener_free(InputListener *list);
bool macro_set_active(MacroState *m, bool active);
void macro_poll_once(MacroState *m, InputListener *list, int timeout_ms, volatile sig_atomic_t *running);

#endif
