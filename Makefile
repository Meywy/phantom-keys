CC ?= gcc
CFLAGS := -std=c17 -O2 -Wall -Wextra -Iinclude
TARGET := phantom-keys
SRCS := src/main.c src/macro.c src/uinput_device.c
OBJS := $(SRCS:.c=.o)

.PHONY: all clean install

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(TARGET)

src/%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

install: $(TARGET)
	mkdir -p $(DESTDIR)/bin
	cp $(TARGET) $(DESTDIR)/bin/$(TARGET)

clean:
	rm -f $(OBJS) $(TARGET)
