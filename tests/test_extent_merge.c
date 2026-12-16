/* SPDX-License-Identifier: BSD-3-Clause */

/*
 * ext4_ext_insert_leaf() merges a new extent into the extent next to it
 * when they are logically and physically contiguous. It did not compare
 * their written state, so new data merged into a preallocated (unwritten)
 * extent and read back as zeros. And when it prepended, it moved the
 * extent's logical start but not its physical start, so every block of
 * the merged extent mapped one block too far, and it left the index key
 * above the leaf at the old start, which e2fsck reports.
 *
 * Each write below allocates a block physically next to an extent (see
 * test_extent_merge.sh):
 *   /a: append right after unwritten blocks 0-9;
 *   /p: write logical block 9, right before unwritten blocks 10-19;
 *   /t: write logical block 9, right before the first written extent of a
 *       file with an extent tree.
 * The files are compared with what they must hold after the writes and
 * after a remount; the check script runs e2fsck.
 */

#include "test_util.h"

#include <string.h>

#define BS 1024

static uint8_t expect[40 * BS], buf[40 * BS];

/* Read block by block: reads of unwritten blocks are single block reads. */
static void check_file(const char *name, uint32_t size)
{
	ext4_file f;
	size_t rcnt;

	TEST_ASSERT_EQ(EOK, ext4_fopen(&f, name, "rb"));
	TEST_ASSERT_EQ(size, ext4_fsize(&f));
	memset(buf, 0x5a, sizeof(buf));
	for (uint32_t off = 0; off < size; off += BS) {
		TEST_ASSERT_EQ(EOK, ext4_fread(&f, buf + off, BS, &rcnt));
		TEST_ASSERT_EQ(BS, rcnt);
	}
	TEST_ASSERT_EQ(EOK, ext4_fclose(&f));
	for (uint32_t i = 0; i < size; i++)
		if (buf[i] != expect[i]) {
			fprintf(stderr, "%s: block %u byte %u is 0x%02x, "
				"expected 0x%02x\n", name, i / BS, i % BS,
				buf[i], expect[i]);
			exit(1);
		}
}

static void write_block(const char *name, uint32_t blk, uint8_t c)
{
	ext4_file f;
	size_t wcnt;

	memset(buf, c, BS);
	TEST_ASSERT_EQ(EOK, ext4_fopen(&f, name, "r+"));
	TEST_ASSERT_EQ(EOK, ext4_fseek(&f, blk * BS, SEEK_SET));
	TEST_ASSERT_EQ(EOK, ext4_fwrite(&f, buf, BS, &wcnt));
	TEST_ASSERT_EQ(BS, wcnt);
	TEST_ASSERT_EQ(EOK, ext4_fclose(&f));
}

static void check_a(void)
{
	memset(expect, 0, 10 * BS);
	memset(expect + 10 * BS, 'A', BS);
	check_file(TEST_MP "a", 11 * BS);
}

static void check_p(void)
{
	memset(expect, 0, 20 * BS);
	memset(expect + 9 * BS, 'P', BS);
	check_file(TEST_MP "p", 20 * BS);
}

static void check_t(void)
{
	memset(expect, 0, 39 * BS);
	memset(expect + 9 * BS, 9, BS);
	for (int blk = 10; blk < 40; blk += 2)
		memset(expect + blk * BS, blk, BS);
	check_file(TEST_MP "t", 39 * BS);
}

int main(int argc, char **argv)
{
	const char *image = test_image_arg(argc, argv);

	TEST_ASSERT_EQ(EOK, test_mount(image, false));
	write_block(TEST_MP "a", 10, 'A');
	write_block(TEST_MP "p", 9, 'P');
	write_block(TEST_MP "t", 9, 9);
	check_a();
	check_p();
	check_t();
	test_umount();

	TEST_ASSERT_EQ(EOK, test_mount(image, false));
	check_a();
	check_p();
	check_t();
	test_umount();
	return 0;
}
