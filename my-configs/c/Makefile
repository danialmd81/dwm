# Native helpers for the dwm session.
#   make            build everything into build/
#   make install    install to $(BINDIR) (default ~/.local/bin)
#
# dwm-monitor  one daemon: Caps/Num Lock, keyboard layout and fan profile
# sb           multi-call status block binary (sb-cpu, sb-memory, sb-netspeed)

CC      ?= cc
CFLAGS  ?= -O2 -pipe
CFLAGS  += -std=c11 -Wall -Wextra -Wpedantic
LDFLAGS ?=

BUILD   := build
PREFIX  ?= $(HOME)/.local
BINDIR  ?= $(PREFIX)/bin
SBDIR   ?= $(BINDIR)/statusbar

COMMON      := common/common.c
MONITOR_SRC := $(wildcard monitor/*.c) $(COMMON)
SB_SRC      := $(wildcard statusbar/*.c) $(COMMON)
SB_BLOCKS   := clock cpu memory netspeed

all: $(BUILD)/dwm-monitor $(BUILD)/sb

$(BUILD):
	mkdir -p $@

$(BUILD)/dwm-monitor: $(MONITOR_SRC) monitor/monitor.h common/common.h | $(BUILD)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(MONITOR_SRC) -lX11

$(BUILD)/sb: $(SB_SRC) statusbar/blocks.h common/common.h | $(BUILD)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(SB_SRC)

# `install` unlinks the destination first, so hardlinked copies are replaced safely.
install: all
	mkdir -p $(BINDIR) $(SBDIR)
	install -m 755 $(BUILD)/dwm-monitor $(BINDIR)/
	install -m 755 $(BUILD)/sb $(SBDIR)/
	for block in $(SB_BLOCKS); do ln -sfn sb $(SBDIR)/sb-$$block; done

clean:
	rm -rf $(BUILD)

.PHONY: all install clean
