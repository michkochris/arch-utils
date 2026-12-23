# arch-utils

> **GPLv3 Clean-Room ISO C89 Rescue Suite & Utilities Library**

`arch-utils` is a zero-external-binary C89 library (`libarchutils.a` / `libarchutils.so`) and multi-call rescue CLI executable (`arch-utils`) providing clean-room implementations of core system utilities:

- **Filesystem & Metadata**: `mkdir -pm`, `rm -rRf`, `cp -arRpf`, `ln -sfn`, `chmod`, `chown -hH`, `touch -ctr`, `readlink -fn`
- **Archives & Streams**: `ar tx`, `tar -xtzJvfC`, `gzip -dc`, `xz -dc`, `zstd -dc`
- **Digests**: `md5sum -c`, `sha256sum -c`
- **Subsystem & Decontamination**: `utility_psychic`, `utility_antimatter`, `utility_defensive`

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
└───> [ 3. arch-utilities (Bin Symlinks) ] ─> Standalone Binaries for arch-utils, deb-pkg, rpm-pkg, arch-pkg, etc.
```

---

## 🏛️ The 2-Layer Multi-Repository Architectural Hierarchy

This repository is Layer 0 in a unified 2-layer, 5-repository modular architecture:

| Global Layer | Repository / Component | Primary Role & Modules | Precise Architecture & Design Purpose |
| :--- | :--- | :--- | :--- |
| **Layer 0: Bare-Metal Rescue Bedrock** | **`arch-utils`** | Pure ANSI C89 Rescue Suite (`utility_psychic`, `utility_*matter`, `utility_pack`, `utility_hash`, `utility_defensive`, `utility_util`). | **The Bare-Metal Foundation:** Zero external library dependencies, zero state/DB requirements, strict C89 purity (`make check-purity`). Holds all low-level filesystem primitives, archive unpacking, `usrmerge` alignment, and memory safety. Runs in standalone emergency recovery mode or initramfs. |
| **Layer 1: Multicall Applet Engine & Stateful Floor** | **`omnivault`** | **1. C89 Applet Floor:** `init`, `mount`, `cp`, `mv`, `rm`, `mkdir`, `tar`, `ar`, `gzip`, `xz`, `zstd`, `grep`, `vi`, `omni_solaris`.<br>**2. Stateful Engine:** `omni_state`, `omni_storage`, `omni_config`, `omni_completion`.<br>**3. Export Pipeline:** `export_>_arch-utils.sh`, `export_>_runepkg.sh`, `export_>_util_dvf.sh`, `export_>_echelon.sh`. | **Master Multicall Engine & Directional Sync Source:** Powers 50+ full-featured desktop applets, zero-heap PID 1 init floor, 8-state transactional FSM engine, and multi-format package database. Houses the automated `export_>_*` directional pipeline that syncs updated code downstream. |
| **Layer 2: Downstream Package Managers & Source Forges** | **`runepkg`**, **`util_dvf`**, **`pacfiend`** | **1. Debian:** `runepkg` (binary CLI) + **`runas`** (Debian Source Mana Fiend for CLFS builds).<br>**2. RPM:** `dvf` (manager) + **`util_dvf`** (RPM/CPIO builder).<br>**3. Arch:** `pacfiend` (ALPM manager) + **`crackpkg`** (Arch `makepkg` source builder). | **Indefinitely Separated Distro Package Managers & Toolchain Forges:** Independent distribution-specific package managers and source package build engines. Consumes Layer 0 (`arch-utils`) and Layer 1 (`omnivault`) via compatibility shims without dragging in unused distribution tools, fueling `omnivault`'s engine growth. |

---

## 🔌 Polyglot FFI & Developer Integration (`omnivault.h`)

`arch-utils` exports a clean C89 / C99 ABI via `_install/include/omnivault.h`, enabling C, C++, Python, and Rust developers to embed arch-utils utilities and tri-distro package engines directly in-memory.

### 💻 1. C / C++ Integration Example

```c
#include <stdio.h>
#include <stdlib.h>
#include "omnivault.h"

int main(int argc, char **argv) {
    char *grep_args[] = { "grep", "-n", "Arch", "README.md" };
    int status;

    /* Initialize library subsystems */
    omni_library_init();
    printf("Arch-Utils Runtime: %s\n", omni_get_version());

    /* Dispatch applets in-memory */
    status = omni_dispatch_call("grep", 4, grep_args);
    return (status == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
```

### 🐍 2. Python Polyglot FFI (`ctypes`) Example

```python
import ctypes
import os

lib_path = os.path.abspath("_install/lib/libarchutils.so")
archutils = ctypes.CDLL(lib_path)

archutils.omni_library_init.restype = ctypes.c_int
archutils.omni_get_version.restype = ctypes.c_char_p
archutils.omni_dispatch_call.argtypes = [ctypes.c_char_p, ctypes.c_int, ctypes.POINTER(ctypes.c_char_p)]
archutils.omni_dispatch_call.restype = ctypes.c_int

archutils.omni_library_init()
print(f"Loaded: {archutils.omni_get_version().decode('utf-8')}")

def run_applet(name, args):
    cmd_args = [name.encode('utf-8')] + [a.encode('utf-8') for a in args]
    argv_type = ctypes.c_char_p * (len(cmd_args) + 1)
    argv = argv_type(*cmd_args, None)
    return archutils.omni_dispatch_call(name.encode('utf-8'), len(cmd_args), argv)

run_applet("md5sum", ["README.md"])
```

### 🦀 3. Rust FFI Integration Example

```rust
use std::ffi::CString;
use std::os::raw::{c_char, c_int};

#[link(name = "archutils")]
extern "C" {
    fn omni_library_init() -> c_int;
    fn omni_get_version() -> *const c_char;
    fn omni_dispatch_call(applet: *const c_char, argc: c_int, argv: *const *const c_char) -> c_int;
}

pub fn dispatch(applet: &str, args: &[&str]) -> i32 {
    unsafe {
        omni_library_init();
        let c_applet = CString::new(applet).unwrap();
        let mut c_args: Vec<CString> = vec![c_applet.clone()];
        for arg in args {
            c_args.push(CString::new(*arg).unwrap());
        }
        let argv: Vec<*const c_char> = c_args.iter().map(|s| s.as_ptr()).chain(std::iter::once(std::ptr::null())).collect();
        omni_dispatch_call(c_applet.as_ptr(), (argv.len() - 1) as c_int, argv.as_ptr())
    }
}

fn main() {
    dispatch("sha256sum", &["README.md"]);
}
```

---

## Building & Installation Instructions

| Target | Description |
| :--- | :--- |
| `make all` | Builds static library (`libarchutils.a`), shared library (`libarchutils.so`), and standalone `arch-utils`. |
| `make install` | Installs binaries (`arch-utils`), libraries, and `omnivault.h` header to `PREFIX`. |
| `make test` | Runs the automated sandbox contract test suite. |
| `make clean` | Cleans all compiled objects, binaries, and libraries. |

```bash
make all
sudo make install PREFIX=/usr/local
```

## License

`arch-utils` is licensed under the [GNU General Public License v3.0 (GPLv3)](LICENSE).
