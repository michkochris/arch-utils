/******************************************************************************
- Filename:    arch_utils_main.c
- Author:      <michkochris@gmail.com>
- Date:        2026-11-28
- Description: Standalone multi-call arch-utils CLI entrypoint sharing the exact clean-room C89 matter core
- LICENSE:     GPLv3
 ******************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "utility_nullmatter.h"
#include "utility_tri_pkg.h"

static const char *base_name(const char *path) {
    const char *slash;
    if (!path) {
        return "";
    }
    slash = strrchr(path, '/');
    return slash ? (slash + 1) : path;
}

static int dispatch_pkg(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: arch-utils pkg <probe|inspect|extract|pack|vercmp> ...\n");
        return 1;
    }

    if (strcmp(argv[1], "probe") == 0 && argc == 3) {
        utility_pkg_format_t fmt = utility_tri_pkg_probe(argv[2]);
        if (fmt == UTILITY_PKG_FORMAT_DEB) printf("DEB\n");
        else if (fmt == UTILITY_PKG_FORMAT_ALPM) printf("ALPM\n");
        else if (fmt == UTILITY_PKG_FORMAT_RPM) printf("RPM\n");
        else printf("UNKNOWN\n");
        return 0;
    } else if (strcmp(argv[1], "inspect") == 0 && argc == 3) {
        return utility_tri_pkg_inspect(argv[2]) == UTILITY_SUCCESS ? 0 : 1;
    } else if (strcmp(argv[1], "extract") == 0 && argc == 4) {
        return utility_tri_pkg_extract(argv[2], argv[3]) == UTILITY_SUCCESS ? 0 : 1;
    } else if (strcmp(argv[1], "pack") == 0 && argc == 4) {
        /* simplistic stub format inference for pack CLI */
        utility_pkg_format_t fmt = utility_tri_pkg_probe(argv[3]);
        return utility_tri_pkg_pack(argv[2], argv[3], fmt) == UTILITY_SUCCESS ? 0 : 1;
    } else if (strcmp(argv[1], "vercmp") == 0 && argc == 5) {
        utility_pkg_format_t fmt = UTILITY_PKG_FORMAT_UNKNOWN;
        if (strcmp(argv[4], "deb") == 0) fmt = UTILITY_PKG_FORMAT_DEB;
        else if (strcmp(argv[4], "alpm") == 0) fmt = UTILITY_PKG_FORMAT_ALPM;
        else if (strcmp(argv[4], "rpm") == 0) fmt = UTILITY_PKG_FORMAT_RPM;

        printf("%d\n", utility_tri_pkg_vercmp(argv[2], argv[3], fmt));
        return 0;
    }

    fprintf(stderr, "Invalid pkg subcommand or arguments\n");
    return 1;
}

int main(int argc, char **argv) {
    utility_nullmatter_ctx_t ctx;
    const char *prog;
    int arg_idx = 1;

    memset(&ctx, 0, sizeof(ctx));

    /* Support busybox-style symlink multi-call invocation (e.g. argv[0] == "mkdir") */
    prog = base_name((argc > 0 && argv[0]) ? argv[0] : "arch-utils");
    if (strcmp(prog, "arch-utils") != 0 && utility_nullmatter_is_applet(prog)) {
        return utility_nullmatter_dispatch(&ctx, prog, argc, argv);
    }

    /* Optional global --sysroot=<path> flag before utility name */
    while (arg_idx < argc && strncmp(argv[arg_idx], "--sysroot=", 10) == 0) {
        ctx.sysroot = argv[arg_idx] + 10;
        arg_idx++;
    }

    if (arg_idx >= argc ||
        strcmp(argv[arg_idx], "-h") == 0 ||
        strcmp(argv[arg_idx], "--help") == 0 ||
        strcmp(argv[arg_idx], "--list") == 0) {
        printf("arch-utils: GPLv3 Clean-room implementations of utilities:\n");
        printf("  ar tx | tar -xtzJvfC | gzip -dc | xz -dc | zstd -dc | mkdir -pm | rm -rRf | cp -arRpf | ln -sfn | chmod | chown -hH | touch -ctr | md5sum -c | sha256sum -c | readlink -fn\n\n");
        printf("  pkg <probe|inspect|extract|pack|vercmp>\n\n");
        printf("Usage: arch-utils [--sysroot=<dir>] <utility> [ARGS...]\n\n");
        printf("Registered utilities & applets:\n");
        utility_nullmatter_print_applets();
        return 0;
    }

    /* Intercept tri-distro package engine subcommands */
    if (strcmp(argv[arg_idx], "pkg") == 0) {
        return dispatch_pkg(argc - arg_idx, argv + arg_idx);
    }

    return utility_nullmatter_dispatch(&ctx, argv[arg_idx], argc - arg_idx, argv + arg_idx);
}
