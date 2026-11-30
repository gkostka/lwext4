# SPDX-License-Identifier: BSD-3-Clause
# 1 KiB blocks, 8192 blocks per group and 8193 blocks: two groups, the
# second one block long.  first_data_block is then raised from 1 to 2 (the
# superblock stays at byte 1024, the descriptor table moves one block
# further, to first_data_block + 1), so the last group's block count,
# blocks_count - first_data_block - blocks_per_group, is -1.  Group 1 is
# marked BLOCK_UNINIT, with its bitmaps and inode table inside its own
# range, so that lwext4 builds its block bitmap from the superblock.
lwext4_mke2fs -t ext4 -b 1024 -g 8192 -N 64 \
	-O ^has_journal,^metadata_csum,^64bit,^flex_bg,^resize_inode,^uninit_bg \
	"$1" 8193
python3 - "$1" <<'PY'
import struct, sys
f = open(sys.argv[1], "r+b")
f.seek(1024)
sb = bytearray(f.read(1024))
g = lambda off: struct.unpack_from("<I", sb, off)[0]
assert (g(0x18), g(0x14), g(0x20), g(0x04)) == (0, 1, 8192, 8193)
f.seek(2048)
gdt = bytearray(f.read(1024))
struct.pack_into("<I", sb, 0x14, 2)                 # first_data_block
first_bg1 = 2 + 8192
struct.pack_into("<III", gdt, 32, first_bg1, first_bg1, first_bg1)
flags = struct.unpack_from("<H", gdt, 32 + 0x12)[0]
struct.pack_into("<H", gdt, 32 + 0x12, flags | 0x2)  # BLOCK_UNINIT
f.seek(1024)
f.write(sb)
f.seek(3072)
f.write(gdt)
f.truncate(8300 * 1024)
PY
