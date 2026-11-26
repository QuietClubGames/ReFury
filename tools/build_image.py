"""Build the Fatal Fury: Wild Ambition program images from the ROM set.

Usage: build_image.py <roms dir> <work dir>

Writes into <work dir>:
  fatfurwa_program_be.bin     the 16 MB cart program (006pr01a..04a), big-endian
  fatfurwa_ram_80000000.bin   main RAM 0x80000000-0x80407FFF as the BIOS leaves it at the game's entry:
                              this is what gets recompiled (code) and searched for jump tables

How the game gets into RAM (like Buriki One; SamSho 64 has a loader of its own instead):
  - The BIOS copies one 4 MB block, as the cart header says: cart 0x8000 -> RAM 0x8000
    (header +0x50 = 0x04008000, +0x54 = 0x00008000, +0x58 = 0x100000 words), and jumps to
    header +0x5C = 0x80008000.
  - The entry code sets sp = 0x80008000 and gp = 0x800915D0, copies 0x200 bytes of exception
    handler from 0x800080B0 to the CPU's vector at 0x80000180, clears 0x80089D10-0x800F21AF,
    and calls main at 0x80039DAC.
  - The game's code is 0x80008000-0x800768A0; data follows.
The header and the entry code are checked, so a different revision of the game fails here
instead of producing a wrong image.
"""
import os, struct, sys

roms, work = sys.argv[1], sys.argv[2]
HEADER = (0x04008000, 0x00008000, 0x100000, 0x80008000)   # cart source, RAM dest, 32-bit words, entry
RAM_IMAGE_SIZE = 0x408000
# The entry code's first instructions: lui sp,0x8001; addiu sp,-0x8000; lui gp,0x8009; addiu gp,0x15D0
ENTRY_WORDS = (0x3C1D8001, 0x27BD8000, 0x3C1C8009, 0x279C15D0)


def interleave(lo_path, hi_path):
    a = open(lo_path, 'rb').read()
    b = open(hi_path, 'rb').read()
    il = bytearray(len(a) * 2)
    for i in range(0, len(a), 2):
        il[i * 2:i * 2 + 2] = a[i:i + 2]
        il[i * 2 + 2:i * 2 + 4] = b[i:i + 2]
    n = len(il) // 4
    return struct.pack('>%dI' % n, *struct.unpack('<%dI' % n, il))


d = os.path.join(roms, 'fatfurwa')
be = interleave(os.path.join(d, '006pr01a.81'), os.path.join(d, '006pr02a.82'))
be += interleave(os.path.join(d, '006pr03a.83'), os.path.join(d, '006pr04a.84'))
if be[0x60:0x6E] != b'HYPER NEOGEO64':
    sys.exit('this does not look like a Hyper Neo Geo 64 program')
header = struct.unpack('>4I', be[0x50:0x60])
if header != HEADER:
    sys.exit('unexpected cart header: %08X %08X %08X %08X' % header)
src, dst, words, entry = header
src &= 0x00FFFFFF
if struct.unpack('>4I', be[src:src + 16]) != ENTRY_WORDS:
    sys.exit('the entry code does not match the revision this project was made for')

ram = bytearray(RAM_IMAGE_SIZE)
ram[dst:dst + words * 4] = be[src:src + words * 4]

os.makedirs(work, exist_ok=True)
open(os.path.join(work, 'fatfurwa_program_be.bin'), 'wb').write(be)
open(os.path.join(work, 'fatfurwa_ram_80000000.bin'), 'wb').write(ram)
print('program %d MB; RAM image 0x%X bytes; cart %06X -> %08X, %d KB; entry %08X'
      % (len(be) >> 20, len(ram), src, 0x80000000 | dst, words * 4 >> 10, entry))
