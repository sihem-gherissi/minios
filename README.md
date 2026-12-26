# minios

[![CI](https://github.com/sihem-gherissi/minios/actions/workflows/ci.yml/badge.svg)](https://github.com/sihem-gherissi/minios/actions/workflows/ci.yml)

Bare-metal `x86_64` operating system kernel (`MiniOS64`) with capability-based security and a simple interactive shell.

## Repository Layout
- `starter/`: Active `MiniOS64` `x86_64` kernel, user programs, and tests.
- `kernel/`, `boot/`, `user/`, and root `Makefile`: Legacy tree.

## Build & Run
Run commands from `starter/` (Ubuntu/WSL requirements: GCC/binutils, NASM, Make, Python 3, and QEMU x86):

```bash
sudo apt install build-essential binutils nasm qemu-system-x86 python3
cd minios/starter
make
make test
make run
```

Additional verified targets:
- `make run-window`: Launch QEMU with a VGA window (requires a graphical environment).
- `make debug`: Bind a GDB stub to loopback port `1234`.
- `make demo-disk` and `make run-window DISK_IMAGE=disks/demo64.img`: Build and boot a separately seeded snapshot image.

## Highlights
- **Kernel (`starter/kernel/`)**: Freestanding C11 (`-march=x86-64`), IDT/TSS/IST, PIT 100 Hz, PMM, 4 KiB W^X/NX VMM, Ring 3 ELF64 processes with private CR3, handles, and typed pipes.
- **Security**: `CAP_NET` capability right enforced by `SYS_NET_STATUS` (25), returning `SYS_EACCESS` when denied and verified automatically on every boot.
- **Storage**: Primary IDE PIO (`0x1F0`) auto-mounting FAT32 on boot via `fat32_vfs.c` (`files` command).
- **Networking**: PCI/RTL8139 DMA driver, DHCP/ARP/ICMP/UDP/TCP/DNS, on-demand RW/NX `VM_ARENA` buffer, and `simex-kv` TCP client (`kv <ip> <port> <cmd>`).

## Shell Commands
```text
help clear version status mem uptime ls files disk save
cat <name> | write <name> <text> | rm <name>
runfile <name> | programs | run <program> | spawn <program> | ps | kill <pid>
netinfo arp dhcp ping <ip> dns <host> kv <ip> <port> <cmd> nethelp
```

## Live QEMU CI Proof
```text
PASS storage: FAT32 mounted
DHCP bound 10.0.2.15
RX=2 TX=2 dropped=0 driver-errors=0
PASS IPC QEMU: 16 MiB and 64 MiB
```

## License
MIT License. See `LICENSE`.
