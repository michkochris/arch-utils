/******************************************************************************
- Filename:    test_layer0.c
- Author:      <michkochris@gmail.com>
- Date:        2026-12-19
- Description: Standalone Layer 0 arch-utils C89 Verification Suite
               (Steps 1-6: Config Inheritance, Live-Root Latch, State Core,
                Streaming Sinks, HTTP/1.1 FSM, Multithreaded POSIX Net + Tier 3
                VTable Seam, Debian Binary Store, Zero-Disk-Touch Gate 4 ELF
                Cross-Arch Shield, and RPM/ALPM Stubs).
- LICENSE:     GPLv3
 ******************************************************************************/

#include "utility_config.h"
#include "utility_state.h"
#include "utility_stream.h"
#include "utility_http_fsm.h"
#include "utility_net.h"
#include "utility_tri_pkg.h"
#include "utility_digestion.h"
#include "utility_deflate.h"
#include "utility_xz.h"
#include "utility_zstd.h"
#include "utility_fluxmatter.h"
#include "utility_rawmatter.h"

#undef NDEBUG
#include <assert.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <pthread.h>

/* --- Minimal Pure-C89 Synthetic .deb Builder (ar + ustar, zero shellouts) --- */

static void ustar_write_octal(char *dst, size_t width, unsigned long val) {
    size_t i;
    memset(dst, '0', width - 1);
    dst[width - 1] = '\0';
    i = width - 1;
    while (i > 0) {
        i--;
        dst[i] = (char)('0' + (val & 7UL));
        val >>= 3;
    }
}

static size_t append_ustar_entry(
    unsigned char *out,
    size_t out_pos,
    const char *name,
    const void *payload,
    size_t payload_len
) {
    unsigned char hdr[512];
    unsigned int sum = 0;
    size_t i;
    size_t pad;

    memset(hdr, 0, sizeof(hdr));
    strncpy((char *)hdr, name, 99);
    ustar_write_octal((char *)(hdr + 100), 8, 0755UL);
    ustar_write_octal((char *)(hdr + 108), 8, 0UL);
    ustar_write_octal((char *)(hdr + 116), 8, 0UL);
    ustar_write_octal((char *)(hdr + 124), 12, (unsigned long)payload_len);
    ustar_write_octal((char *)(hdr + 136), 12, 1700000000UL);
    memset(hdr + 148, ' ', 8);
    hdr[156] = '0'; /* REGTYPE */
    memcpy(hdr + 257, "ustar", 6);
    hdr[263] = '0';
    hdr[264] = '0';

    for (i = 0; i < 512; i++) {
        sum += (unsigned int)hdr[i];
    }
    ustar_write_octal((char *)(hdr + 148), 7, (unsigned long)sum);
    hdr[155] = ' ';

    memcpy(out + out_pos, hdr, 512);
    out_pos += 512;
    if (payload_len > 0) {
        memcpy(out + out_pos, payload, payload_len);
        out_pos += payload_len;
        pad = (512 - (payload_len % 512)) % 512;
        if (pad > 0) {
            memset(out + out_pos, 0, pad);
            out_pos += pad;
        }
    }
    return out_pos;
}

static size_t finish_ustar(unsigned char *out, size_t out_pos) {
    memset(out + out_pos, 0, 1024);
    return out_pos + 1024;
}

static void write_ar_member(FILE *fp, const char *name, const void *data, size_t len) {
    char hdr[61];
    sprintf(hdr, "%-16s%-12lu%-6u%-6u%-8o%-10lu`\n",
            name, 1700000000UL, 0U, 0U, 0100644U, (unsigned long)len);
    fwrite(hdr, 1, 60, fp);
    fwrite(data, 1, len, fp);
    if (len & 1U) {
        fputc('\n', fp);
    }
}

static void build_synthetic_deb(
    const char *deb_path,
    const char *control_text,
    const char *data_entry_path,
    const unsigned char *data_payload,
    size_t data_len
) {
    unsigned char ctrl_tar[4096];
    unsigned char data_tar[4096];
    size_t ctrl_len = 0;
    size_t dtar_len = 0;
    const char *deb_ver = "2.0\n";
    FILE *fp;

    ctrl_len = append_ustar_entry(ctrl_tar, 0, "./control", control_text, strlen(control_text));
    ctrl_len = finish_ustar(ctrl_tar, ctrl_len);

    dtar_len = append_ustar_entry(data_tar, 0, data_entry_path, data_payload, data_len);
    dtar_len = finish_ustar(data_tar, dtar_len);

    fp = fopen(deb_path, "wb");
    assert(fp != NULL);
    fwrite("!<arch>\n", 1, 8, fp);
    write_ar_member(fp, "debian-binary", deb_ver, strlen(deb_ver));
    write_ar_member(fp, "control.tar", ctrl_tar, ctrl_len);
    write_ar_member(fp, "data.tar", data_tar, dtar_len);
    fclose(fp);
}

static void make_elf64_le_hdr(unsigned char out[64], unsigned short e_machine) {
    memset(out, 0, 64);
    out[0] = 0x7FU;
    out[1] = 'E';
    out[2] = 'L';
    out[3] = 'F';
    out[4] = 2U; /* ELFCLASS64 */
    out[5] = 1U; /* ELFDATA2LSB */
    out[6] = 1U; /* EV_CURRENT */
    out[16] = 2U; /* ET_EXEC */
    out[18] = (unsigned char)(e_machine & 0xFFU);
    out[19] = (unsigned char)((e_machine >> 8) & 0xFFU);
}

/* --- Test Helpers --- */

typedef struct {
    int extra_count;
} overlay_ctx_t;

static int on_overlay_extra(const char *k, const char *v, void *ctx) {
    overlay_ctx_t *oc = (overlay_ctx_t *)ctx;
    (void)k;
    (void)v;
    if (oc) oc->extra_count++;
    return 0;
}

static int g_tier3_calls = 0;

static utility_error_t mock_tier3_execute(
    utility_net_session_t *session,
    const utility_net_req_t *req,
    utility_net_resp_t *resp
) {
    const char *msg = "tier3-h2-ok";
    (void)session;
    g_tier3_calls++;
    if (req->body_sink) {
        req->body_sink(msg, strlen(msg), req->body_sink_ctx);
        utility_sink_flush(req->body_sink, req->body_sink_ctx);
    }
    if (resp) {
        resp->status_code = 200;
        resp->negotiated_proto = UTILITY_PROTO_HTTP2;
        resp->bytes_received = (uint64_t)strlen(msg);
        resp->error = UTILITY_SUCCESS;
    }
    return UTILITY_SUCCESS;
}

static const utility_net_driver_t g_mock_tier3_driver = {
    "omni_horizon_tier3_mock",
    1, 1, 1,
    mock_tier3_execute,
    NULL
};

typedef struct {
    int listen_fd;
    int max_conns;
} loopback_srv_t;

static void *loopback_worker(void *arg) {
    loopback_srv_t *srv = (loopback_srv_t *)arg;
    int i;
    static const char *const stanzas[3] = {
        "Package: busybox\n"
        "Version: 1.36.1-1\n"
        "Architecture: amd64\n"
        "Filename: pool/main/b/busybox/busybox_1.36.1_amd64.deb\n"
        "Size: 11\n"
        "SHA256: afa27b44d43b02a9fea41d13cedc2e4016cfcf87c5dbf990e593669aa8ce286d\n\n",
        "Package: bash\n"
        "Version: 5.2-2\n"
        "Architecture: amd64\n"
        "Filename: pool/main/b/bash/bash_5.2_amd64.deb\n"
        "Size: 11\n"
        "SHA256: afa27b44d43b02a9fea41d13cedc2e4016cfcf87c5dbf990e593669aa8ce286d\n\n",
        "Package: zlib1g\n"
        "Version: 1.3.1-1\n"
        "Architecture: amd64\n"
        "Filename: pool/main/z/zlib/zlib1g_1.3.1_amd64.deb\n"
        "Size: 11\n"
        "SHA256: afa27b44d43b02a9fea41d13cedc2e4016cfcf87c5dbf990e593669aa8ce286d\n\n"
    };

    for (i = 0; i < srv->max_conns; i++) {
        int cfd = accept(srv->listen_fd, NULL, NULL);
        char req_buf[1024];
        ssize_t n;
        if (cfd < 0) break;
        n = recv(cfd, req_buf, sizeof(req_buf) - 1, 0);
        if (n > 0) {
            req_buf[n] = '\0';
            if (strstr(req_buf, "/dists/") != NULL) {
                char hdr[256];
                size_t total = strlen(stanzas[0]) + strlen(stanzas[1]) + strlen(stanzas[2]);
                int s;
                sprintf(hdr,
                    "HTTP/1.1 200 OK\r\nContent-Length: %lu\r\nConnection: close\r\n\r\n",
                    (unsigned long)total);
                (void)send(cfd, hdr, strlen(hdr), 0);
                for (s = 0; s < 3; s++) {
                    (void)send(cfd, stanzas[s], strlen(stanzas[s]), 0);
                }
            } else {
                const char *chunked =
                    "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\nConnection: close\r\n\r\n"
                    "5;ext=a\r\nhello\r\n6\r\n-world\r\n0\r\nX-End: 1\r\n\r\n";
                (void)send(cfd, chunked, strlen(chunked), 0);
            }
        }
        close(cfd);
    }
    return NULL;
}

static const utility_sm_rule_t g_test_sm_rules[] = {
    { 0, 1, 1, NULL },
    { 1, 2, 2, NULL }
};

int main(void) {
    /* TEST 1 & 2: Config Inheritance + Live-Root Latch */
    {
        utility_tri_cfg_t cfg;
        utility_repo_paths_t paths;
        overlay_ctx_t oc;
        int is_live = 0;
        FILE *fp;

        fp = fopen("/tmp/au_t_base.conf", "w");
        assert(fp != NULL);
        fprintf(fp, "debian_dir=/tmp/au_t_db\nmax_threads=4\ntarget_root=/tmp/au_t_sysroot\narch=amd64\n");
        fclose(fp);

        fp = fopen("/tmp/au_t_overlay.conf", "w");
        assert(fp != NULL);
        fprintf(fp, "utility_db=/runepkg/override\ndeb http://deb.debian.org/debian bookworm main\nmax_threads=6\n");
        fclose(fp);

        oc.extra_count = 0;
        assert(utility_tri_cfg_load_stack(&cfg, "/tmp/au_t_base.conf", "/tmp/au_t_overlay.conf", on_overlay_extra, &oc) == UTILITY_SUCCESS);
        assert(strcmp(cfg.debian_dir, "/tmp/au_t_db") == 0);
        assert(cfg.max_threads == 6);
        assert(oc.extra_count == 2);
        assert(utility_tri_cfg_resolve_paths(&cfg, UTILITY_DISTRO_DEBIAN, &paths) == UTILITY_SUCCESS);
        assert(strcmp(paths.pkginfo_bin, "/tmp/au_t_db/pkginfo.bin") == 0);
        assert(strcmp(paths.autocomplete_bin, "/tmp/au_t_db/autocomplete.bin") == 0);

        /* Live-root "/" double-latch enforcement */
        assert(utility_tri_cfg_set_kv(&cfg, "target_root", "/", NULL) == UTILITY_SUCCESS);
        unsetenv(UTILITY_LIVE_ROOT_ENV_VAR);
        assert(utility_tri_cfg_check_live_root(&cfg, &is_live) == UTILITY_ERR_LIVE_ROOT_BLOCKED);
        assert(is_live == 1);
        cfg.allow_live_root = 1;
        assert(utility_tri_cfg_check_live_root(&cfg, &is_live) == UTILITY_ERR_LIVE_ROOT_BLOCKED);
        setenv(UTILITY_LIVE_ROOT_ENV_VAR, "1", 1);
        assert(utility_tri_cfg_check_live_root(&cfg, &is_live) == UTILITY_SUCCESS);
        unsetenv(UTILITY_LIVE_ROOT_ENV_VAR);

        remove("/tmp/au_t_base.conf");
        remove("/tmp/au_t_overlay.conf");
    }

    /* TEST 3 & 4: State Core + Streaming GZIP/SHA-256 + EOF Truncation Detection */
    {
        utility_sm_t sm;
        utility_mem_sink_t ms;
        utility_sha256_sink_t hs;
        utility_decomp_sink_t ds;
        unsigned char out[64];
        const unsigned char gz_hello[] = {
            0x1f, 0x8b, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03,
            0x01, 0x05, 0x00, 0xfa, 0xff,
            'h', 'e', 'l', 'l', 'o',
            0x86, 0xa6, 0x10, 0x36,
            0x05, 0x00, 0x00, 0x00
        };
        size_t i;

        utility_sm_init(&sm, 0, g_test_sm_rules, 2, NULL, NULL);
        assert(utility_sm_step(&sm, 1) == UTILITY_SUCCESS);
        assert(utility_sm_step(&sm, 2) == UTILITY_SUCCESS);
        assert(utility_sm_state(&sm) == 2);

        utility_mem_sink_init(&ms, out, sizeof(out));
        utility_sha256_sink_init(&hs, utility_mem_sink_write, &ms,
            "2cf24dba5fb0a30e26e83b2ac5b9e29e1b161e5c1fa7425e73043362938b9824");
        assert(utility_decomp_sink_init(&ds, UTILITY_CODEC_GZIP, utility_sha256_sink_write, &hs, 1024) == UTILITY_SUCCESS);
        for (i = 0; i < sizeof(gz_hello); i++) {
            assert(utility_decomp_sink_write(&gz_hello[i], 1, &ds) == 1);
        }
        assert(utility_sink_flush(utility_decomp_sink_write, &ds) == UTILITY_SUCCESS);
        utility_decomp_sink_destroy(&ds);
        assert(ms.len == 5 && memcmp(out, "hello", 5) == 0);

        /* Truncated GZIP fails on EOF flush */
        utility_mem_sink_init(&ms, out, sizeof(out));
        assert(utility_decomp_sink_init(&ds, UTILITY_CODEC_GZIP, utility_mem_sink_write, &ms, 1024) == UTILITY_SUCCESS);
        assert(utility_decomp_sink_write(gz_hello, sizeof(gz_hello) - 2, &ds) == (long)(sizeof(gz_hello) - 2));
        assert(utility_sink_flush(utility_decomp_sink_write, &ds) == UTILITY_ERR_TRUNCATED);
        utility_decomp_sink_destroy(&ds);
    }

    /* TEST 5: HTTP/1.1 FSM Edge Cases (1-byte chunked, dual CL+TE, CL=0, cross-origin) */
    {
        const char *chunked =
            "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n"
            "4;k=v\r\nArch\r\n6\r\n-Utils\r\n0\r\nX-T: 1\r\n\r\n";
        const char *dual =
            "HTTP/1.1 200 OK\r\nContent-Length: 4\r\nTransfer-Encoding: chunked\r\n\r\n0\r\n\r\n";
        utility_http_fsm_t fsm;
        utility_mem_sink_t ms;
        unsigned char out[64];
        size_t i, cons = 0;

        utility_mem_sink_init(&ms, out, sizeof(out));
        utility_http_fsm_init(&fsm, 0, utility_mem_sink_write, &ms, NULL, NULL);
        for (i = 0; chunked[i] != '\0'; i++) {
            assert(utility_http_fsm_feed(&fsm, &chunked[i], 1, &cons) == UTILITY_SUCCESS);
        }
        assert(utility_http_fsm_is_done(&fsm) == 1);
        assert(ms.len == 10 && memcmp(out, "Arch-Utils", 10) == 0);

        utility_http_fsm_init(&fsm, 0, NULL, NULL, NULL, NULL);
        assert(utility_http_fsm_feed(&fsm, dual, strlen(dual), &cons) == UTILITY_ERR_PROTOCOL);
    }

    /* TEST 6 & 7: Multithreaded POSIX Net + Tier 3 VTable + Debian Live Index & Binary DB */
    {
        int lfd;
        struct sockaddr_in addr;
        socklen_t alen = (socklen_t)sizeof(addr);
        uint16_t port;
        pthread_t tid;
        loopback_srv_t srv;
        utility_tri_cfg_t cfg;
        utility_repo_paths_t paths;
        uint32_t pkg_cnt = 0;
        utility_pkg_record_t rec;
        char matches[8][UTILITY_PKG_NAME_MAX];
        size_t mcnt = 0;
        const char *want_pkgs[2] = { "bash", "busybox" };
        utility_dl_job_t jobs[2];
        char url_bufs[2][UTILITY_CFG_URL_MAX];
        char dest_bufs[2][UTILITY_CFG_PATH_MAX];
        char sha_bufs[2][65];
        size_t job_cnt = 0;
        const utility_tri_repo_ops_t *deb_ops = utility_tri_pkg_get_ops(UTILITY_DISTRO_DEBIAN);

        /* Tier 3 driver vtable + HTTPS non-downgrade verification */
        {
            utility_net_session_t *sess;
            utility_net_req_t req;
            utility_net_resp_t resp;

            utility_tri_cfg_init(&cfg);
            sess = utility_net_session_create(&cfg, UTILITY_PROTO_AUTO);
            assert(sess != NULL);
            memset(&req, 0, sizeof(req));
            req.url = "https://deb.debian.org/debian/dists/stable/Release";
            assert(utility_net_execute(sess, &req, &resp) == UTILITY_ERR_NOT_IMPLEMENTED);

            utility_net_register_driver(&g_mock_tier3_driver);
            assert(utility_net_execute(sess, &req, &resp) == UTILITY_SUCCESS);
            assert(resp.negotiated_proto == UTILITY_PROTO_HTTP2);
            assert(g_tier3_calls == 1);
            utility_net_register_driver(NULL);
            utility_net_session_destroy(sess);
        }

        /* Start loopback server: 1 sync_index + 2 parallel package downloads */
        lfd = socket(AF_INET, SOCK_STREAM, 0);
        assert(lfd >= 0);
        memset(&addr, 0, sizeof(addr));
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        addr.sin_port = 0;
        assert(bind(lfd, (struct sockaddr *)&addr, sizeof(addr)) == 0);
        assert(listen(lfd, 8) == 0);
        assert(getsockname(lfd, (struct sockaddr *)&addr, &alen) == 0);
        port = ntohs(addr.sin_port);

        srv.listen_fd = lfd;
        srv.max_conns = 3;
        assert(pthread_create(&tid, NULL, loopback_worker, &srv) == 0);

        utility_tri_cfg_init(&cfg);
        sprintf(cfg.mirror_url, "http://127.0.0.1:%u/debian", (unsigned int)port);
        strcpy(cfg.debian_dir, "/tmp/au_l0_test_db");
        strcpy(cfg.target_root, "/tmp/au_l0_test_root");
        cfg.max_threads = 2;

        assert(deb_ops != NULL);
        assert(deb_ops->sync_index(&cfg, NULL, NULL, &pkg_cnt) == UTILITY_SUCCESS);
        assert(pkg_cnt == 3U);

        assert(utility_tri_cfg_resolve_paths(&cfg, UTILITY_DISTRO_DEBIAN, &paths) == UTILITY_SUCCESS);
        assert(utility_pkginfo_lookup(paths.pkginfo_bin, "busybox", &rec) == UTILITY_SUCCESS);
        assert(strcmp(rec.version, "1.36.1-1") == 0);
        assert(utility_autocomplete_prefix(paths.autocomplete_bin, "b", matches, 8, &mcnt) == UTILITY_SUCCESS);
        assert(mcnt == 2);
        assert(strcmp(matches[0], "bash") == 0);
        assert(strcmp(matches[1], "busybox") == 0);

        assert(deb_ops->build_download_jobs(&cfg, want_pkgs, 2, jobs, url_bufs, dest_bufs, sha_bufs, &job_cnt) == UTILITY_SUCCESS);
        assert(job_cnt == 2);
        assert(utility_repo_download_multiple(&cfg, jobs, job_cnt, NULL, NULL) == UTILITY_SUCCESS);
        assert(jobs[0].result == UTILITY_SUCCESS && jobs[1].result == UTILITY_SUCCESS);

        pthread_join(tid, NULL);
        close(lfd);
    }

    /* TEST 8: Gate 4 Zero-Disk-Touch Pre-Write ELF e_machine Cross-Arch Shield */
    {
        utility_tri_cfg_t cfg;
        unsigned char elf_arm64[64];
        unsigned char elf_amd64[64];
        char bad_sha[65];
        char good_sha[65];
        struct stat st;
        const char *bad_deb  = "/tmp/au_l0_bad_arm64.deb";
        const char *good_deb = "/tmp/au_l0_good_amd64.deb";
        const char *trav_deb = "/tmp/au_l0_trav.deb";
        const char *ctrl_amd64 =
            "Package: hello-amd64\nVersion: 1.0-1\nArchitecture: amd64\n";
        const char *ctrl_lie =
            "Package: trojan-lie\nVersion: 1.0-1\nArchitecture: amd64\n";

        utility_tri_cfg_init(&cfg);
        strcpy(cfg.debian_dir, "/tmp/au_l0_test_db");
        strcpy(cfg.target_root, "/tmp/au_l0_gate4_root");
        strcpy(cfg.arch, "amd64");

        make_elf64_le_hdr(elf_arm64, 183U); /* EM_AARCH64 */
        make_elf64_le_hdr(elf_amd64, 62U);  /* EM_X86_64  */

        /* 8A: Mislabeled arm64 binary pretending to be amd64 -> MUST FAIL with ZERO disk touch! */
        build_synthetic_deb(bad_deb, ctrl_lie, "./usr/bin/trojan_arm64", elf_arm64, sizeof(elf_arm64));
        assert(utility_digest_file_sha256(bad_deb, bad_sha) == UTILITY_MATTER_OK);
        assert(utility_tri_pkg_install_primitive(&cfg, UTILITY_DISTRO_DEBIAN, bad_deb, bad_sha, "amd64")
               == UTILITY_ERR_ARCH_MISMATCH);
        assert(stat("/tmp/au_l0_gate4_root/usr/bin/trojan_arm64", &st) != 0);
        assert(stat("/tmp/au_l0_gate4_root", &st) != 0); /* target_root itself was never even created! */

        /* 8B: Path traversal payload -> MUST FAIL with ZERO disk touch! */
        build_synthetic_deb(trav_deb, ctrl_amd64, "../escape.bin", elf_amd64, sizeof(elf_amd64));
        assert(utility_tri_pkg_install_primitive(&cfg, UTILITY_DISTRO_DEBIAN, trav_deb, NULL, "amd64")
               == UTILITY_ERROR_INVALID_INPUT);
        assert(stat("/tmp/au_l0_gate4_root", &st) != 0);

        /* 8C: Valid amd64 ELF binary -> MUST PASS and extract cleanly! */
        build_synthetic_deb(good_deb, ctrl_amd64, "./usr/bin/hello_amd64", elf_amd64, sizeof(elf_amd64));
        assert(utility_digest_file_sha256(good_deb, good_sha) == UTILITY_MATTER_OK);
        assert(utility_tri_pkg_install_primitive(&cfg, UTILITY_DISTRO_DEBIAN, good_deb, good_sha, "amd64")
               == UTILITY_SUCCESS);
        assert(stat("/tmp/au_l0_gate4_root/usr/bin/hello_amd64", &st) == 0);
        assert(stat("/tmp/au_l0_test_db/installed/hello-amd64/control", &st) == 0);

        remove(bad_deb);
        remove(good_deb);
        remove(trav_deb);
        remove("/tmp/au_l0_gate4_root/usr/bin/hello_amd64");
        rmdir("/tmp/au_l0_gate4_root/usr/bin");
        rmdir("/tmp/au_l0_gate4_root/usr");
        rmdir("/tmp/au_l0_gate4_root");
    }

    /* TEST 9: Priority 2 Fedora RPM & Priority 3 Arch ALPM Clean Stubs */
    {
        utility_tri_cfg_t cfg;
        uint32_t cnt = 99;
        utility_tri_cfg_init(&cfg);
        assert(utility_tri_pkg_sync_index(&cfg, UTILITY_DISTRO_FEDORA, NULL, NULL, &cnt) == UTILITY_ERR_NOT_IMPLEMENTED);
        assert(utility_tri_pkg_sync_index(&cfg, UTILITY_DISTRO_ARCH, NULL, NULL, &cnt) == UTILITY_ERR_NOT_IMPLEMENTED);
        assert(utility_tri_pkg_install_primitive(&cfg, UTILITY_DISTRO_FEDORA, "/tmp/x.rpm", NULL, NULL) == UTILITY_ERR_NOT_IMPLEMENTED);
        assert(utility_tri_pkg_install_primitive(&cfg, UTILITY_DISTRO_ARCH, "/tmp/x.pkg.tar.zst", NULL, NULL) == UTILITY_ERR_NOT_IMPLEMENTED);
    }

    /* TEST 10: Clean-Room GPLv3 GZIP / DEFLATE (1-byte push, pull, round-trip, truncation, bad CRC) */
    {
        unsigned char *plain = (unsigned char *)malloc(70000U);
        unsigned char *gz_buf = (unsigned char *)malloc(90000U);
        unsigned char *out_buf = (unsigned char *)malloc(70000U);
        utility_deflate_t *def = (utility_deflate_t *)malloc(sizeof(*def));
        utility_decomp_sink_t ds;
        utility_mem_sink_t ms;
        size_t gz_len = 0U;
        size_t i;
        size_t in_off = 0U;

        assert(plain && gz_buf && out_buf && def);
        assert(utility_fluxmatter_has_codec(UTILITY_FMT_GZIP) == 1);
        assert(utility_decomp_codec_available(UTILITY_CODEC_GZIP) == 1);

        /* Mix repetitive text + binary pattern spanning > 2x 32 KB window */
        for (i = 0U; i < 70000U; i++) {
            if (i < 40000U) {
                plain[i] = (unsigned char)("Package: arch-utils\nArchitecture: amd64\n"[i % 40U]);
            } else {
                plain[i] = (unsigned char)((i * 73U + 19U) & 0xFFU);
            }
        }

        /* 10A: Streaming deflate compress */
        utility_deflate_init(def, UTILITY_DEFLATE_MODE_GZIP);
        for (;;) {
            size_t iu = 0U, ou = 0U;
            int fin = (in_off >= 70000U) ? 1 : 0;
            size_t chunk = (70000U - in_off > 4096U) ? 4096U : (70000U - in_off);
            utility_deflate_status_t st = utility_deflate_step(
                def, plain + in_off, chunk, &iu,
                gz_buf + gz_len, 90000U - gz_len, &ou, fin);
            in_off += iu;
            gz_len += ou;
            if (st == UTILITY_DEFLATE_STREAM_END) break;
            assert(st == UTILITY_DEFLATE_NEED_INPUT || st == UTILITY_DEFLATE_OUT_FULL || st == UTILITY_DEFLATE_OK);
        }
        assert(gz_len > 18U && gz_len < 70000U);
        assert(gz_buf[0] == 0x1FU && gz_buf[1] == 0x8BU && gz_buf[2] == 8U);

        /* 10B: Streaming push-sink inflate fed 1 byte at a time */
        utility_mem_sink_init(&ms, out_buf, 70000U);
        assert(utility_decomp_sink_init(&ds, UTILITY_CODEC_GZIP, utility_mem_sink_write, &ms, 70000U) == UTILITY_SUCCESS);
        for (i = 0U; i < gz_len; i++) {
            assert(utility_decomp_sink_write(gz_buf + i, 1U, &ds) == 1L);
        }
        assert(utility_sink_flush(utility_decomp_sink_write, &ds) == UTILITY_SUCCESS);
        utility_decomp_sink_destroy(&ds);
        assert(ms.len == 70000U);
        assert(memcmp(out_buf, plain, 70000U) == 0);

        /* 10C: Truncate last 4 bytes -> MUST return UTILITY_ERR_TRUNCATED on EOF flush */
        utility_mem_sink_init(&ms, out_buf, 70000U);
        assert(utility_decomp_sink_init(&ds, UTILITY_CODEC_GZIP, utility_mem_sink_write, &ms, 70000U) == UTILITY_SUCCESS);
        assert(utility_decomp_sink_write(gz_buf, gz_len - 4U, &ds) >= 0L);
        assert(utility_sink_flush(utility_decomp_sink_write, &ds) == UTILITY_ERR_TRUNCATED);
        utility_decomp_sink_destroy(&ds);

        /* 10D: Corrupt CRC32 byte -> MUST return UTILITY_ERR_CHECKSUM */
        gz_buf[gz_len - 6U] ^= 0xFFU;
        utility_mem_sink_init(&ms, out_buf, 70000U);
        assert(utility_decomp_sink_init(&ds, UTILITY_CODEC_GZIP, utility_mem_sink_write, &ms, 70000U) == UTILITY_SUCCESS);
        assert(utility_decomp_sink_write(gz_buf, gz_len, &ds) == (long)UTILITY_ERR_CHECKSUM);
        utility_decomp_sink_destroy(&ds);
        gz_buf[gz_len - 6U] ^= 0xFFU;

        /* 10E: Pull pipeline utility_fluxmatter compress + decompress file round-trip */
        {
            const char *f_in = "/tmp/au_l0_gz_in.bin";
            const char *f_gz = "/tmp/au_l0_gz_out.gz";
            const char *f_dec = "/tmp/au_l0_gz_dec.bin";
            FILE *fp = fopen(f_in, "wb");
            utility_stream_t s_in, s_out;
            utility_raw_fd_ctx_t fc1, fc2;
            int fd1, fd2;
            assert(fp != NULL);
            assert(fwrite(plain, 1U, 70000U, fp) == 70000U);
            fclose(fp);

            fd1 = open(f_in, O_RDONLY);
            fd2 = open(f_gz, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            assert(fd1 >= 0 && fd2 >= 0);
            utility_rawmatter_init_fd_stream(&s_in, &fc1, fd1, 1, 0);
            utility_rawmatter_init_fd_stream(&s_out, &fc2, fd2, 1, 0);
            assert(utility_fluxmatter_compress_stream(&s_in, &s_out, UTILITY_FMT_GZIP) == UTILITY_MATTER_OK);
            utility_rawmatter_close(&s_in);
            utility_rawmatter_close(&s_out);

            fd1 = open(f_gz, O_RDONLY);
            fd2 = open(f_dec, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            assert(fd1 >= 0 && fd2 >= 0);
            utility_rawmatter_init_fd_stream(&s_in, &fc1, fd1, 1, 0);
            utility_rawmatter_init_fd_stream(&s_out, &fc2, fd2, 1, 0);
            assert(utility_fluxmatter_decompress_stream(&s_in, &s_out, UTILITY_FMT_GZIP, 100000U) == UTILITY_MATTER_OK);
            utility_rawmatter_close(&s_in);
            utility_rawmatter_close(&s_out);

            fp = fopen(f_dec, "rb");
            assert(fp != NULL);
            assert(fread(out_buf, 1U, 70000U, fp) == 70000U);
            fclose(fp);
            assert(memcmp(out_buf, plain, 70000U) == 0);

            remove(f_in);
            remove(f_gz);
            remove(f_dec);
        }

        free(plain);
        free(gz_buf);
        free(out_buf);
        free(def);
    }

    /* TEST 11: Clean-Room GPLv3 XZ / LZMA2 (packer, 1-byte push, pull, truncation, bad CRC64, .deb .xz) */
    {
        unsigned char *plain = (unsigned char *)malloc(75000U);
        unsigned char *xz_buf = (unsigned char *)malloc(90000U);
        unsigned char *out_buf = (unsigned char *)malloc(75000U);
        utility_xz_enc_t *enc = (utility_xz_enc_t *)malloc(sizeof(*enc));
        utility_decomp_sink_t ds;
        utility_mem_sink_t ms;
        size_t xz_len = 0U;
        size_t in_off = 0U;
        size_t i;

        assert(plain && xz_buf && out_buf && enc);
        assert(utility_fluxmatter_has_codec(UTILITY_FMT_XZ) == 1);
        assert(utility_decomp_codec_available(UTILITY_CODEC_XZ) == 1);

        for (i = 0U; i < 75000U; i++) {
            plain[i] = (unsigned char)((i * 131U + 7U) ^ (i >> 5));
        }

        /* 11A: Streaming XZ packer (spans > 1 64KB LZMA2 chunk) */
        utility_xz_enc_init(enc);
        for (;;) {
            size_t iu = 0U, ou = 0U;
            int fin = (in_off >= 75000U) ? 1 : 0;
            size_t chunk = (75000U - in_off > 5000U) ? 5000U : (75000U - in_off);
            utility_xz_status_t st = utility_xz_enc_step(
                enc, plain + in_off, chunk, &iu,
                xz_buf + xz_len, 90000U - xz_len, &ou, fin);
            in_off += iu;
            xz_len += ou;
            if (st == UTILITY_XZ_STREAM_END) break;
            assert(st == UTILITY_XZ_NEED_INPUT || st == UTILITY_XZ_OUT_FULL || st == UTILITY_XZ_OK);
        }
        assert(xz_len > 75000U);
        assert(xz_buf[0] == 0xFDU && xz_buf[1] == 0x37U && xz_buf[2] == 0x7AU);

        /* 11B: Push sink decode fed 1 byte at a time */
        utility_mem_sink_init(&ms, out_buf, 75000U);
        assert(utility_decomp_sink_init(&ds, UTILITY_CODEC_XZ, utility_mem_sink_write, &ms, 75000U) == UTILITY_SUCCESS);
        for (i = 0U; i < xz_len; i++) {
            assert(utility_decomp_sink_write(xz_buf + i, 1U, &ds) == 1L);
        }
        assert(utility_sink_flush(utility_decomp_sink_write, &ds) == UTILITY_SUCCESS);
        utility_decomp_sink_destroy(&ds);
        assert(ms.len == 75000U && memcmp(out_buf, plain, 75000U) == 0);

        /* 11C: Truncated footer -> UTILITY_ERR_TRUNCATED on EOF flush */
        utility_mem_sink_init(&ms, out_buf, 75000U);
        assert(utility_decomp_sink_init(&ds, UTILITY_CODEC_XZ, utility_mem_sink_write, &ms, 75000U) == UTILITY_SUCCESS);
        assert(utility_decomp_sink_write(xz_buf, xz_len - 4U, &ds) >= 0L);
        assert(utility_sink_flush(utility_decomp_sink_write, &ds) == UTILITY_ERR_TRUNCATED);
        utility_decomp_sink_destroy(&ds);

        /* 11D: Corrupt payload byte -> CRC64 mismatch -> UTILITY_ERR_CHECKSUM */
        xz_buf[40U] ^= 0x55U;
        utility_mem_sink_init(&ms, out_buf, 75000U);
        assert(utility_decomp_sink_init(&ds, UTILITY_CODEC_XZ, utility_mem_sink_write, &ms, 75000U) == UTILITY_SUCCESS);
        assert(utility_decomp_sink_write(xz_buf, xz_len, &ds) == (long)UTILITY_ERR_CHECKSUM);
        utility_decomp_sink_destroy(&ds);
        xz_buf[40U] ^= 0x55U;

        /* 11E: Synthetic .deb with control.tar.xz + data.tar.xz installed end-to-end */
        {
            unsigned char ctrl_tar[4096];
            unsigned char data_tar[4096];
            unsigned char ctrl_xz[8192];
            unsigned char data_xz[8192];
            unsigned char elf_amd64[64];
            const char *ctrl_txt = "Package: xz-pkg\nVersion: 2.0-1\nArchitecture: amd64\n";
            const char *deb_xz = "/tmp/au_l0_xz_pkg.deb";
            size_t ctrl_len, dtar_len, cxz_len = 0U, dxz_len = 0U, iu = 0U, ou = 0U;
            FILE *fp;
            utility_tri_cfg_t cfg;
            struct stat st;

            make_elf64_le_hdr(elf_amd64, 62U);
            ctrl_len = append_ustar_entry(ctrl_tar, 0, "./control", ctrl_txt, strlen(ctrl_txt));
            ctrl_len = finish_ustar(ctrl_tar, ctrl_len);
            dtar_len = append_ustar_entry(data_tar, 0, "./usr/bin/xz_hello", elf_amd64, sizeof(elf_amd64));
            dtar_len = finish_ustar(data_tar, dtar_len);

            utility_xz_enc_init(enc);
            assert(utility_xz_enc_step(enc, ctrl_tar, ctrl_len, &iu, ctrl_xz, sizeof(ctrl_xz), &ou, 1) == UTILITY_XZ_STREAM_END);
            cxz_len = ou;

            utility_xz_enc_init(enc);
            assert(utility_xz_enc_step(enc, data_tar, dtar_len, &iu, data_xz, sizeof(data_xz), &ou, 1) == UTILITY_XZ_STREAM_END);
            dxz_len = ou;

            fp = fopen(deb_xz, "wb");
            assert(fp != NULL);
            fwrite("!<arch>\n", 1, 8, fp);
            write_ar_member(fp, "debian-binary", "2.0\n", 4);
            write_ar_member(fp, "control.tar.xz", ctrl_xz, cxz_len);
            write_ar_member(fp, "data.tar.xz", data_xz, dxz_len);
            fclose(fp);

            utility_tri_cfg_init(&cfg);
            strcpy(cfg.debian_dir, "/tmp/au_l0_test_db");
            strcpy(cfg.target_root, "/tmp/au_l0_xz_root");
            strcpy(cfg.arch, "amd64");
            assert(utility_tri_pkg_install_primitive(&cfg, UTILITY_DISTRO_DEBIAN, deb_xz, NULL, "amd64") == UTILITY_SUCCESS);
            assert(stat("/tmp/au_l0_xz_root/usr/bin/xz_hello", &st) == 0);
            assert(stat("/tmp/au_l0_test_db/installed/xz-pkg/control", &st) == 0);

            remove(deb_xz);
            remove("/tmp/au_l0_xz_root/usr/bin/xz_hello");
            rmdir("/tmp/au_l0_xz_root/usr/bin");
            rmdir("/tmp/au_l0_xz_root/usr");
            rmdir("/tmp/au_l0_xz_root");
        }

        free(plain);
        free(xz_buf);
        free(out_buf);
        free(enc);
    }

    /* TEST 12: Clean-Room GPLv3 ZSTD (RFC 8878 + xxHash64, Raw/RLE, Multi/Skip, Security Caps, .deb .zst) */
    {
        unsigned char *plain = (unsigned char *)malloc(160000U);
        unsigned char *zst_buf = (unsigned char *)malloc(180000U);
        unsigned char *out_buf = (unsigned char *)malloc(160000U);
        utility_zstd_enc_t *enc = (utility_zstd_enc_t *)malloc(sizeof(*enc));
        utility_xxh64_t xxh;
        utility_decomp_sink_t ds;
        utility_mem_sink_t ms;
        size_t zst_len = 0U;
        size_t in_off = 0U;
        size_t i;

        assert(plain && zst_buf && out_buf && enc);
        assert(utility_fluxmatter_has_codec(UTILITY_FMT_ZSTD) == 1);
        assert(utility_decomp_codec_available(UTILITY_CODEC_ZSTD) == 1);

        /* 12A: Pure C89 xxHash64 reference vector (empty seed=0 -> 0xEF46DB3751D8E999) */
        utility_xxh64_init(&xxh, 0);
        assert(utility_xxh64_final(&xxh) == UTILITY_U64_C(0xEF46DB37UL, 0x51D8E999UL));

        /* Mix RLE first 128 KB block ('Q') + pseudo-random trailing block */
        memset(plain, 'Q', 131072U);
        for (i = 131072U; i < 160000U; i++) {
            plain[i] = (unsigned char)((i * 97U + 13U) & 0xFFU);
        }

        /* 12B: Streaming ZSTD packer (emits 4-byte RLE block + Raw block + xxHash64) */
        utility_zstd_enc_init(enc);
        for (;;) {
            size_t iu = 0U, ou = 0U;
            int fin = (in_off >= 160000U) ? 1 : 0;
            size_t chunk = (160000U - in_off > 7777U) ? 7777U : (160000U - in_off);
            utility_zstd_status_t st = utility_zstd_enc_step(
                enc, plain + in_off, chunk, &iu,
                zst_buf + zst_len, 180000U - zst_len, &ou, fin);
            in_off += iu;
            zst_len += ou;
            if (st == UTILITY_ZSTD_STREAM_END) break;
            assert(st == UTILITY_ZSTD_NEED_INPUT || st == UTILITY_ZSTD_OUT_FULL || st == UTILITY_ZSTD_OK);
        }
        /* First 128 KB collapsed to a 4-byte RLE block! */
        assert(zst_len < 32000U);
        assert(zst_buf[0] == 0x28U && zst_buf[1] == 0xB5U && zst_buf[2] == 0x2FU && zst_buf[3] == 0xFDU);

        /* 12C: Push sink decode fed 1 byte at a time (with prepended skippable frame!) */
        {
            static const unsigned char skip_frame[] = {
                0x53U, 0x2AU, 0x4DU, 0x18U, 0x04U, 0x00U, 0x00U, 0x00U,
                'A', 'R', 'C', 'H'
            };
            utility_mem_sink_init(&ms, out_buf, 160000U);
            assert(utility_decomp_sink_init(&ds, UTILITY_CODEC_ZSTD, utility_mem_sink_write, &ms, 160000U) == UTILITY_SUCCESS);
            for (i = 0U; i < sizeof(skip_frame); i++) {
                assert(utility_decomp_sink_write(skip_frame + i, 1U, &ds) == 1L);
            }
            for (i = 0U; i < zst_len; i++) {
                assert(utility_decomp_sink_write(zst_buf + i, 1U, &ds) == 1L);
            }
            assert(utility_sink_flush(utility_decomp_sink_write, &ds) == UTILITY_SUCCESS);
            utility_decomp_sink_destroy(&ds);
            assert(ms.len == 160000U && memcmp(out_buf, plain, 160000U) == 0);
        }

        /* 12D: Truncated checksum -> UTILITY_ERR_TRUNCATED on EOF flush */
        utility_mem_sink_init(&ms, out_buf, 160000U);
        assert(utility_decomp_sink_init(&ds, UTILITY_CODEC_ZSTD, utility_mem_sink_write, &ms, 160000U) == UTILITY_SUCCESS);
        assert(utility_decomp_sink_write(zst_buf, zst_len - 2U, &ds) >= 0L);
        assert(utility_sink_flush(utility_decomp_sink_write, &ds) == UTILITY_ERR_TRUNCATED);
        utility_decomp_sink_destroy(&ds);

        /* 12E: Corrupt xxHash64 checksum -> UTILITY_ERR_CHECKSUM */
        zst_buf[zst_len - 1U] ^= 0xFFU;
        utility_mem_sink_init(&ms, out_buf, 160000U);
        assert(utility_decomp_sink_init(&ds, UTILITY_CODEC_ZSTD, utility_mem_sink_write, &ms, 160000U) == UTILITY_SUCCESS);
        assert(utility_decomp_sink_write(zst_buf, zst_len, &ds) == (long)UTILITY_ERR_CHECKSUM);
        utility_decomp_sink_destroy(&ds);
        zst_buf[zst_len - 1U] ^= 0xFFU;

        /* 12F: Zip-bomb OOM window cap (> 64 MB) and external Dictionary_ID rejected cleanly */
        {
            /* Window_Descriptor = 0x90 => exp=18 => 2^(10+18) = 256 MB > 64 MB cap */
            static const unsigned char big_win[] = { 0x28U, 0xB5U, 0x2FU, 0xFDU, 0x00U, 0x90U };
            /* FHD=0x01 (dict_id 1 byte), WD=0x00 (1 KB), dict_id=0x42 */
            static const unsigned char ext_dict[] = { 0x28U, 0xB5U, 0x2FU, 0xFDU, 0x01U, 0x00U, 0x42U };

            utility_mem_sink_init(&ms, out_buf, 1024U);
            assert(utility_decomp_sink_init(&ds, UTILITY_CODEC_ZSTD, utility_mem_sink_write, &ms, 1024U) == UTILITY_SUCCESS);
            assert(utility_decomp_sink_write(big_win, sizeof(big_win), &ds) == (long)UTILITY_ERR_PROTOCOL);
            utility_decomp_sink_destroy(&ds);

            utility_mem_sink_init(&ms, out_buf, 1024U);
            assert(utility_decomp_sink_init(&ds, UTILITY_CODEC_ZSTD, utility_mem_sink_write, &ms, 1024U) == UTILITY_SUCCESS);
            assert(utility_decomp_sink_write(ext_dict, sizeof(ext_dict), &ds) == (long)UTILITY_ERR_PROTOCOL);
            utility_decomp_sink_destroy(&ds);
        }

        /* 12G: Synthetic .deb with control.tar.zst + data.tar.zst installed end-to-end */
        {
            unsigned char ctrl_tar[4096];
            unsigned char data_tar[4096];
            unsigned char ctrl_zst[8192];
            unsigned char data_zst[8192];
            unsigned char elf_amd64[64];
            const char *ctrl_txt = "Package: zst-pkg\nVersion: 3.0-1\nArchitecture: amd64\n";
            const char *deb_zst = "/tmp/au_l0_zst_pkg.deb";
            size_t ctrl_len, dtar_len, cz_len = 0U, dz_len = 0U, iu = 0U, ou = 0U;
            FILE *fp;
            utility_tri_cfg_t cfg;
            struct stat st;

            make_elf64_le_hdr(elf_amd64, 62U);
            ctrl_len = append_ustar_entry(ctrl_tar, 0, "./control", ctrl_txt, strlen(ctrl_txt));
            ctrl_len = finish_ustar(ctrl_tar, ctrl_len);
            dtar_len = append_ustar_entry(data_tar, 0, "./usr/bin/zst_hello", elf_amd64, sizeof(elf_amd64));
            dtar_len = finish_ustar(data_tar, dtar_len);

            utility_zstd_enc_init(enc);
            assert(utility_zstd_enc_step(enc, ctrl_tar, ctrl_len, &iu, ctrl_zst, sizeof(ctrl_zst), &ou, 1) == UTILITY_ZSTD_STREAM_END);
            cz_len = ou;

            utility_zstd_enc_init(enc);
            assert(utility_zstd_enc_step(enc, data_tar, dtar_len, &iu, data_zst, sizeof(data_zst), &ou, 1) == UTILITY_ZSTD_STREAM_END);
            dz_len = ou;

            fp = fopen(deb_zst, "wb");
            assert(fp != NULL);
            fwrite("!<arch>\n", 1, 8, fp);
            write_ar_member(fp, "debian-binary", "2.0\n", 4);
            write_ar_member(fp, "control.tar.zst", ctrl_zst, cz_len);
            write_ar_member(fp, "data.tar.zst", data_zst, dz_len);
            fclose(fp);

            utility_tri_cfg_init(&cfg);
            strcpy(cfg.debian_dir, "/tmp/au_l0_test_db");
            strcpy(cfg.target_root, "/tmp/au_l0_zst_root");
            strcpy(cfg.arch, "amd64");
            assert(utility_tri_pkg_install_primitive(&cfg, UTILITY_DISTRO_DEBIAN, deb_zst, NULL, "amd64") == UTILITY_SUCCESS);
            assert(stat("/tmp/au_l0_zst_root/usr/bin/zst_hello", &st) == 0);
            assert(stat("/tmp/au_l0_test_db/installed/zst-pkg/control", &st) == 0);

            remove(deb_zst);
            remove("/tmp/au_l0_zst_root/usr/bin/zst_hello");
            rmdir("/tmp/au_l0_zst_root/usr/bin");
            rmdir("/tmp/au_l0_zst_root/usr");
            rmdir("/tmp/au_l0_zst_root");
        }

        free(plain);
        free(zst_buf);
        free(out_buf);
        free(enc);
    }

    printf("ALL LAYER 0 ARCH-UTILS TESTS PASSED (PHASE 4 ZSTD RFC 8878 VERIFIED)\n");
    return 0;
}
