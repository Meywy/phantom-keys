#include "uinput_device.h"

#include <fcntl.h>
#include <linux/uinput.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static bool emit(int fd, int type, int code, int val) {
    struct input_event ev = {
        .type = (__u16)type,
        .code = (__u16)code,
        .value = val,
    };
    return write(fd, &ev, sizeof(ev)) == (ssize_t)sizeof(ev);
}

bool uinput_device_init(UinputDevice *dev, const char *name) {
    dev->fd = open("/dev/uinput", O_WRONLY | O_NONBLOCK);
    if (dev->fd < 0) {
        perror("open /dev/uinput");
        return false;
    }

    dev->name = name;
    if (ioctl(dev->fd, UI_SET_EVBIT, EV_KEY) < 0) {
        perror("UI_SET_EVBIT");
        uinput_device_destroy(dev);
        return false;
    }

    return true;
}

bool uinput_device_enable_key(UinputDevice *dev, int keycode) {
    if (ioctl(dev->fd, UI_SET_KEYBIT, keycode) < 0) {
        perror("UI_SET_KEYBIT");
        return false;
    }
    return true;
}

bool uinput_device_create(UinputDevice *dev) {
    struct uinput_setup setup;
    memset(&setup, 0, sizeof(setup));
    setup.id.bustype = BUS_USB;
    setup.id.vendor = 0x1234;
    setup.id.product = 0x5678;
    snprintf(setup.name, UINPUT_MAX_NAME_SIZE, "%s", dev->name);

    if (ioctl(dev->fd, UI_DEV_SETUP, &setup) < 0 || ioctl(dev->fd, UI_DEV_CREATE) < 0) {
        perror("uinput create");
        return false;
    }

    return true;
}

bool uinput_device_set_key(UinputDevice *dev, int keycode, bool pressed) {
    int val = pressed ? 1 : 0;
    return emit(dev->fd, EV_KEY, keycode, val) && emit(dev->fd, EV_SYN, SYN_REPORT, 0);
}

void uinput_device_destroy(UinputDevice *dev) {
    if (dev->fd >= 0) {
        ioctl(dev->fd, UI_DEV_DESTROY);
        close(dev->fd);
        dev->fd = -1;
    }
}
