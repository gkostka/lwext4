# SPDX-License-Identifier: BSD-3-Clause
# ext4 with 1 KiB blocks, dir_index and metadata_csum.  The test makes an
# htree directory with lwext4; the image is then edited with
# "sh -e $1.count <directory>": the count of the directory's dx root is set
# far above its limit, and the root's checksum is recomputed by debugfs so
# that only the count is wrong.
lwext4_mke2fs -t ext4 -b 1024 -O ^has_journal,metadata_csum,dir_index "$1" 8M
cat >"$1.count" <<'SH'
PATH="$PATH:/sbin:/usr/sbin"
img=${0%.count}
b=$(debugfs -R "bmap $1 0" "$img" 2>/dev/null)
[ "$b" -gt 0 ]
# The dx root starts with "." and ".." (12 + 12 bytes), then the 8-byte
# dx_root_info, then the countlimit pair: limit (le16) at offset 32, count
# (le16) at offset 34.
printf '\377\177' | dd of="$img" bs=1 seek=$((b * 1024 + 34)) conv=notrunc 2>/dev/null
SH
