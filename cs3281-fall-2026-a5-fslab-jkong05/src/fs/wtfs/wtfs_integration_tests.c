/*
 * This file is part of the Nautilus AeroKernel developed
 * by the Hobbes and V3VEE Projects with funding from the
 * United States National Science Foundation and the Department of Energy.
 *
 * The V3VEE Project is a joint project between Northwestern University
 * and the University of New Mexico.  The Hobbes Project is a collaboration
 * led by Sandia National Laboratories that includes several national
 * laboratories and universities. You can find out more at:
 * http://www.v3vee.org  and
 * http://xstack.sandia.gov/hobbes
 *
 * Copyright (c) 2024-2025, Natalie Hill, Jason Lu
 * Copyright (c) 2024-2025, The V3VEE Project  <http://www.v3vee.org>
 *                     The Hobbes Project <http://xstack.sandia.gov/hobbes>
 * All rights reserved.
 *
 * Authors: Natalie Hill <nataliehill2025@u.northwestern.edu>
 *          Jason Lu     <jasonlu2025@u.northwestern.edu>
 *
 * Modified 2026 for Vanderbilt CS 3281 by Mohammad Kavousi.
 *
 * This is free software.  You are permitted to use,
 * redistribute, and modify it as specified in the file "LICENSE.txt".
 */

#include "wtfs_integration_tests.h"

int wtfs_integration(char *buf, void *priv) {
  // CS 3281: this test changes its disk images in place, so a second run in the
  // same boot would fail even for correct code. Say so instead of running.
  static int already_run = 0;
  if (already_run) {
    nk_vc_printf("This test was already run in this boot and changed its disk images.\n");
    nk_vc_printf("Quit QEMU and ./run again before you repeat it.\n");
    return 0;
  }
  already_run = 1;


  // ===========================================================================
  /**
   * Setting up State and Memory
   */
  // ===========================================================================

  int test_failed = 0;
  nk_vc_printf("Running WTFS Integration Tests!\n");

  struct wtfs_state *s = NULL;
  if (get_state(&s)) {
    nk_vc_printf("Failed to get state\n");
    test_failed = 1;
    goto clean_up;
  }

  // Load a blank disk image
  wtfs_reattach(s, "blankint");

  uint8_t *inode_bitmap = (uint8_t *)malloc(BLOCK_SIZE);
  if (inode_bitmap == NULL) {
    ERROR("Error allocating memory for inode bitmap\n");
    test_failed = 1;
    goto clean_up;
  }
  uint8_t *data_block_bitmap = (uint8_t *)malloc(BLOCK_SIZE);
  if (data_block_bitmap == NULL) {
    ERROR("Error allocating memory for data block bitmap\n");
    test_failed = 1;
    goto clean_up;
  }

  uint8_t *bootblock = (uint8_t *)malloc(BLOCK_SIZE);
  if (bootblock == NULL) {
    ERROR("Error allocating memory for bootblock\n");
    test_failed = 1;
    goto clean_up;
  }

  struct inode *expected_inode = (struct inode *)malloc(sizeof(struct inode));
  if (expected_inode == NULL) {
    ERROR("Error allocating memory for expected inode\n");
    test_failed = 1;
    goto clean_up;
  }

  uint8_t *zero_block = (uint8_t *)malloc(BLOCK_SIZE);
  if (zero_block == NULL) {
    ERROR("Error allocating memory for zero block\n");
    test_failed = 1;
    goto clean_up;
  }

  struct dirent *expected_dirent =
      (struct dirent *)malloc(sizeof(struct dirent));
  if (expected_dirent == NULL) {
    ERROR("Error allocating memory for expected dirent\n");
    test_failed = 1;
    goto clean_up;
  }

  uint8_t *expected_data_block = (uint8_t *)malloc(BLOCK_SIZE);
  if (expected_data_block == NULL) {
    ERROR("Error allocating memory for expected data block\n");
    test_failed = 1;
    goto clean_up;
  }

  struct nk_fs_stat *st =
      (struct nk_fs_stat *)malloc(sizeof(struct nk_fs_stat));
  if (st == NULL) {
    ERROR("Error allocating memory for file stat\n");
    test_failed = 1;
    goto clean_up;
  }

  char *full_small_write_buffer = (char *)malloc(8 * BLOCK_SIZE);
  if (full_small_write_buffer == NULL) {
    ERROR("Error allocating memory for write buffer\n");
    test_failed = 1;
    goto clean_up;
  }

  char *write_buffer_large = (char *)malloc(BLOCK_SIZE);
  if (write_buffer_large == NULL) {
    ERROR("Error allocating memory for write buffer\n");
    test_failed = 1;
    goto clean_up;
  }

  char *doubly_indirect_write_buffer =
      (char *)malloc(NUM_BLOCKS_BEFORE_DOUBLY_INDIRECT * BLOCK_SIZE);
  if (doubly_indirect_write_buffer == NULL) {
    ERROR("Error allocating memory for doubly indirect write buffer\n");
    test_failed = 1;
    goto clean_up;
  }

  char *read_buffer = (char *)malloc(8 * BLOCK_SIZE);
  if (read_buffer == NULL) {
    ERROR("Error allocating memory for read buffer\n");
    test_failed = 1;
    goto clean_up;
  }

  char *read_buffer_small_plus_one = (char *)malloc(8 * BLOCK_SIZE + 1);
  if (read_buffer_small_plus_one == NULL) {
    ERROR("Error allocating memory for read buffer\n");
    test_failed = 1;
    goto clean_up;
  }

  uint16_t *expected_indirect_block = (uint16_t *)malloc(BLOCK_SIZE);
  if (expected_indirect_block == NULL) {
    ERROR("Error allocating memory for expected indirect block\n");
    test_failed = 1;
    goto clean_up;
  }

  char *read_buffer_full_indirects = (char *)malloc(1792 * BLOCK_SIZE);
  if (read_buffer_full_indirects == NULL) {
    ERROR("Error allocating memory for read buffer\n");
    test_failed = 1;
    goto clean_up;
  }

  char *read_buffer_second_indirect_in_doubly =
      (char *)malloc(256 * BLOCK_SIZE + 1);
  if (read_buffer_second_indirect_in_doubly == NULL) {
    ERROR("Error allocating memory for read buffer\n");
    test_failed = 1;
    goto clean_up;
  }

  char *write_buffer_all_data_block_used =
      (char *)malloc((1792 + 104) * BLOCK_SIZE);
  if (write_buffer_all_data_block_used == NULL) {
    ERROR("Error allocating memory for write buffer\n");
    test_failed = 1;
    goto clean_up;
  }

  // ===========================================================================
  /**
   * Test 1: Check that the file system is correct on initialization
   *
   * Checks the following:
   * Verify the bootblock magic number is correct
   * Superblock values are correct
   * Inode bitmap is zerored except for root inode
   * Data block bitmap is zeroed
   * Inode table is empty except for root inode in first block
   * Data blocks are empty
   *
   */
  // ===========================================================================

  // Check that the bootblock magic number is correct
  if (read_block(s, BOOTBLOCK_SECTOR, bootblock) == -1) {
    ERROR("Error reading bootblock\n");
    test_failed = 1;
    goto clean_up;
  }
  uint16_t magic_num = (bootblock[1] << 8) | bootblock[0];
  if (magic_num != BOOTBLOCK_MAGIC_NUM) {
    ERROR("Bootblock magic number is incorrect\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check that the superblock is correct
  struct wtfs_superblock *super = &s->super;

  int s_isize = super->s_isize == 256;
  int s_fsize = super->s_fsize == 4 + 256 + 4096;
  int s_flock = super->s_flock == 0;
  int s_ilock = super->s_ilock == 0;
  int s_fmod = super->s_fmod == 0;
  int s_ronly = super->s_ronly == 0;
  int s_time = super->s_time[0] == 0 && super->s_time[1] == 0;
  int s_block_size = super->s_block_size == BLOCK_SIZE;

  if (!s_isize || !s_fsize || !s_flock || !s_ilock || !s_fmod || !s_ronly ||
      !s_time || !s_block_size) {
    ERROR("Superblock values may be corrupted\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check that the inode bitmap is zeroed except for root inode
  if (read_block(s, INODE_BITMAP_SECTOR, inode_bitmap) == -1) {
    ERROR("Error reading inode bitmap\n");
    test_failed = 1;
    goto clean_up;
  }
  if (inode_bitmap[0] != 0x80) {
    ERROR("Root inode is not allocated\n");
    test_failed = 1;
    goto clean_up;
  }
  for (int i = 1; i < BLOCK_SIZE; i++) {
    if (inode_bitmap[i] != 0) {
      ERROR("Inode bitmap is not zeroed\n");
      test_failed = 1;
      goto clean_up;
    }
  }

  // Check that the data block bitmap is zeroed
  if (read_block(s, DATA_BLOCK_BITMAP_SECTOR, data_block_bitmap) == -1) {
    ERROR("Error reading data block bitmap\n");
    test_failed = 1;
    goto clean_up;
  }

  for (int i = 0; i < BLOCK_SIZE; i++) {
    if (data_block_bitmap[i] != 0) {
      ERROR("Data block bitmap is not zeroed\n");
      test_failed = 1;
      goto clean_up;
    }
  }

  // Check that the inode table is empty except for root inode
  expected_inode->i_mode = (IALLOC | IFDIR);
  expected_inode->i_uid = 0;
  expected_inode->i_gid = 0;
  expected_inode->i_size = 0;
  for (int i = 0; i < 8; i++) {
    expected_inode->i_addr[i] = 0;
  }
  expected_inode->i_atime[0] = 0;
  expected_inode->i_atime[1] = 0;
  expected_inode->i_mtime[0] = 0;
  expected_inode->i_mtime[1] = 0;

  if (check_inode(s, ROOT_INUMBER, expected_inode, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check rest of inodes in inode table
  for (int i = 2; i <= super->s_isize * 16; i++) {
    expected_inode->i_mode = 0;
    expected_inode->i_uid = 0;
    expected_inode->i_gid = 0;
    expected_inode->i_size = 0;
    for (int j = 0; j < 8; j++) {
      expected_inode->i_addr[j] = 0;
    }
    expected_inode->i_atime[0] = 0;
    expected_inode->i_atime[1] = 0;
    expected_inode->i_mtime[0] = 0;
    expected_inode->i_mtime[1] = 0;

    if (check_inode(s, i, expected_inode, 0) == -1) {
      test_failed = 1;
      goto clean_up;
    }
  }

  // Check that the data blocks are empty
  for (int i = DATABLOCK_START_SECTOR; i < super->s_fsize; i++) {
    memset(zero_block, 0, BLOCK_SIZE);

    if (check_data_block(s, i, zero_block, 0) == -1) {
      test_failed = 1;
      goto clean_up;
    }
  }

  nk_vc_printf("Test 1 survived\n");

  // ===========================================================================
  /**
   * Test 2: Try removing root directory and fail, then create a file in root
   * and write to it
   *
   * Checks the following:
   * Root directory cannot be removed
   * Inode bitmap is updated correctly
   * Data block bitmap is updated correctly
   * Inode is created correctly
   * Directory entry is present in the block of dirents for root /
   * Check that written data is correct in allocated data block
   * Check that the file size is updated correctly using stat_path
   * Check that file exists using exists
   */
  // ===========================================================================

  // Try removing root directory and fail
  if (wtfs_remove(s, "/") != -1) {
    ERROR("Root directory should not be removed\n");
    test_failed = 1;
    goto clean_up;
  }

  // Create a file in root
  if ((uint64_t)wtfs_create_file(s, "/root_file.txt") == -1) {
    ERROR("/root_file.txt failed to create\n");
    test_failed = 1;
    goto clean_up;
  }

  // Write to the file
  void *inum = wtfs_open(s, "/root_file.txt");
  char *test_text = "Hello, World!";
  int bytes_written = wtfs_write(s, inum, test_text, 0, 13);
  if (bytes_written != 13) {
    ERROR("Error writing to root file\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check that the inode bitmap is updated correctly
  if (read_block(s, INODE_BITMAP_SECTOR, inode_bitmap) == -1) {
    ERROR("Error reading inode bitmap\n");
    test_failed = 1;
    goto clean_up;
  }
  for (int i = 0; i < 2; i++) {
    if (check_bitmap_bit(inode_bitmap, INODE_BITMAP_SECTOR, i, 1) == -1) {
      test_failed = 1;
      goto clean_up;
    }
  }

  // Check that the data block bitmap is updated correctly
  if (read_block(s, DATA_BLOCK_BITMAP_SECTOR, data_block_bitmap) == -1) {
    ERROR("Error reading data block bitmap\n");
    test_failed = 1;
    goto clean_up;
  }
  for (int i = 0; i < 2; i++) {
    if (check_bitmap_bit(data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR, i, 1) ==
        -1) {
      test_failed = 1;
      goto clean_up;
    }
  }

  // Check that the Root Inode is updated correctly
  expected_inode->i_mode = (IALLOC | IFDIR);
  expected_inode->i_uid = 0;
  expected_inode->i_gid = 0;
  expected_inode->i_size = 16;
  expected_inode->i_addr[0] = 260;
  for (int i = 1; i < 8; i++) {
    expected_inode->i_addr[i] = 0;
  }
  expected_inode->i_atime[0] = 0;
  expected_inode->i_atime[1] = 0;
  expected_inode->i_mtime[0] = 0;
  expected_inode->i_mtime[1] = 0;

  if (check_inode(s, ROOT_INUMBER, expected_inode, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check that the file Inode is created correctly
  expected_inode->i_mode = IALLOC;
  expected_inode->i_uid = 0;
  expected_inode->i_gid = 0;
  expected_inode->i_size = 13;
  expected_inode->i_addr[0] = 261;
  for (int i = 1; i < 8; i++) {
    expected_inode->i_addr[i] = 0;
  }
  expected_inode->i_atime[0] = 0;
  expected_inode->i_atime[1] = 0;
  expected_inode->i_mtime[0] = 0;
  expected_inode->i_mtime[1] = 0;
  if (check_inode(s, 2, expected_inode, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check directory entry present in the block of dirents for root /
  expected_dirent->d_inumber = 2;
  strncpy(expected_dirent->d_name, "root_file.txt", 13);

  if (check_dirent_block(s, 260, 0, expected_dirent, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check that the data block is written to correctly
  memset(expected_data_block, 0, BLOCK_SIZE);
  strncpy((char *)expected_data_block, test_text, 13);
  if (check_data_block(s, 261, expected_data_block, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Use wtfs_read to check that the data is correct
  if (wtfs_read(s, inum, read_buffer, 0, 13) != 13) {
    ERROR("Error reading from root file\n");
    test_failed = 1;
    goto clean_up;
  }
  if (memcmp(read_buffer, test_text, 13) != 0) {
    ERROR("Data read from root file is incorrect\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check that the file size is updated correctly using stat_path
  if (wtfs_stat_path(s, "/root_file.txt", st) == -1) {
    ERROR("Error getting file size\n");
    test_failed = 1;
    goto clean_up;
  }
  if (st->st_size != 13) {
    ERROR("File size is incorrect\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check that the root file exists using exists
  if (!wtfs_exists(s, "/root_file.txt")) {
    ERROR("root_file.txt does not exist\n");
    test_failed = 1;
    goto clean_up;
  }

  nk_vc_printf("Test 2 survived\n");

  // ===========================================================================
  /**
   * Test 3: Create a directory in root with max name length
   *
   * Checks the following:
   * Directory creation is only allowed for names less than or equal to 14
   * characters Inode bitmap is updated correctly Data block bitmap is updated
   * correctly Inode is created correctly Check that data is correct in dirent
   * data block Use stat_path to check that directory size is 0 Use exists to
   * check that directory exists
   */
  // ===========================================================================
  if ((uint64_t)wtfs_create_dir(s, "/directory14char") != -1) {
    ERROR("Allowed directory name to be greater than 14 characters\n");
    test_failed = 1;
    goto clean_up;
  }

  if ((uint64_t)wtfs_create_dir(s, "/directory14cha") == -1) {
    ERROR("Error creating directory with max length name\n");
    test_failed = 1;
    goto clean_up;
  }

  //  Disallow creating directory with empty name
  if ((uint64_t)wtfs_create_dir(s, "/") != -1) {
    ERROR("Allowed creating root directory\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check that the inode bitmap is updated correctly
  if (read_block(s, INODE_BITMAP_SECTOR, inode_bitmap) == -1) {
    ERROR("Error reading inode bitmap\n");
    test_failed = 1;
    goto clean_up;
  }
  for (int i = 0; i < 3; i++) {
    if (check_bitmap_bit(inode_bitmap, INODE_BITMAP_SECTOR, i, 1) == -1) {
      test_failed = 1;
      goto clean_up;
    }
  }

  // Check that the data block bitmap is updated correctly
  if (read_block(s, DATA_BLOCK_BITMAP_SECTOR, data_block_bitmap) == -1) {
    ERROR("Error reading data block bitmap\n");
    test_failed = 1;
    goto clean_up;
  }
  for (int i = 0; i < 2; i++) {
    if (check_bitmap_bit(data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR, i, 1) ==
        -1) {
      test_failed = 1;
      goto clean_up;
    }
  }

  // Check that the directory Inode is created correctly
  expected_inode->i_mode = (IALLOC | IFDIR);
  expected_inode->i_uid = 0;
  expected_inode->i_gid = 0;
  expected_inode->i_size = 0;
  for (int i = 0; i < 8; i++) {
    expected_inode->i_addr[i] = 0;
  }
  expected_inode->i_atime[0] = 0;
  expected_inode->i_atime[1] = 0;
  expected_inode->i_mtime[0] = 0;
  expected_inode->i_mtime[1] = 0;

  if (check_inode(s, 3, expected_inode, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check the dirent block for the new dirent
  expected_dirent->d_inumber = 3;
  strncpy(expected_dirent->d_name, "directory14cha", 14);
  if (check_dirent_block(s, 260, 1, expected_dirent, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check that the directory size is 0 using stat_path
  if (wtfs_stat_path(s, "/directory14cha", st) == -1) {
    ERROR("Error getting directory size\n");
    test_failed = 1;
    goto clean_up;
  }
  if (st->st_size != 0) {
    ERROR("Directory size is incorrect\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check that the directory exists using exists
  if (!wtfs_exists(s, "/directory14cha")) {
    ERROR("Directory does not exist\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check that the directory with > 14 characters does not exist
  if (wtfs_exists(s, "/directory14char")) {
    ERROR("Directory with > 14 characters exists\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check that completely random directory does not exist
  if (wtfs_exists(s, "/random")) {
    ERROR("Random directory exists\n");
    test_failed = 1;
    goto clean_up;
  }

  nk_vc_printf("Test 3 survived\n");

  // ===========================================================================
  /**
   * Test 4: Create a nested directory in the non-root directory and create a
   * file in the nested directory and write 8 full blocks to it (Small Mode Max)
   *
   * Checks the following:
   * Inode bitmap is updated correctly
   * Data block bitmap is updated correctly
   * Inode is created correctly
   * Check that written data is correct in allocated data block
   * Check that the dirents are all correct
   * Check that the file size is updated correctly using stat_path
   * Check that file exists using exists
   */
  // ===========================================================================

  // Create a directory in the non-root directory
  if ((uint64_t)wtfs_create_dir(s, "/directory14cha/nested_dir") == -1) {
    ERROR("Error creating file in non-root directory\n");
    test_failed = 1;
    goto clean_up;
  }

  // Create a file in the nested directory
  if ((uint64_t)wtfs_create_file(
          s, "/directory14cha/nested_dir/nestedfile.txt") == -1) {
    ERROR("Error creating file in nested directory\n");
    test_failed = 1;
    goto clean_up;
  }

  // Write to the file 8 full blocks (Max of small mode)
  inum = wtfs_open(s, "/directory14cha/nested_dir/nestedfile.txt");
  memset(full_small_write_buffer, 17,
         8 * BLOCK_SIZE); // 17 chosen as arbitrary byte value
  bytes_written =
      wtfs_write(s, inum, full_small_write_buffer, 0, 8 * BLOCK_SIZE);
  if (bytes_written != 8 * BLOCK_SIZE) {
    ERROR("Error writing to nested file\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check that the inode bitmap is updated correctly
  if (read_block(s, INODE_BITMAP_SECTOR, inode_bitmap) == -1) {
    ERROR("Error reading inode bitmap\n");
    test_failed = 1;
    goto clean_up;
  }
  for (int i = 0; i < 5; i++) {
    if (check_bitmap_bit(inode_bitmap, INODE_BITMAP_SECTOR, i, 1) == -1) {
      test_failed = 1;
      goto clean_up;
    }
  }

  // Check that the data block bitmap is updated correctly
  if (read_block(s, DATA_BLOCK_BITMAP_SECTOR, data_block_bitmap) == -1) {
    ERROR("Error reading data block bitmap\n");
    test_failed = 1;
    goto clean_up;
  }
  for (int i = 0; i < 12; i++) {
    if (check_bitmap_bit(data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR, i, 1) ==
        -1) {
      test_failed = 1;
      goto clean_up;
    }
  }

  // Check that the nested file Inode is created correctly
  expected_inode->i_mode = IALLOC;
  expected_inode->i_uid = 0;
  expected_inode->i_gid = 0;
  expected_inode->i_size = 4096;
  for (int i = 0; i < 8; i++) {
    expected_inode->i_addr[i] = 264 + i;
  }
  expected_inode->i_atime[0] = 0;
  expected_inode->i_atime[1] = 0;
  expected_inode->i_mtime[0] = 0;
  expected_inode->i_mtime[1] = 0;

  if (check_inode(s, 5, expected_inode, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check that the data blocks are written to correctly
  for (int i = 264; i < 264 + 8; i++) {
    memset(expected_data_block, 17, BLOCK_SIZE);
    if (check_data_block(s, i, expected_data_block, 0) == -1) {
      test_failed = 1;
      goto clean_up;
    }
  }

  // Use the wtfs_read to check that the data is correct
  int bytes_read = wtfs_read(s, inum, read_buffer, 0, 8 * BLOCK_SIZE);
  if (bytes_read != 8 * BLOCK_SIZE) {
    ERROR("Error reading from nested file\n");
    test_failed = 1;
    goto clean_up;
  }
  if (memcmp(read_buffer, full_small_write_buffer, 8 * BLOCK_SIZE) != 0) {
    ERROR("Read data does not match written data\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check the dirents are all correct
  expected_dirent->d_inumber = 4;
  strncpy(expected_dirent->d_name, "nested_dir", 10);
  for (int i = 10; i < MAX_DIR_NAME_LENGTH; i++) { // Zero out rest of the name
    expected_dirent->d_name[i] = 0;
  }
  if (check_dirent_block(s, 262, 0, expected_dirent, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }
  expected_dirent->d_inumber = 5;
  strncpy(expected_dirent->d_name, "nestedfile.txt", 14);
  if (check_dirent_block(s, 263, 0, expected_dirent, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check that the file size is updated correctly using stat_path
  if (wtfs_stat_path(s, "/directory14cha/nested_dir/nestedfile.txt", st) ==
      -1) {
    ERROR("Error getting nested file size\n");
    test_failed = 1;
    goto clean_up;
  }
  if (st->st_size != 4096) {
    ERROR("Nested file size is incorrect\n");
    test_failed = 1;
    goto clean_up;
  }
  if (wtfs_stat_path(s, "/directory14cha/nested_dir", st) == -1) {
    ERROR("Error getting nested directory size\n");
    test_failed = 1;
    goto clean_up;
  }
  if (st->st_size != 16) {
    ERROR("Nested directory size is incorrect\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check that the nested file exists using exists
  if (!wtfs_exists(s, "/directory14cha/nested_dir/nestedfile.txt")) {
    ERROR("Nested file does not exist\n");
    test_failed = 1;
    goto clean_up;
  }

  if (!wtfs_exists(s, "/directory14cha/nested_dir")) {
    ERROR("Nested directory does not exist\n");
    test_failed = 1;
    goto clean_up;
  }

  nk_vc_printf("Test 4 survived\n");

  // ===========================================================================
  /**
   * Test 5: Write to the nested file to force it into Large Mode
   *
   * Checks the following:
   * Inode bitmap is untouched
   * Data block bitmap is updated correctly
   * Inode is updated correctly
   * Check that written data is correct in allocated data block
   * Check that the indirect block is allocated and written to correctly
   * Check that the file size is updated correctly using stat_path
   * Check that file exists using exists
   */
  // ===========================================================================

  // Write an extra byte to the nested file to force it into Large Mode
  inum = wtfs_open(s, "/directory14cha/nested_dir/nestedfile.txt");

  memset(write_buffer_large, 18,
         BLOCK_SIZE); // 18 chosen as arbitrary byte value
  bytes_written = wtfs_write(s, inum, write_buffer_large, 4096, 1);
  if (bytes_written != 1) {
    ERROR("Error writing to nested file\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check that the inode bitmap is updated correctly
  if (read_block(s, INODE_BITMAP_SECTOR, inode_bitmap) == -1) {
    ERROR("Error reading inode bitmap\n");
    test_failed = 1;
    goto clean_up;
  }
  for (int i = 0; i < 5; i++) {
    if (check_bitmap_bit(inode_bitmap, INODE_BITMAP_SECTOR, i, 1) == -1) {
      test_failed = 1;
      goto clean_up;
    }
  }
  if (check_bitmap_bit(inode_bitmap, INODE_BITMAP_SECTOR, 5, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check that the data block bitmap is updated correctly
  if (read_block(s, DATA_BLOCK_BITMAP_SECTOR, data_block_bitmap) == -1) {
    ERROR("Error reading data block bitmap\n");
    test_failed = 1;
    goto clean_up;
  }
  for (int i = 0; i < 14; i++) {
    if (check_bitmap_bit(data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR, i, 1) ==
        -1) {
      test_failed = 1;
      goto clean_up;
    }
  }
  if (check_bitmap_bit(data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR, 15, 0) ==
      -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check that the nested file Inode is updated correctly
  expected_inode->i_mode = (IALLOC | ILARG);
  expected_inode->i_uid = 0;
  expected_inode->i_gid = 0;
  expected_inode->i_size = 4097;
  expected_inode->i_addr[0] = 273;
  for (int i = 1; i < 8; i++) {
    expected_inode->i_addr[i] = 0;
  }
  expected_inode->i_atime[0] = 0;
  expected_inode->i_atime[1] = 0;
  expected_inode->i_mtime[0] = 0;
  expected_inode->i_mtime[1] = 0;

  if (check_inode(s, 5, expected_inode, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check that the data blocks are still written to correctly
  for (int i = 264; i < 264 + 8; i++) {
    memset(expected_data_block, 17, BLOCK_SIZE);
    if (check_data_block(s, i, expected_data_block, 0) == -1) {
      test_failed = 1;
      goto clean_up;
    }
  }
  memset(expected_data_block, 18, 1);
  memset(expected_data_block + 1, 0, BLOCK_SIZE - 1);
  if (check_data_block(s, 272, expected_data_block, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check that the indirect block is allocated and written to correctly
  memset(expected_indirect_block, 0, BLOCK_SIZE);
  for (int i = 264; i <= 264 + 8; i++) {
    expected_indirect_block[i - 264] = i;
  }
  if (check_indirect_block(s, 273, expected_indirect_block, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Use wtfs_read to check that the data is correct
  bytes_read = wtfs_read(s, inum, read_buffer_small_plus_one, 0, 4097);
  if (bytes_read != 4097) {
    ERROR("Error reading from nested file\n");
    test_failed = 1;
    goto clean_up;
  }
  if (memcmp(read_buffer_small_plus_one, full_small_write_buffer,
             8 * BLOCK_SIZE) != 0) {
    ERROR("Read data does not match written data for first 8 full blocks\n");
    test_failed = 1;
    goto clean_up;
  }
  if (memcmp(read_buffer_small_plus_one + 8 * BLOCK_SIZE, write_buffer_large,
             1) != 0) {
    ERROR("Read data does not match written data for 1 byte that forced large "
          "mode\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check that the file size is updated correctly using stat_path
  if (wtfs_stat_path(s, "/directory14cha/nested_dir/nestedfile.txt", st) ==
      -1) {
    ERROR("Error getting nested file size\n");
    test_failed = 1;
    goto clean_up;
  }
  if (st->st_size != 4097) {
    ERROR("Nested file size is incorrect\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check that the nested file exists using exists
  if (!wtfs_exists(s, "/directory14cha/nested_dir/nestedfile.txt")) {
    ERROR("Nested file does not exist\n");
    test_failed = 1;
    goto clean_up;
  }

  nk_vc_printf("Test 5 survived\n");

  // ===========================================================================
  /**
   * Test 6: Write enough just before forcing to doubly indirect block usage in
   * Large Mode, then write 1 byte to force doubly indirect block usage
   *
   * Checks the following:
   * Inode bitmap is untouched
   * Data block bitmap is updated correctly
   * Inode is updated correctly before doubly indirect block usage
   * Check that written data is correct in allocated data blocks
   * Check that the indirect blocks are allocated and written to correctly
   * Check that the file size is updated correctly using stat_path
   * Check that the Inode is updated correctly after doubly indirect block usage
   * Check that the doubly indirect block is allocated and written to correctly
   * Check that the written data is correct in allocated data blocks
   * Check that the single indirect blocks are allocated and written to
   * correctly Check that the file size is updated correctly using stat_path
   * Check that file exists using exists
   */
  // ===========================================================================

  // Write enough to force doubly indirect block usage in Large Mode
  inum = wtfs_open(s, "/directory14cha/nested_dir/nestedfile.txt");

  memset(doubly_indirect_write_buffer, 37,
         NUM_BLOCKS_BEFORE_DOUBLY_INDIRECT *
             BLOCK_SIZE); // 37 chosen as arbitrary byte value
  bytes_written = wtfs_write(s, inum, doubly_indirect_write_buffer, 4096 + 1,
                             NUM_BLOCKS_BEFORE_DOUBLY_INDIRECT * BLOCK_SIZE -
                                 1); // Fill up all 7 indirect blocks

  if (bytes_written != 1784 * BLOCK_SIZE - 1) {
    ERROR("Error writing to nested file\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check that the inode bitmap is updated correctly
  if (read_block(s, INODE_BITMAP_SECTOR, inode_bitmap) == -1) {
    ERROR("Error reading inode bitmap\n");
    test_failed = 1;
    goto clean_up;
  }
  for (int i = 0; i < 5; i++) {
    if (check_bitmap_bit(inode_bitmap, INODE_BITMAP_SECTOR, i, 1) == -1) {
      test_failed = 1;
      goto clean_up;
    }
  }
  if (check_bitmap_bit(inode_bitmap, INODE_BITMAP_SECTOR, 5, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }
  // Check that the data block bitmap is updated correctly
  if (read_block(s, DATA_BLOCK_BITMAP_SECTOR, data_block_bitmap) == -1) {
    ERROR("Error reading data block bitmap\n");
    test_failed = 1;
    goto clean_up;
  }
  for (int i = 0; i < 1803; i++) {
    if (check_bitmap_bit(data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR, i, 1) ==
        -1) {
      test_failed = 1;
      goto clean_up;
    }
  }
  if (check_bitmap_bit(data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR, 1803, 0) ==
      -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check that the nested file Inode is updated correctly before doubly
  // indirect block usage
  expected_inode->i_mode = (IALLOC | ILARG);
  expected_inode->i_uid = 0;
  expected_inode->i_gid = 0;
  expected_inode->i_size = 1792 * BLOCK_SIZE;
  expected_inode->i_addr[0] = 273; // Remember small mode already fills 8 full
                                   // blocks, and we also fill 1 more
  expected_inode->i_addr[1] =
      273 + 247 + 1 +
      1; // Key to note is, data block is written first before indirect block is
         // created,
         //  so it always comes after a data block belonging to itself
  expected_inode->i_addr[2] =
      522 + 255 + 1 +
      1; // 522 is prev indirect block, 255 is 255 more blocks,
         // 1 is the data block before indirect blocks get allocated,
         // and 1 more for the block number of the indirect block
  expected_inode->i_addr[3] = 779 + 255 + 1 + 1;
  expected_inode->i_addr[4] = 1036 + 255 + 1 + 1;
  expected_inode->i_addr[5] = 1293 + 255 + 1 + 1;
  expected_inode->i_addr[6] = 1550 + 255 + 1 + 1;
  expected_inode->i_addr[7] = 0; // Doubly indirect block not in use yet

  expected_inode->i_atime[0] = 0;
  expected_inode->i_atime[1] = 0;
  expected_inode->i_mtime[0] = 0;
  expected_inode->i_mtime[1] = 0;

  if (check_inode(s, 5, expected_inode, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check that the data blocks and indirect blocks are written to correctly
  // Check that the partial block is filled
  memset(expected_data_block, 18, 1);
  memset(expected_data_block + 1, 37, BLOCK_SIZE - 1);
  if (check_data_block(s, 272, expected_data_block, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  for (int i = 274; i < 2063; i++) {
    // Check rest of the blocks that are not indirect blocks
    if (i != 522 && i != 779 && i != 1036 && i != 1293 && i != 1550 &&
        i != 1807) {
      memset(expected_data_block, 37, BLOCK_SIZE);
      if (check_data_block(s, i, expected_data_block, 0) == -1) {
        test_failed = 1;
        goto clean_up;
      }
    } else { // Check the blocks that are indirect blocks
      memset(expected_indirect_block, 0, BLOCK_SIZE);
      expected_indirect_block[0] = i - 1;
      for (int j = 1; j < 256; j++) {
        expected_indirect_block[j] = i + j;
      }
      if (check_indirect_block(s, i, expected_indirect_block, 0) == -1) {
        test_failed = 1;
        goto clean_up;
      }
    }
  }

  // Use wtfs_read to check that the data is correct
  bytes_read =
      wtfs_read(s, inum, read_buffer_full_indirects, 0, 1792 * BLOCK_SIZE);
  if (bytes_read != 1792 * BLOCK_SIZE) {
    ERROR(
        "Error reading from nested file right before doubly indirect usage\n");
    test_failed = 1;
    goto clean_up;
  }
  if (memcmp(read_buffer_full_indirects, full_small_write_buffer,
             8 * BLOCK_SIZE) != 0) {
    ERROR("Read data does not match written data for first 8 blocks\n");
    test_failed = 1;
    goto clean_up;
  }
  if (memcmp(read_buffer_full_indirects + 8 * BLOCK_SIZE, write_buffer_large,
             1) != 0) {
    ERROR("Read data does not match written data for 1 byte after 8 blocks\n");
    test_failed = 1;
    goto clean_up;
  }
  if (memcmp(read_buffer_full_indirects + 8 * BLOCK_SIZE + 1,
             doubly_indirect_write_buffer, 1784 * BLOCK_SIZE - 1) != 0) {
    ERROR("Read data does not match written data for the rest of the blocks\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check that the file size is updated correctly using stat_path
  if (wtfs_stat_path(s, "/directory14cha/nested_dir/nestedfile.txt", st) ==
      -1) {
    ERROR("Error getting nested file size\n");
    test_failed = 1;
    goto clean_up;
  }
  if (st->st_size != 1792 * BLOCK_SIZE) {
    ERROR("Nested file size is incorrect\n");
    test_failed = 1;
    goto clean_up;
  }

  // Write 1 byte to force doubly indirect block usage
  memset(doubly_indirect_write_buffer, 53,
         1); // 53 chosen as arbitrary byte value
  bytes_written =
      wtfs_write(s, inum, doubly_indirect_write_buffer, 1792 * BLOCK_SIZE, 1);
  if (bytes_written != 1) {
    ERROR("Error writing to nested file\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check that the inode bitmap is updated correctly
  if (read_block(s, INODE_BITMAP_SECTOR, inode_bitmap) == -1) {
    ERROR("Error reading inode bitmap\n");
    test_failed = 1;
    goto clean_up;
  }
  for (int i = 0; i < 5; i++) {
    if (check_bitmap_bit(inode_bitmap, INODE_BITMAP_SECTOR, i, 1) == -1) {
      test_failed = 1;
      goto clean_up;
    }
  }
  if (check_bitmap_bit(inode_bitmap, INODE_BITMAP_SECTOR, 5, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check that the data block bitmap is updated correctly
  if (read_block(s, DATA_BLOCK_BITMAP_SECTOR, data_block_bitmap) == -1) {
    ERROR("Error reading data block bitmap\n");
    test_failed = 1;
    goto clean_up;
  }
  for (int i = 0; i < 1806; i++) {
    if (check_bitmap_bit(data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR, i, 1) ==
        -1) {
      test_failed = 1;
      goto clean_up;
    }
  }
  if (check_bitmap_bit(data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR, 1806, 0) ==
      -1) {
    test_failed = 1;
    goto clean_up;
  }

  /*
   ===========================================================================
   NOTE: Relaxing integration test for doubly indirect block allocation ordering
   ===========================================================================
  */

  // Possibility Set 1: Doubly allocated after singly indirect
  int expected_doubly_indirect_position_set_1 = 1807 + 255 + 1 + 1 + 1;
  int expected_singly_indirect_position_set_1 = 1807 + 255 + 1 + 1;

  // Possibility Set 2: Doubly allocated before singly indirect
  int expected_doubly_indirect_position_set_2 = 1807 + 255 + 1 + 1;
  int expected_singly_indirect_position_set_2 = 1807 + 255 + 1 + 1 + 1;

  int set = 1; // Set to 1 to check first set of possibilities

  // Check that the nested file Inode is updated correctly after doubly indirect
  // block usage
  expected_inode->i_mode = (IALLOC | ILARG);
  expected_inode->i_uid = 0;
  expected_inode->i_gid = 0;
  expected_inode->i_size = 1792 * BLOCK_SIZE + 1;
  expected_inode->i_addr[0] = 273;
  expected_inode->i_addr[1] = 273 + 247 + 1 + 1;
  expected_inode->i_addr[2] = 522 + 255 + 1 + 1;
  expected_inode->i_addr[3] = 779 + 255 + 1 + 1;
  expected_inode->i_addr[4] = 1036 + 255 + 1 + 1;
  expected_inode->i_addr[5] = 1293 + 255 + 1 + 1;
  expected_inode->i_addr[6] = 1550 + 255 + 1 + 1;
  expected_inode->i_addr[7] =
      expected_doubly_indirect_position_set_1; // Doubly indirect block now in
                                               // use (2065) 1807 is prev
                                               // indirect block, 255 is 255
                                               // more blocks, 1 is the data
                                               // block before indirect 1 is the
                                               // indirect block before doubly
                                               // indirect block 1 more for the
                                               // doubly indirect block itself
  expected_inode->i_atime[0] = 0;
  expected_inode->i_atime[1] = 0;
  expected_inode->i_mtime[0] = 0;
  expected_inode->i_mtime[1] = 0;

  if (check_inode(s, 5, expected_inode, 0) == -1) {
    // Check second set of possibilities
    set = 2;
    expected_inode->i_addr[7] =
        expected_doubly_indirect_position_set_2; // Doubly indirect block now in
                                                 // use (2064) 1807 is prev
                                                 // indirect block, 255 is 255
                                                 // more blocks, 1 is the
                                                 // additional data block 1 more
                                                 // for the doubly indirect
                                                 // block itself

    if (check_inode(s, 5, expected_inode, 0) == -1) {
      test_failed = 1;
      goto clean_up;
    }
  }

  // Check that the data blocks and indirect blocks are written to correctly
  // Check that the partial block is filled
  memset(expected_data_block, 18, 1);
  memset(expected_data_block + 1, 37, BLOCK_SIZE - 1);
  if (check_data_block(s, 272, expected_data_block, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  for (int i = 274; i < 2063; i++) {
    // Check rest of the blocks that are not indirect blocks
    if (i != 522 && i != 779 && i != 1036 && i != 1293 && i != 1550 &&
        i != 1807) {
      memset(expected_data_block, 37, BLOCK_SIZE);
      if (check_data_block(s, i, expected_data_block, 0) == -1) {
        test_failed = 1;
        goto clean_up;
      }
    } else { // Check the blocks that are indirect blocks
      memset(expected_indirect_block, 0, BLOCK_SIZE);
      expected_indirect_block[0] = i - 1;
      for (int j = 1; j < 256; j++) {
        expected_indirect_block[j] = i + j;
      }
      if (check_indirect_block(s, i, expected_indirect_block, 0) == -1) {
        test_failed = 1;
        goto clean_up;
      }
    }
  }

  // Check the partial block with a singular byte is written correctly
  memset(expected_data_block, 53, 1);
  memset(expected_data_block + 1, 0, BLOCK_SIZE - 1);
  if (check_data_block(s, 2063, expected_data_block, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  /*
  ===========================================================================
  NOTE: Relaxing integration test for doubly indirect block usage
  ===========================================================================
 */

  if (set == 1) {
    // Check the indirect block before the doubly indirect block is written
    // correctly
    memset(expected_indirect_block, 0, BLOCK_SIZE);
    expected_indirect_block[0] = 2063;
    if (check_indirect_block(s, 2064, expected_indirect_block, 0) == -1) {
      test_failed = 1;
      goto clean_up;
    }

    // Check the doubly indirect block is written correctly
    expected_indirect_block[0] = 2064;
    if (check_indirect_block(s, 2065, expected_indirect_block, 0) == -1) {
      test_failed = 1;
      goto clean_up;
    }
  } else if (set == 2) {
    // Check the indirect block after the doubly indirect block is written
    // correctly
    memset(expected_indirect_block, 0, BLOCK_SIZE);
    expected_indirect_block[0] = 2063;
    if (check_indirect_block(s, 2065, expected_indirect_block, 0) == -1) {
      test_failed = 1;
      goto clean_up;
    }

    // Check the doubly indirect block is written correctly
    expected_indirect_block[0] = 2065;
    if (check_indirect_block(s, 2064, expected_indirect_block, 0) == -1) {
      test_failed = 1;
      goto clean_up;
    }
  }

  // Use wtfs_read to check that the data is correct
  bytes_read =
      wtfs_read(s, inum, read_buffer_full_indirects, 0, 1792 * BLOCK_SIZE);
  if (bytes_read != 1792 * BLOCK_SIZE) {
    ERROR(
        "Error reading from nested file right before doubly indirect usage\n");
    test_failed = 1;
    goto clean_up;
  }
  if (memcmp(read_buffer_full_indirects, full_small_write_buffer,
             8 * BLOCK_SIZE) != 0) {
    ERROR("Read data does not match written data for first 8 blocks\n");
    test_failed = 1;
    goto clean_up;
  }
  if (memcmp(read_buffer_full_indirects + 8 * BLOCK_SIZE, write_buffer_large,
             1) != 0) {
    ERROR("Read data does not match written data for 1 byte after 8 blocks\n");
    test_failed = 1;
    goto clean_up;
  }
  memset(doubly_indirect_write_buffer, 37,
         NUM_BLOCKS_BEFORE_DOUBLY_INDIRECT *
             BLOCK_SIZE); // 37 chosen as arbitrary byte value
  if (memcmp(read_buffer_full_indirects + 8 * BLOCK_SIZE + 1,
             doubly_indirect_write_buffer, 1784 * BLOCK_SIZE - 1) != 0) {
    ERROR("Read data does not match written data for the rest of the blocks\n");
    test_failed = 1;
    goto clean_up;
  }

  // Read the 1 byte that was written to force doubly indirect block usage
  memset(read_buffer, 0, 8 * BLOCK_SIZE);
  bytes_read = wtfs_read(s, inum, read_buffer, 1792 * BLOCK_SIZE, 1);
  if (bytes_read != 1) {
    ERROR(
        "Error reading 1 byte from nested file after doubly indirect usage\n");
    test_failed = 1;
    goto clean_up;
  }
  memset(doubly_indirect_write_buffer, 53,
         1); // 53 chosen as arbitrary byte value
  if (memcmp(read_buffer, doubly_indirect_write_buffer, 1) != 0) {
    ERROR("Read data does not match written data for 1 byte after doubly "
          "indirect usage\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check that the file size is updated correctly using stat_path
  if (wtfs_stat_path(s, "/directory14cha/nested_dir/nestedfile.txt", st) ==
      -1) {
    ERROR("Error getting nested file size\n");
    test_failed = 1;
    goto clean_up;
  }
  if (st->st_size != 1792 * BLOCK_SIZE + 1) {
    ERROR("Nested file size is incorrect\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check that the nested file exists using exists
  if (!wtfs_exists(s, "/directory14cha/nested_dir/nestedfile.txt")) {
    ERROR("Nested file does not exist\n");
    test_failed = 1;
    goto clean_up;
  }

  nk_vc_printf("Test 6 survived\n");

  // ===========================================================================
  /**
   * Test 7: Write enough to force use of second indirect block in doubly
   * indirect block
   *
   * Checks the following:
   * Inode bitmap is untouched
   * Data block bitmap is updated correctly
   * Inode is updated correctly
   * Check that written data is correct in allocated data blocks
   * Check that the indirect blocks are allocated and written to correctly
   * Check that the doubly indirect block is correct
   * Check that the file size is updated correctly using stat_path
   * Check that file exists using exists
   */
  // ===========================================================================

  // Write enough to force use of second indirect block in doubly indirect block
  inum = wtfs_open(s, "/directory14cha/nested_dir/nestedfile.txt");

  memset(doubly_indirect_write_buffer, 71,
         NUM_BLOCKS_BEFORE_DOUBLY_INDIRECT *
             BLOCK_SIZE); // 71 chosen as arbitrary byte value

  bytes_written = wtfs_write(s, inum, doubly_indirect_write_buffer,
                             1792 * BLOCK_SIZE + 1, 256 * BLOCK_SIZE);

  if (bytes_written != 256 * BLOCK_SIZE) {
    ERROR("Error writing to nested file\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check that the inode bitmap is updated correctly
  if (read_block(s, INODE_BITMAP_SECTOR, inode_bitmap) == -1) {
    ERROR("Error reading inode bitmap\n");
    test_failed = 1;
    goto clean_up;
  }
  for (int i = 0; i < 5; i++) {
    if (check_bitmap_bit(inode_bitmap, INODE_BITMAP_SECTOR, i, 1) == -1) {
      test_failed = 1;
      goto clean_up;
    }
  }
  if (check_bitmap_bit(inode_bitmap, INODE_BITMAP_SECTOR, 5, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check that the data block bitmap is updated correctly
  if (read_block(s, DATA_BLOCK_BITMAP_SECTOR, data_block_bitmap) == -1) {
    ERROR("Error reading data block bitmap\n");
    test_failed = 1;
    goto clean_up;
  }
  for (int i = 0; i < 2063; i++) {
    if (check_bitmap_bit(data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR, i, 1) ==
        -1) {
      test_failed = 1;
      goto clean_up;
    }
  }
  if (check_bitmap_bit(data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR, 2063, 0) ==
      -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check that the nested file Inode is updated correctly
  expected_inode->i_mode = (IALLOC | ILARG);
  expected_inode->i_uid = 0;
  expected_inode->i_gid = 0;
  expected_inode->i_size = 1792 * BLOCK_SIZE + 1 + 256 * BLOCK_SIZE;
  expected_inode->i_addr[0] = 273;
  expected_inode->i_addr[1] = 273 + 247 + 1 + 1;
  expected_inode->i_addr[2] = 522 + 255 + 1 + 1;
  expected_inode->i_addr[3] = 779 + 255 + 1 + 1;
  expected_inode->i_addr[4] = 1036 + 255 + 1 + 1;
  expected_inode->i_addr[5] = 1293 + 255 + 1 + 1;
  expected_inode->i_addr[6] = 1550 + 255 + 1 + 1;

  // ===========================================================================
  // NOTE: Relaxing integration test for doubly indirect block allocation
  // ordering
  // ===========================================================================
  if (set == 1) {
    expected_inode->i_addr[7] =
        1807 + 255 + 1 + 1 + 1; // Doubly indirect block now in use (2065)
  } else if (set == 2) {
    expected_inode->i_addr[7] =
        1807 + 255 + 1 + 1; // Doubly indirect block now in use (2064)
  }

  expected_inode->i_atime[0] = 0;
  expected_inode->i_atime[1] = 0;
  expected_inode->i_mtime[0] = 0;
  expected_inode->i_mtime[1] = 0;

  if (check_inode(s, 5, expected_inode, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check that the data blocks and indirect blocks are written to correctly
  // Check that the first partial block is filled
  memset(expected_data_block, 53, 1);
  memset(expected_data_block + 1, 71, BLOCK_SIZE - 1);
  if (check_data_block(s, 2063, expected_data_block, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }
  // Check the rest of the blocks
  for (int i = 2064; i < 2323; i++) {
    // Check rest of the blocks that are not indirect blocks
    if (i != 2064 && i != 2065 && i != 2321 && i != 2322) {
      memset(expected_data_block, 71, BLOCK_SIZE);
      if (check_data_block(s, i, expected_data_block, 0) == -1) {
        test_failed = 1;
        goto clean_up;
      }
    } else { // Check the blocks that are indirect blocks or doubly indirect
             // blocks
      if (i == 2065 && set == 1) { // The doubly indirect block
        memset(expected_indirect_block, 0, BLOCK_SIZE);
        expected_indirect_block[0] = 2064;
        expected_indirect_block[1] = 2322;
        if (check_indirect_block(s, i, expected_indirect_block, 0) == -1) {
          test_failed = 1;
          goto clean_up;
        }
      } else if (i == 2065 &&
                 set == 2) { // The singly indirect block with 256 Data Blocks
        memset(expected_indirect_block, 0, BLOCK_SIZE);
        expected_indirect_block[0] = 2063;
        for (int j = 1; j < 256; j++) {
          expected_indirect_block[j] = i + j;
        }
        if (check_indirect_block(s, i, expected_indirect_block, 0) == -1) {
          test_failed = 1;
          goto clean_up;
        }

      } else if (i == 2322) { // indirect block with one data block
        memset(expected_indirect_block, 0, BLOCK_SIZE);
        expected_indirect_block[0] = 2321;
        if (check_indirect_block(s, i, expected_indirect_block, 0) == -1) {
          test_failed = 1;
          goto clean_up;
        }
      } else if (i == 2064 && set == 1) { // indirect block with 256 data blocks
        memset(expected_indirect_block, 0, BLOCK_SIZE);
        expected_indirect_block[0] = 2063;
        for (int j = 1; j < 256; j++) {
          expected_indirect_block[j] =
              i + j +
              1; // Need an extra 1 because of the doubly after the singly
        }
        if (check_indirect_block(s, i, expected_indirect_block, 0) == -1) {
          test_failed = 1;
          goto clean_up;
        }
      } else if (i == 2064 && set == 2) { // The doubly indirect block
        memset(expected_indirect_block, 0, BLOCK_SIZE);
        expected_indirect_block[0] = 2065;
        expected_indirect_block[1] = 2322;
        if (check_indirect_block(s, i, expected_indirect_block, 0) == -1) {
          test_failed = 1;
          goto clean_up;
        }

      } else if (i == 2321) { // partial data block (1 byte)
        memset(expected_data_block, 0, BLOCK_SIZE);
        expected_data_block[0] = 71;
        if (check_data_block(s, i, expected_data_block, 0) == -1) {
          test_failed = 1;
          goto clean_up;
        }
      }
    }
  }
  // Check that block 2323 is empty
  memset(expected_data_block, 0, BLOCK_SIZE);
  if (check_data_block(s, 2323, expected_data_block, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Use wtfs_read to check that the data is correct
  bytes_read = wtfs_read(s, inum, read_buffer_second_indirect_in_doubly,
                         1792 * BLOCK_SIZE, 256 * BLOCK_SIZE + 1);
  if (bytes_read != 256 * BLOCK_SIZE + 1) {
    ERROR("Error reading from nested file after second indirect block used\n");
    test_failed = 1;
    goto clean_up;
  }
  memset(doubly_indirect_write_buffer, 53, 1);
  memset(doubly_indirect_write_buffer + 1, 71, 256 * BLOCK_SIZE);
  if (memcmp(read_buffer_second_indirect_in_doubly,
             doubly_indirect_write_buffer, 256 * BLOCK_SIZE + 1) != 0) {
    ERROR("Read data does not match written data for entirety of first "
          "indirect block in doubly and 1 byte of the second indirect\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check that the file size is updated correctly using stat_path
  if (wtfs_stat_path(s, "/directory14cha/nested_dir/nestedfile.txt", st) ==
      -1) {
    ERROR("Error getting nested file size\n");
    test_failed = 1;
    goto clean_up;
  }
  if (st->st_size != 1792 * BLOCK_SIZE + 256 * BLOCK_SIZE + 1) {
    ERROR("Nested file size is incorrect\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check that the nested file exists using exists
  if (!wtfs_exists(s, "/directory14cha/nested_dir/nestedfile.txt")) {
    ERROR("Nested file does not exist\n");
    test_failed = 1;
    goto clean_up;
  }

  nk_vc_printf("Test 7 survived\n");

  // ===========================================================================
  /**
   * Test 8: Use up all but one inode (saved for next test)
   *
   * Checks the following:
   * Inode bitmap is updated correctly
   * Data block bitmap is updated correctly
   * Inodes are created correctly for new files
   * Check dirents exist in the directories
   * Check that the indirect blocks are allocated and written to correctly
   * Check that files exist using exists
   */
  // ===========================================================================

  // 4096 - 5 = 4091 inodes free, need to use 4090
  // Create files in the root directory
  for (int i = 0; i < 4090; i++) {
    char filename[15];
    sprintf(filename, "/file%d.txt", i);
    if ((uint64_t)wtfs_create_file(s, filename) == -1) {
      ERROR("Error creating file %s\n", filename);
      test_failed = 1;
      goto clean_up;
    }
  }

  // Check that the inode bitmap is updated correctly
  if (read_block(s, INODE_BITMAP_SECTOR, inode_bitmap) == -1) {
    ERROR("Error reading inode bitmap\n");
    test_failed = 1;
    goto clean_up;
  }
  for (int i = 0; i < 4090 + 5; i++) {
    if (check_bitmap_bit(inode_bitmap, INODE_BITMAP_SECTOR, i, 1) == -1) {
      test_failed = 1;
      goto clean_up;
    }
  }
  if (check_bitmap_bit(inode_bitmap, INODE_BITMAP_SECTOR, 4090 + 5, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check that the data block bitmap is updated correctly
  if (read_block(s, DATA_BLOCK_BITMAP_SECTOR, data_block_bitmap) == -1) {
    ERROR("Error reading data block bitmap\n");
    test_failed = 1;
    goto clean_up;
  }
  for (int i = 0; i < 2063 + 127 + 1;
       i++) { // Another 127 directory blocks should have been used, 1 for new
              // indirect block allocated
    if (check_bitmap_bit(data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR, i, 1) ==
        -1) {
      test_failed = 1;
      goto clean_up;
    }
  }
  if (check_bitmap_bit(data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR,
                       2063 + 127 + 1, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check root inode is updated correctly
  expected_inode->i_mode = (IALLOC | ILARG | IFDIR);
  expected_inode->i_uid = 0;
  expected_inode->i_gid = 0;
  expected_inode->i_size = 4092 * sizeof(struct dirent);
  expected_inode->i_addr[0] = 2331;
  expected_inode->i_addr[1] = 0;
  expected_inode->i_addr[2] = 0;
  expected_inode->i_addr[3] = 0;
  expected_inode->i_addr[4] = 0;
  expected_inode->i_addr[5] = 0;
  expected_inode->i_addr[6] = 0;
  expected_inode->i_addr[7] = 0;

  expected_inode->i_atime[0] = 0;
  expected_inode->i_atime[1] = 0;
  expected_inode->i_mtime[0] = 0;
  expected_inode->i_mtime[1] = 0;

  if (check_inode(s, ROOT_INUMBER, expected_inode, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check that inodes are created correctly for new files
  for (int i = 6; i < 4096; i++) {
    expected_inode->i_mode = (IALLOC);
    expected_inode->i_uid = 0;
    expected_inode->i_gid = 0;
    expected_inode->i_size = 0;
    expected_inode->i_addr[0] = 0;
    expected_inode->i_addr[1] = 0;
    expected_inode->i_addr[2] = 0;
    expected_inode->i_addr[3] = 0;
    expected_inode->i_addr[4] = 0;
    expected_inode->i_addr[5] = 0;
    expected_inode->i_addr[6] = 0;
    expected_inode->i_addr[7] = 0;

    expected_inode->i_atime[0] = 0;
    expected_inode->i_atime[1] = 0;
    expected_inode->i_mtime[0] = 0;
    expected_inode->i_mtime[1] = 0;

    if (check_inode(s, i, expected_inode, 0) == -1) {
      test_failed = 1;
      goto clean_up;
    }
  }

  // Check indirect block is allocated and written to correctly
  memset(expected_indirect_block, 0, BLOCK_SIZE);
  expected_indirect_block[0] = 260;
  for (int i = 1; i < 9; i++) {
    expected_indirect_block[i] = 2063 + 260 + i - 1;
  }
  for (int i = 9; i < 128; i++) {
    expected_indirect_block[i] = 2063 + 260 + i;
  }

  if (check_indirect_block(s, 2331, expected_indirect_block, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check that the last directory block is written to correctly
  for (int i = 0; i < 28; i++) {
    memset(expected_dirent, 0, sizeof(struct dirent));
    expected_dirent->d_inumber = 4068 + i;
    snprintf(expected_dirent->d_name, 13, "file%d.txt", 4062 + i);
    if (check_dirent_block(s, 2450, i, expected_dirent, 0) == -1) {
      test_failed = 1;
      goto clean_up;
    }
  }

  // Check that each file exists
  for (int i = 0; i < 4090; i++) {
    char filename[15];
    sprintf(filename, "/file%d.txt", i);
    if (!wtfs_exists(s, filename)) {
      ERROR("File %s does not exist\n", filename);
      test_failed = 1;
      goto clean_up;
    }
  }

  nk_vc_printf("Test 8 survived\n");

  // ===========================================================================
  /**
   * Test 9: Use up all of the remaining data blocks
   *
   * Checks the following:
   * Inode bitmap is updated correctly
   * Data block bitmap is updated correctly
   * Writing anything past the max data blocks results in failure
   * Creating another file results in failure
   * Inode is created correctly for new file
   * Check dirent exists in the directory block
   * Check the size of the file
   * Check that file exists using exists
   */
  // ===========================================================================

  // 1905 Blocks left, need 1792 + 7 for a full indirect blocks, 1 block for
  // doubly, 1 for indirect and 104 for data

  // Write the file
  if ((uint64_t)wtfs_create_file(s, "/directory14cha/large_file.txt") == -1) {
    ERROR("Error creating large file\n");
    test_failed = 1;
    goto clean_up;
  }

  inum = wtfs_open(s, "/directory14cha/large_file.txt");

  memset(write_buffer_all_data_block_used, 101, (1792 + 104) * BLOCK_SIZE);
  bytes_written = wtfs_write(s, inum, write_buffer_all_data_block_used, 0,
                             (1792 + 104) * BLOCK_SIZE);
  if (bytes_written != (1792 + 104) * BLOCK_SIZE) {
    ERROR("Error writing to large file\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check that the inode bitmap is updated correctly
  if (read_block(s, INODE_BITMAP_SECTOR, inode_bitmap) == -1) {
    ERROR("Error reading inode bitmap\n");
    test_failed = 1;
    goto clean_up;
  }
  for (int i = 0; i < 4096; i++) {
    if (check_bitmap_bit(inode_bitmap, INODE_BITMAP_SECTOR, i, 1) == -1) {
      test_failed = 1;
      goto clean_up;
    }
  }

  // Check that the data block bitmap is updated correctly
  if (read_block(s, DATA_BLOCK_BITMAP_SECTOR, data_block_bitmap) == -1) {
    ERROR("Error reading data block bitmap\n");
    test_failed = 1;
    goto clean_up;
  }
  for (int i = 0; i < 4096; i++) {
    if (check_bitmap_bit(data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR, i, 1) ==
        -1) {
      test_failed = 1;
      goto clean_up;
    }
  }

  // Check that writing anything past the max data blocks results in failure
  bytes_written = wtfs_write(s, inum, write_buffer_all_data_block_used,
                             (1792 + 104) * BLOCK_SIZE, 1);
  if (bytes_written != -1) {
    ERROR("Writing past max data blocks did not fail\n");
    test_failed = 1;
    goto clean_up;
  }

  // ===========================================================================
  // NOTE: Relaxing integration test for doubly indirect block allocation
  // ordering
  // ===========================================================================

  int test_9_expected_doubly_indirect_position = 4252;
  set = 1;

  // Check that the inode is created correctly
  expected_inode->i_mode = (IALLOC | ILARG);
  expected_inode->i_uid = 0;
  expected_inode->i_gid = 0;
  expected_inode->i_size = (1792 + 104) * BLOCK_SIZE;
  expected_inode->i_addr[0] = 2460;
  expected_inode->i_addr[1] = 2709;
  expected_inode->i_addr[2] = 2966;
  expected_inode->i_addr[3] = 3223;
  expected_inode->i_addr[4] = 3480;
  expected_inode->i_addr[5] = 3737;
  expected_inode->i_addr[6] = 3994;
  expected_inode->i_addr[7] = test_9_expected_doubly_indirect_position;

  expected_inode->i_atime[0] = 0;
  expected_inode->i_atime[1] = 0;
  expected_inode->i_mtime[0] = 0;
  expected_inode->i_mtime[1] = 0;

  if (check_inode(s, 4096, expected_inode, 0) == -1) {
    set = 2;
    expected_inode->i_addr[7] = test_9_expected_doubly_indirect_position -
                                1; // Doubly indirect block allocated first
    if (check_inode(s, 4096, expected_inode, 0) == -1) {
      test_failed = 1;
      goto clean_up;
    }
  }

  // Check trying to create another file results in failure
  if ((uint64_t)wtfs_create_file(s, "/fail_file.txt") != -1) {
    ERROR("Creating another file after all inodes are used did not fail\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check file dirent exists in block 262
  memset(expected_dirent, 0, sizeof(struct dirent));
  expected_dirent->d_inumber = 4096;
  strncpy(expected_dirent->d_name, "large_file.txt", 14);
  if (check_dirent_block(s, 262, 1, expected_dirent, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check the size of the file
  if (wtfs_stat_path(s, "/directory14cha/large_file.txt", st) == -1) {
    ERROR("Error getting large file size\n");
    test_failed = 1;
    goto clean_up;
  }
  if (st->st_size != (1792 + 104) * BLOCK_SIZE) {
    ERROR("Large file size is incorrect\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check that the file exists using exists
  if (!wtfs_exists(s, "/directory14cha/large_file.txt")) {
    ERROR("Large file does not exist\n");
    test_failed = 1;
    goto clean_up;
  }

  nk_vc_printf("Test 9 survived\n");

  // ===========================================================================
  /**
   * Test 10: Shrink small mode file by less than its full size
   *
   * Checks the following:
   * Inode bitmap stays constant
   * Data block bitmap stays constant
   * Inode is correctly updated
   * File data is correctly updated
   * Check dirent exists in the directory block
   * Check the size of the file using stat_path
   * Check that file exists using exists
   */
  // ===========================================================================

  // Shrink the file by less than its full size
  inum = wtfs_open(s, "/root_file.txt");

  if (wtfs_truncate(s, inum, 6) == -1) { // Shrink file from 13 to 6 bytes
    ERROR("Error truncating (shrinking) file\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check that the inode bitmap is updated correctly
  if (read_block(s, INODE_BITMAP_SECTOR, inode_bitmap) == -1) {
    ERROR("Error reading inode bitmap\n");
    test_failed = 1;
    goto clean_up;
  }
  for (int i = 0; i < 4096; i++) {
    if (check_bitmap_bit(inode_bitmap, INODE_BITMAP_SECTOR, i, 1) == -1) {
      test_failed = 1;
      goto clean_up;
    }
  }

  // Check that the data block bitmap is updated correctly
  if (read_block(s, DATA_BLOCK_BITMAP_SECTOR, data_block_bitmap) == -1) {
    ERROR("Error reading data block bitmap\n");
    test_failed = 1;
    goto clean_up;
  }
  for (int i = 0; i < 4096; i++) {
    if (check_bitmap_bit(data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR, i, 1) ==
        -1) {
      test_failed = 1;
      goto clean_up;
    }
  }

  // Check that the inode is updated correctly
  expected_inode->i_mode = (IALLOC);
  expected_inode->i_uid = 0;
  expected_inode->i_gid = 0;
  expected_inode->i_size = 6;
  expected_inode->i_addr[0] = 261;
  expected_inode->i_addr[1] = 0;
  expected_inode->i_addr[2] = 0;
  expected_inode->i_addr[3] = 0;
  expected_inode->i_addr[4] = 0;
  expected_inode->i_addr[5] = 0;
  expected_inode->i_addr[6] = 0;
  expected_inode->i_addr[7] = 0;

  expected_inode->i_atime[0] = 0;
  expected_inode->i_atime[1] = 0;
  expected_inode->i_mtime[0] = 0;
  expected_inode->i_mtime[1] = 0;

  if (check_inode(s, 2, expected_inode, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check that the file data is updated correctly
  memset(expected_data_block, 0, BLOCK_SIZE);
  strncpy(expected_data_block, "Hello,", 6);
  if (check_data_block(s, 261, expected_data_block, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check that the dirent exists in the directory block
  memset(expected_dirent, 0, sizeof(struct dirent));
  expected_dirent->d_inumber = 2;
  strncpy(expected_dirent->d_name, "root_file.txt", 13);
  if (check_dirent_block(s, 260, 0, expected_dirent, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check the size of the file
  if (wtfs_stat_path(s, "/root_file.txt", st) == -1) {
    ERROR("Error getting root file size\n");
    test_failed = 1;
    goto clean_up;
  }
  if (st->st_size != 6) {
    ERROR("Root file size is incorrect\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check that the file exists using exists
  if (!wtfs_exists(s, "/root_file.txt")) {
    ERROR("Root file does not exist\n");
    test_failed = 1;
    goto clean_up;
  }

  nk_vc_printf("Test 10 survived\n");

  // ===========================================================================
  /**
   * Test 11: Shrink small mode file to 0 bytes
   *
   * Checks the following:
   * Inode bitmap stays constant
   * Data block bitmap is updated
   * Inode is correctly updated
   * File data is correctly updated (not zeroed)
   * Check dirent exists in the directory block
   * Check the size of the file using stat_path
   * Check that file exists using exists
   */
  // ===========================================================================
  inum = wtfs_open(s, "/root_file.txt");

  if (wtfs_truncate(s, inum, 0) == -1) { // Shrink file from 6 to 0 bytes
    ERROR("Error truncating (shrinking) file\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check that the inode bitmap is updated correctly
  if (read_block(s, INODE_BITMAP_SECTOR, inode_bitmap) == -1) {
    ERROR("Error reading inode bitmap\n");
    test_failed = 1;
    goto clean_up;
  }
  for (int i = 0; i < 4096; i++) {
    if (check_bitmap_bit(inode_bitmap, INODE_BITMAP_SECTOR, i, 1) == -1) {
      test_failed = 1;
      goto clean_up;
    }
  }

  // Check that the data block bitmap is updated correctly
  if (read_block(s, DATA_BLOCK_BITMAP_SECTOR, data_block_bitmap) == -1) {
    ERROR("Error reading data block bitmap\n");
    test_failed = 1;
    goto clean_up;
  }
  if (check_bitmap_bit(data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR, 1, 0) ==
      -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check that the inode is updated correctly
  expected_inode->i_mode = (IALLOC);
  expected_inode->i_uid = 0;
  expected_inode->i_gid = 0;
  expected_inode->i_size = 0;
  expected_inode->i_addr[0] = 0;
  expected_inode->i_addr[1] = 0;
  expected_inode->i_addr[2] = 0;
  expected_inode->i_addr[3] = 0;
  expected_inode->i_addr[4] = 0;
  expected_inode->i_addr[5] = 0;
  expected_inode->i_addr[6] = 0;
  expected_inode->i_addr[7] = 0;

  expected_inode->i_atime[0] = 0;
  expected_inode->i_atime[1] = 0;
  expected_inode->i_mtime[0] = 0;
  expected_inode->i_mtime[1] = 0;

  if (check_inode(s, 2, expected_inode, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check that the file data remains the same, as zeroing out happens on
  // allocation
  memset(expected_data_block, 0, BLOCK_SIZE);
  strncpy(expected_data_block, "Hello,", 6);
  if (check_data_block(s, 261, expected_data_block, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }
  // Check that the dirent exists in the directory block
  memset(expected_dirent, 0, sizeof(struct dirent));
  expected_dirent->d_inumber = 2;
  strncpy(expected_dirent->d_name, "root_file.txt", 13);
  if (check_dirent_block(s, 260, 0, expected_dirent, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check the size of the file
  if (wtfs_stat_path(s, "/root_file.txt", st) == -1) {
    ERROR("Error getting root file size\n");
    test_failed = 1;
    goto clean_up;
  }

  if (st->st_size != 0) {
    ERROR("Root file size is incorrect\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check that the file exists using exists
  if (!wtfs_exists(s, "/root_file.txt")) {
    ERROR("Root file does not exist\n");
    test_failed = 1;
    goto clean_up;
  }

  nk_vc_printf("Test 11 survived\n");

  // ===========================================================================
  /**
   * Test 12: Shrink large mode file within its doubly indirect block
   *
   * Checks the following:
   * Inode bitmap stays constant
   * Data block bitmap is updated
   * Inode is correctly updated
   * Check dirent exists in the directory block
   * Check the size of the file using stat_path
   * Check that file exists using exists
   */
  // ===========================================================================

  inum = wtfs_open(s, "/directory14cha/large_file.txt");

  if (wtfs_truncate(s, inum, 1792 * BLOCK_SIZE + 1) ==
      -1) { // Shrink file from 1792 * BLOCK_SIZE + 104 to 1792 * BLOCK_SIZE + 1
            // bytes
    ERROR("Error truncating (shrinking) file\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check that the inode bitmap is updated correctly
  if (read_block(s, INODE_BITMAP_SECTOR, inode_bitmap) == -1) {
    ERROR("Error reading inode bitmap\n");
    test_failed = 1;
    goto clean_up;
  }
  for (int i = 0; i < 4096; i++) {
    if (check_bitmap_bit(inode_bitmap, INODE_BITMAP_SECTOR, i, 1) == -1) {
      test_failed = 1;
      goto clean_up;
    }
  }

  // Check that the data block bitmap is updated correctly
  if (read_block(s, DATA_BLOCK_BITMAP_SECTOR, data_block_bitmap) == -1) {
    ERROR("Error reading data block bitmap\n");
    test_failed = 1;
    goto clean_up;
  }
  // Last 103 blocks should be freed
  if (check_bitmap_bit(data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR, 3992, 1) ==
      -1) {
    test_failed = 1;
    goto clean_up;
  }
  for (int i = 4096 - 103; i < 4096; i++) {
    if (check_bitmap_bit(data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR, i, 0) ==
        -1) {
      test_failed = 1;
      goto clean_up;
    }
  }

  // ===========================================================================
  // NOTE: Relaxing integration test for doubly indirect block allocation
  // ordering
  // ===========================================================================

  int test_12_expected_doubly_indirect_position;
  if (set == 1) {
    test_12_expected_doubly_indirect_position =
        test_9_expected_doubly_indirect_position;
  } else {
    test_12_expected_doubly_indirect_position =
        test_9_expected_doubly_indirect_position - 1;
  }

  // Check that the inode is updated correctly
  expected_inode->i_mode = (IALLOC | ILARG);
  expected_inode->i_uid = 0;
  expected_inode->i_gid = 0;
  expected_inode->i_size = 1792 * BLOCK_SIZE + 1;
  expected_inode->i_addr[0] = 2460;
  expected_inode->i_addr[1] = 2709;
  expected_inode->i_addr[2] = 2966;
  expected_inode->i_addr[3] = 3223;
  expected_inode->i_addr[4] = 3480;
  expected_inode->i_addr[5] = 3737;
  expected_inode->i_addr[6] = 3994;
  expected_inode->i_addr[7] = test_12_expected_doubly_indirect_position;

  expected_inode->i_atime[0] = 0;
  expected_inode->i_atime[1] = 0;
  expected_inode->i_mtime[0] = 0;
  expected_inode->i_mtime[1] = 0;

  if (check_inode(s, 4096, expected_inode, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check that the dirent exists in the directory block
  memset(expected_dirent, 0, sizeof(struct dirent));
  expected_dirent->d_inumber = 4096;
  strncpy(expected_dirent->d_name, "large_file.txt", 14);
  if (check_dirent_block(s, 262, 1, expected_dirent, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check the size of the file
  if (wtfs_stat_path(s, "/directory14cha/large_file.txt", st) == -1) {
    ERROR("Error getting large file size\n");
    test_failed = 1;
    goto clean_up;
  }
  if (st->st_size != 1792 * BLOCK_SIZE + 1) {
    ERROR("Large file size is incorrect\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check that the file exists using exists
  if (!wtfs_exists(s, "/directory14cha/large_file.txt")) {
    ERROR("Large file does not exist\n");
    test_failed = 1;
    goto clean_up;
  }

  // Read the bitmap and print the last 103 bits
  if (read_block(s, DATA_BLOCK_BITMAP_SECTOR, data_block_bitmap) == -1) {
    ERROR("Error reading data block bitmap\n");
    test_failed = 1;
    goto clean_up;
  }

  nk_vc_printf("Test 12 survived\n");

  // ===========================================================================
  /**
   * Test 13: Shrink large mode file to only use indirect blocks (1792 *
   * BLOCK_SIZE)
   *
   * Checks the following:
   * Inode bitmap stays constant
   * Data block bitmap is updated
   * Inode is correctly updated
   * Check dirent exists in the directory block
   * Check the size of the file using stat_path
   * Check that file exists using exists
   */
  // ===========================================================================

  inum = wtfs_open(s, "/directory14cha/large_file.txt");

  if (wtfs_truncate(s, inum, 1792 * BLOCK_SIZE) ==
      -1) { // Shrink file from 1792 * BLOCK_SIZE + 1 to 1792 * BLOCK_SIZE bytes
    ERROR("Error truncating (shrinking) file\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check that the inode bitmap is updated correctly
  if (read_block(s, INODE_BITMAP_SECTOR, inode_bitmap) == -1) {
    ERROR("Error reading inode bitmap\n");
    test_failed = 1;
    goto clean_up;
  }

  for (int i = 0; i < 4096; i++) {
    if (check_bitmap_bit(inode_bitmap, INODE_BITMAP_SECTOR, i, 1) == -1) {
      test_failed = 1;
      goto clean_up;
    }
  }

  // Check that the data block bitmap is updated correctly
  if (read_block(s, DATA_BLOCK_BITMAP_SECTOR, data_block_bitmap) == -1) {
    ERROR("Error reading data block bitmap\n");
    test_failed = 1;
    goto clean_up;
  }

  // Last 106 blocks should be freed (103 data blocks -> 1 doubly indirect -> 1
  // indirect -> 1 more data block) // NOTE: Fix bitmap for shrinking from
  // doubly down to just indirects
  for (int i = 4096 - 106; i < 4096; i++) {
    if (check_bitmap_bit(data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR, i, 0) ==
        -1) {
      test_failed = 1;
      goto clean_up;
    }
  }
  if (check_bitmap_bit(data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR,
                       4096 - 106 - 1, 1) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check that the inode is updated correctly
  expected_inode->i_mode = (IALLOC | ILARG);
  expected_inode->i_uid = 0;
  expected_inode->i_gid = 0;
  expected_inode->i_size = 1792 * BLOCK_SIZE;
  expected_inode->i_addr[0] = 2460;
  expected_inode->i_addr[1] = 2709;
  expected_inode->i_addr[2] = 2966;
  expected_inode->i_addr[3] = 3223;
  expected_inode->i_addr[4] = 3480;
  expected_inode->i_addr[5] = 3737;
  expected_inode->i_addr[6] = 3994;
  expected_inode->i_addr[7] = 0;

  expected_inode->i_atime[0] = 0;
  expected_inode->i_atime[1] = 0;
  expected_inode->i_mtime[0] = 0;
  expected_inode->i_mtime[1] = 0;

  if (check_inode(s, 4096, expected_inode, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check that the dirent exists in the directory block
  memset(expected_dirent, 0, sizeof(struct dirent));
  expected_dirent->d_inumber = 4096;
  strncpy(expected_dirent->d_name, "large_file.txt", 14);
  if (check_dirent_block(s, 262, 1, expected_dirent, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check the size of the file
  if (wtfs_stat_path(s, "/directory14cha/large_file.txt", st) == -1) {
    ERROR("Error getting large file size\n");
    test_failed = 1;
    goto clean_up;
  }
  if (st->st_size != 1792 * BLOCK_SIZE) {
    ERROR("Large file size is incorrect\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check that the file exists using exists
  if (!wtfs_exists(s, "/directory14cha/large_file.txt")) {
    ERROR("Large file does not exist\n");
    test_failed = 1;
    goto clean_up;
  }

  nk_vc_printf("Test 13 survived\n");

  // ===========================================================================
  /**
   * Test 14: Shrink large mode file back down to small mode
   *
   * Checks the following:
   * Inode bitmap stays constant
   * Data block bitmap is updated
   * Inode is correctly updated
   * Check dirent exists in the directory block
   * Check the size of the file using stat_path
   * Check that file exists using exists
   */
  // ===========================================================================
  inum = wtfs_open(s, "/directory14cha/large_file.txt");

  if (wtfs_truncate(s, inum, 1) ==
      -1) { // Shrink file from 1792 * BLOCK_SIZE to 1 Byte
    ERROR("Error truncating (shrinking) file\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check that the inode bitmap is updated correctly
  if (read_block(s, INODE_BITMAP_SECTOR, inode_bitmap) == -1) {
    ERROR("Error reading inode bitmap\n");
    test_failed = 1;
    goto clean_up;
  }
  for (int i = 0; i < 4096; i++) {
    if (check_bitmap_bit(inode_bitmap, INODE_BITMAP_SECTOR, i, 1) == -1) {
      test_failed = 1;
      goto clean_up;
    }
  }

  // Check that the data block bitmap is updated correctly
  if (read_block(s, DATA_BLOCK_BITMAP_SECTOR, data_block_bitmap) == -1) {
    ERROR("Error reading data block bitmap\n");
    test_failed = 1;
    goto clean_up;
  }
  // 1904 datablocks should be freed total from this large file now
  for (int i = 4096 - 1904; i < 4096; i++) {
    if (check_bitmap_bit(data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR, i, 0) ==
        -1) {
      test_failed = 1;
      goto clean_up;
    }
  }
  // Check that the bitmap is correct for rest of the blocks
  for (int i = 0; i < 4096 - 1904; i++) {
    if (i == 1) {
      if (check_bitmap_bit(data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR, i, 0) ==
          -1) {
        test_failed = 1;
        goto clean_up;
      }
    } else {
      if (check_bitmap_bit(data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR, i, 1) ==
          -1) {
        test_failed = 1;
        goto clean_up;
      }
    }
  }

  // Check that the inode is updated correctly
  expected_inode->i_mode = (IALLOC);
  expected_inode->i_uid = 0;
  expected_inode->i_gid = 0;
  expected_inode->i_size = 1;
  expected_inode->i_addr[0] = 2451;
  expected_inode->i_addr[1] = 0;
  expected_inode->i_addr[2] = 0;
  expected_inode->i_addr[3] = 0;
  expected_inode->i_addr[4] = 0;
  expected_inode->i_addr[5] = 0;
  expected_inode->i_addr[6] = 0;
  expected_inode->i_addr[7] = 0;

  expected_inode->i_atime[0] = 0;
  expected_inode->i_atime[1] = 0;
  expected_inode->i_mtime[0] = 0;
  expected_inode->i_mtime[1] = 0;

  if (check_inode(s, 4096, expected_inode, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check that the dirent exists in the directory block
  memset(expected_dirent, 0, sizeof(struct dirent));
  expected_dirent->d_inumber = 4096;
  strncpy(expected_dirent->d_name, "large_file.txt", 14);
  if (check_dirent_block(s, 262, 1, expected_dirent, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check the size of the file
  if (wtfs_stat_path(s, "/directory14cha/large_file.txt", st) == -1) {
    ERROR("Error getting large file size\n");
    test_failed = 1;
    goto clean_up;
  }
  if (st->st_size != 1) {
    ERROR("Large file size is incorrect\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check that the file exists using exists
  if (!wtfs_exists(s, "/directory14cha/large_file.txt")) {
    ERROR("Large file does not exist\n");
    test_failed = 1;
    goto clean_up;
  }

  nk_vc_printf("Test 14 survived\n");

  // ===========================================================================
  /**
   * Test 15: Remove a file from the root directory
   *
   * Checks the following:
   * Inode bitmap updated correctly
   * Data block bitmap is updated correctly
   * File Inode remains constant (will be zeroed out in allocation, not on
   * removal) Check dirent removed from the directory block (That position will
   * be zeroed) Check that file does not exist
   */
  // ===========================================================================

  // Save the current size of the root directory to compare with after we remove
  // a file
  if (wtfs_stat_path(s, "/", st) == -1) {
    ERROR("Error getting file size\n");
    test_failed = 1;
    goto clean_up;
  }
  int parent_dir_size = st->st_size;

  if (wtfs_remove(s, "/root_file.txt") == -1) {
    ERROR("Error removing file\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check that the inode bitmap is updated correctly
  if (read_block(s, INODE_BITMAP_SECTOR, inode_bitmap) == -1) {
    ERROR("Error reading inode bitmap\n");
    test_failed = 1;
    goto clean_up;
  }
  for (int i = 0; i < 4096; i++) {
    if (i == 1) {
      if (check_bitmap_bit(inode_bitmap, INODE_BITMAP_SECTOR, i, 0) == -1) {
        test_failed = 1;
        goto clean_up;
      }
    } else {
      if (check_bitmap_bit(inode_bitmap, INODE_BITMAP_SECTOR, i, 1) == -1) {
        test_failed = 1;
        goto clean_up;
      }
    }
  }

  // Check that the data block bitmap is updated correctly
  if (read_block(s, DATA_BLOCK_BITMAP_SECTOR, data_block_bitmap) == -1) {
    ERROR("Error reading data block bitmap\n");
    test_failed = 1;
    goto clean_up;
  }
  for (int i = 0; i < 4096; i++) {
    if (i == 1 || i > 2191) {
      if (check_bitmap_bit(data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR, i, 0) ==
          -1) {
        test_failed = 1;
        goto clean_up;
      }
    } else {
      if (check_bitmap_bit(data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR, i, 1) ==
          -1) {
        test_failed = 1;
        goto clean_up;
      }
    }
  }

  // Check that the inode remains constant
  expected_inode->i_mode = (IALLOC);
  expected_inode->i_uid = 0;
  expected_inode->i_gid = 0;
  expected_inode->i_size = 0;
  expected_inode->i_addr[0] = 0;
  expected_inode->i_addr[1] = 0;
  expected_inode->i_addr[2] = 0;
  expected_inode->i_addr[3] = 0;
  expected_inode->i_addr[4] = 0;
  expected_inode->i_addr[5] = 0;
  expected_inode->i_addr[6] = 0;
  expected_inode->i_addr[7] = 0;

  expected_inode->i_atime[0] = 0;
  expected_inode->i_atime[1] = 0;
  expected_inode->i_mtime[0] = 0;
  expected_inode->i_mtime[1] = 0;

  if (check_inode(s, 2, expected_inode, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check that the file's parent directory has been shrunk by one dirent
  if (wtfs_stat_path(s, "/", st) == -1) {
    ERROR("Error getting file size\n");
    test_failed = 1;
    goto clean_up;
  }
  if (st->st_size != parent_dir_size - sizeof(struct dirent)) {
    ERROR("File size is incorrect: Expected %d, got %d\n",
          parent_dir_size - sizeof(struct dirent), st->st_size);
    test_failed = 1;
    goto clean_up;
  }

  // Check that the file does not exist using exists
  if (wtfs_exists(s, "/root_file.txt")) {
    ERROR("Root file still exists after removal\n");
    test_failed = 1;
    goto clean_up;
  }

  nk_vc_printf("Test 15 survived\n");

  // ===========================================================================
  /**
   * Test 16: Remove a file from a directory
   *
   * Checks the following:
   * Inode bitmap updated correctly
   * Data block bitmap is updated correctly
   * File Inode exists, but size field and blocks are 0 (will be zeroed out in
   * allocation, not on removal) Check the single data block still exists (not
   * zeroed out) Check dirent removed from the directory block (That position
   * will be zeroed) Check that file does not exist
   */
  // ===========================================================================

  if (wtfs_remove(s, "/directory14cha/large_file.txt") == -1) {
    ERROR("Error removing file\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check that the inode bitmap is updated correctly
  if (read_block(s, INODE_BITMAP_SECTOR, inode_bitmap) == -1) {
    ERROR("Error reading inode bitmap\n");
    test_failed = 1;
    goto clean_up;
  }
  for (int i = 0; i < 4096; i++) {
    if (i == 1 || i == 4095) {
      if (check_bitmap_bit(inode_bitmap, INODE_BITMAP_SECTOR, i, 0) == -1) {
        test_failed = 1;
        goto clean_up;
      }
    } else {
      if (check_bitmap_bit(inode_bitmap, INODE_BITMAP_SECTOR, i, 1) == -1) {
        test_failed = 1;
        goto clean_up;
      }
    }
  }

  // Check that the data block bitmap is updated correctly
  if (read_block(s, DATA_BLOCK_BITMAP_SECTOR, data_block_bitmap) == -1) {
    ERROR("Error reading data block bitmap\n");
    test_failed = 1;
    goto clean_up;
  }
  for (int i = 0; i < 4096; i++) {
    if (i == 1 || i > 2190) {
      if (check_bitmap_bit(data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR, i, 0) ==
          -1) {
        test_failed = 1;
        goto clean_up;
      }
    } else {
      if (check_bitmap_bit(data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR, i, 1) ==
          -1) {
        test_failed = 1;
        goto clean_up;
      }
    }
  }

  // Check that the inode exists, but size is 0
  expected_inode->i_mode = (IALLOC);
  expected_inode->i_uid = 0;
  expected_inode->i_gid = 0;
  expected_inode->i_size = 0;
  expected_inode->i_addr[0] = 0;
  expected_inode->i_addr[1] = 0;
  expected_inode->i_addr[2] = 0;
  expected_inode->i_addr[3] = 0;
  expected_inode->i_addr[4] = 0;
  expected_inode->i_addr[5] = 0;
  expected_inode->i_addr[6] = 0;
  expected_inode->i_addr[7] = 0;

  expected_inode->i_atime[0] = 0;
  expected_inode->i_atime[1] = 0;
  expected_inode->i_mtime[0] = 0;
  expected_inode->i_mtime[1] = 0;

  if (check_inode(s, 4096, expected_inode, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check that the file data still exists
  memset(expected_data_block, 0, BLOCK_SIZE);
  memset(expected_data_block, 101, 1);
  if (check_data_block(s, 2451, expected_data_block, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check that the dirent is removed from the directory block
  memset(expected_dirent, 0, sizeof(struct dirent));
  if (check_dirent_block(s, 262, 1, expected_dirent, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check that the file does not exist using exists
  if (wtfs_exists(s, "/directory14cha/large_file.txt")) {
    ERROR("Large file still exists after removal\n");
    test_failed = 1;
    goto clean_up;
  }

  nk_vc_printf("Test 16 survived\n");

  // ===========================================================================
  /**
   * Test 17: Try Removing a non-empty directory, an empty directory, and the
   * root directory
   *
   * Checks the following:
   * Removing a non-empty directory should fail
   * Check that the root directory cannot be removed
   * Removing an empty directory should succeed
   * Inode bitmap updated correctly
   * Data block bitmap is updated correctly
   * Directory Inode exists, but size field and blocks are 0 (will be zeroed out
   * in allocation, not on removal) Check that the dirent/directory block is
   * zeroed out Check that directory does not exist
   *
   */
  // ===========================================================================

  // Try removing a non-empty directory
  if (wtfs_remove(s, "/directory14cha") != -1) {
    ERROR("Removing non-empty directory should fail\n");
    test_failed = 1;
    goto clean_up;
  }

  // Try removing the root directory
  if (wtfs_remove(s, "/") != -1) {
    ERROR("Removing root directory should fail\n");
    test_failed = 1;
    goto clean_up;
  }

  // Remove a nestedfile.txt to create an empty directory
  if (wtfs_remove(s, "/directory14cha/nested_dir/nestedfile.txt") == -1) {
    ERROR("Error removing file\n");
    test_failed = 1;
    goto clean_up;
  }

  // Remove the empty directory
  if (wtfs_remove(s, "/directory14cha/nested_dir") == -1) {
    ERROR("Error removing directory\n");
    test_failed = 1;
    goto clean_up;
  }

  // Check that the inode bitmap is updated correctly
  if (read_block(s, INODE_BITMAP_SECTOR, inode_bitmap) == -1) {
    ERROR("Error reading inode bitmap\n");
    test_failed = 1;
    goto clean_up;
  }
  for (int i = 0; i < 4096; i++) {
    if (i == 1 || i == 3 || i == 4 || i == 4095) {
      if (check_bitmap_bit(inode_bitmap, INODE_BITMAP_SECTOR, i, 0) == -1) {
        test_failed = 1;
        goto clean_up;
      }
    } else {
      if (check_bitmap_bit(inode_bitmap, INODE_BITMAP_SECTOR, i, 1) == -1) {
        test_failed = 1;
        goto clean_up;
      }
    }
  }

  // Check that the data block bitmap is updated correctly
  if (read_block(s, DATA_BLOCK_BITMAP_SECTOR, data_block_bitmap) == -1) {
    ERROR("Error reading data block bitmap\n");
    test_failed = 1;
    goto clean_up;
  }
  for (int i = 0; i < 4096; i++) {
    if (i == 0 ||
        (i > 2062 &&
         i < 2063 + 127 + 1)) { // Root directory block, /directory14cha block,
                                // and all other root directory blocks + its
                                // indirect block should exist
      if (check_bitmap_bit(data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR, i, 1) ==
          -1) {
        test_failed = 1;
        goto clean_up;
      }
    } else {
      if (check_bitmap_bit(data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR, i, 0) ==
          -1) {
        test_failed = 1;
        goto clean_up;
      }
    }
  }

  // Check that the inode exists, but size is 0 and all blocks are 0
  expected_inode->i_mode = (IALLOC | IFDIR);
  expected_inode->i_uid = 0;
  expected_inode->i_gid = 0;
  expected_inode->i_size = 0;
  expected_inode->i_addr[0] = 0;
  expected_inode->i_addr[1] = 0;
  expected_inode->i_addr[2] = 0;
  expected_inode->i_addr[3] = 0;
  expected_inode->i_addr[4] = 0;
  expected_inode->i_addr[5] = 0;
  expected_inode->i_addr[6] = 0;
  expected_inode->i_addr[7] = 0;

  expected_inode->i_atime[0] = 0;
  expected_inode->i_atime[1] = 0;
  expected_inode->i_mtime[0] = 0;
  expected_inode->i_mtime[1] = 0;

  if (check_inode(s, 4, expected_inode, 0) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check that the file's parent directory is now empty
  if (wtfs_stat_path(s, "/directory14cha", st) == -1) {
    ERROR("Error getting file size\n");
    test_failed = 1;
    goto clean_up;
  }
  if (st->st_size != 0) {
    ERROR("File size is incorrect: Expected %d, got %d\n",
          parent_dir_size - sizeof(struct dirent), st->st_size);
    test_failed = 1;
    goto clean_up;
  }

  // Check that the directory does not exist using exists
  if (wtfs_exists(s, "/directory14cha/nested_dir")) {
    ERROR("Directory still exists after removal\n");
    test_failed = 1;
    goto clean_up;
  }

  nk_vc_printf("Test 17 survived\n");

clean_up:

  // Free memory
  free(inode_bitmap);
  free(data_block_bitmap);
  free(bootblock);
  free(expected_inode);
  free(zero_block);
  free(expected_dirent);
  free(expected_data_block);
  free(st);
  free(full_small_write_buffer);
  free(write_buffer_large);
  free(doubly_indirect_write_buffer);
  free(read_buffer_small_plus_one);
  free(read_buffer);
  free(read_buffer_full_indirects);
  free(expected_indirect_block);
  free(read_buffer_second_indirect_in_doubly);
  free(write_buffer_all_data_block_used);

  if (test_failed) {
    nk_vc_printf("Failed WTFS Integration Tests\n");
  } else {
    nk_vc_printf("Survived WTFS Integration Tests\n");
  }

  return 0;
}
