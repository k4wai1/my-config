PREFIX ?= $(HOME)/.local
BINDIR ?= $(PREFIX)/bin
DATADIR ?= $(PREFIX)/share/vitbar

CC ?= cc
WAYLAND_SCANNER ?= wayland-scanner
PKG_CONFIG ?= pkg-config

CFLAGS ?= -O2 -Wall -Wextra -std=c11
EXTRA_CFLAGS ?=

FCFT_CFLAGS ?= $(shell $(PKG_CONFIG) --cflags fcft 2>/dev/null)
FCFT_LIBS ?= $(shell $(PKG_CONFIG) --libs fcft 2>/dev/null || echo -lfcft)

CPPFLAGS += -Ibuild $(EXTRA_CFLAGS) $(shell $(PKG_CONFIG) --cflags pixman-1 wayland-client) $(FCFT_CFLAGS)
LDLIBS := $(shell $(PKG_CONFIG) --libs pixman-1 wayland-client wayland-cursor) $(FCFT_LIBS) -lm

BUILD_DIR := build
PROTO_DIR := protocols

LAYER_XML := $(PROTO_DIR)/wlr-layer-shell-unstable-v1.xml
XDG_XML := $(PROTO_DIR)/xdg-output-unstable-v1.xml
XDG_SHELL_XML := $(PROTO_DIR)/xdg-shell.xml

LAYER_H := $(BUILD_DIR)/wlr-layer-shell-unstable-v1-protocol.h
LAYER_C := $(BUILD_DIR)/wlr-layer-shell-unstable-v1-protocol.c
XDG_H := $(BUILD_DIR)/xdg-output-unstable-v1-protocol.h
XDG_C := $(BUILD_DIR)/xdg-output-unstable-v1-protocol.c
XDG_SHELL_H := $(BUILD_DIR)/xdg-shell-client-protocol.h
XDG_SHELL_C := $(BUILD_DIR)/xdg-shell-protocol.c

SRC := vitbar.c $(LAYER_C) $(XDG_C) $(XDG_SHELL_C)
OBJ := $(BUILD_DIR)/vitbar.o $(BUILD_DIR)/wlr-layer-shell-unstable-v1-protocol.o $(BUILD_DIR)/xdg-output-unstable-v1-protocol.o $(BUILD_DIR)/xdg-shell-protocol.o

all: vitbar

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(LAYER_H): $(LAYER_XML) | $(BUILD_DIR)
	$(WAYLAND_SCANNER) client-header $< $@

$(LAYER_C): $(LAYER_XML) | $(BUILD_DIR)
	$(WAYLAND_SCANNER) private-code $< $@

$(XDG_H): $(XDG_XML) | $(BUILD_DIR)
	$(WAYLAND_SCANNER) client-header $< $@

$(XDG_C): $(XDG_XML) | $(BUILD_DIR)
	$(WAYLAND_SCANNER) private-code $< $@

$(XDG_SHELL_H): $(XDG_SHELL_XML) | $(BUILD_DIR)
	$(WAYLAND_SCANNER) client-header $< $@

$(XDG_SHELL_C): $(XDG_SHELL_XML) | $(BUILD_DIR)
	$(WAYLAND_SCANNER) private-code $< $@

$(BUILD_DIR)/vitbar.o: vitbar.c $(LAYER_H) $(XDG_H) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/wlr-layer-shell-unstable-v1-protocol.o: $(LAYER_C) $(LAYER_H) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Wno-unused-parameter -c $< -o $@

$(BUILD_DIR)/xdg-output-unstable-v1-protocol.o: $(XDG_C) $(XDG_H) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Wno-unused-parameter -c $< -o $@

$(BUILD_DIR)/xdg-shell-protocol.o: $(XDG_SHELL_C) $(XDG_SHELL_H) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Wno-unused-parameter -c $< -o $@

vitbar: $(OBJ)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(OBJ) $(LDLIBS)

install: vitbar
	install -Dm755 vitbar $(DESTDIR)$(BINDIR)/vitbar
	install -Dm644 config $(DESTDIR)$(DATADIR)/config
	install -Dm644 cava.conf $(DESTDIR)$(DATADIR)/cava.conf

uninstall:
	rm -f $(DESTDIR)$(BINDIR)/vitbar
	rm -rf $(DESTDIR)$(DATADIR)

clean:
	rm -rf $(BUILD_DIR) vitbar

.PHONY: all install uninstall clean
