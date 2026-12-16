# Odyink Server build system

ifeq ($(origin CC),default)
CC := gcc
endif
CPPFLAGS ?=
CFLAGS ?= -Wall -W -pedantic -std=c99
LDFLAGS ?=
LDLIBS ?=
TARGET ?= OdyinkServer
BUILD_DIR ?= build
LIBODY_DIR := ../../libody
LIBODY := $(LIBODY_DIR)/libody.a
LIBODY_DEPS := $(shell find $(LIBODY_DIR) -type f \( -name '*.c' -o -name '*.h' -o -name 'Makefile' \) -print 2>/dev/null)
GUI_BUILD_DIR ?= ../../build
GUI_TARGET ?= OdyinkServerGUI
BIN_DIR ?= ../../build/server

CC_TRIPLE := $(shell $(CC) -dumpmachine 2>/dev/null)
ifeq ($(OS),Windows_NT)
EXEEXT ?= .exe
else ifneq (,$(findstring mingw,$(CC_TRIPLE)))
EXEEXT ?= .exe
else
EXEEXT ?=
endif

INCLUDES := -Iinclude -I$(LIBODY_DIR) -I$(LIBODY_DIR)/include -I$(LIBODY_DIR)/lap/include
DEPFLAGS := -MMD -MP

SRC_DIRS := \
	command \
	fileop \
	opendoc \
	options

SOURCES := $(wildcard *.c)
SOURCES += $(foreach dir,$(SRC_DIRS),$(wildcard $(dir)/*.c))
OBJECTS := $(patsubst %.c,$(BUILD_DIR)/%.o,$(SOURCES))
DEPS := $(OBJECTS:.o=.d)
BINARY := $(BIN_DIR)/$(TARGET)$(EXEEXT)
GUI_BINARY := $(BIN_DIR)/$(GUI_TARGET)$(EXEEXT)

ifeq ($(V),1)
Q :=
CC_MSG :=
LD_MSG :=
else
Q := @
CC_MSG = @printf '  CC      %s\n' $<
LD_MSG = @printf '  LD      %s\n' $@
endif

.DEFAULT_GOAL := gui
.PHONY: all gui cui clean help

all: gui

gui: $(GUI_BUILD_DIR)/CMakeCache.txt
	$(Q)cmake --build $(GUI_BUILD_DIR) --target $(GUI_TARGET) -j
	@echo "GUI executable: $(GUI_BINARY)"

$(GUI_BUILD_DIR)/CMakeCache.txt:
	$(Q)cmake -S ../.. -B $(GUI_BUILD_DIR) -G Ninja -DCMAKE_BUILD_TYPE=Release

cui: $(BINARY)
	@echo "CUI executable: $(BINARY)"

$(LIBODY): $(LIBODY_DEPS)
	$(Q)$(MAKE) -C $(LIBODY_DIR) --no-print-directory

$(BINARY): $(OBJECTS) $(LIBODY)
	$(Q)mkdir -p $(dir $@)
	$(LD_MSG)
	$(Q)$(CC) $(LDFLAGS) -o $@ $(OBJECTS) $(LIBODY) $(LDLIBS)

$(BUILD_DIR)/%.o: %.c
	$(Q)mkdir -p $(dir $@)
	$(CC_MSG)
	$(Q)$(CC) $(CPPFLAGS) $(INCLUDES) $(CFLAGS) $(DEPFLAGS) -c -o $@ $<

$(OBJECTS): Makefile

clean:
	$(Q)rm -rf $(BUILD_DIR) $(BINARY)
	$(Q)$(MAKE) -C $(LIBODY_DIR) clean --no-print-directory
	$(Q)rm -f ../../$(TARGET)$(EXEEXT)
	$(Q)rm -f ../../$(GUI_TARGET)$(EXEEXT)
	$(Q)rm -f $(TARGET)$(EXEEXT)
	$(Q)rm -f $(GUI_BINARY)
	$(Q)rm -f $(GUI_TARGET)$(EXEEXT)
	$(Q)rm -f $(GUI_BUILD_DIR)/bin/$(GUI_TARGET)$(EXEEXT)

help:
	@echo "Usage: make [target] [V=1]"
	@echo ""
	@echo "Targets:"
	@echo "  all        build the GUI (default)"
	@echo "  gui        build $(GUI_BINARY)"
	@echo "  cui        build the character interface $(BINARY)"
	@echo "  clean      remove build output"
	@echo "  help       show this help"
	@echo ""
	@echo "Use V=1 to show CUI compiler commands."

-include $(DEPS)
