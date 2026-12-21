# ==============================================================================
# Arch-Utils Master Makefile — Zero-Dependency C89 Primitives & Package Helpers
# ==============================================================================

# --- COLOR DEFINITIONS (Light-Themed / Vibrant Sci-Fi Palette) ---
C_RESET   = \033[0m
C_BOLD    = \033[1m
C_BLUE    = \033[1;34m
C_CYAN    = \033[1;36m
C_AZURE   = \033[38;5;39m
C_SKY     = \033[38;5;117m
C_GREEN   = \033[1;32m
C_RED     = \033[1;31m
C_WHITE   = \033[1;37m

CC       ?= gcc
CXX      ?= g++
AR       ?= ar
PREFIX   ?= /usr/local
DESTDIR  ?=

STATIC ?= 0
ifeq ($(STATIC),1)
  CC = musl-gcc
  STATIC_FLAGS = -static
else
  STATIC_FLAGS =
endif

CFLAGS   = -std=c89 -D_POSIX_C_SOURCE=200809L -D_XOPEN_SOURCE=700 -Wall -Wextra -Wpedantic -Werror -Wshadow -Wundef -O3 -DNDEBUG -I. $(STATIC_FLAGS)
CXXFLAGS = -std=c++17 -Wall -Wextra -O3 -DNDEBUG -I. $(STATIC_FLAGS)
SO_FLAGS = -fPIC -fvisibility=hidden
LIBS     = -pthread $(STATIC_FLAGS)

INSTALL_DIR = _install
BIN_DIR     = $(INSTALL_DIR)/bin
LIB_DIR     = $(INSTALL_DIR)/lib
INC_DIR     = $(INSTALL_DIR)/include

# Pure ANSI C89 Layer 0 canonical source inventory (30 zero-dependency modules)
C_SOURCES = utility_config.c utility_state.c utility_stream.c utility_http_fsm.c utility_net.c utility_h2.c utility_h3.c \
            utility_tri_pkg.c utility_tri_pkg_deb.c utility_tri_pkg_rpm.c utility_tri_pkg_alpm.c \
            utility_digestion.c utility_defensive.c utility_host.c utility_antimatter.c \
            utility_deflate.c utility_xz.c utility_zstd.c \
            utility_truematter.c utility_rawmatter.c utility_neomatter.c utility_voidmatter.c \
            utility_mirrormatter.c utility_spinmatter.c utility_darkmatter.c utility_fluxmatter.c \
            utility_oddmatter.c utility_submatter.c utility_exomatter.c utility_nullmatter.c

LIB_OBJS  = $(C_SOURCES:.c=.pic.o)
STD_OBJS  = $(C_SOURCES:.c=.o)

APPLETS   = mkdir rm cp ln chmod chown touch readlink ar tar gzip gunzip xz unxz zstd unzstd md5sum sha256sum

.DEFAULT_GOAL := all
.PHONY: all shared static check-purity audit-layer0 test-layer0 test-zstd-real clean clean-all install

all: check-purity shared static $(BIN_DIR)/arch-utils arch-utils
	@printf "$(C_GREEN)$(C_BOLD)==> [Arch-Utils] Pure C89 Suite Built & Staged in $(INSTALL_DIR)/!$(C_RESET)\n"

check-purity:
	@printf "$(C_AZURE)$(C_BOLD)==> [Arch-Utils] Verifying Zero External Library Header Purity Contract...$(C_RESET)\n"
	@if grep -rnE '#include *[<"](stdbool|zlib|lzma|zstd)\.h[">]' *.c *.h 2>/dev/null | grep -v 'Makefile'; then \
		printf "$(C_RED)$(C_BOLD)ERROR: Forbidden external library headers detected in arch-utils!$(C_RESET)\n"; exit 1; \
	fi

%.pic.o: %.c
	@printf "$(C_BLUE)  [CC-PIC] $(C_SKY)%-30s$(C_RESET)\n" "$<"
	@$(CC) $(CFLAGS) $(SO_FLAGS) -c $< -o $@

%.o: %.c
	@printf "$(C_BLUE)  [CC]     $(C_SKY)%-30s$(C_RESET)\n" "$<"
	@$(CC) $(CFLAGS) -c $< -o $@

%.o: %.cpp
	@printf "$(C_CYAN)  [CXX]    $(C_SKY)%-30s$(C_RESET)\n" "$<"
	@$(CXX) $(CXXFLAGS) -c $< -o $@

%.o: %.cc
	@printf "$(C_CYAN)  [CXX]    $(C_SKY)%-30s$(C_RESET)\n" "$<"
	@$(CXX) $(CXXFLAGS) -c $< -o $@

$(LIB_DIR)/libarchutils.a: $(STD_OBJS)
	@mkdir -p $(LIB_DIR)
	@printf "$(C_CYAN)$(C_BOLD)==> [LINK-AR] Creating Static Library ($@)...$(C_RESET)\n"
	@$(AR) rcs $@ $(STD_OBJS)

libarchutils.a: $(LIB_DIR)/libarchutils.a

$(LIB_DIR)/libarchutils.so: $(LIB_OBJS)
	@mkdir -p $(LIB_DIR)
	@printf "$(C_CYAN)$(C_BOLD)==> [LINK-SO] Creating Shared Library ($@)...$(C_RESET)\n"
	@$(CC) -shared -Wl,-soname,libarchutils.so.1 $(LIB_OBJS) -o $@ $(LIBS)

static: $(LIB_DIR)/libarchutils.a
shared: $(LIB_DIR)/libarchutils.so

arch-utils: arch_utils_main.c $(LIB_DIR)/libarchutils.a
	@printf "$(C_CYAN)$(C_BOLD)==> [LINK-BIN] Linking Standalone arch-utils Rescue Executable ($@)...$(C_RESET)\n"
	@$(CC) $(CFLAGS) arch_utils_main.c $(LIB_DIR)/libarchutils.a $(LIBS) -o $@

$(BIN_DIR)/arch-utils: arch-utils
	@mkdir -p $(BIN_DIR) $(INC_DIR)
	@cp -f arch-utils $(BIN_DIR)/arch-utils
	@cp -f utility_*.h $(INC_DIR)/ 2>/dev/null || true
	@printf "$(C_AZURE)==> Staging Applet Rescue Symlinks inside $(BIN_DIR)/...$(C_RESET)\n"
	@cd $(BIN_DIR) && for applet in $(APPLETS); do ln -sf arch-utils $$applet 2>/dev/null || true; done

audit-layer0: $(LIB_DIR)/libarchutils.a
	@printf "$(C_CYAN)$(C_BOLD)==> Auditing libarchutils.a undefined symbols (nm -u)...$(C_RESET)\n"
	@nm -g --defined-only $(LIB_DIR)/libarchutils.a | awk 'NF>=3{print $$3}' | sort -u > /tmp/.au_def.txt
	@nm -u $(LIB_DIR)/libarchutils.a | awk 'NF>=2{print $$2}' | sort -u > /tmp/.au_undef.txt
	@comm -23 /tmp/.au_undef.txt /tmp/.au_def.txt | tee /tmp/.au_ext.txt
	@if grep -E '^(inflate|deflate|crc32|lzma_|ZSTD_|g_target_|g_system_|g_install_|g_verbose_)' /tmp/.au_ext.txt; then \
		printf "$(C_RED)$(C_BOLD)AUDIT FAILED: Forbidden external lib or extern global symbol detected!$(C_RESET)\n"; exit 1; \
	fi
	@rm -f /tmp/.au_def.txt /tmp/.au_undef.txt /tmp/.au_ext.txt
	@printf "$(C_GREEN)$(C_BOLD)==> AUDIT PASSED: Zero external compression libs, zero extern global leaks!$(C_RESET)\n"

test-layer0: arch_utils_main.c $(LIB_DIR)/libarchutils.a
	@printf "$(C_CYAN)$(C_BOLD)==> Building & running Layer 0 standalone test suite (test_layer0)...$(C_RESET)\n"
	@$(CC) $(CFLAGS) test_layer0.c $(LIB_DIR)/libarchutils.a $(LIBS) -o test_layer0
	@./test_layer0
	@printf "$(C_GREEN)$(C_BOLD)ALL LAYER 0 ARCH-UTILS TESTS PASSED!$(C_RESET)\n"

test-zstd-real: arch-utils
	@printf "$(C_CYAN)$(C_BOLD)==> Cross-testing clean-room ZSTD decoder against host zstd (-1, -3, -19)...$(C_RESET)\n"
	@zstd -1 -f /bin/sh -o /tmp/sh_1.zst 2>/dev/null
	@zstd -3 -f /bin/sh -o /tmp/sh_3.zst 2>/dev/null
	@zstd -19 -f /bin/sh -o /tmp/sh_19.zst 2>/dev/null
	@./arch-utils zstd -dc /tmp/sh_1.zst | cmp - /bin/sh && printf "  $(C_GREEN)[PASS] host zstd -1 /bin/sh ELF -> clean-room arch-utils zstd -dc$(C_RESET)\n"
	@./arch-utils zstd -dc /tmp/sh_3.zst | cmp - /bin/sh && printf "  $(C_GREEN)[PASS] host zstd -3 /bin/sh ELF -> clean-room arch-utils zstd -dc$(C_RESET)\n"
	@./arch-utils zstd -dc /tmp/sh_19.zst | cmp - /bin/sh && printf "  $(C_GREEN)[PASS] host zstd -19 /bin/sh ELF -> clean-room arch-utils zstd -dc$(C_RESET)\n"
	@./arch-utils zstd -c /bin/sh > /tmp/sh_our.zst
	@zstd -dc /tmp/sh_our.zst | cmp - /bin/sh && printf "  $(C_GREEN)[PASS] clean-room arch-utils zstd -c -> host zstd -dc$(C_RESET)\n"
	@rm -f /tmp/sh_1.zst /tmp/sh_3.zst /tmp/sh_19.zst /tmp/sh_our.zst

clean:
	@printf "$(C_BLUE)==> Purging Arch-Utils Object Files and Staging Directory...$(C_RESET)\n"
	@rm -rf *.o *.pic.o *.d test_layer0 arch-utils $(INSTALL_DIR)

clean-all: clean
