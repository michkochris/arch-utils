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

CFLAGS   = -std=c89 -D_POSIX_C_SOURCE=200809L -D_XOPEN_SOURCE=700 -Wall -Wextra -Wpedantic -Werror -Wshadow -Wstrict-aliasing=2 -O3 -DNDEBUG -I.
CXXFLAGS = -std=c++17 -Wall -Wextra -O3 -DNDEBUG -I.
SO_FLAGS = -fPIC -fvisibility=hidden
LIBS     = -lz -llzma -lzstd -pthread

INSTALL_DIR = _install
BIN_DIR     = $(INSTALL_DIR)/bin
LIB_DIR     = $(INSTALL_DIR)/lib
INC_DIR     = $(INSTALL_DIR)/include

C_SOURCES = utility_truematter.c utility_rawmatter.c utility_neomatter.c \
            utility_voidmatter.c utility_mirrormatter.c utility_spinmatter.c \
            utility_darkmatter.c utility_fluxmatter.c utility_oddmatter.c \
            utility_submatter.c utility_exomatter.c utility_digestion.c \
            utility_redmatter.c utility_protomatter.c utility_graymatter.c \
            utility_nullmatter.c utility_antimatter.c utility_defensive.c \
            utility_utilities.c utility_package.c utility_hashtable.c utility_psychic.c \
            utility_cpio.c utility_zstd.c utility_tri_pkg.c utility_tri_pkg_dep.c \
            utility_tri_pkg_deb.c utility_tri_pkg_alpm.c utility_tri_pkg_rpm.c

LIB_OBJS  = $(C_SOURCES:.c=.pic.o)
STD_OBJS  = $(C_SOURCES:.c=.o)

APPLETS   = mkdir rm cp ln chmod chown touch readlink ar tar gzip gunzip xz unxz zstd unzstd md5sum sha256sum

.DEFAULT_GOAL := all
.PHONY: all shared static check-purity clean clean-all install

all: check-purity shared static $(BIN_DIR)/arch-utils
	@printf "$(C_GREEN)$(C_BOLD)==> [Arch-Utils] Pure C89 Suite Built & Staged in $(INSTALL_DIR)/!$(C_RESET)\n"

check-purity:
	@printf "$(C_AZURE)$(C_BOLD)==> [Arch-Utils] Verifying Zero Package-Database Leakage Purity Contract...$(C_RESET)\n"
	@if grep -rnE '(runepkg|runas|util_dvf|pacfiend|crackpkg|omnivault|stdbool\.h|_GNU_SOURCE)' *.c *.h 2>/dev/null | grep -v 'Makefile' | grep -v 'arch_utils_main.c'; then \
		printf "$(C_RED)$(C_BOLD)ERROR: Forbidden stateful dependencies or non-C89 features detected in arch-utils!$(C_RESET)\n"; exit 1; \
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

$(LIB_DIR)/libarchutils.a: $(LIB_OBJS)
	@mkdir -p $(LIB_DIR)
	@printf "$(C_CYAN)$(C_BOLD)==> [LINK-AR] Creating Static Library ($@)...$(C_RESET)\n"
	@$(AR) rcs $@ $(LIB_OBJS)

$(LIB_DIR)/libarchutils.so: $(LIB_OBJS)
	@mkdir -p $(LIB_DIR)
	@printf "$(C_CYAN)$(C_BOLD)==> [LINK-SO] Creating Shared Library ($@)...$(C_RESET)\n"
	@$(CC) -shared -Wl,-soname,libarchutils.so.1 $(LIB_OBJS) -o $@ $(LIBS)

static: $(LIB_DIR)/libarchutils.a
shared: $(LIB_DIR)/libarchutils.so

$(BIN_DIR)/arch-utils: arch_utils_main.c $(LIB_DIR)/libarchutils.a
	@mkdir -p $(BIN_DIR) $(INC_DIR)
	@printf "$(C_CYAN)$(C_BOLD)==> [LINK-BIN] Linking Standalone arch-utils Rescue Executable ($@)...$(C_RESET)\n"
	@$(CC) $(CFLAGS) arch_utils_main.c $(LIB_DIR)/libarchutils.a $(LIBS) -o $@
	@cp -f utility_*.h $(INC_DIR)/ 2>/dev/null || true
	@printf "$(C_AZURE)==> Staging Applet Rescue Symlinks inside $(BIN_DIR)/...$(C_RESET)\n"
	@cd $(BIN_DIR) && for applet in $(APPLETS); do ln -sf arch-utils $$applet 2>/dev/null || true; done

clean:
	@printf "$(C_BLUE)==> Purging Arch-Utils Object Files and Staging Directory...$(C_RESET)\n"
	@rm -rf *.o *.pic.o *.d $(INSTALL_DIR)

clean-all: clean
