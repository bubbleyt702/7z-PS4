TITLE := 7-Zip
VERSION ?= 00.01
TITLE_ID := ZZIP00001
CONTENT_ID := IV0000-ZZIP00001_00-7ZPS4APP00000000
TOOLCHAIN := $(OO_PS4_TOOLCHAIN)
CC := clang
CXX := clang++
LD := ld.lld
PKG := $(TOOLCHAIN)/bin/linux
INTDIR := build
LIBS := -lc -lkernel -lc++ -lSceLibcInternal -lSceUserService -lSceVideoOut -lSceAudioOut -lScePad -lSceSysmodule -lSceFreeType -lSDL2
CFLAGS := --target=x86_64-pc-freebsd12-elf -fPIC -O2 -isysroot $(TOOLCHAIN) -isystem $(TOOLCHAIN)/include -Ithird_party/miniz
CXXFLAGS := -Ithird_party/miniz --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -c -O2 -isysroot $(TOOLCHAIN) -isystem $(TOOLCHAIN)/include -isystem $(TOOLCHAIN)/include/c++/v1
LDFLAGS := -m elf_x86_64 -pie --script $(TOOLCHAIN)/link.x --eh-frame-hdr -L$(TOOLCHAIN)/lib $(LIBS) $(TOOLCHAIN)/lib/crt1.o
SOURCES := $(wildcard src/*.cpp)
C_SOURCES := $(wildcard third_party/miniz/*.c)
OBJECTS := $(patsubst src/%.cpp,$(INTDIR)/%.o,$(SOURCES)) $(patsubst third_party/miniz/%.c,$(INTDIR)/miniz_%.o,$(C_SOURCES))
ASSETS := $(shell find assets -type f ! -name 'icon0.svg' 2>/dev/null | LC_ALL=C sort)
MODULES := $(wildcard sce_module/*)

all: $(CONTENT_ID).pkg

$(INTDIR):
	mkdir -p $(INTDIR)

$(INTDIR)/%.o: src/%.cpp | $(INTDIR)
	$(CXX) $(CXXFLAGS) -o $@ $<

$(INTDIR)/miniz_%.o: third_party/miniz/%.c | $(INTDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

eboot.bin: $(OBJECTS)
	$(LD) $(OBJECTS) -o $(INTDIR)/7z.elf $(LDFLAGS)
	$(PKG)/create-fself -in=$(INTDIR)/7z.elf -out=$(INTDIR)/7z.oelf --eboot "eboot.bin" --paid 0x3800000000000011
	test -s eboot.bin
	rm -f $(INTDIR)/7z.oelf

sce_sys/param.sfo: Makefile
	mkdir -p sce_sys
	$(PKG)/PkgTool.Core sfo_new $@
	$(PKG)/PkgTool.Core sfo_setentry $@ APP_TYPE --type Integer --maxsize 4 --value 1
	$(PKG)/PkgTool.Core sfo_setentry $@ APP_VER --type Utf8 --maxsize 8 --value '$(VERSION)'
	$(PKG)/PkgTool.Core sfo_setentry $@ ATTRIBUTE --type Integer --maxsize 4 --value 0
	$(PKG)/PkgTool.Core sfo_setentry $@ CATEGORY --type Utf8 --maxsize 4 --value 'gd'
	$(PKG)/PkgTool.Core sfo_setentry $@ CONTENT_ID --type Utf8 --maxsize 48 --value '$(CONTENT_ID)'
	$(PKG)/PkgTool.Core sfo_setentry $@ DOWNLOAD_DATA_SIZE --type Integer --maxsize 4 --value 0
	$(PKG)/PkgTool.Core sfo_setentry $@ SYSTEM_VER --type Integer --maxsize 4 --value 0
	$(PKG)/PkgTool.Core sfo_setentry $@ TITLE --type Utf8 --maxsize 128 --value '$(TITLE)'
	$(PKG)/PkgTool.Core sfo_setentry $@ TITLE_ID --type Utf8 --maxsize 12 --value '$(TITLE_ID)'
	$(PKG)/PkgTool.Core sfo_setentry $@ VERSION --type Utf8 --maxsize 8 --value '$(VERSION)'

pkg.gp4: eboot.bin sce_sys/param.sfo sce_sys/icon0.png sce_sys/about/right.sprx $(MODULES) $(ASSETS)
	$(PKG)/create-gp4 -out $@ --content-id=$(CONTENT_ID) --files "$^"
	test -s $@

$(CONTENT_ID).pkg: pkg.gp4
	$(PKG)/PkgTool.Core pkg_build $< .
	test -s $@

clean:
	rm -rf $(INTDIR) eboot.bin pkg.gp4 sce_sys/param.sfo *.pkg

.PHONY: all clean
