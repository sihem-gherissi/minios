#!/usr/bin/env python3
"""Create a small FAT32 disk image holding the given files in its root directory.

    python3 tools/mkfat32.py disk.img build/HELLO.ELF NOTES.TXT

Pure Python, so it needs neither mkfs nor mtools. Names must be 8.3.
An existing image is overwritten.
"""
import argparse
from pathlib import Path
import re
import struct

SECTOR, TOTAL, RESERVED, FAT_SECTORS = 512, 70000, 32, 550
DATA = RESERVED + 2 * FAT_SECTORS
END = 0x0FFFFFFF


def build(files):
    if len(files) > 15:
        raise ValueError('At most 15 files (one root directory sector)')
    boot = bytearray(SECTOR)
    boot[0:11] = b'\xeb\x58\x90MINIOS  '
    struct.pack_into('<HBHB', boot, 11, SECTOR, 1, RESERVED, 2)
    boot[21] = 0xF8
    struct.pack_into('<I', boot, 32, TOTAL)
    struct.pack_into('<IHHIHH', boot, 36, FAT_SECTORS, 0, 0, 2, 1, 6)
    boot[66] = 0x29
    boot[82:90] = b'FAT32   '
    boot[510:512] = b'\x55\xaa'
    fat = [0x0FFFFFF8, END, END]  # cluster 2 is the root directory
    directory = bytearray(SECTOR)
    contents = []
    names = set()
    for slot, (name, data) in enumerate(files):
        name = name.upper()
        match = re.fullmatch(r'([A-Z0-9_-]{1,8})(?:\.([A-Z0-9_-]{1,3}))?', name)
        if not match or name in names:
            raise ValueError(f'Not a unique 8.3 name: {name}')
        names.add(name)
        clusters = (len(data) + SECTOR - 1) // SECTOR
        first = len(fat) if clusters else 0
        if len(fat) + clusters > TOTAL - DATA:
            raise ValueError('Image is full')
        fat += [len(fat) + 1 + i for i in range(clusters)]
        if clusters:
            fat[-1] = END
        entry = slot * 32
        directory[entry:entry+11] = (match[1].ljust(8) + (match[2] or '').ljust(3)).encode()
        directory[entry+11] = 0x20
        struct.pack_into('<H', directory, entry + 20, first >> 16)
        struct.pack_into('<HI', directory, entry + 26, first & 0xFFFF, len(data))
        contents.append(data + bytes(clusters * SECTOR - len(data)))
    info = bytearray(SECTOR)
    info[0:4], info[484:488] = b'RRaA', b'rrAa'
    struct.pack_into('<II', info, 488, TOTAL - DATA - (len(fat) - 2), len(fat))
    info[510:512] = b'\x55\xaa'
    image = bytearray(TOTAL * SECTOR)

    def put(sector, data):
        image[sector*SECTOR:sector*SECTOR+len(data)] = data

    for copy in (0, 6):
        put(copy, boot)
        put(copy + 1, info)
    table = struct.pack(f'<{len(fat)}I', *fat)
    put(RESERVED, table)
    put(RESERVED + FAT_SECTORS, table)
    put(DATA, directory)
    put(DATA + 1, b''.join(contents))
    return image


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('image', type=Path)
    parser.add_argument('files', nargs='*', type=Path)
    args = parser.parse_args()
    try:
        image = build([(path.name, path.read_bytes()) for path in args.files])
    except (ValueError, OSError) as error:
        parser.error(str(error))
    args.image.write_bytes(image)
    print(f'FAT32 image with {len(args.files)} file(s): {args.image}')


if __name__ == '__main__':
    main()
