#ifndef UINPUT_DEVICE_H
#define UINPUT_DEVICE_H

#include <stdbool.h>

typedef struct {
    int fd;
    const char *name;
} UinputDevice;

bool uinput_device_init(UinputDevice *dev, const char *name);
bool uinput_device_enable_key(UinputDevice *dev, int keycode);
bool uinput_device_create(UinputDevice *dev);
bool uinput_device_set_key(UinputDevice *dev, int keycode, bool pressed);
void uinput_device_destroy(UinputDevice *dev);

#endif
