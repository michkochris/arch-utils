cat << 'EOF' > Makefile
# ******************************************************************************
# * Filename:    Makefile
# * Author:      <michkochris@gmail.com>
# * Date:        2026-03-04
# * Description: Arch-Utils Zero-Dependency C89 Primitives & Utility Suite
# *              Staged in _install/ (_install/bin/, _install/lib/, _install/include/)
# * LICENSE:     GPLv3
# ******************************************************************************/

# --- COLOR DEFINITIONS ---
C_RESET   = \033[0m
C_BOLD    = \033[1m
C_CYAN    = \033[1;36m
C_GREEN   = \033[1;32m
C_YELLOW  = \033[1;33m
C_BLUE    = \033[1;34m
C_PURPLE  = \033[1;35m
C_RED     = \033[1;31m

# --- COMPILER & FLAGS ---
CC       ?= gcc
AR       ?= ar
PREFIX   ?= /usr/local
DESTDIR  ?=

ZLIB_AVAILABLE := $(shell pkg-config --exists zlib 2>/dev/null && echo 1 || (echo "int main(){}" | $(CC) -x c - -lz -o /dev/null >/dev/null 2>&1 && echo 1 || echo 0))
LZMA_AVAILABLE := $(shell pkg-config --exists liblzma 2>/dev/null && echo 1 || (echo "int main(){}" | $(CC) -x c - -llzma -o /dev/null >/dev/null 2>&1 && echo 1 || echo 0))
ZSTD_AVAILABLE := $(shell pkg-config --exists libzstd 2>/dev/null && echo 1 || (echo "int main(){}" | $(CC) -x c - -lzstd -o /dev/null >/dev/null 2>&1 && echo 1 || echo 0))

BASE_CFLAGS = -std=c89 -Wall -Wextra -Wpedantic -O3 -DNDEBUG -fno-semantic-interposition \
              -D_GNU_SOURCE -D_XOPEN_SOURCE=700 -I.

LIBS =
ifeq ($(ZLIB_AVAILABLE),1)
  BASE_CFLAGS += -DRUNEPKG_HAVE_ZLIB
  LIBS        += -lz
endif
ifeq ($(LZMA_AVAILABLE),1)
  BASE_CFLAGS += -DRUNEPKG_HAVE_LZMA
  LIBS        += -llzma
endif
ifeq ($(ZSTD_AVAILABLE),1)
  BASE_CFLAGS += -DRUNEPKG_HAVE_ZSTD
  LIBS        += -lzstd
endif

CFLAGS   := $(BASE_CFLAGS) $(CFLAGS)
SO_FLAGS  = -fPIC -fvisibility=hidden

# --- STAGING DIRECTORY (_install/) ---
INSTALL_DIR = _install
BIN_DIR     = $(INSTALL_DIR)/bin
LIB_DIR     = $(INSTALL_DIR)/lib
INC_DIR     = $(INSTALL_DIR)/include

# --- SOURCES & OBJECTS ---
C_SOURCES = runepkg_truematter.c runepkg_rawmatter.c runepkg_neomatter.c \
            runepkg_voidmatter.c runepkg_mirrormatter.c runepkg_spinmatter.c \
            runepkg_darkmatter.c runepkg_fluxmatter.c runepkg_oddmatter.c \
            runepkg_submatter.c runepkg_exomatter.c runepkg_digest.c \
            runepkg_redmatter.c runepkg_protomatter.c runepkg_graymatter.c \
            runepkg_nullmatter.c runepkg_psychic.c runepkg_antimatter.c \
            runepkg_defensive.c runepkg_util.c runepkg_config.c \
            runepkg_host.c runepkg_state.c runepkg_storage.c \
            runepkg_hash.c runepkg_pack.c runepkg_completion.c

LIB_OBJS  = $(C_SOURCES:.c=.pic.o)
STD_OBJS  = $(C_SOURCES:.c=.o)

APPLETS   = mkdir rm cp ln chmod chown touch readlink ar tar gzip gunzip xz unxz zstd unzstd md5sum sha256sum

# --- MASTER TARGETS ---
.DEFAULT_GOAL := all
.PHONY: all compile binary shared static libarchutils libarch-utils arch-utils-lib arch-utils arch-utilities clean clean-all install uninstall FORCE

all: shared static arch-utils arch-utilities
	@printf "$(C_GREEN)$(C_BOLD)==> [Arch-Utils Sovereign] All primitives, libraries & utility symlinks built & staged in $(INSTALL_DIR)/!$(C_RESET)\n"

%.pic.o: %.c
	@printf "$(C_BLUE)  CC  [PIC] $<$(C_RESET)\n"
	@$(CC) $(CFLAGS) $(SO_FLAGS) -c $< -o $@

%.o: %.c
	@printf "$(C_PURPLE)  CC  [STD] $<$(C_RESET)\n"
	@$(CC) $(CFLAGS) -c $< -o $@

$(LIB_DIR)/libarchutils.a: $(LIB_OBJS)
	@mkdir -p $(LIB_DIR)
	@printf "$(C_CYAN)$(C_BOLD)==> Creating static archive library ($(LIB_DIR)/libarchutils.a)...$(C_RESET)\n"
	@$(AR) rcs $@ $(LIB_OBJS)

$(LIB_DIR)/libarchutils.so: $(LIB_OBJS)
	@mkdir -p $(LIB_DIR)
	@printf "$(C_CYAN)$(C_BOLD)==> Linking shared C89 library ($(LIB_DIR)/libarchutils.so)...$(C_RESET)\n"
	@$(CC) -shared -Wl,-soname,libarchutils.so.1 $(LIB_OBJS) -o $@ $(LIBS)

static: $(LIB_DIR)/libarchutils.a
shared: $(LIB_DIR)/libarchutils.so
libarchutils: static shared
libarch-utils: libarchutils
arch-utils-lib: libarchutils

$(BIN_DIR)/arch-utils: arch_utils_main.c $(LIB_DIR)/libarchutils.a
	@mkdir -p $(BIN_DIR) $(INC_DIR)
	@printf "$(C_CYAN)$(C_BOLD)==> Linking arch-utils standalone CLI binary ($(BIN_DIR)/arch-utils)...$(C_RESET)\n"
	@$(CC) $(CFLAGS) arch_utils_main.c $(LIB_DIR)/libarchutils.a $(LIBS) -o $@
	@cp -f runepkg_*.h $(INC_DIR)/ 2>/dev/null || true

arch-utils: $(BIN_DIR)/arch-utils

arch-utilities: $(BIN_DIR)/arch-utils
	@mkdir -p $(BIN_DIR)
	@printf "$(C_YELLOW)==> Generating standalone utility symlinks inside $(BIN_DIR)/...$(C_RESET)\n"
	@cd $(BIN_DIR) && for applet in $(APPLETS); do ln -sf arch-utils $$applet; done
	@printf "$(C_GREEN)==> Utility symlinks staged successfully in $(BIN_DIR)/.$(C_RESET)\n"

clean:
	@printf "$(C_YELLOW)==> Cleaning object files, libraries, and staged binaries in $(INSTALL_DIR)/...$(C_RESET)\n"
	@rm -rf *.o *.pic.o *.d libarchutils.a libarchutils.so bin $(INSTALL_DIR)

clean-all: clean

install: all
	@mkdir -p $(DESTDIR)$(PREFIX)/bin $(DESTDIR)$(PREFIX)/lib $(DESTDIR)$(PREFIX)/include/archutils
	@cp -f $(BIN_DIR)/arch-utils $(DESTDIR)$(PREFIX)/bin/arch-utils
	@chmod 755 $(DESTDIR)$(PREFIX)/bin/arch-utils
	@cd $(DESTDIR)$(PREFIX)/bin && for applet in $(APPLETS); do ln -sf arch-utils $$applet; done
	@cp -f $(LIB_DIR)/libarchutils.a $(LIB_DIR)/libarchutils.so $(DESTDIR)$(PREFIX)/lib/
	@ln -sf libarchutils.so $(DESTDIR)$(PREFIX)/lib/libarchutils.so.1
	@cp -f runepkg_*.h $(DESTDIR)$(PREFIX)/include/archutils/ 2>/dev/null || true
	@printf "$(C_GREEN)==> Installation complete under $(PREFIX).$(C_RESET)\n"

uninstall:
	@rm -f $(DESTDIR)$(PREFIX)/bin/arch-utils
	@cd $(DESTDIR)$(PREFIX)/bin && rm -f $(APPLETS)
	@rm -f $(DESTDIR)$(PREFIX)/lib/libarchutils.a $(DESTDIR)$(PREFIX)/lib/libarchutils.so $(DESTDIR)$(PREFIX)/lib/libarchutils.so.1
	@rm -rf $(DESTDIR)$(PREFIX)/include/archutils
	@printf "$(C_GREEN)==> Uninstallation complete.$(C_RESET)\n"
EOF
