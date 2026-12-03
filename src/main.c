#define _POSIX_C_SOURCE 200809L

#include "macro.h"
#include "uinput_device.h"

#include <linux/input-event-codes.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>

static volatile sig_atomic_t running = 1;

static void on_sig(int sig) {
    (void)sig;
    running = 0;
}

int main(void) {
    struct sigaction sa = { .sa_handler = on_sig };
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    UinputDevice kb = { .fd = -1 };
    if (!uinput_device_init(&kb, "phantom-keys")) return 1;
    if (!uinput_device_enable_key(&kb, KEY_W) || !uinput_device_enable_key(&kb, KEY_SPACE)) {
        uinput_device_destroy(&kb);
        return 1;
    }
    if (!uinput_device_create(&kb)) {
        uinput_device_destroy(&kb);
        return 1;
    }

    InputListener list = { 0 };
    if (!input_listener_init(&list, 32, "phantom-keys")) {
        fprintf(stderr, "no readable keyboards found\n");
        uinput_device_destroy(&kb);
        return 1;
    }

    MacroState macro = {
        .kb = &kb,
        .toggle_key = KEY_F8,
        .key_a = KEY_W,
        .key_b = KEY_SPACE,
        .active = false,
    };

    printf("running (F8 to toggle, Ctrl+C to quit)\n");
    fflush(stdout);

    while (running) {
        macro_poll_once(&macro, &list, 200, &running);
    }

    if (macro.active) macro_set_active(&macro, false);

    input_listener_free(&list);
    uinput_device_destroy(&kb);
    return 0;
}
