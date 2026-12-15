# arch-utils

> **GPLv3 Clean-Room ISO C89 Rescue Suite & Utilities Library**

`arch-utils` is a zero-external-binary C89 library (`libarchutils`) and multi-call rescue CLI executable (`arch-utils`) providing clean-room implementations of core system utilities:

- **Filesystem & Metadata**: `mkdir -pm`, `rm -rRf`, `cp -arRpf`, `ln -sfn`, `chmod`, `chown -hH`, `touch -ctr`, `readlink -fn`
- **Archives & Streams**: `ar tx`, `tar -xtzJvfC`, `gzip -dc`, `xz -dc`, `zstd -dc`
- **Digests**: `md5sum -c`, `sha256sum -c`
- **Subsystem & Decontamination**: `runepkg_psychic`, `runepkg_antimatter`, `runepkg_defensive`

---

## Architectural Overview & Independent Entity

`arch-utils` is engineered as a completely independent Layer 0 entity separate from `runepkg` and `omnivault`. It can be compiled, tested, installed, and integrated into external build systems, custom Linux distributions, rescue initrd environments, and init systems with zero dependencies beyond standard `libc` (`glibc` or `musl`).

```text
[ arch-utils Independent Suite ]
│
├───> [ 1. libarchutils (.a / .so) ] ────> Clean-Room C89 Core Engine & Filesystem/Archive/Digest APIs
│
├───> [ 2. arch-utils (Multi-Call CLI) ] ─> Busybox-Style Rescue Executable with Applet Dispatcher
│
└───> [ 3. arch-utilities (Bin Symlinks) ] ─> Standalone Symlinks for mkdir, rm, cp, ln, tar, gzip, md5sum, etc.
```

---

## 🏛️ The 2-Layer Multi-Repository Architectural Hierarchy

This repository is Layer 0 in a unified 2-layer, 5-repository modular architecture:

```text
                  +-----------------------------------+
                  |      arch-utils (Layer 0)         |
                  | Pure C89 Bare-Metal Rescue Engine |
                  +-----------------+-----------------+
                                    |
                                    v
+-----------------------+ +--------------------+ +-----------------------+
|  THE LINUX TRIFECTA   | |                    | |  EXPORT PIPELINE &    |
| (Package Fuel Drive)  | |     OMNIVAULT      | |  OMNIVAULT APPLET     |
|                       | |      (Layer 1)     | |     CAPABILITIES      |
| [1] runepkg (Debian)  | |                    | |                       |
|     .deb Payloads     |---> Master Stateful  |---> export_>_arch-utils |
|                       | |  Package Engine &  | |  export_>_runepkg     |
| [2] util_dvf (RPM)    | | Multicall Applet   | |  export_>_util_dvf    |
|     .rpm Payloads     |--->   Dispatcher     |---> export_>_echelon    |
|                       | |                    | |                       |
| [3] pacfiend (Arch)   | |                    | |  * omniash POSIX Sh   |
|     .pkg.tar.zst      | |                    | |  * SIMD grep / vi     |
+-----------------------+ +---------+----------+ +-----------------------+
                                    |
                                    v
                  +-----------------------------------+
                  |        Echelon (Layer 4)          |
                  | Dedicated Init & Supervisor System|
                  | Solarus PID 1 & Titan Supervisor  |
                  +-----------------------------------+
```

| Global Layer | Repository / Component | Primary Role & Modules | Precise Architecture & Design Purpose |
| :--- | :--- | :--- | :--- |
| **Layer 0: Bare-Metal Rescue Bedrock** | **`arch-utils`** | Pure ANSI C89 Rescue Suite (`utility_psychic`, `utility_*matter`, `utility_pack`, `utility_hash`, `utility_defensive`, `utility_util`). | **The Bare-Metal Foundation:** Zero external library dependencies, zero state/DB requirements, strict C89 purity (`make check-purity`). Holds all low-level filesystem primitives, archive unpacking, `usrmerge` alignment, and memory safety. Runs in standalone emergency recovery mode or initramfs. |
| **Layer 1: Multicall Applet Engine & Stateful Floor** | **`omnivault`** | **1. C89 Applet Floor:** `init`, `mount`, `cp`, `mv`, `rm`, `mkdir`, `tar`, `ar`, `gzip`, `xz`, `zstd`, `grep`, `vi`, `omni_solaris`.<br>**2. Stateful Engine:** `omni_state`, `omni_storage`, `omni_config`, `omni_completion`.<br>**3. Export Pipeline:** `export_>_arch-utils.sh`, `export_>_runepkg.sh`, `export_>_util_dvf.sh`, `export_>_echelon.sh`. | **Master Multicall Engine & Directional Sync Source:** Powers 50+ full-featured desktop applets, zero-heap PID 1 init floor, 8-state transactional FSM engine, and multi-format package database. Houses the automated `export_>_*` directional pipeline that syncs updated code downstream. |
| **Layer 2: Downstream Package Managers & Source Forges** | **`runepkg`**, **`util_dvf`**, **`pacfiend`** | **1. Debian:** `runepkg` (binary CLI) + **`runas`** (Debian Source Mana Fiend for CLFS builds).<br>**2. RPM:** `dvf` (manager) + **`util_dvf`** (RPM/CPIO builder).<br>**3. Arch:** `pacfiend` (ALPM manager) + **`crackpkg`** (Arch `makepkg` source builder). | **Indefinitely Separated Distro Package Managers & Toolchain Forges:** Independent distribution-specific package managers and source package build engines. Consumes Layer 0 (`arch-utils`) and Layer 1 (`omnivault`) via compatibility shims without dragging in unused distribution tools, fueling `omnivault`'s engine growth. |
| **Layer 3: Extended C++20 FFI Performance Engines** | **`omnivault`** / **`runepkg`** | `omniash` POSIX shell, `omni_nebula.cc` (multi-threaded streaming), SIMD `grep`, `omni_index.cc` (Patricia Trie), `omni_titan.cc` (supervisor), `omni_tui.cc`, parallel HTTP downloader (`libcurl` on host builds). | **High-Level Performance Weaved via C ABI:** High-level C++20 engines weaved back into Layer 1 (`omnivault`) and Layer 2 (`runepkg` / `runas`) across the flat `extern "C"` ABI bridge (`omni_bridge.h`). Provides multi-threading, SIMD pattern matching, parallel downloads, and Patricia Trie lookup while preserving pure C89 minimal mode (`WITH_CPP=0`). |
| **Layer 4: Dedicated Init System & Supervisor** | **`Echelon`** | Solarus zero-heap ANSI C89 PID 1 floor (`omni_solaris.c`) + Titan C++20 DAG supervisor (`omni_titan.cc`). | **The Apex Dedicated Init System:** Fully isolated, self-healing init system and daemon supervisor (`_install/sbin/init`), completely decoupled from package managers (`-DECHELON_STANDALONE_INIT`), growing independently into the ultimate system boot architecture. |

---

## Building & Installation Instructions

### Prerequisites
- Any standard ISO C89 / C90 compiler (`gcc`, `clang`, or `musl-gcc`)
- GNU `make`
- Optional compression codecs: `zlib`, `liblzma`, `libzstd` (auto-detected via pkg-config or standard flags)

### Makefile Targets

| Target | Description |
| :--- | :--- |
| `make all` | Builds static library, shared library, multi-call binary, and independent utility symlinks. |
| `make arch-utils-lib` | Builds just static (`libarchutils.a`) and shared (`libarchutils.so`) libraries. |
| `make arch-utils` | Builds just the multi-call rescue CLI executable (`arch-utils`). |
| `make arch-utilities` | Creates all independent utility symlinks in the local `bin/` directory. |
| `make install` | Installs binaries, libraries, and public headers to `PREFIX` (default: `/opt/arch-utils`). |
| `make uninstall` | Removes installed binaries, libraries, and headers from `PREFIX`. |
| `make test` | Runs the automated sandbox contract test suite (`PATH=/nonexistent` isolation). |
| `make test-install` | Verifies external package consumption of installed `libarchutils` headers and library. |
| `make clean` | Cleans all compiled objects, binaries, libraries, and `bin/` symlinks. |

### Building All Targets
```bash
make all
```

### Installing System-Wide or to Custom Prefix
```bash
# Install to default /opt/arch-utils (requires root permissions)
sudo make install

# Or install to a custom prefix
make install PREFIX=/usr/local
```

### Uninstalling
To cleanly remove `arch-utils` binaries, shared/static libraries, and include headers from `PREFIX`:
```bash
sudo make uninstall
```

---

## Running Contract Verification Tests

```bash
make test
make test-install
```

## License

`arch-utils` is licensed under the [GNU General Public License v3.0 (GPLv3)](LICENSE).
