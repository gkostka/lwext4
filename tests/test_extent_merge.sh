# SPDX-License-Identifier: BSD-3-Clause
# ext4, 1 KiB blocks. Each file is laid out so that the block lwext4
# allocates for the test's write is physically contiguous with an extent
# next to it:
#   /a: blocks 0-9 preallocated (unwritten); the block after them is free.
#   /p: blocks 10-19 preallocated (unwritten); the block before them is free.
#   /t: 15 written one-block extents at logical 10, 12, ... 38 (too many for
#       the inode: an extent tree with one leaf); the block before the first
#       one is free.
# Two one-block files keep the blocks after /a and before /t taken while the
# others are allocated, and are removed at the end. debugfs fallocate leaves
# room before /p for its logical blocks 0-9.
dir="$1.d"
mkdir -p "$dir"
dd if=/dev/zero bs=1024 count=1 2>/dev/null | tr '\0' '\001' >"$dir/pad"
: >"$dir/sparse"
for blk in 10 12 14 16 18 20 22 24 26 28 30 32 34 36 38; do
	dd if=/dev/zero bs=1024 count=1 2>/dev/null | tr '\0' "\\$(printf '%03o' "$blk")" |
		dd of="$dir/sparse" bs=1024 seek="$blk" conv=notrunc 2>/dev/null
done
lwext4_mke2fs -t ext4 -b 1024 "$1" 8M
debugfs -w -f - "$1" >/dev/null 2>&1 <<EOF
write /dev/null a
fallocate /a 0 9
sif /a size 10240
write $dir/pad pad1
write $dir/pad pad2
write $dir/sparse t
write /dev/null p
fallocate /p 10 19
sif /p size 20480
rm pad2
rm pad1
EOF
# Check the layout the test relies on.
img=$1
free() { debugfs -R "testb $1" "$img" 2>/dev/null | grep -q 'not in use'; }
# "1627 (uninit)" for an unwritten block
pblk() { debugfs -R "bmap $1 $2" "$img" 2>/dev/null | awk '{ print $1 }'; }
a9=$(pblk /a 9)
p10=$(pblk /p 10)
t10=$(pblk /t 10)
free $((a9 + 1)) || { echo "/a: block after the extent is in use" >&2; exit 1; }
free $((p10 - 1)) || { echo "/p: block before the extent is in use" >&2; exit 1; }
free $((t10 - 1)) || { echo "/t: block before the first extent is in use" >&2; exit 1; }
debugfs -R "ex /a" "$img" 2>/dev/null | grep -q '0 -     9 .*10 Uninit' ||
	{ echo "/a: no unwritten extent 0-9" >&2; exit 1; }
debugfs -R "ex /p" "$img" 2>/dev/null | grep -q '10 -    19 .*10 Uninit' ||
	{ echo "/p: no unwritten extent 10-19" >&2; exit 1; }
debugfs -R "ex /t" "$img" 2>/dev/null | grep -q '^ 0/ 1 ' ||
	{ echo "/t: no extent tree" >&2; exit 1; }
