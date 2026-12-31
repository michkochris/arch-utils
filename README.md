# <img src="./docs/arch-utils-icon.svg" width="32" height="32" align="absmiddle" alt="Arch-Utils" /> arch-utils — Linux Rescue Archetype

[![Libc: musl static](https://img.shields.io/badge/Libc-musl%20static-06b6d4?style=flat-square&labelColor=f1f5f9)](https://musl.libc.org/)
[![Standard: ANSI C89 / C90](https://img.shields.io/badge/Standard-ANSI%20C89%20%2F%20C90-0284c7?style=flat-square&labelColor=f1f5f9)](https://en.wikipedia.org/wiki/ANSI_C)
[![Language: Pure C](https://img.shields.io/badge/Language-Pure%20C-38bdf8?style=flat-square&labelColor=f1f5f9)](https://github.com/michkochris/arch-utils)
[![Dependencies: Zero](https://img.shields.io/badge/Dependencies-Zero-94a3b8?style=flat-square&labelColor=f1f5f9)](#%EF%B8%8F-build--compilation-instructions-pure-c89-purity-contract)
[![License: GPLv3 Platinum Shield](https://img.shields.io/badge/License-GPLv3%20Platinum%20Shield-d4af37?style=flat-square&labelColor=f1f5f9)](https://www.gnu.org/licenses/gpl-3.0)

> [!TIP]
> `BUILD STATE:` `STEADY STABLE`  
> `STATUS:` `[████████████████] 100%` `PROGRESS: Very Good`
> ```text
> [!] Layer 0 White-Hat Jewel of Low-Level GNU Linux systems...
> ```
> 🍃 Good time to build upon arch-utils rescue archetype...

 🧙 **`arch-utils`** is truly a white-hat jewel of Low-Level GNU Linux systems rescue/programming. A zero-dependency, pure ANSI C89 Layer 0 systems bedrock spanning clever cross-arch safety and decontamination, clean-room GPLv3 compression and post-quantum networking, tri-distro packaging, and deterministic lexer/parser archetype built to power shells and compilers.

🤍 **White-Hat Precision:** Zero external shared libraries (`libz`, `liblzma`, `libzstd`, `libcurl`, `libssl`), zero `<stdint.h>` requirement, zero runtime `/usr/bin/*` shellouts, zero symlinks in `_install/`, strict `-std=c89 -Wall -Wextra -Wpedantic -Werror -Wshadow -Wundef`, ASan + UBSan clean (0 leaks, 0 UB), and verified `nm -u` symbol hygiene across every object file.

🛡️ GPLv3: is the platinum shield of open source software and freedom—turning code into a permanent public asset that protects builders and users from patent warfare and locked-down hardware.

💎 Gemini AI Architect: Designed and architected with Gemini as the preferred primary AI coding agent, arch-utils maintains a pristine flat Layer 0 source tree (utility_*.c / utility_*.h), clean-room implementations of public standards (ANSI C89, POSIX, Linux UAPI, SysV AMD64 psABI, ELF64, RFC 1951/8446/8878/9000/9113/10024, FIPS 180-4/202/203), and rock-solid extern "C" ABI contracts (libarchutils.a & libarchutils.so).

🧊 **arch-utils** is a zero-dependency, pure ANSI C89 `Layer 0 Archetype ` foundation built to do two jobs from one codebase: act as a single static `musl` rescue binary you can drop onto a broken or air-gapped Linux system, and serve as the foundational library (`libarchutils.a` / `libarchutils.so`) that higher-level systems software builds upon. Standalone, it brings clean-room GPLv3 compression codecs, TLS 1.3 networking, tri-distro package recovery solutions for `Debian,` `RPM Based Linux Distro's` and `Arch Linux` (`deb-pkg` · `rpm-pkg` · `arch-pkg`), ELF/usr-merge repair (`doctor`), and solo-rescue text and diff/patch applets into one self-contained executable. As a Layer 0 core, it exports those same audited codecs, protocols, and zero-I/O lexer, expression, regex, and diff engines cleanly to downstream package managers, shells, init systems, and compilers.

🧊 **Layer 0 Systems Archetype:** More than a loose collection of standalone tools, **`arch-utils` is a deterministic, zero-dependency Layer 0 systems archetype** built on a strict ANSI C89 substrate (`libarchutils.a`). Rather than repeating ad-hoc memory management and fragile dynamic linking in every binary, Layer 0 enforces a single architectural blueprint across the entire ecosystem: zero-copy `utility_slice` views, O(1) `utility_arena` memory lifetimes and monotonic string interning, uniform `file:line:col` diagnostics (`utility_diag_t`), and composable engines (7-mode pull lexer, Pratt expression evaluator, Pike VM regex, bounded Myers diff/confined patch, and native compression/PQC cryptography). Every upper-layer binary—from bare-metal rescue applets and scripting engines to `omniash`, `echelon`, and `ccc`—instantiates this exact substrate, guaranteeing predictable, self-contained execution with zero external runtime dependencies.


## 🔮 How arch-utils was Born

How Psychic & Antimatter Modules Forged `arch-utils`

There are levels to `arch-utils`, and its name is no accident.

`arch-utils` was originally born inside **`runepkg`** (our Debian package manager) with one uncompromising mission: give `runepkg` **zero Linux host dependencies** by replacing every brittle `/usr/bin/ar`, `/bin/tar`, `gzip`, `xz`, `zstd`, `cp`, `rm`, `mkdir`, `ln`, and `curl` shellout with clean-room GPLv3 ANSI C89 utilities built right into the binary.

Then came two signature modules that revealed a much bigger destiny:

- 🔮 **`utility_psychic` (Multi-Arch Prophecy & Sysroot Alignment):** Predicted and normalized cross-architecture targets (`amd64`, `arm64`, `riscv64`, `armhf`, `i386`), evaluated `Multi-Arch: same/foreign/allowed` dependency rules, verified `usrmerge` FHS symlinks, reconciled `ld-linux` dynamic linker anchors, and injected Matryoshka bootstrap essentials before extraction.
- 🔮 **`utility_antimatter` (Decontamination Chamber & Anti-Matter Shield):** Probed host vs. cross-arch environments, inspected ELF `e_machine` headers in memory before a single byte touched disk, asserted strict sysroot jail boundaries, shielded critical core host packages, and scrubbed tainted environments cleanly via `utility_antimatter_plunger()` and `utility_antimatter_purge()`.

Those two engines—**psychic** and **antimatter**—gave way to the name **`arch-utils`**: a sovereign, cross-architecture white-hat foundation that no longer belonged to just one package manager, but to every repository, distro, shell, and compiler in the entire stack.

## 🔮 Level 1 — Cross-Arch Prophecy, Decontamination & White-Hat Sanitation

Before a single file is unpacked or a single rootfs is touched, `arch-utils` wraps host and cross-arch sysroot operations in layered, zero-trust pure C89 sanitation:

| White-Hat Module | Role | Exact Defenses & Capabilities |
| :--- | :--- | :--- |
| **`utility_psychic`** | Cross-Arch Prophecy & FHS Alignment | Normalizes `amd64`, `arm64`, `riscv64`, `armhf`, `i386` targets and GNU triplets (`arm64:aarch64-linux-gnu`); resolves `Multi-Arch` (`same`/`foreign`/`allowed`) qualifiers; verifies `usrmerge` FHS symlinks and anchors `ld-linux` dynamic linker paths inside target sysroots. |
| **`utility_antimatter`** | Decontamination Chamber & ELF Shield | Probes host vs. target cross-arch contexts; runs zero-disk-touch ELF `e_machine` payload validation (`utility_antimatter_validate_payload_arch`); enforces jail-root boundary assertions; shields core host packages; scrubs tainted environment state with `antimatter_plunger` / `antimatter_purge` (zero extern global leaks). |
| **`utility_security`** | Zero-Heap Security Primitives | Constant-time compare (`utility_sec_ct_memcmp`), dead-store-proof volatile wipe (`utility_sec_zeroize`), overflow-checked `u64`/`size_t` arithmetic, fixed-capacity mid-archive symlink-swap detector (`utility_sec_symlink_table_t`), decompression bomb ratio & window caps, HTTP header/chunk/redirect caps, and Linux kernel `SO_PEERCRED` / `SO_PEERSEC` credential extraction. |
| **`utility_defensive`** | Hardened Memory & Conflict Guards | Bounded `utility_secure_*` allocation/copy helpers (256 MiB alloc cap, 1 MiB string cap, 100K file cap), explicit `utility_error_t` fault codes (`UTILITY_ERR_LIVE_ROOT_BLOCKED`, `UTILITY_ERR_ARCH_MISMATCH`, `UTILITY_ERR_SEC_BOMB_CAP`), and critical host package protection. |
| **`utility_truematter` & `utility_redmatter`** | Magic Detection & Emergency Sysroot Repair | Magic-byte container detection (`ar`, `tar`, `gzip`, `xz`, `zstd`, `ELF`), lexical/physical path canonicalization with symlink-loop-safe `readlink` (`UTILITY_MAX_SYMLINK_DEPTH = 40`), plus `redmatter` emergency host/sysroot repair diagnosing broken/looping symlinks and corrupted `dpkg` status stanzas. |

> **Hard Live-Root Safety Latch:** By default, `arch-utils` anchors isolated installs inside `/srv/lib/arch-utils_dir/install_dir`. Writing to live host `/` is blocked at Gate 1 unless both `--allow-live-root` (or `allow_live_root=1`) and `ARCH_UTILS_ALLOW_LIVE_ROOT=1` are explicitly armed.

## 🧊 Level 2 — Zero-Shellout `*matter` Core & Clean-Room Compression

Every Linux file primitive, archive format, compression codec, and cryptographic digest lives natively inside `arch-utils` in pure ANSI C89—zero external binaries, zero `popen()` shellouts, zero `libz`/`liblzma`/`libzstd`:

| Subsystem | Modules | Clean-Room C89 Implementation |
| :--- | :--- | :--- |
| **Container & Archive Pipeline** | `utility_darkmatter`, `utility_submatter`, `utility_oddmatter`, `utility_exomatter`, `utility_cpio`, `utility_fluxmatter` | `ar` parser (`darkmatter`), single-pass USTAR/GNU/PAX `tar` extractor (`submatter` + `oddmatter`), `.deb` zero-shellout orchestrator (`exomatter`: `ar -> codec -> tar`), SVR4/SVR5 `cpio` engine (`utility_cpio`), and narrow streaming router (`fluxmatter`). |
| **Clean-Room Compression Codecs** | `utility_deflate`, `utility_xz`, `utility_zstd` | Streaming DEFLATE / GZIP (RFC 1951), XZ / LZMA2 (`.xz` 1.0.4), and Zstandard (RFC 8878, cross-tested byte-for-byte against host `zstd -1`, `-3`, and `-19`) with decompression-bomb ratio & sliding-window caps. |
| **Atomic Filesystem & Bootstrap** | `utility_rawmatter`, `utility_neomatter`, `utility_mirrormatter`, `utility_spinmatter`, `utility_voidmatter`, `utility_protomatter` | Bomb-guarded chunked I/O (`rawmatter`), recursive `mkdir -p` / `cp -a` / atomic rename (`neomatter`), jailed `symlink()`/`link()` (`mirrormatter`), `chmod`/`lchown`/`utimensat` restoration (`spinmatter`), non-symlink-following root-protected recursive `rm` (`voidmatter`), and `usrmerge` FHS chroot/rootfs bootstrapper (`protomatter`). |
| **Multi-Call Rescue & C++ Bridge** | `utility_nullmatter`, `utility_graymatter`, `utility_matter` | Zero-external-binary multi-call rescue router (`nullmatter`), shared status/entry/stream contracts (`matter`), and static C89 ↔ C++ ABI bridge (`graymatter`). |
| **Cryptographic Digests** | `utility_digestion`, `utility_keccak`, `utility_md5sums` | Streaming MD5 (RFC 1321), SHA-256 (FIPS 180-4), and NIST FIPS 202 Keccak-f[1600] / SHA-3 sponge engine. |

## 🌐 Level 3 — Sovereign Network Stack, PQC TLS 1.3 & Tri-Distro Engine

No `libcurl`. No `libssl`. No `libalpm`, `librpm`, or `dpkg` dependency. `arch-utils` speaks modern encrypted networking and all three major Linux package formats natively in ANSI C89:

- 🔐 **Clean-Room TLS 1.3 & Hybrid Post-Quantum Cryptography (`utility_tls13`, `utility_mlkem768`, `utility_tls13_hybrid`):** Pure C89 TLS 1.3 (RFC 8446) paired with a drop-in NIST FIPS 203 ML-KEM-768 + RFC 10024 Hybrid Post-Quantum (`X25519MLKEM768`, `0x11EC`) driver with X25519 fallback and `HelloRetryRequest` support (43/43 KATs verified, toggleable via `TLS_HYBRID=1`, keeping `utility_tls13.c/.h` frozen and untouched).
- 🚀 **HTTP/1.1, HTTP/2 & QUIC/HTTP/3 Floor (`utility_net`, `utility_http_fsm`, `utility_h2`, `utility_h3`, `utility_state`):** Multithreaded POSIX socket floor, deterministic closed-set FSM HTTP/1.1 client, HTTP/2 binary framing (RFC 9113), and QUIC / HTTP/3 (RFC 9000) primitives.
- 📦 **Tri-Distro Package Engine (`utility_tri_pkg`, `utility_tri_pkg_deb`, `utility_tri_pkg_rpm`, `utility_tri_pkg_alpm`, `utility_tri_pkg_dep`):** Uniform `utility_tri_repo_ops_t` VTable covering Debian (`.deb` / `deb-pkg`), Fedora/RHEL (`.rpm` v6 hardened / `rpm-pkg`), and Arch (`.pkg.tar.zst` / `arch-pkg`)—storing binary-neutral 8-byte-aligned LE records (`pkginfo.bin` = 560B, `installed_pkg.bin` = 496B, `mmap` `autocomplete.bin`) strictly under `/srv/lib` with LIFO uninstall and epoch-aware `vercmp`.

## ⚡ Level 4 — Gen 2 Evolution: Lexer, Parser & Future `ccc` Compiler Archetype

**Two-generation split:** Gen 1 (frozen metal floor) and Gen 2 (deterministic, zero-heap language primitives).

With Gen 2, `arch-utils` stepped onto a completely new plane: evolving into a complete pure C89 lexer, parser, expression evaluator, ReDoS-proof regex engine, and bounded Myers diff / confined patch archetype built once at Layer 0 so every future Omnivault language engine links `libarchutils.a` and starts halfway to the finish line:

- 🐚 **`sh` & `omniash`:** Inherits zero-copy `utility_slice_t` spans, 7-mode POSIX shell lexing (`SQUOTE`, `DQUOTE`, `CMD_SUBST`, `BACKTICK`, `ARITH`, `HEREDOC` tab-only stripping), `CHECKED64` `$((...))` arithmetic, and ReDoS-proof `[[ =~ ]]` matching directly from Layer 0.
- 🧬 **`omni-m4` & `omni-perlz`:** Reuses runtime multi-byte `changequote`/`changecom` lexing, monotonic string interning (`utility_intern_t`), `WRAP32` POSIX `m4 eval()` arithmetic, and the 15-capture Pike VM regex engine (`$0..$15`) alongside native Layer 0 codecs and hybrid PQC TLS 1.3.
- 🏛️ **`ccc` (Future Clean-Room GPLv3 C89 Compiler):** Built directly atop `utility_portable.h` (`#if !defined(__CCC__)` self-hosting guards), 3-tier arenas (`sym_arena` / `ast_arena` / `ir_arena`), `utility_lexer` C89 `pp-number` mode, `WRAP64_UNSIGNED` `#if` constant folding, and `utility_slice_t` (exact 16-byte SysV AMD64 ABI proof target) toward a 3-stage self-hosting compiler (`ccc0 -> ccc1 -> ccc2`).

| Gen 2 Phase | Modules | Core Capabilities | Verified Proofs & `nm -u` Hygiene |
| :--- | :--- | :--- | :--- |
| **Phase [1] (Done)** | `utility_portable.h`<br>`utility_slice.{h,c}`<br>`utility_arena.{h,c}` | Pure C89 fixed-width types (`utility_u8_t`..`utility_i64_t`, zero `<stdint.h>`, `__CCC__` guard), 16B `{data, len}` zero-copy slices, `utility_diag_t` pinpointed diagnostics, fixed/chained-heap arenas (`mark`/`reset_to`), and monotonic 64-bit FNV-1a interner. | **5,409 / 5,409 PASS** (`-O3` + ASan/UBSan)<br>`utility_slice.l0.o`: zero stdio/errno/ctype/heap<br>7 / 7 Proof Gates · 5-Repo Sync PASS |
| **Phase [2] (Done)** | `utility_lexer.{h,c}` | Zero-heap pull tokenizer with non-swallowing `peek()`, compact 64B mode stack, and 7 concrete scanning modes (`NORMAL`, `CMD_SUBST`, `BACKTICK`, `SQUOTE`, `DQUOTE`, `ARITH`, `HEREDOC`). Presets for `config`, `m4`, `shell`, and `c89` (`pp-number`). | **356 / 356 PASS** (`-O3` + ASan/UBSan)<br>`utility_lexer.l0.o`: zero heap, stdio, errno, ctype<br>72B `utility_token_t` ABI Lock · 7 / 7 PASS |
| **Phase [3] (Done)** | `utility_expr.{h,c}` | Zero-heap 14-level Pratt parser & evaluator layered on `utility_lexer`: right-associative `**` & `?:`, short-circuiting `&&`/`\|\|`/`?:`, `CHECKED64`, `WRAP32` (`m4 eval()`), and `WRAP64_UNSIGNED` modes with variable callback & recursion cap. | **938 / 938 PASS** (`-O3` + ASan/UBSan)<br>`utility_expr.l0.o`: **zero libc imports** (`nm -u`)<br>24B `utility_expr_result_t` ABI Lock · 7 / 7 PASS |
| **Phase [4a] (Done)** | `utility_regex.{h,c}` | Bounded, ReDoS-proof Thompson NFA Pike VM separating immutable bytecode (`utility_regex_t`) from caller-owned match scratch (`utility_regex_ctx_t`). 15 capture groups (`$0..$15`), leftmost-first priority, BRE-to-ERE translator, `gen[]` epsilon-loop guard, nested `{m,n}` bomb cap. | **122 / 122 PASS** (`-O3` + ASan/UBSan)<br>`utility_regex.l0.o`: zero direct heap, stdio, errno, ctype<br>280B `utility_regex_match_t` ABI Lock · 7 / 7 PASS |
| **Phase [4b] (Done)** | `utility_diff.{h,c}` | Bounded triangular Myers `O(ND)` unified diff generator (1440U default / 2048U hard cap) and fail-closed symlink-confined `-pN` patch applier (`NUL`/LF/CRLF/no-EOL byte-exact round-trip, `/dev/null` exemption, `+2B` `"/_"` leaf-symlink probe). | **56 / 56 PASS** (`-O3` + ASan/UBSan)<br>`utility_diff.l0.o`: zero direct heap, stdio, errno, `strtoul`, ctype<br>64/56/40/56B ABI Locks · 7 / 7 & 5-Repo Sync PASS |

---

## 🧊 Global Multi-Repository Architecture (The 5-Layer, 5-Repo Hierarchy)

`arch-utils` is **Layer 0**—the shared pure ANSI C89 foundation consumed upward by every repository and future language engine:

```text
                  +----------------------------------------+
                  |       ccc (Future Clean-Room C89)      |
                  |   C89 Preprocessor · IR · x86_64 ELF64 |
                  +-------------------+--------------------+
                                      ^
                                      | links libarchutils.a
                                      |
+-----------------------+ +-----------+----------+ +-----------------------+
|  THE LINUX TRIFECTA   | |                      | |   LANGUAGE & SHELL    |
| (Layer 2 Pkg Forges)  | |      OMNIVAULT       | |    RUNTIME HORIZON    |
|                       | |      (Layer 1)       | |                       |
| [1] runepkg / runas   |<--- Master Multicall --->| * sh / omniash        |
|     (.deb Payloads)   | |  Engine & Sync Hub   | | * omni-m4             |
| [2] util_dvf / dvf    | |                      | | * omni-perlz          |
|     (.rpm Payloads)   | |   Echelon (Layer 4)  | | * SIMD grep / sed     |
| [3] pacfiend/crackpkg | |   Solarus + Titan    | | * omni-sudos          |
+-----------+-----------+ +-----------+----------+ +-----------+-----------+
            ^                         ^                        ^
            +-------------------------+------------------------+
                                      |
                                      | pure C89 extern "C" ABI
                                      |
                  +-------------------+--------------------+
                  |          ARCH-UTILS (Layer 0)          |
                  | Psychic · Antimatter · Matter · Codecs |
                  | PQC TLS 1.3 · Tri-Pkg · Gen 2 Substrate|
                  +----------------------------------------+
```

| Global Layer | Repository / Component | Primary Role & Modules | Precise Architecture & Design Purpose |
| :--- | :--- | :--- | :--- |
| **Layer 0: Bare-Metal, Cross-Arch & Language Bedrock** | **`arch-utils`** | **Gen 1:** `utility_psychic`, `utility_antimatter`, `utility_security`, `utility_*matter`, `utility_deflate/xz/zstd/cpio`, `utility_tls13*`, `utility_tri_pkg*`.<br>**Gen 2:** `utility_portable`, `utility_slice`, `utility_arena`, `utility_lexer`, `utility_expr`, `utility_regex`, `utility_diff`. | **The White-Hat Layer 0 Jewel:** Zero external library dependencies, strict ANSI C89 purity (`make check-purity` & `make audit-layer0`). Unites cross-arch prophecy & ELF decontamination, zero-shellout codecs & PQC TLS 1.3, tri-distro ArchGate packaging, and deterministic lexer/parser/expr/regex/diff primitives. |
| **Layer 1: Multicall Applet Engine & Stateful Floor** | **`omnivault`** | 55+ full-featured desktop applets, zero-heap PID 1 init floor, directional `export_>_*` sync pipeline. | **Master Multicall Engine & Sync Source:** Consumes `arch-utils` directly and pushes synchronized Layer 0 updates cleanly downstream across all 5 repositories. |
| **Layer 2: Downstream Package Managers & Source Forges** | **`runepkg`**, **`util_dvf`**, **`pacfiend`** | **Debian:** `runepkg` + `runas`<br>**RPM:** `dvf` + `util_dvf`<br>**Arch:** `pacfiend` + `crackpkg` | **Indefinitely Separated Distro Package Managers:** Where `arch-utils` was born (`runepkg`), now cleanly powering all three Linux ecosystems without cross-distro bloat. |
| **Layer 3: Extended C++20 FFI & Language Runtimes** | **`omniash`**, **`omni-m4`**, **`omni-perlz`**, **`ccc`** | POSIX shell (`omniash`), macro processor (`omni-m4`), scripting VM (`omni-perlz`), and future clean-room C89 compiler (`ccc`). | **High-Level Engines & Compilers over `libarchutils.a`:** Links directly to Layer 0's slices, arenas, 7-mode lexer, Pratt evaluator, Pike VM regex, and Myers diff across locked `omni_guard.h` ABI boundaries. |
| **Layer 4: Dedicated Init System & Supervisor** | **`Echelon`** | Solarus zero-heap ANSI C89 PID 1 (`omni_solaris.c`) + Titan C++20 DAG supervisor (`omni_titan.cc`). | **The Apex Dedicated Init System:** Shares Layer 0's `utility_state`, `utility_config`, and `utility_antimatter` primitives for self-healing Linux boot supervision. |

## <img src="./docs/arch-utils-icon.svg" width="32" height="32" align="absmiddle" alt="Arch-Utils" /> Build & Installation

`arch-utils` enforces strict pure ANSI C89 (`-std=c89 -Wall -Wextra -Wpedantic -Werror -Wshadow -Wundef`) with zero external library dependencies. All artifacts stage cleanly inside `_install/` with zero symlinks.

```sh
cd arch-utils

# Default build (auto-detects gcc or clang) -> _install/bin/arch-utils, libarchutils.a, libarchutils.so
make all

# Optional: override compiler (gcc, clang, or any C89-compatible toolchain)
make TOOLCHAIN=gcc all
make TOOLCHAIN=clang all
make CC=<cc> all

# Build fully static musl binary (bare-metal rescue ready)
make STATIC=1 all

# Optional: enable Hybrid Post-Quantum TLS 1.3 (X25519MLKEM768)
make TLS_HYBRID=1 all

# Verify header purity, symbol hygiene, and Gen 1 / Gen 2 test suites
make check-purity audit-layer0
make test-layer0 test-layer0-security test-tls13-hybrid test-rpm-v6
make test-gen2-phase1 test-gen2-phase2 test-gen2-phase3 test-gen2-phase4a test-gen2-phase4b

# Install to /usr/local (or custom PREFIX / DESTDIR)
sudo make install
make PREFIX=/opt/arch-utils install
make DESTDIR=/tmp/pkgroot PREFIX=/usr install

# Uninstall or clean
sudo make uninstall
make clean        # remove object files
make clean-all    # also remove _install/
```

### Staged Artifact Layout (`_install/`)
- `_install/bin/arch-utils` — Standalone Layer 0 multi-call rescue & tri-distro CLI
- `_install/lib/libarchutils.a` — Pure ANSI C89 static substrate archive for embedding in `runepkg`, `omni-m4`, `perlz`, `omniash`, `echelon`, and `ccc`
- `_install/lib/libarchutils.so` — Reusable shared systems library (`-fPIC -fvisibility=hidden`)
- `_install/include/` — Layer 0 public C89/C++20 headers (`utility_*.h`)

---

## <img src="./docs/arch-utils-icon.svg" width="32" height="32" align="absmiddle" alt="Arch-Utils" /> Usage

![arch-utils CLI Usage](./docs/arch-utils-usage-logo.svg)

`arch-utils` operates as a single self-contained multi-call binary covering tri-distro package recovery, ELF/usr-merge repair, clean-room compression, POSIX coreutils/text tools, and `ccc` lexer/parser frontends.

```sh
# System rescue & diagnostics (read-only audit by default; --fix applies atomic repairs)
arch-utils psychic-doctor --check-elf --check-db
arch-utils --root=/mnt/rescue psychic-doctor --fix --merge-split

# Tri-distro package recovery (deb-pkg | rpm-pkg | arch-pkg share the same subcommands)
arch-utils deb-pkg --update
arch-utils deb-pkg resolve-tree coreutils
arch-utils --root=/mnt/rescue deb-pkg --install bash coreutils
arch-utils rpm-pkg --status
arch-utils arch-pkg --extract pkg.pkg.tar.zst /tmp/out

# Clean-room archives, codecs & digests (zero external binaries or libs)
arch-utils tar -xzf archive.tar.gz -C /tmp/out
arch-utils zstd -dc payload.zst > payload.bin
arch-utils sha256sum payload.bin

# Coreutils, diff/patch, Pike VM grep, expr & POSIX m4
arch-utils diff -u old.c new.c > fix.patch
arch-utils patch -p1 < fix.patch
arch-utils grep -En 'pattern' file.txt
arch-utils m4 -DVER=1.0 template.m4

# CCC lexer/parser frontends (C, C++, Java, Fortran, Go, Rust, Zig, Ada, COBOL)
arch-utils ccc_c --parse main.c
arch-utils ccc_java --lex App.java

# Enable shell tab-completion
eval "$(arch-utils --completion-script)"
```

---

## 💎 Using `libarchutils.a` & `libarchutils.so` in External Projects

`libarchutils.a` and `libarchutils.so` expose the entire Layer 0 white-hat substrate as an embeddable, zero-dependency pure C89 library. External applications (C, C++, Rust, Python, Go, Android JNI) can run cross-arch ELF validation, slices, arenas, 7-mode lexing, Pratt expressions, Pike VM regex, bounded Myers diff/patch, clean-room compression, hybrid PQC TLS 1.3, and tri-distro package operations in-memory without spawning external binaries or linking third-party libraries.

### 📚 Comprehensive API & ABI Documentation
For complete, junior-friendly tutorials, code examples (C, C++, Python, Rust), and deep-dive binary ABI specifications, refer to our dedicated documentation inside the `docs/` directory of each repository:
- API Reference & Developer Guide (`docs/API.md`)
- Universal C ABI Specification (`docs/ABI.md`)

---

## Philosophy & Contract

Built with 🤍 for the GNU/Linux community. `arch-utils` treats low-level Linux primitives, cross-arch safety shields, compression codecs, parsers, and future compilers as clean, inspectable building blocks rather than untouchable black boxes. There is no reason why you can't and should when it comes to license—GPLv3 offers a chance to do things better, freedom from greedy patent people, hardware lock-down hooligans, and other shenanigans...

Developed from years of experience with Custom Cross Linux From Scratch (CLFS), using my knowledge and intellect as an old school GNU Linux enthusiast and as a programmer. 🧙 [michkochris@gmail.com](mailto:michkochris@gmail.com)

<img src="./docs/arch-utils-wide.svg" width="100%" alt="Arch-Utils" />
