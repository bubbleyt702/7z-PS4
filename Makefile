# Build system for the PS4 Homebrew Template.
# Project-specific values live in project.mk.

include project.mk

TOOLCHAIN ?= $(OO_PS4_TOOLCHAIN)
SDL2_INCLUDE_DIR ?= $(shell if [ -n "$(TOOLCHAIN)" ]; then find "$(TOOLCHAIN)" -type f -name SDL.h -print -quit | xargs -r dirname; fi)
SDL2_LIB_DIR ?= $(shell find "$(TOOLCHAIN)" -type f \( -name 'libSDL2.a' -o -name 'libSDL2.so' \) -print -quit | xargs -r dirname)
PKG_TOOLS := $(TOOLCHAIN)/bin/linux

CC = clang
CXX = clang++
LD = ld.lld

BUILD_DIR := build
TARGET_ELF := $(BUILD_DIR)/app.elf
TARGET_PKG := $(PKG_NAME)-$(VERSION).pkg

C_SOURCES := $(wildcard src/*.c)
CPP_SOURCES := $(wildcard src/*.cpp)
C_OBJECTS := $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(C_SOURCES))
CPP_OBJECTS := $(patsubst src/%.cpp,$(BUILD_DIR)/%.o,$(CPP_SOURCES))
OBJECTS := $(C_OBJECTS) $(CPP_OBJECTS)
DEPFILES := $(OBJECTS:.o=.d)

SDL_CFLAGS :=
SDL_LIBS :=
ifeq ($(USE_SDL2),1)
  SDL_CFLAGS := -isystem $(SDL2_INCLUDE_DIR)
  SDL_LIBS := -lSDL2\n  SDL_LDFLAGS := -L$(SDL2_LIB_DIR)
endif

LIBS ?= -lc -lkernel -lc++ -lSceLibcInternal -lSceUserService -lSceVideoOut -lSceAudioOut -lScePad -lSceSysmodule -lSceFreeType $(SDL_LIBS) $(EXTRA_LIBS)
COMMON_FLAGS := --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -O2 -Iinclude -isysroot $(TOOLCHAIN) -isystem $(TOOLCHAIN)/include $(SDL_CFLAGS)
CFLAGS ?= $(COMMON_FLAGS) -MMD -MP -c
CXXFLAGS ?= $(COMMON_FLAGS) -isystem $(TOOLCHAIN)/include/c++/v1 -std=c++17 -MMD -MP -c
LDFLAGS ?= -m elf_x86_64 -pie --script $(TOOLCHAIN)/link.x --eh-frame-hdr -L$(TOOLCHAIN)/lib $(SDL_LDFLAGS) $(LIBS) $(TOOLCHAIN)/lib/crt1.o

all: $(TARGET_PKG)

print-version:
	@echo "$(VERSION)"

print-pkg-name:
	@echo "$(PKG_NAME)"

print-use-sdl2:
	@echo "$(USE_SDL2)"

check-config:
	@printf '%s\n' '$(CONTENT_ID)' | awk 'length($$0) == 36 { ok=1 } END { if (!ok) { print "CONTENT_ID must be exactly 36 characters: $(CONTENT_ID)" > "/dev/stderr"; exit 1 } }'
	@printf '%s\n' '$(TITLE_ID)' | awk 'length($$0) == 9 { ok=1 } END { if (!ok) { print "TITLE_ID must be exactly 9 characters: $(TITLE_ID)" > "/dev/stderr"; exit 1 } }'
	@printf '%s\n' '$(PKG_NAME)' | grep -Eq '^[A-Za-z0-9._-]+$$' || (echo "PKG_NAME may contain only letters, numbers, dot, underscore and hyphen" && exit 1)
	@test -n "$(APP_NAME)" || (echo "APP_NAME cannot be empty" && exit 1)
	@test -n "$(VERSION)" || (echo "VERSION cannot be empty" && exit 1)
	@if [ "$(USE_SDL2)" != "0" ] && [ "$(USE_SDL2)" != "1" ]; then echo "USE_SDL2 must be 0 or 1"; exit 1; fi
	@if [ "$(USE_SDL2)" = "1" ]; then test -n "$(SDL2_INCLUDE_DIR)" -a -n "$(SDL2_LIB_DIR)" || (echo "SDL2 was enabled but its headers/library were not found"; exit 1); fi

$(BUILD_DIR):
	mkdir -p $@

$(BUILD_DIR)/%.o: src/%.c Makefile project.mk | $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $@ $<

$(BUILD_DIR)/%.o: src/%.cpp Makefile project.mk | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -o $@ $<

$(TARGET_ELF): $(OBJECTS) Makefile project.mk | check-config
	@test -n "$(OBJECTS)" || (echo "No .c or .cpp files found in src/" && exit 1)
	$(LD) $(OBJECTS) -o $@ $(LDFLAGS)

eboot.bin: $(TARGET_ELF)
	$(PKG_TOOLS)/create-fself -in=$(TARGET_ELF) -out=$(BUILD_DIR)/app.oelf --eboot "eboot.bin" --paid $(PAID)
	@test -s eboot.bin
	rm -f $(BUILD_DIR)/app.oelf

sce_sys/param.sfo: Makefile project.mk | check-config
	mkdir -p sce_sys
	$(PKG_TOOLS)/PkgTool.Core sfo_new $@
	$(PKG_TOOLS)/PkgTool.Core sfo_setentry $@ APP_TYPE --type Integer --maxsize 4 --value 1
	$(PKG_TOOLS)/PkgTool.Core sfo_setentry $@ APP_VER --type Utf8 --maxsize 8 --value '$(VERSION)'
	$(PKG_TOOLS)/PkgTool.Core sfo_setentry $@ ATTRIBUTE --type Integer --maxsize 4 --value 0
	$(PKG_TOOLS)/PkgTool.Core sfo_setentry $@ CATEGORY --type Utf8 --maxsize 4 --value 'gd'
	$(PKG_TOOLS)/PkgTool.Core sfo_setentry $@ CONTENT_ID --type Utf8 --maxsize 48 --value '$(CONTENT_ID)'
	$(PKG_TOOLS)/PkgTool.Core sfo_setentry $@ DOWNLOAD_DATA_SIZE --type Integer --maxsize 4 --value 0
	$(PKG_TOOLS)/PkgTool.Core sfo_setentry $@ SYSTEM_VER --type Integer --maxsize 4 --value 0
	$(PKG_TOOLS)/PkgTool.Core sfo_setentry $@ TITLE --type Utf8 --maxsize 128 --value '$(APP_NAME)'
	$(PKG_TOOLS)/PkgTool.Core sfo_setentry $@ TITLE_ID --type Utf8 --maxsize 12 --value '$(TITLE_ID)'
	$(PKG_TOOLS)/PkgTool.Core sfo_setentry $@ VERSION --type Utf8 --maxsize 8 --value '$(VERSION)'

pkg.gp4: eboot.bin sce_sys/param.sfo sce_sys/icon0.png sce_sys/about/right.sprx $(wildcard sce_module/*) $(shell find assets -type f ! -name 'icon0.svg' ! -name 'README.md' 2>/dev/null | LC_ALL=C sort) | check-config
	$(PKG_TOOLS)/create-gp4 -out $@ --content-id=$(CONTENT_ID) --files "$^"
	@test -s $@

$(TARGET_PKG): pkg.gp4
	@rm -f "$@"
	$(PKG_TOOLS)/PkgTool.Core pkg_build $< .
	@if [ ! -s "$@" ]; then \
		generated="$$(find . -type f -name '*.pkg' ! -path './.git/*' ! -path './build/*' ! -name '$@' -print -quit)"; \
		if [ -z "$$generated" ]; then echo "PkgTool.Core completed but no PKG output was found."; find . -type f -name '*.pkg' -print; exit 1; fi; \
		mv "$$generated" "$@"; \
	fi
	@test -s "$@"

clean:
	rm -rf $(BUILD_DIR) eboot.bin pkg.gp4 sce_sys/param.sfo *.pkg pkg-entries.txt extracted

-include $(DEPFILES)

.PHONY: all clean print-version print-pkg-name print-use-sdl2 check-config
