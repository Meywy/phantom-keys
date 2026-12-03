#define _POSIX_C_SOURCE 200809L

#include "macro.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <linux/input.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static bool can_press_keys(int fd) {
    unsigned long evbit = 0;
    return ioctl(fd, EVIOCGBIT(0, sizeof(evbit)), &evbit) >= 0 && (evbit & (1UL << EV_KEY));
}

static bool is_our_device(int fd, const char *ignore_name) {
    if (!ignore_name) return false;
    char name[128] = {0};
    return ioctl(fd, EVIOCGNAME(sizeof(name)), name) >= 0 && strcmp(name, ignore_name) == 0;
}

bool input_listener_init(InputListener *list, int cap, const char *ignore_name) {
    list->fds = calloc((size_t)cap, sizeof(*list->fds));
    if (!list->fds) {
        perror("calloc");
        return false;
    }

    list->count = 0;
    list->cap = cap;

    DIR *dir = opendir("/dev/input");
    if (!dir) {
        perror("opendir /dev/input");
        input_listener_free(list);
        return false;
    }

    struct dirent *ent;
    while ((ent = readdir(dir)) && list->count < list->cap) {
        if (strncmp(ent->d_name, "event", 5) != 0) continue;

        char path[PATH_MAX];
        int n = snprintf(path, sizeof(path), "/dev/input/%s", ent->d_name);
        if (n < 0 || (size_t)n >= sizeof(path)) continue;

        int fd = open(path, O_RDONLY | O_NONBLOCK);
        if (fd < 0) continue;

        if (is_our_device(fd, ignore_name) || !can_press_keys(fd)) {
            close(fd);
            continue;
        }

        list->fds[list->count].fd = fd;
        list->fds[list->count].events = POLLIN;
        list->count++;
    }

    closedir(dir);

    if (list->count == 0) {
        input_listener_free(list);
        return false;
    }

    return true;
}

void input_listener_free(InputListener *list) {
    if (list->fds) {
        for (int i = 0; i < list->count; i++) {
            if (list->fds[i].fd >= 0) close(list->fds[i].fd);
        }
        free(list->fds);
        list->fds = NULL;
    }
    list->count = 0;
    list->cap = 0;
}

bool macro_set_active(MacroState *m, bool active) {
    if (!uinput_device_set_key(m->kb, m->key_a, active)) return false;
    if (!uinput_device_set_key(m->kb, m->key_b, active)) {
        // don't leave key_a stuck if the second key fails
        uinput_device_set_key(m->kb, m->key_a, !active);
        return false;
    }

    m->active = active;
    printf("hold: %s\n", active ? "on" : "off");
    fflush(stdout);
    return true;
}

static void read_events(MacroState *m, int fd, volatile sig_atomic_t *running) {
    struct input_event ev;
    while (*running) {
        ssize_t n = read(fd, &ev, sizeof(ev));
        if (n < 0) {
            if (errno == EINTR) continue;
            break;
        }
        if ((size_t)n != sizeof(ev)) break;

        if (ev.type == EV_KEY && ev.code == (__u16)m->toggle_key && ev.value == 1) {
            if (!macro_set_active(m, !m->active)) {
                fprintf(stderr, "failed to toggle macro\n");
            }
        }
    }
}

void macro_poll_once(MacroState *m, InputListener *list, int timeout_ms, volatile sig_atomic_t *running) {
    if (!*running) return;

    int rc = poll(list->fds, (nfds_t)list->count, timeout_ms);
    if (rc < 0) {
        if (errno != EINTR) perror("poll");
        return;
    }
    if (rc == 0) return;

    for (int i = 0; i < list->count && *running; i++) {
        short revents = list->fds[i].revents;

        // device went away (unplugged) - drop it instead of spinning on POLLERR
        if (revents & (POLLERR | POLLHUP | POLLNVAL)) {
            close(list->fds[i].fd);
            list->fds[i] = list->fds[--list->count];
            i--;
            continue;
        }

        if (revents & POLLIN) {
            read_events(m, list->fds[i].fd, running);
        }
    }
}
