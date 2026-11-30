/* SPDX-License-Identifier: BSD-3-Clause */

/*
 * A last block group whose block count, computed from the superblock,
 * wraps (issue #172).
 *
 * ext4_fs_init_block_bitmap() took the last group's block count as
 * blocks_count - first_data_block - blocks_per_group * (groups - 1),
 * unchecked, and ext4_fs_mark_bitmap_end() then marked the bitmap from
 * there to its end: with a count of 0xffffffff (see the .sh) the memset()
 * wrote far past the block (heap-buffer-overflow with AddressSanitizer).
 *
 * Building group 1's block bitmap must fail with EIO.
 */

#include "test_util.h"

#include <ext4_fs.h>
#include <ext4_super.h>

#include <stddef.h>

int main(int argc, char **argv)
{
	const char *img = test_image_arg(argc, argv);
	struct ext4_sblock *sb;
	struct ext4_fs *fs;
	struct ext4_block_group_ref bg;

	TEST_ASSERT_EQ(EOK, test_mount(img, false));
	TEST_ASSERT_EQ(EOK, ext4_get_sblock(TEST_MP, &sb));
	fs = (struct ext4_fs *)((char *)sb - offsetof(struct ext4_fs, sb));
	TEST_ASSERT_EQ(2, ext4_block_group_cnt(sb));
	TEST_ASSERT_EQ(EIO, ext4_fs_get_block_group_ref(fs, 1, &bg));
	test_umount();
	return 0;
}
