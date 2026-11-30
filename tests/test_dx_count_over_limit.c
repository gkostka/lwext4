/* SPDX-License-Identifier: BSD-3-Clause */

/*
 * A dx node whose count is larger than its limit (issue #169).
 *
 * ext4_dir_dx_csum_verify() checked that the limit leaves room for the dx
 * tail, but not the count, and ext4_dir_dx_checksum() takes the length it
 * checksums from the count, so on a metadata_csum image the crc32c read
 * far past the block (heap-buffer-overflow with AddressSanitizer).
 *
 * lwext4 makes an htree directory /d, the image's dx root count is then set
 * to 0x7fff (see the .sh), and lookups in /d must not read outside the
 * block.  A failed dx root checksum is only reported (DBG_WARN) and the
 * lookup goes on through the leaves, so a name added before is still
 * found and a missing one is not; the test is that neither lookup reads
 * past the block, which AddressSanitizer checks.
 */

#include "test_util.h"

#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
	const char *img = test_image_arg(argc, argv);
	char path[300], cmd[600];
	ext4_file f;

	TEST_ASSERT_EQ(EOK, test_mount(img, false));
	TEST_ASSERT_EQ(EOK, ext4_dir_mk(TEST_MP "d"));
	/* Enough long names to turn /d into an htree with a dx root */
	for (int i = 0; i < 64; i++) {
		snprintf(path, sizeof(path), TEST_MP "d/%0200d", i);
		TEST_ASSERT_EQ(EOK, ext4_fopen(&f, path, "wb"));
		TEST_ASSERT_EQ(EOK, ext4_fclose(&f));
	}
	test_umount();

	snprintf(cmd, sizeof(cmd), "sh -e %s.count /d", img);
	TEST_ASSERT_EQ(0, system(cmd));

	TEST_ASSERT_EQ(EOK, test_mount(img, true));
	snprintf(path, sizeof(path), TEST_MP "d/%0200d", 7);
	if (ext4_fopen(&f, path, "rb") == EOK)
		TEST_ASSERT_EQ(EOK, ext4_fclose(&f));
	TEST_ASSERT(ext4_fopen(&f, TEST_MP "d/missing", "rb") != EOK);
	test_umount();
	return 0;
}
