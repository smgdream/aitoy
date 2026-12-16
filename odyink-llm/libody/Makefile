# libody build system

ifeq ($(origin CC),default)
CC := gcc
endif
CPPFLAGS ?=
CFLAGS ?= -Wall -W -pedantic -std=c99
LDFLAGS ?=
BUILD_DIR ?= build

AR ?= ar
ARFLAGS = rcs

INCLUDES := -I. -Iinclude -Ilap/include
DEPFLAGS := -MMD -MP

SRC_DIRS := \
	lap \
	lap/chain \
	lap/laparc \
	lap/list \
	lap/other \
	ocfg \
	fileop \
	process \
	network \
	query \
	document \
	store \
	other

SOURCES := $(wildcard *.c)
SOURCES += $(foreach dir,$(SRC_DIRS),$(wildcard $(dir)/*.c))
OBJECTS := $(patsubst %.c,$(BUILD_DIR)/%.o,$(SOURCES))
DEPS := $(OBJECTS:.o=.d)
LIBRARY := libody.a

ifeq ($(V),1)
Q :=
CC_MSG :=
AR_MSG :=
else
Q := @
CC_MSG = @printf '  CC      %s\n' $<
AR_MSG = @printf '  AR      %s\n' $@
endif

.DEFAULT_GOAL := all
.PHONY: all clean help

all: $(LIBRARY)

$(LIBRARY): $(OBJECTS)
	$(AR_MSG)
	$(Q)$(AR) $(ARFLAGS) $@ $(OBJECTS)

$(BUILD_DIR)/%.o: %.c
	$(Q)mkdir -p $(dir $@)
	$(CC_MSG)
	$(Q)$(CC) $(CPPFLAGS) $(INCLUDES) $(CFLAGS) $(DEPFLAGS) -c -o $@ $<

$(OBJECTS): Makefile

clean:
	$(Q)rm -rf $(BUILD_DIR) $(LIBRARY)

help:
	@echo "Usage: make [target] [V=1]"
	@echo ""
	@echo "Targets:"
	@echo "  all        build $(LIBRARY) (default)"
	@echo "  clean      remove build output"
	@echo "  help       show this help"
	@echo ""
	@echo "Use V=1 to show compiler commands."

-include $(DEPS)
