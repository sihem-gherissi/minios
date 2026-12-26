#!/usr/bin/env python3
"""Run ELF programs from a FAT32 disk through the shell's exec command."""
import argparse
import re
import socket
import sys
import tempfile
import threading
import time
from pathlib import Path
from test_boot import ROOT, VM, READY

sys.path.insert(0, str(ROOT / 'tools'))
from mkfat32 import build  # noqa: E402


def run(qemu, disk):
    vm = VM(qemu, ROOT / 'build/kernel.bin', ram=16, serial_input=True,
            extra=('-drive', f'file={disk},format=raw,if=ide,index=0'))
    uart = socket.socket(socket.AF_UNIX)
    try:
        deadline = time.monotonic() + 5
        while not (vm.folder / 'uart').exists():
            assert time.monotonic() < deadline
            time.sleep(.01)
        uart.connect(str(vm.folder / 'uart'))

        def drain():
            try:
                while uart.recv(4096):
                    pass
            except OSError:
                pass
        threading.Thread(target=drain, daemon=True).start()
        # The network status line and shell banner follow READY.
        vm.wait_for(READY.split(b'\r\n')[-2])
        vm.wait_for(b'x64> ')

        def command(text, expected):
            start = len(vm.output())
            uart.sendall((text + '\n').encode())
            deadline = time.monotonic() + 20
            while True:
                output = vm.output()[start:]
                if expected in output and output.endswith(b'x64> '):
                    return output
                assert time.monotonic() < deadline, output
                time.sleep(.01)

        def free():
            return int(re.search(rb'Frames free=(\d+)', command('mem', b'Frames free='))[1])
        baseline = free()
        for _ in range(3):
            command('exec HELLO.ELF', b'hello from disk\r\n[exit] 0')
            command('exec big.elf', b'[exit] 0')
        command('cat hello.txt', b'hello from disk')

        def interact(text, expected):
            start = len(vm.output())
            uart.sendall(text.encode())
            deadline = time.monotonic() + 10
            while expected not in vm.output()[start:]:
                assert time.monotonic() < deadline, vm.output()[-600:]
                time.sleep(.01)
        interact('exec CALC.ELF\n', b'calc> ')
        interact('12*34\n', b'408\r\ncalc> ')
        interact('7 - 1x\b0\n', b'-3\r\ncalc> ')
        interact('1/0\n', b'division by zero\r\ncalc> ')
        # Idle far longer than the foreground CPU limit: waiting must not count.
        time.sleep(3)
        interact('q\n', b'[exit] 0\r\nx64> ')
        interact('exec CALC.ELF\n', b'calc> ')
        interact('\x03', b'[exit] -2002\r\nx64> ')
        command('exec NOPE.ELF', b'exec: file not found')
        command('exec BAD.ELF', b'[exit] -12')
        command('exec HUGE.ELF', b'exec: file is empty or larger than 256 KiB')
        command('exec EMPTY.ELF', b'exec: file is empty or larger than 256 KiB')
        command('exec', b'Usage: exec <file>')
        assert free() == baseline, 'exec leaked frames'
    finally:
        uart.close()
        vm.close()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--qemu', default='qemu-system-x86_64')
    args = parser.parse_args()
    files = [('HELLO.ELF', (ROOT / 'build/HELLO.ELF').read_bytes()),
             ('CALC.ELF', (ROOT / 'build/CALC.ELF').read_bytes()),
             ('BIG.ELF', (ROOT / 'build/BIG.ELF').read_bytes()),
             ('BAD.ELF', b'not an executable'),
             ('HUGE.ELF', bytes(256 * 1024 + 1)),
             ('EMPTY.ELF', b'')]
    with tempfile.TemporaryDirectory(prefix='exec-disk-') as folder:
        disk = Path(folder) / 'disk.img'
        disk.write_bytes(build(files))
        run(args.qemu, disk)
    print('PASS x64 exec: FAT32 programs, 512 KiB BSS, bad input rejection, frame cleanup')


if __name__ == '__main__':
    main()
