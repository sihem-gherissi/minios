# MiniOS Kernel Merge Plan (i386 -> x86_64)

This repository currently contains two distinct kernels:

- Root (`boot/`, `kernel/`, `user/`): 32-bit x86 (`-m32`) with PCI, RTL8139, Ethernet/IP/UDP/TCP, user sockets, `http.c`, and FAT32.
- `starter/` (`minios64`): 64-bit x86_64 (`-m64`) with capabilities, handles, objects, typed pipes, supervisor IPC, transactional `store.c`, and LeakSanitizer host tests.

## Target Architecture

Adopt `starter/` (`x86_64`) as the single canonical kernel core, and port the unique subsystems from the legacy `i386` root kernel in small, tested PRs.

## Phased PR Roadmap

1. **PR #1 (`docs/kernel-merge-plan`)**: Record architecture baseline and merge roadmap.
2. **PR #2 (`feat/port-net-wire-64`)**: Port pure C11 wire parsers (`net_wire.c`, `tcp_wire.c`) and host ASan/UBSan tests (`net_wire_test.c`, `socket_wire_test.c`).
3. **PR #3 (`feat/port-rtl8139-net-64`)**: Port `pci.c`, `rtl8139.c`, `net.c`, and `socket.c` to `x86_64` with QEMU network tests.
4. **PR #4 (`feat/port-fat32-and-kv`)**: Integrate `fat32.c` into `starter/kernel/vfs.c`, align `store_wire.c` with `simex-kv`, and add `user/http.c` and `user/kv.c`.
5. **PR #5 (`chore/promote-x86-64-root`)**: Promote unified `x86_64` kernel to repository root and archive legacy `i386` sources.

## Constraints

- Every PR must keep host tests green under `-Wall -Wextra -Werror -fsanitize=address,undefined`.
- No unverified changes to boot assembly or linker scripts during wire/subsystem ports.
