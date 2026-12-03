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

#include "wtfs_unit_tests.h"

// ========================================
// CHECKDISK UNIT TESTS
// ========================================
int test_checkdisk(char *buf, void *priv) {
  nk_vc_printf("Running CheckDisk on ALL Disk Images!\n");

  // Get fs state
  struct wtfs_state *fs = NULL;
  if (get_state(&fs)) {
    nk_vc_printf("Failed to get state\n");
    return -1;
  }

  int correct = 0;
  int incorrect = 0;

  nk_vc_printf("\n##################################################\n");
  nk_vc_printf("# VALID TESTS (these should all PASS)\n");
  nk_vc_printf("##################################################\n");

  nk_vc_printf("\ncheckdisk_valid1.img\n");
  wtfs_reattach(fs, "checkdisk_valid1");
  if (wtfs_checkdisk(buf, priv) != 0) {
    nk_vc_printf("TEST INCORRECTLY FAILED\n");
    incorrect++;
  } else {
    nk_vc_printf("TEST CORRECTLY PASSED\n");
    correct++;
  }
  nk_vc_printf("--------------------------------------------------\n");

  nk_vc_printf("\ncheckdisk_valid2.img\n");
  wtfs_reattach(fs, "checkdisk_valid2");
  if (wtfs_checkdisk(buf, priv) != 0) {
    nk_vc_printf("TEST INCORRECTLY FAILED\n");
    incorrect++;
  } else {
    nk_vc_printf("TEST CORRECTLY PASSED\n");
    correct++;
  }
  nk_vc_printf("--------------------------------------------------\n");

  nk_vc_printf("\ncheckdisk_valid3.img\n");
  wtfs_reattach(fs, "checkdisk_valid3");
  if (wtfs_checkdisk(buf, priv) != 0) {
    nk_vc_printf("TEST INCORRECTLY FAILED\n");
    incorrect++;
  } else {
    nk_vc_printf("TEST CORRECTLY PASSED\n");
    correct++;
  }
  nk_vc_printf("--------------------------------------------------\n");

  nk_vc_printf("\ncheckdisk_valid4.img\n");
  wtfs_reattach(fs, "checkdisk_valid4");
  if (wtfs_checkdisk(buf, priv) != 0) {
    nk_vc_printf("TEST INCORRECTLY FAILED\n");
    incorrect++;
  } else {
    nk_vc_printf("TEST CORRECTLY PASSED\n");
    correct++;
  }
  nk_vc_printf("--------------------------------------------------\n");

  nk_vc_printf("\ncheckdisk_valid5.img\n");
  wtfs_reattach(fs, "checkdisk_valid5");
  if (wtfs_checkdisk(buf, priv) != 0) {
    nk_vc_printf("TEST INCORRECTLY FAILED\n");
    incorrect++;
  } else {
    nk_vc_printf("TEST CORRECTLY PASSED\n");
    correct++;
  }
  nk_vc_printf("--------------------------------------------------\n");

  nk_vc_printf("\ncheckdisk_valid6.img\n");
  wtfs_reattach(fs, "checkdisk_valid6");
  if (wtfs_checkdisk(buf, priv) != 0) {
    nk_vc_printf("TEST INCORRECTLY FAILED\n");
    incorrect++;
  } else {
    nk_vc_printf("TEST CORRECTLY PASSED\n");
    correct++;
  }
  nk_vc_printf("--------------------------------------------------\n");

  nk_vc_printf("\ncheckdisk_valid7.img\n");
  wtfs_reattach(fs, "checkdisk_valid7");
  if (wtfs_checkdisk(buf, priv) != 0) {
    nk_vc_printf("TEST INCORRECTLY FAILED\n");
    incorrect++;
  } else {
    nk_vc_printf("TEST CORRECTLY PASSED\n");
    correct++;
  }
  nk_vc_printf("--------------------------------------------------\n");

  nk_vc_printf("\ncheckdisk_valid8.img\n");
  wtfs_reattach(fs, "checkdisk_valid8");
  if (wtfs_checkdisk(buf, priv) != 0) {
    nk_vc_printf("TEST INCORRECTLY FAILED\n");
    incorrect++;
  } else {
    nk_vc_printf("TEST CORRECTLY PASSED\n");
    correct++;
  }
  nk_vc_printf("--------------------------------------------------\n");

  nk_vc_printf("\ncheckdisk_valid9.img\n");
  wtfs_reattach(fs, "checkdisk_valid9");
  if (wtfs_checkdisk(buf, priv) != 0) {
    nk_vc_printf("TEST INCORRECTLY FAILED\n");
    incorrect++;
  } else {
    nk_vc_printf("TEST CORRECTLY PASSED\n");
    correct++;
  }
  nk_vc_printf("--------------------------------------------------\n");

  // CS 3281: the only image whose root directory is longer than one block
  // (96 entries in three blocks); a copy of directory_layer_unit_test.img
  nk_vc_printf("\ncheckdisk_valid10.img\n");
  wtfs_reattach(fs, "checkdisk_valid10");
  if (wtfs_checkdisk(buf, priv) != 0) {
    nk_vc_printf("TEST INCORRECTLY FAILED\n");
    incorrect++;
  } else {
    nk_vc_printf("TEST CORRECTLY PASSED\n");
    correct++;
  }
  nk_vc_printf("--------------------------------------------------\n");

  nk_vc_printf("\n##################################################\n");
  nk_vc_printf("# CORRUPT TESTS (these should all FAIL)\n");
  nk_vc_printf("##################################################\n");

  nk_vc_printf("\ncheckdisk_corrupt1.img\n");
  wtfs_reattach(fs, "checkdisk_corrupt1");
  if (wtfs_checkdisk(buf, priv) == 0) {
    nk_vc_printf("TEST INCORRECTLY PASSED\n");
    incorrect++;
  } else {
    nk_vc_printf("TEST CORRECTLY FAILED\n");
    correct++;
  }
  nk_vc_printf("--------------------------------------------------\n");

  nk_vc_printf("\ncheckdisk_corrupt2.img\n");
  wtfs_reattach(fs, "checkdisk_corrupt2");
  if (wtfs_checkdisk(buf, priv) == 0) {
    nk_vc_printf("TEST INCORRECTLY PASSED\n");
    incorrect++;
  } else {
    nk_vc_printf("TEST CORRECTLY FAILED\n");
    correct++;
  }
  nk_vc_printf("--------------------------------------------------\n");

  nk_vc_printf("\ncheckdisk_corrupt3.img\n");
  wtfs_reattach(fs, "checkdisk_corrupt3");
  if (wtfs_checkdisk(buf, priv) == 0) {
    nk_vc_printf("TEST INCORRECTLY PASSED\n");
    incorrect++;
  } else {
    nk_vc_printf("TEST CORRECTLY FAILED\n");
    correct++;
  }
  nk_vc_printf("--------------------------------------------------\n");

  nk_vc_printf("\ncheckdisk_corrupt4.img\n");
  wtfs_reattach(fs, "checkdisk_corrupt4");
  if (wtfs_checkdisk(buf, priv) == 0) {
    nk_vc_printf("TEST INCORRECTLY PASSED\n");
    incorrect++;
  } else {
    nk_vc_printf("TEST CORRECTLY FAILED\n");
    correct++;
  }
  nk_vc_printf("--------------------------------------------------\n");

  nk_vc_printf("\ncheckdisk_corrupt5.img\n");
  wtfs_reattach(fs, "checkdisk_corrupt5");
  if (wtfs_checkdisk(buf, priv) == 0) {
    nk_vc_printf("TEST INCORRECTLY PASSED\n");
    incorrect++;
  } else {
    nk_vc_printf("TEST CORRECTLY FAILED\n");
    correct++;
  }
  nk_vc_printf("--------------------------------------------------\n");

  nk_vc_printf("\ncheckdisk_corrupt6.img\n");
  wtfs_reattach(fs, "checkdisk_corrupt6");
  if (wtfs_checkdisk(buf, priv) == 0) {
    nk_vc_printf("TEST INCORRECTLY PASSED\n");
    incorrect++;
  } else {
    nk_vc_printf("TEST CORRECTLY FAILED\n");
    correct++;
  }
  nk_vc_printf("--------------------------------------------------\n");

  nk_vc_printf("\ncheckdisk_corrupt7.img\n");
  wtfs_reattach(fs, "checkdisk_corrupt7");
  if (wtfs_checkdisk(buf, priv) == 0) {
    nk_vc_printf("TEST INCORRECTLY PASSED\n");
    incorrect++;
  } else {
    nk_vc_printf("TEST CORRECTLY FAILED\n");
    correct++;
  }
  nk_vc_printf("--------------------------------------------------\n");

  nk_vc_printf("\ncheckdisk_corrupt8.img\n");
  wtfs_reattach(fs, "checkdisk_corrupt8");
  if (wtfs_checkdisk(buf, priv) == 0) {
    nk_vc_printf("TEST INCORRECTLY PASSED\n");
    incorrect++;
  } else {
    nk_vc_printf("TEST CORRECTLY FAILED\n");
    correct++;
  }
  nk_vc_printf("--------------------------------------------------\n");

  nk_vc_printf("\ncheckdisk_corrupt9.img\n");
  wtfs_reattach(fs, "checkdisk_corrupt9");
  if (wtfs_checkdisk(buf, priv) == 0) {
    nk_vc_printf("TEST INCORRECTLY PASSED\n");
    incorrect++;
  } else {
    nk_vc_printf("TEST CORRECTLY FAILED\n");
    correct++;
  }
  nk_vc_printf("--------------------------------------------------\n");

  nk_vc_printf("\n##################################################\n");
  nk_vc_printf("# CHECKDISK TESTS COMPLETE (%d of %d correct)\n", correct, (incorrect+correct));
  nk_vc_printf("##################################################\n");

  return 0;
}

// ========================================
// BITMAP LAYER UNIT TESTS
// ========================================
int wtfs_bitmap_layer_unit_tests(char *buf, void *priv) {
  // CS 3281: this test changes its disk images in place, so a second run in the
  // same boot would fail even for correct code. Say so instead of running.
  static int already_run = 0;
  if (already_run) {
    nk_vc_printf("This test was already run in this boot and changed its disk images.\n");
    nk_vc_printf("Quit QEMU and ./run again before you repeat it.\n");
    return 0;
  }
  already_run = 1;


  int test_failed = 0;
  nk_vc_printf("Running Bitmap Layer Unit Tests!\n");

  // Initialize pointers for the test
  struct wtfs_state *s = NULL;
  uint8_t *data_block_bitmap = NULL;

  if (get_state(&s)) {
    test_failed = 1;
    goto bitmap_clean_up;

    nk_vc_printf("Failed to get state\n");
  }

  // A blank disk image is used for this test
  wtfs_reattach(s, "blankunit");

  data_block_bitmap = (uint8_t *)malloc(BLOCK_SIZE);
  if (data_block_bitmap == NULL) {
    ERROR("Error allocating memory for data block bitmap\n");
    test_failed = 1;
    goto bitmap_clean_up;
  }

  // Call reserve_bit_in_bitmap 4096 times (fill the bitmap)
  nk_vc_printf(
      "-> Reserving all bits in the bitmap with reserve_bit_in_bitmap()\n");
  for (int i = 0; i < BLOCK_SIZE * 8; i++) {
    int bit_offset = reserve_bit_in_bitmap(s, DATA_BLOCK_BITMAP_SECTOR);

    if (bit_offset != i) {
      ERROR("Bit offset is not as expected :( Expected "
            "%d, got %d\n",
            i, bit_offset);
      test_failed = 1;
      goto bitmap_clean_up;
    }
  }

  // Read the bitmap from disk
  if (read_block(s, DATA_BLOCK_BITMAP_SECTOR, data_block_bitmap) == -1) {
    ERROR("Error reading datablock bitmap\n");
    test_failed = 1;
    goto bitmap_clean_up;
  }

  // Check that the bitmap is full
  nk_vc_printf("-> Checking that the bitmap is full\n");
  for (int i = 0; i < BLOCK_SIZE * 8; i++) {
    if (check_bitmap_bit(data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR, i, 1) ==
        -1) {
      test_failed = 1;
      goto bitmap_clean_up;
    }
  }

  // Free select bits in the bitmap
  int list_of_bits[5] = {0, 68, 69, 3008, 4095};

  // Free the list of selected bits
  nk_vc_printf("-> Freeing select bits in the bitmap\n");
  for (int i = 0; i < 5; i++) {
    if (free_bit_in_bitmap(s, list_of_bits[i], DATA_BLOCK_BITMAP_SECTOR) ==
        -1) {
      ERROR("Error freeing bit in Inode bitmap\n");
      test_failed = 1;
      goto bitmap_clean_up;
    }

    if (read_block(s, DATA_BLOCK_BITMAP_SECTOR, data_block_bitmap) == -1) {
      ERROR("Error reading datablock bitmap\n");
      test_failed = 1;
      goto bitmap_clean_up;
    }

    if (check_bitmap_bit(data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR,
                         list_of_bits[i], 0) == -1) {
      test_failed = 1;
      goto bitmap_clean_up;
    }
  }

  // Call reserve_bit_in_bitmap 5 times and expect a filled bitmap with correct
  // indices.
  nk_vc_printf("-> Reserving the previously freed bits in the bitmap\n");
  for (int i = 0; i < 5; i++) {
    int bit_offset = reserve_bit_in_bitmap(s, DATA_BLOCK_BITMAP_SECTOR);

    if (bit_offset != list_of_bits[i]) {
      ERROR("Bit offset is not as expected :( Expected %d, got %d\n",
            list_of_bits[i], bit_offset);
      test_failed = 1;
      goto bitmap_clean_up;
    }
  }

  // Read the bitmap from disk
  if (read_block(s, DATA_BLOCK_BITMAP_SECTOR, data_block_bitmap) == -1) {
    ERROR("Error reading datablock bitmap\n");
    test_failed = 1;
    goto bitmap_clean_up;
  }

  // Check that the bitmap is full again
  nk_vc_printf("-> Checking that the bitmap is full again\n");
  for (int i = 0; i < BLOCK_SIZE * 8; i++) {
    if (check_bitmap_bit(data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR, i, 1) ==
        -1) {
      test_failed = 1;
      goto bitmap_clean_up;
    }
  }

  // Call reserve_bit_in_bitmap 1 more time (a 6th time) and ensure failure
  nk_vc_printf("-> Reserving a bit in a full bitmap (expect failure)\n");
  int bit_offset = reserve_bit_in_bitmap(s, DATA_BLOCK_BITMAP_SECTOR);
  if (bit_offset != -1) {
    ERROR("Did not error on reserving from a full bitmap\n");
    test_failed = 1;
    goto bitmap_clean_up;
  }

bitmap_clean_up:
  free(data_block_bitmap);

  if (test_failed) {
    nk_vc_printf("Failed Bitmap Layer Unit Tests\n");
  } else {
    nk_vc_printf("Survived Bitmap Layer Unit Tests\n");
  }

  return 0;
}

// ========================================
// INODE LAYER UNIT TESTS
// ========================================
// CS 3281: the names of the seven cases, in the order the test runs them
static const char *const inode_case_names[] = {"1a", "1b", "2a", "2b",
                                               "2c", "3a", "3b"};

// CS 3281: does the case with this name run? `only` is the case that was named
// on the command line, or NULL when none was named: then all seven cases run.
static int inode_case_wanted(const char *only, const char *name) {
  return only == NULL || strncmp(only, name, 2) == 0;
}

int wtfs_inode_layer_unit_tests(char *buf, void *priv) {
  // CS 3281: "wtfs-test-unit-inode 2b" runs only Case 2b, which helps when an
  // earlier case stops the kernel. Without a case name all seven cases run.
  const char *only = NULL;
  const char *arg = buf;
  while (*arg != 0 && (unsigned char)*arg <= ' ') {
    arg++; // blanks in front of the command
  }
  while ((unsigned char)*arg > ' ') {
    arg++; // the command itself
  }
  while (*arg != 0 && (unsigned char)*arg <= ' ') {
    arg++; // blanks in front of the case name
  }
  if (*arg != 0) {
    for (int i = 0; i < 7; i++) {
      if (strncmp(arg, inode_case_names[i], 2) == 0) {
        const char *rest = arg + 2;
        while (*rest != 0 && (unsigned char)*rest <= ' ') {
          rest++; // blanks after the case name
        }
        if (*rest == 0) {
          only = inode_case_names[i]; // one known name and nothing after it
        }
      }
    }
    if (only == NULL) {
      nk_vc_printf("No inode case named %s; the cases are 1a 1b 2a 2b 2c 3a 3b\n", arg);
      return 0;
    }
  }

  // CS 3281: this test changes its disk images in place, so a second run in the
  // same boot would fail even for correct code. Say so instead of running.
  static int already_run = 0;
  if (already_run) {
    nk_vc_printf("This test was already run in this boot and changed its disk images.\n");
    nk_vc_printf("Quit QEMU and ./run again before you repeat it.\n");
    return 0;
  }
  already_run = 1;

  int test_failed = 0;  // set by the case that is running
  int cases_failed = 0; // CS 3281: the seven cases are judged independently
  // CS 3281: Cases 3a and 3b both compare against these block numbers. They are
  // declared here so that they are set whichever cases run.
  uint32_t expected_block_nums[] = {270,  519,  776,  1033,
                                    1290, 1547, 1804, 2062};
  nk_vc_printf("Running Inode Layer Unit Tests!\n");

  uint16_t *expected_indirect_block = (uint16_t *)malloc(BLOCK_SIZE);

  if (expected_indirect_block == NULL) {
    ERROR("Error allocating memory for expected indirect block\n");
    test_failed = 1;
    goto inode_clean_up;
  }

  // Initialize pointers for the test
  struct wtfs_state *s = NULL;

  if (get_state(&s)) {
    test_failed = 1;
    goto inode_clean_up;

    nk_vc_printf("Failed to get state\n");
  }

  // ------------------------------------------------
  // Case 1a: Transition to large mode from maxed out small mode
  // ------------------------------------------------
  char *test = "[Case 1a]";
  if (!inode_case_wanted(only, "1a")) {
    goto inode_case_1a_skipped;
  }
  nk_vc_printf("-> Inode Layer Unit Test %s\n", test);
  wtfs_reattach(s, "inode_layer_unit_test_1a");

  // Extract the inode
  struct inode inode;
  if (read_inode(s, 2, &inode) == -1) {
    ERROR("%s Error reading inode\n", test);
    test_failed = 1;
    goto inode_case_1a_done;
  }

  uint32_t original_size = inode.i_size;

  uint16_t data_block_num =
      999; // Arbitrary free data block, since this doesn't test the file layer
           // Bringing in the bitmap layer with alloc_block would also violate
           // unit test principles
  uint32_t size_update =
      420; // Arbitrary size update reflecting valid bytes of new block.

  // Call the function under test
  if (add_block_to_inode(s, &inode, data_block_num, size_update) == -1) {
    ERROR("%s Error calling add_block_to_inode()\n", test);
    test_failed = 1;
    goto inode_case_1a_done;
  }

  // Write inode back to disk
  if (write_inode(s, 2, &inode) == -1) {
    ERROR("%s Error writing inode back to disk\n", test);
    test_failed = 1;
    goto inode_case_1a_done;
  }

  // Check inode mode
  if (!(inode.i_mode & ILARG)) {
    ERROR("%s Inode mode not updated correctly\n", test);
    test_failed = 1;
    goto inode_case_1a_done;
  }

  // Check that the inode only contains the indirect block
  uint32_t indirect_block_num = 269; // Next expected free block to be allocated
                                     // according to the disk image

  if (inode.i_addr[0] != indirect_block_num) {
    ERROR("%s Inode not updated correctly\n", test);
    test_failed = 1;
    goto inode_case_1a_done;
  }

  for (int i = 1; i < 8; i++) {
    if (inode.i_addr[i] != 0) {
      ERROR("%s Inode not updated correctly\n", test);
      test_failed = 1;
      goto inode_case_1a_done;
    }
  }

  // Check that the indirect block contains the data block #'s
  memset(expected_indirect_block, 0, BLOCK_SIZE);

  for (int i = 0; i < 8; i++) {
    expected_indirect_block[i] = indirect_block_num - 8 + i;
  }
  expected_indirect_block[8] = data_block_num;

  if (check_indirect_block(s, indirect_block_num, expected_indirect_block, 0) ==
      -1) {
    ERROR("%s Indirect block not updated correctly\n", test);
    test_failed = 1;
    goto inode_case_1a_done;
  }

  // Check the size of the inode is updated correctly
  if (inode.i_size != original_size + size_update) {
    ERROR("%s Inode size not updated correctly\n", test);
    test_failed = 1;
    goto inode_case_1a_done;
  }

inode_case_1a_done:
  // CS 3281: report this case and go on. Every case starts from its own disk
  // image, so a case that fails does not affect the cases after it.
  if (test_failed) {
    nk_vc_printf("=> %s FAILED\n", test);
    cases_failed++;
    test_failed = 0;
  } else {
    nk_vc_printf("=> %s passed\n", test);
  }
inode_case_1a_skipped:

  // ------------------------------------------------
  // Case 1b: Small mode with a free slot, store the block number in the inode
  // ------------------------------------------------
  test = "[Case 1b]";
  if (!inode_case_wanted(only, "1b")) {
    goto inode_case_1b_skipped;
  }
  nk_vc_printf("-> Inode Layer Unit Test %s\n", test);
  wtfs_reattach(s, "inode_layer_unit_test_1b");

  // Extract the inode
  if (read_inode(s, 2, &inode) == -1) {
    ERROR("%s Error reading inode\n", test);
    test_failed = 1;
    goto inode_case_1b_done;
  }

  original_size = inode.i_size;

  data_block_num = 999; // Arbitrary free data block, since this doesn't test
                        // the file layer Bringing in the bitmap layer with
                        // alloc_block() would also violate unit test principles
  size_update =
      420; // Arbitrary size update reflecting valid bytes of new block.

  // Call the function under test
  if (add_block_to_inode(s, &inode, data_block_num, size_update) == -1) {
    ERROR("%s Error calling add_block_to_inode()\n", test);
    test_failed = 1;
    goto inode_case_1b_done;
  }

  // Write inode back to disk for debug printing if needed
  if (write_inode(s, 2, &inode) == -1) {
    ERROR("%s Error writing inode back to disk\n", test);
    test_failed = 1;
    goto inode_case_1b_done;
  }

  // Check inode mode
  if (inode.i_mode & ILARG) {
    ERROR("%s Inode mode incorrect\n", test);
    test_failed = 1;
    goto inode_case_1b_done;
  }

  // Check that the inode contains the correct block #'s
  for (int i = 0; i < 6; i++) {
    if (inode.i_addr[i] != 261 + i) {
      ERROR("%s Inode block numbers not updated correctly\n", test);
      test_failed = 1;
      goto inode_case_1b_done;
    }
  }
  if (inode.i_addr[6] != data_block_num) {
    ERROR("%s Inode block numbers not updated correctly\n", test);
    test_failed = 1;
    goto inode_case_1b_done;
  }
  if (inode.i_addr[7] != 0) {
    ERROR("%s Inode block numbers not updated correctly\n", test);
    test_failed = 1;
    goto inode_case_1b_done;
  }

  // Check the size of the inode is updated correctly
  if (inode.i_size != original_size + size_update) {
    ERROR("%s Inode size not updated correctly\n", test);
    test_failed = 1;
    goto inode_case_1b_done;
  }

inode_case_1b_done:
  // CS 3281: report this case and go on. Every case starts from its own disk
  // image, so a case that fails does not affect the cases after it.
  if (test_failed) {
    nk_vc_printf("=> %s FAILED\n", test);
    cases_failed++;
    test_failed = 0;
  } else {
    nk_vc_printf("=> %s passed\n", test);
  }
inode_case_1b_skipped:

  // ------------------------------------------------
  // Case 2a: Large mode, all 7 indirect blocks full, start the doubly indirect block
  // ------------------------------------------------
  test = "[Case 2a]";
  if (!inode_case_wanted(only, "2a")) {
    goto inode_case_2a_skipped;
  }
  nk_vc_printf("-> Inode Layer Unit Test %s\n", test);
  wtfs_reattach(s, "inode_layer_unit_test_2a");

  // Extract the inode
  if (read_inode(s, 2, &inode) == -1) {
    ERROR("%s Error reading inode\n", test);
    test_failed = 1;
    goto inode_case_2a_done;
  }

  original_size = inode.i_size;

  data_block_num =
      3333; // Arbitrary free data block, since this doesn't test
            // the file layer Bringing in the bitmap layer with
            // alloc_block() would also violate unit test principles
  size_update =
      420; // Arbitrary size update reflecting valid bytes of new block.

  // Call the function under test
  if (add_block_to_inode(s, &inode, data_block_num, size_update) == -1) {
    ERROR("%s Error calling add_block_to_inode()\n", test);
    test_failed = 1;
    goto inode_case_2a_done;
  }

  // Write inode back to disk for debugging
  if (write_inode(s, 2, &inode) == -1) {
    ERROR("%s Error writing inode back to disk\n", test);
    test_failed = 1;
    goto inode_case_2a_done;
  }

  // Check inode mode
  if (!(inode.i_mode & ILARG)) {
    ERROR("%s Inode mode incorrect\n", test);
    test_failed = 1;
    goto inode_case_2a_done;
  }

  // Check that the inode contains all previous indirect blocks and a doubly
  // indirect block #. 2 Cases: 1) Doubly indirect block comes before singly
  // indirect block 2) Doubly indirect block comes after singly indirect block
  uint32_t doubly_indirect_block_num_1 =
      1804 + 255 + 1; // Doubly comes before indirect
  uint32_t doubly_indirect_block_num_2 =
      1804 + 255 + 1 + 1; // Doubly comes after indirect

  bool doubly_indirect_block_first = false;

  uint32_t indirect_block_nums[] = {270, 519, 776, 1033, 1290, 1547, 1804};

  for (int i = 0; i < 7; i++) {
    if (inode.i_addr[i] != indirect_block_nums[i]) {
      ERROR("%s Inode block nums incorrectly altered\n", test);
      test_failed = 1;
      goto inode_case_2a_done;
    }
  }

  if (inode.i_addr[7] != doubly_indirect_block_num_1) {
    if (inode.i_addr[7] != doubly_indirect_block_num_2) {
      ERROR("%s Inode block nums incorrectly altered\n", test);
      test_failed = 1;
      goto inode_case_2a_done;
    }
  } else {
    doubly_indirect_block_first = true;
  }

  // Check that the doubly indirect block contains the correct indirect block
  memset(expected_indirect_block, 0, BLOCK_SIZE);

  if (doubly_indirect_block_first) {
    expected_indirect_block[0] = doubly_indirect_block_num_1 + 1;
    if (check_indirect_block(s, doubly_indirect_block_num_1,
                             expected_indirect_block, 0) == -1) {
      ERROR("%s Doubly indirect block not updated correctly\n", test);
      test_failed = 1;
      goto inode_case_2a_done;
    }
  } else {
    expected_indirect_block[0] = doubly_indirect_block_num_2 - 1;
    if (check_indirect_block(s, doubly_indirect_block_num_2,
                             expected_indirect_block, 0) == -1) {
      ERROR("%s Doubly indirect block not updated correctly\n", test);
      test_failed = 1;
      goto inode_case_2a_done;
    }
  }

  // Check that the indirect block contains the correct data block #.
  memset(expected_indirect_block, 0, BLOCK_SIZE);

  expected_indirect_block[0] = data_block_num;

  if (doubly_indirect_block_first) {
    if (check_indirect_block(s, doubly_indirect_block_num_1 + 1,
                             expected_indirect_block, 0) == -1) {
      ERROR("%s Doubly indirect block not updated correctly\n", test);
      test_failed = 1;
      goto inode_case_2a_done;
    }
  } else {
    if (check_indirect_block(s, doubly_indirect_block_num_2 - 1,
                             expected_indirect_block, 0) == -1) {
      ERROR("%s Doubly indirect block not updated correctly\n", test);
      test_failed = 1;
      goto inode_case_2a_done;
    }
  }

  // Check the size of the inode is updated correctly
  if (inode.i_size != original_size + size_update) {
    ERROR("%s Inode size not updated correctly\n", test);
    test_failed = 1;
    goto inode_case_2a_done;
  }

inode_case_2a_done:
  // CS 3281: report this case and go on. Every case starts from its own disk
  // image, so a case that fails does not affect the cases after it.
  if (test_failed) {
    nk_vc_printf("=> %s FAILED\n", test);
    cases_failed++;
    test_failed = 0;
  } else {
    nk_vc_printf("=> %s passed\n", test);
  }
inode_case_2a_skipped:

  // ------------------------------------------------
  // Case 2b: In large mode, add a new singly indirect block
  // ------------------------------------------------
  test = "[Case 2b]";
  if (!inode_case_wanted(only, "2b")) {
    goto inode_case_2b_skipped;
  }
  nk_vc_printf("-> Inode Layer Unit Test %s\n", test);
  wtfs_reattach(s, "inode_layer_unit_test_2b");

  // Extract the inode
  if (read_inode(s, 2, &inode) == -1) {
    ERROR("%s Error reading inode\n", test);
    test_failed = 1;
    goto inode_case_2b_done;
  }

  original_size = inode.i_size;

  data_block_num =
      1337; // Arbitrary free data block, since this doesn't test
            // the file layer Bringing in the bitmap layer with
            // alloc_block() would also violate unit test principles
  size_update =
      123; // Arbitrary size update reflecting valid bytes of new block.

  // Call the function under test
  if (add_block_to_inode(s, &inode, data_block_num, size_update) == -1) {
    ERROR("%s Error calling add_block_to_inode()\n", test);
    test_failed = 1;
    goto inode_case_2b_done;
  }

  // Write inode back to disk for debugging
  if (write_inode(s, 2, &inode) == -1) {
    ERROR("%s Error writing inode back to disk\n", test);
    test_failed = 1;
    goto inode_case_2b_done;
  }

  // Check inode mode
  if (!(inode.i_mode & ILARG)) {
    ERROR("%s Inode mode incorrect\n", test);
    test_failed = 1;
    goto inode_case_2b_done;
  }

  // Check that the inode contains the first indirect block and the new indirect
  // block
  indirect_block_num = 270 + 255 + 1 - 8;
  // 270 is first indirect block (8 blocks + 1 block past boundary + 1 indirect
  // block) 255 is for the 255 more data blocks in an indirect 1 is the for
  // indirect block -8 accounts for the first 8 data blocks in small mode
  // another +1 is ommitted (for unit testing) since we aren't allocating a
  // block for the additional data block

  if (inode.i_addr[0] != 270) {
    ERROR("%s Inode block nums incorrectly altered\n", test);
    test_failed = 1;
    goto inode_case_2b_done;
  }

  if (inode.i_addr[1] != indirect_block_num) {
    ERROR("%s New Inode block num incorrect\n", test);
    test_failed = 1;
    goto inode_case_2b_done;
  }

  for (int i = 2; i < 8; i++) {
    if (inode.i_addr[i] != 0) {
      ERROR("%s Inode block nums incorrectly altered\n", test);
      test_failed = 1;
      goto inode_case_2b_done;
    }
  }

  // Check that the indirect block contains the correct data block #.
  memset(expected_indirect_block, 0, BLOCK_SIZE);

  expected_indirect_block[0] = data_block_num;

  if (check_indirect_block(s, indirect_block_num, expected_indirect_block, 0) ==
      -1) {
    ERROR("%s Indirect block not updated correctly\n", test);
    test_failed = 1;
    goto inode_case_2b_done;
  }

  // Check the size of the inode is updated correctly
  if (inode.i_size != original_size + size_update) {
    ERROR("%s Inode size not updated correctly\n", test);
    test_failed = 1;
    goto inode_case_2b_done;
  }

inode_case_2b_done:
  // CS 3281: report this case and go on. Every case starts from its own disk
  // image, so a case that fails does not affect the cases after it.
  if (test_failed) {
    nk_vc_printf("=> %s FAILED\n", test);
    cases_failed++;
    test_failed = 0;
  } else {
    nk_vc_printf("=> %s passed\n", test);
  }
inode_case_2b_skipped:

  // ------------------------------------------------
  // Case 2c: In large mode, room in existing indirect block
  // ------------------------------------------------
  test = "[Case 2c]";
  if (!inode_case_wanted(only, "2c")) {
    goto inode_case_2c_skipped;
  }
  nk_vc_printf("-> Inode Layer Unit Test %s\n", test);
  wtfs_reattach(s, "inode_layer_unit_test_2c");

  // Extract the inode
  if (read_inode(s, 2, &inode) == -1) {
    ERROR("%s Error reading inode\n", test);
    test_failed = 1;
    goto inode_case_2c_done;
  }

  original_size = inode.i_size;

  data_block_num =
      1337; // Arbitrary free data block, since this doesn't test
            // the file layer. Bringing in the bitmap layer with
            // alloc_block() would also violate unit test principles
  size_update =
      456; // Arbitrary size update reflecting valid bytes of new block.

  // Call the function under test
  if (add_block_to_inode(s, &inode, data_block_num, size_update) == -1) {
    ERROR("%s Error calling add_block_to_inode()\n", test);
    test_failed = 1;
    goto inode_case_2c_done;
  }

  // Write inode back to disk for debugging
  if (write_inode(s, 2, &inode) == -1) {
    ERROR("%s Error writing inode back to disk\n", test);
    test_failed = 1;
    goto inode_case_2c_done;
  }

  // Check inode mode
  if (!(inode.i_mode & ILARG)) {
    ERROR("%s Inode mode incorrect\n", test);
    test_failed = 1;
    goto inode_case_2c_done;
  }

  indirect_block_num = 270;

  // Check that the inode contains only the first indirect block
  if (inode.i_addr[0] != indirect_block_num) {
    ERROR("%s Inode block nums incorrectly altered\n", test);
    test_failed = 1;
    goto inode_case_2c_done;
  }

  for (int i = 1; i < 8; i++) {
    if (inode.i_addr[i] != 0) {
      ERROR("%s Inode block nums incorrectly altered\n", test);
      test_failed = 1;
      goto inode_case_2c_done;
    }
  }

  // Check that the indirect block contains the correct data block #.
  memset(expected_indirect_block, 0, BLOCK_SIZE);

  for (int i = 0; i < 9; i++) {
    expected_indirect_block[i] = 261 + i;
  }
  expected_indirect_block[9] = data_block_num;

  if (check_indirect_block(s, indirect_block_num, expected_indirect_block, 0) ==
      -1) {
    ERROR("%s Indirect block not updated correctly\n", test);
    test_failed = 1;
    goto inode_case_2c_done;
  }

  // Check the size of the inode is updated correctly
  if (inode.i_size != original_size + size_update) {
    ERROR("%s Inode size not updated correctly\n", test);
    test_failed = 1;
    goto inode_case_2c_done;
  }

inode_case_2c_done:
  // CS 3281: report this case and go on. Every case starts from its own disk
  // image, so a case that fails does not affect the cases after it.
  if (test_failed) {
    nk_vc_printf("=> %s FAILED\n", test);
    cases_failed++;
    test_failed = 0;
  } else {
    nk_vc_printf("=> %s passed\n", test);
  }
inode_case_2c_skipped:

  // ------------------------------------------------
  // Case 3a: In large mode, doubly in use, need new indirect block
  // ------------------------------------------------
  test = "[Case 3a]";
  if (!inode_case_wanted(only, "3a")) {
    goto inode_case_3a_skipped;
  }
  nk_vc_printf("-> Inode Layer Unit Test %s\n", test);
  wtfs_reattach(s, "inode_layer_unit_test_3a");

  // Extract the inode
  if (read_inode(s, 2, &inode) == -1) {
    ERROR("%s Error reading inode\n", test);
    test_failed = 1;
    goto inode_case_3a_done;
  }

  original_size = inode.i_size;

  data_block_num =
      2468; // Arbitrary free data block, since this doesn't test
            // the file layer. Bringing in the bitmap layer with
            // alloc_block() would also violate unit test principles
  size_update =
      100; // Arbitrary size update reflecting valid bytes of new block.

  // Call the function under test
  if (add_block_to_inode(s, &inode, data_block_num, size_update) == -1) {
    ERROR("%s Error calling add_block_to_inode()\n", test);
    test_failed = 1;
    goto inode_case_3a_done;
  }

  // Write inode back to disk for debugging
  if (write_inode(s, 2, &inode) == -1) {
    ERROR("%s Error writing inode back to disk\n", test);
    test_failed = 1;
    goto inode_case_3a_done;
  }

  // Check inode mode
  if (!(inode.i_mode & ILARG)) {
    ERROR("%s Inode mode incorrect\n", test);
    test_failed = 1;
    goto inode_case_3a_done;
  }

  // Check that the inode contains the same indirect blocks and doubly indirect
  // block unaltered

  for (int i = 0; i < 8; i++) {
    if (inode.i_addr[i] != expected_block_nums[i]) {
      ERROR("%s Inode block nums incorrectly altered\n", test);
      test_failed = 1;
      goto inode_case_3a_done;
    }
  }

  // Check that the doubly indirect block contains the correct indirect block
  // #'s.
  memset(expected_indirect_block, 0, BLOCK_SIZE);

  expected_indirect_block[0] = expected_block_nums[7] - 1;
  expected_indirect_block[1] =
      expected_block_nums[7] - 1 + 255 + 1 +
      1; // 2061 is first indirect block, 255 more data blocks, 1 for
         // indirect block, +1 to account for the doubly block itself

  if (check_indirect_block(s, expected_block_nums[7], expected_indirect_block,
                           0) == -1) {
    ERROR("%s Doubly indirect block not updated correctly\n", test);
    test_failed = 1;
    goto inode_case_3a_done;
  }

  // Check that the new indirect block contains the correct data block #.
  memset(expected_indirect_block, 0, BLOCK_SIZE);

  expected_indirect_block[0] = data_block_num;

  if (check_indirect_block(s, expected_block_nums[7] - 1 + 255 + 1 + 1,
                           expected_indirect_block, 0) == -1) {
    ERROR("%s Indirect block not updated correctly\n", test);
    test_failed = 1;
    goto inode_case_3a_done;
  }

  // Check the size of the inode is updated correctly
  if (inode.i_size != original_size + size_update) {
    ERROR("%s Inode size not updated correctly\n", test);
    test_failed = 1;
    goto inode_case_3a_done;
  }

inode_case_3a_done:
  // CS 3281: report this case and go on. Every case starts from its own disk
  // image, so a case that fails does not affect the cases after it.
  if (test_failed) {
    nk_vc_printf("=> %s FAILED\n", test);
    cases_failed++;
    test_failed = 0;
  } else {
    nk_vc_printf("=> %s passed\n", test);
  }
inode_case_3a_skipped:

  // ------------------------------------------------
  // Case 3b: In large mode, doubly in use, space in existing indirect block
  // ------------------------------------------------
  test = "[Case 3b]";
  if (!inode_case_wanted(only, "3b")) {
    goto inode_case_3b_skipped;
  }
  nk_vc_printf("-> Inode Layer Unit Test %s\n", test);
  wtfs_reattach(s, "inode_layer_unit_test_3b");

  // Extract the inode
  if (read_inode(s, 2, &inode) == -1) {
    ERROR("%s Error reading inode\n", test);
    test_failed = 1;
    goto inode_case_3b_done;
  }

  original_size = inode.i_size;

  data_block_num =
      3000; // Arbitrary free data block, since this doesn't test
            // the file layer. Bringing in the bitmap layer with
            // alloc_block() would also violate unit test principles
  size_update =
      42; // Arbitrary size update reflecting valid bytes of new block.

  // Call the function under test
  if (add_block_to_inode(s, &inode, data_block_num, size_update) == -1) {
    ERROR("%s Error calling add_block_to_inode()\n", test);
    test_failed = 1;
    goto inode_case_3b_done;
  }

  // Write inode back to disk for debugging
  if (write_inode(s, 2, &inode) == -1) {
    ERROR("%s Error writing inode back to disk\n", test);
    test_failed = 1;
    goto inode_case_3b_done;
  }

  // Check inode mode
  if (!(inode.i_mode & ILARG)) {
    ERROR("%s Inode mode incorrect\n", test);
    test_failed = 1;
    goto inode_case_3b_done;
  }

  for (int i = 0; i < 8; i++) {
    if (inode.i_addr[i] != expected_block_nums[i]) {
      ERROR("%s Inode block nums incorrectly altered\n", test);
      test_failed = 1;
      goto inode_case_3b_done;
    }
  }

  // Check that the doubly indirect block contains the correct indirect block #
  memset(expected_indirect_block, 0, BLOCK_SIZE);

  expected_indirect_block[0] = expected_block_nums[7] - 1;

  if (check_indirect_block(s, expected_block_nums[7], expected_indirect_block,
                           0) == -1) {
    ERROR("%s Doubly indirect incorrectly altered\n", test);
    test_failed = 1;
    goto inode_case_3b_done;
  }

  // Check that the existing indirect block contains the correct data block #'s.
  memset(expected_indirect_block, 0, BLOCK_SIZE);

  expected_indirect_block[0] = expected_block_nums[7] - 2;
  expected_indirect_block[1] = data_block_num;

  if (check_indirect_block(s, expected_block_nums[7] - 1,
                           expected_indirect_block, 0) == -1) {
    ERROR("%s Indirect block not updated correctly\n", test);
    test_failed = 1;
    goto inode_case_3b_done;
  }

  // Check the size of the inode is updated correctly
  if (inode.i_size != original_size + size_update) {
    ERROR("%s Inode size not updated correctly\n", test);
    test_failed = 1;
    goto inode_case_3b_done;
  }

inode_case_3b_done:
  // CS 3281: report this case and go on. Every case starts from its own disk
  // image, so a case that fails does not affect the cases after it.
  if (test_failed) {
    nk_vc_printf("=> %s FAILED\n", test);
    cases_failed++;
    test_failed = 0;
  } else {
    nk_vc_printf("=> %s passed\n", test);
  }
inode_case_3b_skipped:

inode_clean_up:
  free(expected_indirect_block);

  if (only != NULL && !test_failed) {
    // CS 3281: one case alone gives no verdict on the whole test
    nk_vc_printf("Only Case %s was run\n", only);
  } else if (test_failed || cases_failed) {
    nk_vc_printf("Failed Inode Layer Unit Tests\n");
  } else {
    nk_vc_printf("Survived Inode Layer Unit Tests\n");
  }

  return 0;
}

int wtfs_file_layer_unit_tests(char *buf, void *priv) {
  // CS 3281: this test changes its disk images in place, so a second run in the
  // same boot would fail even for correct code. Say so instead of running.
  static int already_run = 0;
  if (already_run) {
    nk_vc_printf("This test was already run in this boot and changed its disk images.\n");
    nk_vc_printf("Quit QEMU and ./run again before you repeat it.\n");
    return 0;
  }
  already_run = 1;


  int test_failed = 0;
  nk_vc_printf("Running File Layer Unit Tests!\n");

  // Initialize pointers for the test
  struct wtfs_state *s = NULL;

  if (get_state(&s)) {
    test_failed = 2;
    goto file_clean_up;

    nk_vc_printf("Failed to get state\n");
  }

  uint8_t *expected_data_block_bitmap = (uint8_t *)malloc(BLOCK_SIZE);
  if (expected_data_block_bitmap == NULL) {
    ERROR("Error allocating memory for data block bitmap\n");
    test_failed = 2;
    goto file_clean_up;
  }

  struct inode expected_inode;

  wtfs_reattach(s, "file_layer_unit_test_expand");

  // ------------------------------------------------
  // Test 1: Try expanding past the limit (should fail)
  // ------------------------------------------------
  char *test = "[Expand past limit failure]";
  nk_vc_printf("-> File Layer Unit Test: %s\n", test);
  struct inode inode;

  if (read_inode(s, 2, &inode) == -1) {
    ERROR("%s Error reading inode\n", test);
    test_failed = 1;
    goto file_clean_up;
  }

  if (truncate_file(s, &inode, 2, 4078 * BLOCK_SIZE + 1) != -1) {
    ERROR("%s Did not error on expanding past limit\n", test);
    test_failed = 1;
    goto file_clean_up;
  } // 4078 * BLOCK SIZE is limit

  // ------------------------------------------------
  // Test 2: Expand from 0, new blocks required
  // ------------------------------------------------
  test = "[Expand from zero]";
  nk_vc_printf("-> File Layer Unit Test: %s\n", test);

  uint32_t update_size = 2 * BLOCK_SIZE + (BLOCK_SIZE / 2);

  if (truncate_file(s, &inode, 2, update_size) == -1) {
    ERROR("%s Error expanding file\n", test);
    test_failed = 1;
    goto file_clean_up;
  }

  // Check bitmap for correct allocation of 3 new blocks
  if (read_block(s, DATA_BLOCK_BITMAP_SECTOR, expected_data_block_bitmap) ==
      -1) {
    ERROR("%s Error reading data block bitmap\n", test);
    test_failed = 1;
    goto file_clean_up;
  }

  for (int i = 0; i < 4096; i++) {
    if (i < 4) { // 1st block is for dirents, 2-4 are new blocks
      if (check_bitmap_bit(expected_data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR,
                           i, 1) == -1) {
        ERROR("%s Data block bitmap not updated correctly\n", test);
        test_failed = 1;
        goto file_clean_up;
      }
    } else {
      if (check_bitmap_bit(expected_data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR,
                           i, 0) == -1) {
        ERROR("%s Data block bitmap not updated correctly\n", test);
        test_failed = 1;
        goto file_clean_up;
      }
    }
  }

  // Check inode for correct block additions
  memset(&expected_inode, 0, sizeof(struct inode));
  expected_inode.i_mode = (IALLOC);
  expected_inode.i_uid = 0;
  expected_inode.i_gid = 0;
  expected_inode.i_size = update_size;
  expected_inode.i_addr[0] = 261;
  expected_inode.i_addr[1] = 262;
  expected_inode.i_addr[2] = 263;
  for (int i = 3; i < 8; i++) {
    expected_inode.i_addr[i] = 0;
  }
  expected_inode.i_atime[0] = 0;
  expected_inode.i_atime[1] = 0;
  expected_inode.i_mtime[0] = 0;
  expected_inode.i_mtime[1] = 0;

  if (check_inode(s, 2, &expected_inode, 0) == -1) {
    ERROR("%s Inode not updated correctly. truncate_file() is provided, so "
          "check your Task 2 and Task 3 code\n",
          test);
    test_failed = 1;
    goto file_clean_up;
  }

  // ------------------------------------------------
  // Test 3: Expand, no new blocks required
  // ------------------------------------------------
  test = "[Expand without new blocks]";
  nk_vc_printf("-> File Layer Unit Test: %s\n", test);

  update_size = update_size + (BLOCK_SIZE / 2);

  if (truncate_file(s, &inode, 2, update_size) == -1) {
    ERROR("%s Error expanding file\n", test);
    test_failed = 1;
    goto file_clean_up;
  }

  // Check bitmap for correct allocation of 3 previous blocks
  if (read_block(s, DATA_BLOCK_BITMAP_SECTOR, expected_data_block_bitmap) ==
      -1) {
    ERROR("%s Error reading data block bitmap\n", test);
    test_failed = 1;
    goto file_clean_up;
  }

  for (int i = 0; i < 4096; i++) {
    if (i < 4) {
      if (check_bitmap_bit(expected_data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR,
                           i, 1) == -1) {
        ERROR("%s Data block bitmap incorrectly updated\n", test);
        test_failed = 1;
        goto file_clean_up;
      }
    } else {
      if (check_bitmap_bit(expected_data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR,
                           i, 0) == -1) {
        ERROR("%s Data block bitmap incorrectly updated\n", test);
        test_failed = 1;
        goto file_clean_up;
      }
    }
  }

  // Check inode for correctness
  memset(&expected_inode, 0, sizeof(struct inode));
  expected_inode.i_mode = (IALLOC);
  expected_inode.i_uid = 0;
  expected_inode.i_gid = 0;
  expected_inode.i_size = update_size;
  expected_inode.i_addr[0] = 261;
  expected_inode.i_addr[1] = 262;
  expected_inode.i_addr[2] = 263;
  for (int i = 3; i < 8; i++) {
    expected_inode.i_addr[i] = 0;
  }
  expected_inode.i_atime[0] = 0;
  expected_inode.i_atime[1] = 0;
  expected_inode.i_mtime[0] = 0;
  expected_inode.i_mtime[1] = 0;

  if (check_inode(s, 2, &expected_inode, 0) == -1) {
    ERROR("%s Inode not updated correctly. truncate_file() is provided, so "
          "check your Task 2 and Task 3 code\n",
          test);
    test_failed = 1;
    goto file_clean_up;
  }

  // ------------------------------------------------
  // Test 4: Expand, small mode to large mode
  // ------------------------------------------------
  test = "[Expand to large mode]";
  nk_vc_printf("-> File Layer Unit Test: %s\n", test);

  update_size = 8 * BLOCK_SIZE + (BLOCK_SIZE / 2);

  if (truncate_file(s, &inode, 2, update_size) == -1) {
    ERROR("%s Error expanding file\n", test);
    test_failed = 1;
    goto file_clean_up;
  }

  // Check bitmap for correct allocation of 9 data blocks + 1 indirect block
  if (read_block(s, DATA_BLOCK_BITMAP_SECTOR, expected_data_block_bitmap) ==
      -1) {
    ERROR("%s Error reading data block bitmap\n", test);
    test_failed = 1;
    goto file_clean_up;
  }

  for (int i = 0; i < 4096; i++) {
    if (i < 11) { // 1st block is for dirents, 2-10 are new blocks, 11 is for
                  // indirect block
      if (check_bitmap_bit(expected_data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR,
                           i, 1) == -1) {
        ERROR("%s Data block bitmap not updated correctly\n", test);
        test_failed = 1;
        goto file_clean_up;
      }
    } else {
      if (check_bitmap_bit(expected_data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR,
                           i, 0) == -1) {
        ERROR("%s Data block bitmap not updated correctly\n", test);
        test_failed = 1;
        goto file_clean_up;
      }
    }
  }

  // Check inode for correctness
  memset(&expected_inode, 0, sizeof(struct inode));
  expected_inode.i_mode = (IALLOC | ILARG);
  expected_inode.i_uid = 0;
  expected_inode.i_gid = 0;
  expected_inode.i_size = update_size;
  expected_inode.i_addr[0] = 270;
  for (int i = 1; i < 8; i++) {
    expected_inode.i_addr[i] = 0;
  }
  expected_inode.i_atime[0] = 0;
  expected_inode.i_atime[1] = 0;
  expected_inode.i_mtime[0] = 0;
  expected_inode.i_mtime[1] = 0;

  if (check_inode(s, 2, &expected_inode, 0) == -1) {
    ERROR("%s Inode not updated correctly. truncate_file() is provided, so "
          "check your Task 2 and Task 3 code\n",
          test);
    test_failed = 1;
    goto file_clean_up;
  }

  // ------------------------------------------------
  // Test 5: Expand, large mode, doubly indirect block required
  // ------------------------------------------------
  test = "[Expand to use doubly indirect block]";
  nk_vc_printf("-> File Layer Unit Test: %s\n", test);

  update_size = 7 * 256 * BLOCK_SIZE + (BLOCK_SIZE / 4);

  if (truncate_file(s, &inode, 2, update_size) == -1) {
    ERROR("%s Error expanding file\n", test);
    test_failed = 1;
    goto file_clean_up;
  }

  // Check bitmap for correct allocation of 7 * 256 + 1 data blocks + 8 indirect
  // blocks + 1 doubly indirect
  if (read_block(s, DATA_BLOCK_BITMAP_SECTOR, expected_data_block_bitmap) ==
      -1) {
    ERROR("%s Error reading data block bitmap\n", test);
    test_failed = 1;
    goto file_clean_up;
  }

  for (int i = 0; i < 4096; i++) {
    if (i <
        7 * 256 + 1 + 8 + 1 + 1) { // An extra block for the dirent block 260
      if (check_bitmap_bit(expected_data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR,
                           i, 1) == -1) {
        ERROR("%s Data block bitmap not updated correctly\n", test);
        test_failed = 1;
        goto file_clean_up;
      }
    } else {
      if (check_bitmap_bit(expected_data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR,
                           i, 0) == -1) {
        ERROR("%s Data block bitmap not updated correctly\n", test);
        test_failed = 1;
        goto file_clean_up;
      }
    }
  }

  // Check inode for correctness
  memset(&expected_inode, 0, sizeof(struct inode));
  expected_inode.i_mode = (IALLOC | ILARG);
  expected_inode.i_uid = 0;
  expected_inode.i_gid = 0;
  expected_inode.i_size = update_size;
  expected_inode.i_addr[0] = 270; // First indirect block after transition from
                                  // 8 data blocks in small mode
  expected_inode.i_addr[1] =
      270 + 255 + 1 + 1 - 8; // 255 more data blocks,
                             // 1 for data block past boundary, +1
                             // for the new indirect block
  expected_inode.i_addr[2] = 519 + 255 + 1 + 1;
  expected_inode.i_addr[3] = 776 + 255 + 1 + 1;
  expected_inode.i_addr[4] = 1033 + 255 + 1 + 1;
  expected_inode.i_addr[5] = 1290 + 255 + 1 + 1;
  expected_inode.i_addr[6] = 1547 + 255 + 1 + 1;
  expected_inode.i_addr[7] =
      1804 + 255 + 1 + 1 + 1; // Indirect allocated before doubly indirect
  expected_inode.i_atime[0] = 0;
  expected_inode.i_atime[1] = 0;
  expected_inode.i_mtime[0] = 0;
  expected_inode.i_mtime[1] = 0;

  if (check_inode(s, 2, &expected_inode, 0) == -1) {
    expected_inode.i_addr[7] =
        1804 + 255 + 1 + 1; // Indirect allocated after doubly indirect
    if (check_inode(s, 2, &expected_inode, 0) == -1) {
      ERROR("%s Inode not updated correctly. truncate_file() is provided, so "
            "check your Task 2 and Task 3 code\n",
            test);
      test_failed = 1;
      goto file_clean_up;
    }
  }

  // ------------------------------------------------
  // Test 6: Expand to absolute limit
  // ------------------------------------------------
  test = "[Expand to limit]";
  nk_vc_printf("-> File Layer Unit Test: %s\n", test);

  update_size = 4078 * BLOCK_SIZE;

  if (truncate_file(s, &inode, 2, update_size) == -1) {
    ERROR("%s Error expanding file\n", test);
    test_failed = 1;
    goto file_clean_up;
  }

  // Check bitmap for correct allocation of all 4096 data blocks
  if (read_block(s, DATA_BLOCK_BITMAP_SECTOR, expected_data_block_bitmap) ==
      -1) {
    ERROR("%s Error reading data block bitmap\n", test);
    test_failed = 1;
    goto file_clean_up;
  }

  for (int i = 0; i < 4096; i++) {
    if (check_bitmap_bit(expected_data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR,
                         i, 1) == -1) {
      ERROR("%s Data block bitmap not updated correctly\n", test);
      test_failed = 1;
      goto file_clean_up;
    }
  }

  // Check inode for correctness
  memset(&expected_inode, 0, sizeof(struct inode));
  expected_inode.i_mode = (IALLOC | ILARG);
  expected_inode.i_uid = 0;
  expected_inode.i_gid = 0;
  expected_inode.i_size = update_size;
  expected_inode.i_addr[0] = 270; // First indirect block after transition from
                                  // 8 data blocks in small mode
  expected_inode.i_addr[1] =
      270 + 255 + 1 + 1 - 8; // 255 more data blocks,
                             // 1 for data block past boundary, +1
                             // for the new indirect block
  expected_inode.i_addr[2] = 519 + 255 + 1 + 1;
  expected_inode.i_addr[3] = 776 + 255 + 1 + 1;
  expected_inode.i_addr[4] = 1033 + 255 + 1 + 1;
  expected_inode.i_addr[5] = 1290 + 255 + 1 + 1;
  expected_inode.i_addr[6] = 1547 + 255 + 1 + 1;
  expected_inode.i_addr[7] =
      1804 + 255 + 1 + 1 + 1; // Indirect allocated before doubly indirect
  expected_inode.i_atime[0] = 0;
  expected_inode.i_atime[1] = 0;
  expected_inode.i_mtime[0] = 0;
  expected_inode.i_mtime[1] = 0;

  if (check_inode(s, 2, &expected_inode, 0) == -1) {
    expected_inode.i_addr[7] =
        1804 + 255 + 1 + 1; // Indirect allocated after doubly indirect
    if (check_inode(s, 2, &expected_inode, 0) == -1) {
      ERROR("%s Inode not updated correctly. truncate_file() is provided, so "
            "check your Task 2 and Task 3 code\n",
            test);
      test_failed = 1;
      goto file_clean_up;
    }
  }

  // ------------------------------------------------
  // TRANSITION TO SHRINKING
  // ------------------------------------------------
  wtfs_reattach(s, "file_layer_unit_test_shrink");

  // ------------------------------------------------
  // Test 7: Shrink file within doubly indirect block
  // ------------------------------------------------
  test = "[Shrink file from limit]";
  nk_vc_printf("-> File Layer Unit Test: %s\n", test);

  update_size = 7 * 256 * BLOCK_SIZE + (BLOCK_SIZE / 2);

  if (truncate_file(s, &inode, 2, update_size) == -1) {
    ERROR("%s Error shrinking file\n", test);
    test_failed = 1;
    goto file_clean_up;
  }

  // Check bitmap for correct deallocation of data blocks
  if (read_block(s, DATA_BLOCK_BITMAP_SECTOR, expected_data_block_bitmap) ==
      -1) {
    ERROR("%s Error reading data block bitmap\n", test);
    test_failed = 1;
    goto file_clean_up;
  }

  for (int i = 0; i < 4096; i++) {
    if (i < 1803) { // 1 dirent block, 7 * 256 + 1 data blocks, 8 indirect
                    // blocks, 1 doubly indirect block
      if (check_bitmap_bit(expected_data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR,
                           i, 1) == -1) {
        ERROR("%s Data block bitmap not updated correctly\n", test);
        test_failed = 1;
        goto file_clean_up;
      }
    } else {
      if (check_bitmap_bit(expected_data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR,
                           i, 0) == -1) {
        ERROR("%s Data block bitmap not updated correctly\n", test);
        test_failed = 1;
        goto file_clean_up;
      }
    }
  }

  // Check inode for correctness
  memset(&expected_inode, 0, sizeof(struct inode));
  expected_inode.i_mode = (IALLOC | ILARG);
  expected_inode.i_uid = 0;
  expected_inode.i_gid = 0;
  expected_inode.i_size = update_size;
  expected_inode.i_addr[0] = 270; // First indirect block after transition from
                                  // 8 data blocks in small mode
  expected_inode.i_addr[1] =
      270 + 255 + 1 + 1 - 8; // 255 more data blocks,
                             // 1 for data block past boundary, +1
                             // for the new indirect block
  expected_inode.i_addr[2] = 519 + 255 + 1 + 1;
  expected_inode.i_addr[3] = 776 + 255 + 1 + 1;
  expected_inode.i_addr[4] = 1033 + 255 + 1 + 1;
  expected_inode.i_addr[5] = 1290 + 255 + 1 + 1;
  expected_inode.i_addr[6] = 1547 + 255 + 1 + 1;
  expected_inode.i_addr[7] =
      1804 + 255 + 1 + 1 + 1; // Indirect allocated before doubly indirect
  expected_inode.i_atime[0] = 0;
  expected_inode.i_atime[1] = 0;
  expected_inode.i_mtime[0] = 0;
  expected_inode.i_mtime[1] = 0;

  if (check_inode(s, 2, &expected_inode, 0) == -1) {
    expected_inode.i_addr[7] =
        1804 + 255 + 1 + 1; // Indirect allocated after doubly indirect
    if (check_inode(s, 2, &expected_inode, 0) == -1) {
      ERROR("%s Inode not updated correctly. truncate_file() is provided, so "
            "check your Task 2 and Task 3 code\n",
            test);
      test_failed = 1;
      goto file_clean_up;
    }
  }

  // Check that the last logical block of the file is zeroed out properly
  uint8_t zeroed_block[BLOCK_SIZE] = {0};

  memset(zeroed_block, 'x', BLOCK_SIZE / 2);

  if (check_data_block(s, 2060, zeroed_block, 0) == -1) {
    ERROR("%s Last logical block not zeroed correctly\n", test);
    test_failed = 1;
    goto file_clean_up;
  }

  // ------------------------------------------------
  // Test 8: Shrink file to just indirect blocks in large mode
  // ------------------------------------------------
  test = "[Shrink file to indirect blocks]";
  nk_vc_printf("-> File Layer Unit Test: %s\n", test);

  update_size = 6 * 256 * BLOCK_SIZE + (BLOCK_SIZE / 4);

  if (truncate_file(s, &inode, 2, update_size) == -1) {
    ERROR("%s Error shrinking file\n", test);
    test_failed = 1;
    goto file_clean_up;
  }

  // Check bitmap for correct deallocation of data blocks
  if (read_block(s, DATA_BLOCK_BITMAP_SECTOR, expected_data_block_bitmap) ==
      -1) {
    ERROR("%s Error reading data block bitmap\n", test);
    test_failed = 1;
    goto file_clean_up;
  }

  for (int i = 0; i < 4096; i++) {
    if (i < 1545) { // 1 dirent block, 6 * 256 + 1 data blocks, 7 indirect
                    // blocks
      if (check_bitmap_bit(expected_data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR,
                           i, 1) == -1) {
        ERROR("%s Data block bitmap not updated correctly\n", test);
        test_failed = 1;
        goto file_clean_up;
      }
    } else {
      if (check_bitmap_bit(expected_data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR,
                           i, 0) == -1) {
        ERROR("%s Data block bitmap not updated correctly\n", test);
        test_failed = 1;
        goto file_clean_up;
      }
    }
  }

  // Check inode for correctness
  memset(&expected_inode, 0, sizeof(struct inode));
  expected_inode.i_mode = (IALLOC | ILARG);
  expected_inode.i_uid = 0;
  expected_inode.i_gid = 0;
  expected_inode.i_size = update_size;
  expected_inode.i_addr[0] = 270; // First indirect block after transition from
                                  // 8 data blocks in small mode
  expected_inode.i_addr[1] =
      270 + 255 + 1 + 1 - 8; // 255 more data blocks,
                             // 1 for data block past boundary, +1
                             // for the new indirect block
  expected_inode.i_addr[2] = 519 + 255 + 1 + 1;
  expected_inode.i_addr[3] = 776 + 255 + 1 + 1;
  expected_inode.i_addr[4] = 1033 + 255 + 1 + 1;
  expected_inode.i_addr[5] = 1290 + 255 + 1 + 1;
  expected_inode.i_addr[6] = 1547 + 255 + 1 + 1;
  expected_inode.i_addr[7] = 0;
  expected_inode.i_atime[0] = 0;
  expected_inode.i_atime[1] = 0;
  expected_inode.i_mtime[0] = 0;
  expected_inode.i_mtime[1] = 0;

  if (check_inode(s, 2, &expected_inode, 0) == -1) {
    ERROR("%s Inode not updated correctly. truncate_file() is provided, so "
          "check your Task 2 and Task 3 code\n",
          test);
    test_failed = 1;
    goto file_clean_up;
  }

  // Check that the last logical block of the file is zeroed out properly
  memset(zeroed_block, 0, BLOCK_SIZE);
  memset(zeroed_block, 'x', BLOCK_SIZE / 4);

  if (check_data_block(s, 1803, zeroed_block, 0) ==
      -1) { // 1 block before indirect block
    ERROR("%s Last logical block not zeroed correctly\n", test);
    test_failed = 1;
    goto file_clean_up;
  }

  // ------------------------------------------------
  // Test 9: Shrink file to small mode, border
  // ------------------------------------------------
  test = "[Shrink file to small mode border (8 full blocks)]";
  nk_vc_printf("-> File Layer Unit Test: %s\n", test);

  update_size = 8 * BLOCK_SIZE;

  if (truncate_file(s, &inode, 2, update_size) == -1) {
    ERROR("%s Error shrinking file\n", test);
    test_failed = 1;
    goto file_clean_up;
  }

  // Check bitmap for correct deallocation of data blocks
  if (read_block(s, DATA_BLOCK_BITMAP_SECTOR, expected_data_block_bitmap) ==
      -1) {
    ERROR("%s Error reading data block bitmap\n", test);
    test_failed = 1;
    goto file_clean_up;
  }

  for (int i = 0; i < 4096; i++) {
    if (i < 9) { // 1 dirent block, 8 data blocks
      if (check_bitmap_bit(expected_data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR,
                           i, 1) == -1) {
        ERROR("%s Data block bitmap not updated correctly\n", test);
        test_failed = 1;
        goto file_clean_up;
      }
    } else {
      if (check_bitmap_bit(expected_data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR,
                           i, 0) == -1) {
        ERROR("%s Data block bitmap not updated correctly\n", test);
        test_failed = 1;
        goto file_clean_up;
      }
    }
  }

  // Check inode for correctness
  memset(&expected_inode, 0, sizeof(struct inode));
  expected_inode.i_mode = (IALLOC);
  expected_inode.i_uid = 0;
  expected_inode.i_gid = 0;
  expected_inode.i_size = update_size;
  for (int i = 0; i < 8; i++) {
    expected_inode.i_addr[i] = 261 + i;
  }
  expected_inode.i_atime[0] = 0;
  expected_inode.i_atime[1] = 0;
  expected_inode.i_mtime[0] = 0;
  expected_inode.i_mtime[1] = 0;

  if (check_inode(s, 2, &expected_inode, 0) == -1) {
    ERROR("%s Inode not updated correctly. truncate_file() is provided, so "
          "check your Task 2 and Task 3 code\n",
          test);
    test_failed = 1;
    goto file_clean_up;
  }

  // Check that the last logical block of the file is not zeroed at all
  memset(zeroed_block, 'x', BLOCK_SIZE);

  if (check_data_block(s, 268, zeroed_block, 0) == -1) {
    ERROR("%s Last logical block not zeroed correctly\n", test);
    test_failed = 1;
    goto file_clean_up;
  }

  // ------------------------------------------------
  // Test 10: Shrink file to 0
  // ------------------------------------------------
  test = "[Shrink file to zero]";
  nk_vc_printf("-> File Layer Unit Test: %s\n", test);

  update_size = 0;

  if (truncate_file(s, &inode, 2, update_size) == -1) {
    ERROR("%s Error shrinking file\n", test);
    test_failed = 1;
    goto file_clean_up;
  }

  // Check bitmap for correct deallocation of data blocks
  if (read_block(s, DATA_BLOCK_BITMAP_SECTOR, expected_data_block_bitmap) ==
      -1) {
    ERROR("%s Error reading data block bitmap\n", test);
    test_failed = 1;
    goto file_clean_up;
  }

  for (int i = 0; i < 4096; i++) {
    if (i < 1) { // 1 dirent block
      if (check_bitmap_bit(expected_data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR,
                           i, 1) == -1) {
        ERROR("%s Data block bitmap not updated correctly\n", test);
        test_failed = 1;
        goto file_clean_up;
      }
    } else {
      if (check_bitmap_bit(expected_data_block_bitmap, DATA_BLOCK_BITMAP_SECTOR,
                           i, 0) == -1) {
        ERROR("%s Data block bitmap not updated correctly\n", test);
        test_failed = 1;
        goto file_clean_up;
      }
    }
  }

  // Check inode for correctness
  memset(&expected_inode, 0, sizeof(struct inode));
  expected_inode.i_mode = (IALLOC);
  expected_inode.i_uid = 0;
  expected_inode.i_gid = 0;
  expected_inode.i_size = update_size;
  for (int i = 0; i < 8; i++) {
    expected_inode.i_addr[i] = 0;
  }
  expected_inode.i_atime[0] = 0;
  expected_inode.i_atime[1] = 0;
  expected_inode.i_mtime[0] = 0;
  expected_inode.i_mtime[1] = 0;

  if (check_inode(s, 2, &expected_inode, 0) == -1) {
    ERROR("%s Inode not updated correctly. truncate_file() is provided, so "
          "check your Task 2 and Task 3 code\n",
          test);
    test_failed = 1;
    goto file_clean_up;
  }

  // No need to check zeroed block, as there are no more logical data blocks in
  // this file

  // Yay you've made it here!
  // You're actually reading the unit test code! Thanks for checking it out!

file_clean_up:
  if (test_failed == 1) {
    free(expected_data_block_bitmap);
  }

  if (test_failed) {
    nk_vc_printf("Failed File Layer Unit Tests\n");
  } else {
    nk_vc_printf("Survived File Layer Unit Tests\n");
  }

  return 0;
}

int wtfs_directory_layer_unit_tests(char *buf, void *priv) {
  // CS 3281: this test changes its disk images in place, so a second run in the
  // same boot would fail even for correct code. Say so instead of running.
  static int already_run = 0;
  if (already_run) {
    nk_vc_printf("This test was already run in this boot and changed its disk images.\n");
    nk_vc_printf("Quit QEMU and ./run again before you repeat it.\n");
    return 0;
  }
  already_run = 1;

  int test_failed = 0;
  nk_vc_printf("Running Directory Layer Unit Tests!\n");

  // Initialize pointers for the test
  struct wtfs_state *s = NULL;

  if (get_state(&s)) {
    test_failed = 1;
    goto directory_clean_up;

    nk_vc_printf("Failed to get state\n");
  }

  // ------------------------------------------------
  // The disk image contains the following structure:
  // 1. Root directory with 3 full blocks of dirents
  // 2. Subdirectory "dir" with 2 full blocks of dirents
  // and 1 partial block (3 files)
  // ------------------------------------------------
  wtfs_reattach(s, "directory_layer_unit_test");

  // ------------------------------------------------
  // Test 1: Try getting file with name greater than 14 characters (Failure)
  // ------------------------------------------------
  char *test = "[Get dirent with name > 14 characters (failure)]";
  nk_vc_printf("-> Directory Layer Unit Test: %s\n", test);

  struct dirent dirent;

  if (get_remove_dirent(s, "thisisaverylongname", 1, &dirent, true) != -1) {
    ERROR("%s Did not error on name > 14 characters\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // ------------------------------------------------
  // Test 2: Inode with no dirents (Failure)
  // ------------------------------------------------
  test = "[Get Inode with no dirents (failure)]";
  nk_vc_printf("-> Directory Layer Unit Test: %s\n", test);

  if (get_remove_dirent(s, "hello.txt", 99, &dirent, true) != -1) {
    ERROR("%s Did not error on inode with no dirents\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // ------------------------------------------------
  // Test 3: Get a non-existent file (Failure)
  // ------------------------------------------------
  test = "[Get non-existent file (failure)]";
  nk_vc_printf("-> Directory Layer Unit Test: %s\n", test);

  if (get_remove_dirent(s, "noexist.txt", 2, &dirent, true) != -1) {
    ERROR("%s Did not error on non-existent file\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // ------------------------------------------------
  // Test 4: Get dirents in root directory
  // ------------------------------------------------
  test = "[Get dirents in root directory]";
  nk_vc_printf("-> Directory Layer Unit Test: %s\n", test);

  // Get the first logical dirent in the root directory
  if (get_remove_dirent(s, "dir", 1, &dirent, true) == -1) {
    ERROR("%s Error getting dirent\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Check the dirent for correctness
  struct dirent expected_dirent;
  memset(&expected_dirent, 0, sizeof(struct dirent));
  expected_dirent.d_inumber = 2;
  strncpy(expected_dirent.d_name, "dir", 3);

  if (check_dirent(&dirent, &expected_dirent, 0) == -1) {
    ERROR("%s Retrieved dirent is incorrect\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  //--------------------------------------------------------------------------------

  // Get the dirent in the middle of the first block of dirents in the root
  // directory
  if (get_remove_dirent(s, "file14.txt", 1, &dirent, true) == -1) {
    ERROR("%s Error getting dirent\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Check the dirent for correctness
  memset(&expected_dirent, 0, sizeof(struct dirent));
  expected_dirent.d_inumber = 17;
  strncpy(expected_dirent.d_name, "file14.txt", 10);

  if (check_dirent(&dirent, &expected_dirent, 0) == -1) {
    ERROR("%s Retrieved dirent is incorrect\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  //--------------------------------------------------------------------------------

  // Get the dirent at the start of block 2 of dirents in the root directory
  if (get_remove_dirent(s, "file31.txt", 1, &dirent, true) == -1) {
    ERROR("%s Error getting dirent\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Check the dirent for correctness
  memset(&expected_dirent, 0, sizeof(struct dirent));
  expected_dirent.d_inumber = 34;
  strncpy(expected_dirent.d_name, "file31.txt", 10);

  if (check_dirent(&dirent, &expected_dirent, 0) == -1) {
    ERROR("%s Retrieved dirent is incorrect\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  //--------------------------------------------------------------------------------

  // Get the last dirent in block 2 of dirents in the root directory
  if (get_remove_dirent(s, "file62.txt", 1, &dirent, true) == -1) {
    ERROR("%s Error getting dirent\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Check the dirent for correctness
  memset(&expected_dirent, 0, sizeof(struct dirent));
  expected_dirent.d_inumber = 65;
  strncpy(expected_dirent.d_name, "file62.txt", 10);

  if (check_dirent(&dirent, &expected_dirent, 0) == -1) {
    ERROR("%s Retrieved dirent is incorrect\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  //--------------------------------------------------------------------------------

  // Get the last dirent in the root directory
  if (get_remove_dirent(s, "file94.txt", 1, &dirent, true) == -1) {
    ERROR("%s Error getting dirent\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Check the dirent for correctness
  memset(&expected_dirent, 0, sizeof(struct dirent));
  expected_dirent.d_inumber = 97;
  strncpy(expected_dirent.d_name, "file94.txt", 10);

  if (check_dirent(&dirent, &expected_dirent, 0) == -1) {
    ERROR("%s Retrieved dirent is incorrect\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // ------------------------------------------------
  // Test 5: Get dirents in subdirectory
  // ------------------------------------------------
  test = "[Get dirents in subdirectory]";
  nk_vc_printf("-> Directory Layer Unit Test: %s\n", test);

  // Get the first logical dirent in the subdirectory
  if (get_remove_dirent(s, "subdir0", 2, &dirent, true) == -1) {
    ERROR("%s Error getting dirent\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Check the dirent for correctness
  memset(&expected_dirent, 0, sizeof(struct dirent));
  expected_dirent.d_inumber = 98;
  strncpy(expected_dirent.d_name, "subdir0", 7);

  if (check_dirent(&dirent, &expected_dirent, 0) == -1) {
    ERROR("%s Retrieved dirent is incorrect\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  //--------------------------------------------------------------------------------

  // Get the dirent in the middle of the first block of dirents in the
  // subdirectory
  if (get_remove_dirent(s, "subdir15", 2, &dirent, true) == -1) {
    ERROR("%s Error getting dirent\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Check the dirent for correctness
  memset(&expected_dirent, 0, sizeof(struct dirent));
  expected_dirent.d_inumber = 113;
  strncpy(expected_dirent.d_name, "subdir15", 8);

  if (check_dirent(&dirent, &expected_dirent, 0) == -1) {
    ERROR("%s Retrieved dirent is incorrect\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  //--------------------------------------------------------------------------------

  // Get the dirent at the start of block 2 of dirents in the subdirectory
  if (get_remove_dirent(s, "subdir32", 2, &dirent, true) == -1) {
    ERROR("%s Error getting dirent\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Check the dirent for correctness
  memset(&expected_dirent, 0, sizeof(struct dirent));
  expected_dirent.d_inumber = 130;
  strncpy(expected_dirent.d_name, "subdir32", 8);

  if (check_dirent(&dirent, &expected_dirent, 0) == -1) {
    ERROR("%s Retrieved dirent is incorrect\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  //--------------------------------------------------------------------------------

  // Get the last dirent in block 2 of dirents in the subdirectory
  if (get_remove_dirent(s, "subdir63", 2, &dirent, true) == -1) {
    ERROR("%s Error getting dirent\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Check the dirent for correctness
  memset(&expected_dirent, 0, sizeof(struct dirent));
  expected_dirent.d_inumber = 161;
  strncpy(expected_dirent.d_name, "subdir63", 8);

  if (check_dirent(&dirent, &expected_dirent, 0) == -1) {
    ERROR("%s Retrieved dirent is incorrect\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  //--------------------------------------------------------------------------------

  // Get the last dirent in the subdirectory
  if (get_remove_dirent(s, "file2.txt", 2, &dirent, true) == -1) {
    ERROR("%s Error getting dirent\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Check the dirent for correctness
  memset(&expected_dirent, 0, sizeof(struct dirent));
  expected_dirent.d_inumber = 164;
  strncpy(expected_dirent.d_name, "file2.txt", 9);

  if (check_dirent(&dirent, &expected_dirent, 0) == -1) {
    ERROR("%s Retrieved dirent is incorrect\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // ------------------------------------------------
  // Test 6: Remove dirents in root directory
  // ------------------------------------------------
  test = "[Remove dirents in root directory]";
  nk_vc_printf("-> Directory Layer Unit Test: %s\n", test);

  // Remove the first logical dirent in the root directory
  struct inode inode;
  if (read_inode(s, 1, &inode) == -1) {
    ERROR("%s Error reading root inode\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  int original_size = inode.i_size;

  if (get_remove_dirent(s, "dir", 1, &dirent, false) == -1) {
    ERROR("%s Error removing dirent\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Check root inode for size truncation
  if (read_inode(s, 1, &inode) == -1) {
    ERROR("%s Error reading root inode\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  if (inode.i_size != original_size - sizeof(struct dirent)) {
    ERROR("%s Root inode size not updated correctly\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Check that the dirent was replaced with the last dirent in the root
  // directory
  uint8_t dirent_block[BLOCK_SIZE];
  if (read_block(s, 260, dirent_block) == -1) {
    ERROR("%s Error reading root directory block\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  memset(&expected_dirent, 0, sizeof(struct dirent));
  expected_dirent.d_inumber = 97;
  strncpy(expected_dirent.d_name, "file94.txt", 10);

  if (memcmp(dirent_block, &expected_dirent, sizeof(struct dirent)) != 0) {
    ERROR("%s Dirent not replaced with last dirent in root directory\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Get should now fail for the removed dirent
  if (get_remove_dirent(s, "dir", 1, &dirent, true) != -1) {
    ERROR("%s Get did not fail for removed dirent\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Get should still succeed for the previously last dirent in the root
  // directory
  if (get_remove_dirent(s, "file94.txt", 1, &dirent, true) == -1) {
    ERROR("%s Get failed for previously last dirent in root directory\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // --------------------------------------------------------------
  // Remove a dirent from the middle of the second block of dirents in the root
  // directory

  // Get original size
  if (read_inode(s, 1, &inode) == -1) {
    ERROR("%s Error reading root inode\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  original_size = inode.i_size;

  if (get_remove_dirent(s, "file47.txt", 1, &dirent, false) == -1) {
    ERROR("%s Error removing dirent\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Check root inode for size truncation
  if (read_inode(s, 1, &inode) == -1) {
    ERROR("%s Error reading root inode\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  if (inode.i_size != original_size - sizeof(struct dirent)) {
    ERROR("%s Root inode size not updated correctly\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Check that the dirent was replaced with the last dirent in the root
  // directory
  if (read_block(s, 261, dirent_block) == -1) {
    ERROR("%s Error reading root directory block\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  memset(&expected_dirent, 0, sizeof(struct dirent));
  expected_dirent.d_inumber = 96;
  strncpy(expected_dirent.d_name, "file93.txt", 10);

  if (memcmp(dirent_block + sizeof(struct dirent) * 16, &expected_dirent,
             sizeof(struct dirent)) != 0) {
    ERROR("%s Dirent not replaced with last dirent in root directory\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Get should now fail for the removed dirent
  if (get_remove_dirent(s, "file47.txt", 1, &dirent, true) != -1) {
    ERROR("%s Get did not fail for removed dirent\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Get should still succeed for the previously last dirent in the root
  // directory
  if (get_remove_dirent(s, "file93.txt", 1, &dirent, true) == -1) {
    ERROR("%s Get failed for previously last dirent in root directory\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // --------------------------------------------------------------
  // Remove a dirent from the start of the partial block of dirents in the root
  // directory

  // Get original size
  if (read_inode(s, 1, &inode) == -1) {
    ERROR("%s Error reading root inode\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  original_size = inode.i_size;

  if (get_remove_dirent(s, "file63.txt", 1, &dirent, false) == -1) {
    ERROR("%s Error removing dirent\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Check root inode for size truncation
  if (read_inode(s, 1, &inode) == -1) {
    ERROR("%s Error reading root inode\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  if (inode.i_size != original_size - sizeof(struct dirent)) {
    ERROR("%s Root inode size not updated correctly\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Check that the dirent was replaced with the last dirent in the root
  // directory
  if (read_block(s, 262, dirent_block) == -1) {
    ERROR("%s Error reading root directory block\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  memset(&expected_dirent, 0, sizeof(struct dirent));
  expected_dirent.d_inumber = 95;
  strncpy(expected_dirent.d_name, "file92.txt", 10);

  if (memcmp(dirent_block, &expected_dirent, sizeof(struct dirent)) != 0) {
    ERROR("%s Dirent not replaced with last dirent in root directory\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Get should now fail for the removed dirent
  if (get_remove_dirent(s, "file63.txt", 1, &dirent, true) != -1) {
    ERROR("%s Get did not fail for removed dirent\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Get should still succeed for the previously last dirent in the root
  // directory
  if (get_remove_dirent(s, "file92.txt", 1, &dirent, true) == -1) {
    ERROR("%s Get failed for previously last dirent in root directory\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // --------------------------------------------------------------
  // Remove a dirent from the end of the partial block of dirents in the root

  // Get original size
  if (read_inode(s, 1, &inode) == -1) {
    ERROR("%s Error reading root inode\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  original_size = inode.i_size;

  if (get_remove_dirent(s, "file91.txt", 1, &dirent, false) == -1) {
    ERROR("%s Error removing dirent\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Check root inode for size truncation
  if (read_inode(s, 1, &inode) == -1) {
    ERROR("%s Error reading root inode\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  if (inode.i_size != original_size - sizeof(struct dirent)) {
    ERROR("%s Root inode size not updated correctly\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Check that the dirent was replaced and zeroed out
  if (read_block(s, 262, dirent_block) == -1) {
    ERROR("%s Error reading root directory block\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  memset(&expected_dirent, 0, sizeof(struct dirent));

  if (memcmp(dirent_block + sizeof(struct dirent) * 31, &expected_dirent,
             sizeof(struct dirent)) != 0) {
    ERROR("%s Dirent not zeroed out\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Get should now fail for the removed dirent
  if (get_remove_dirent(s, "file91.txt", 1, &dirent, true) != -1) {
    ERROR("%s Get did not fail for removed dirent\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // ------------------------------------------------
  // Test 7: Remove dirents in subdirectory
  // ------------------------------------------------
  test = "[Remove dirents in subdirectory]";
  nk_vc_printf("-> Directory Layer Unit Test: %s\n", test);

  // Remove the last logical dirent in the subdirectory
  if (read_inode(s, 2, &inode) == -1) {
    ERROR("%s Error reading subdirectory inode\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  original_size = inode.i_size;

  if (get_remove_dirent(s, "file2.txt", 2, &dirent, false) == -1) {
    ERROR("%s Error removing dirent\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Check subdirectory inode for size truncation
  if (read_inode(s, 2, &inode) == -1) {
    ERROR("%s Error reading subdirectory inode\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  if (inode.i_size != original_size - sizeof(struct dirent)) {
    ERROR("%s Subdirectory inode size not updated correctly\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Check that the dirent was replaced completely (0'd out)
  if (read_block(s, 265, dirent_block) == -1) {
    ERROR("%s Error reading subdirectory block\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  memset(&expected_dirent, 0, sizeof(struct dirent));

  if (memcmp(dirent_block + sizeof(struct dirent) * 2, &expected_dirent,
             sizeof(struct dirent)) != 0) {
    ERROR("%s Dirent not zeroed out\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Get should now fail for the removed dirent
  if (get_remove_dirent(s, "file2.txt", 2, &dirent, true) != -1) {
    ERROR("%s Get did not fail for removed dirent\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // --------------------------------------------------------------
  // Remove the dirent at the start of the partial block of dirents in the
  // subdirectory

  // Get original size
  if (read_inode(s, 2, &inode) == -1) {
    ERROR("%s Error reading subdirectory inode\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  original_size = inode.i_size;

  if (get_remove_dirent(s, "file0.txt", 2, &dirent, false) == -1) {
    ERROR("%s Error removing dirent\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Check subdirectory inode for size truncation
  if (read_inode(s, 2, &inode) == -1) {
    ERROR("%s Error reading subdirectory inode\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  if (inode.i_size != original_size - sizeof(struct dirent)) {
    ERROR("%s Subdirectory inode size not updated correctly\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Check that the dirent was replaced with the last dirent in the subdirectory
  if (read_block(s, 265, dirent_block) == -1) {
    ERROR("%s Error reading subdirectory block\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  memset(&expected_dirent, 0, sizeof(struct dirent));
  expected_dirent.d_inumber = 163;
  strncpy(expected_dirent.d_name, "file1.txt", 9);

  if (memcmp(dirent_block, &expected_dirent, sizeof(struct dirent)) != 0) {
    ERROR("%s Dirent not replaced with last dirent in subdirectory\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Get should now fail for the removed dirent
  if (get_remove_dirent(s, "file0.txt", 2, &dirent, true) != -1) {
    ERROR("%s Get did not fail for removed dirent\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Get should still succeed for the previously last dirent in the subdirectory
  if (get_remove_dirent(s, "file1.txt", 2, &dirent, true) == -1) {
    ERROR("%s Get failed for previously last dirent in subdirectory\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // --------------------------------------------------------------
  // Remove the last dirent from the second block of dirents in the subdirectory

  // Get original size
  if (read_inode(s, 2, &inode) == -1) {
    ERROR("%s Error reading subdirectory inode\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  original_size = inode.i_size;

  if (get_remove_dirent(s, "subdir63", 2, &dirent, false) == -1) {
    ERROR("%s Error removing dirent\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Check subdirectory inode for size truncation
  if (read_inode(s, 2, &inode) == -1) {
    ERROR("%s Error reading subdirectory inode\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  if (inode.i_size != original_size - sizeof(struct dirent)) {
    ERROR("%s Subdirectory inode size not updated correctly\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Check that the dirent was replaced with the last dirent in the subdirectory
  if (read_block(s, 264, dirent_block) == -1) {
    ERROR("%s Error reading subdirectory block\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  memset(&expected_dirent, 0, sizeof(struct dirent));
  expected_dirent.d_inumber = 163;
  strncpy(expected_dirent.d_name, "file1.txt", 9);

  if (memcmp(dirent_block + sizeof(struct dirent) * 31, &expected_dirent,
             sizeof(struct dirent)) != 0) {
    ERROR("%s Dirent not replaced with last dirent in subdirectory\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Get should now fail for the removed dirent
  if (get_remove_dirent(s, "subdir63", 2, &dirent, true) != -1) {
    ERROR("%s Get did not fail for removed dirent\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Get should still succeed for the previously last dirent in the subdirectory
  if (get_remove_dirent(s, "file1.txt", 2, &dirent, true) == -1) {
    ERROR("%s Get failed for previously last dirent in subdirectory\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // --------------------------------------------------------------
  // Remove the very first dirent in the subdirectory

  // Get original size
  if (read_inode(s, 2, &inode) == -1) {
    ERROR("%s Error reading subdirectory inode\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  original_size = inode.i_size;

  if (get_remove_dirent(s, "subdir0", 2, &dirent, false) == -1) {
    ERROR("%s Error removing dirent\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Check subdirectory inode for size truncation
  if (read_inode(s, 2, &inode) == -1) {
    ERROR("%s Error reading subdirectory inode\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  if (inode.i_size != original_size - sizeof(struct dirent)) {
    ERROR("%s Subdirectory inode size not updated correctly\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Check that the dirent was replaced with the last dirent in the subdirectory
  if (read_block(s, 263, dirent_block) == -1) {
    ERROR("%s Error reading subdirectory block\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  memset(&expected_dirent, 0, sizeof(struct dirent));
  expected_dirent.d_inumber = 163;
  strncpy(expected_dirent.d_name, "file1.txt", 9);

  if (memcmp(dirent_block, &expected_dirent, sizeof(struct dirent)) != 0) {
    ERROR("%s Dirent not replaced with last dirent in subdirectory\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Get should now fail for the removed dirent
  if (get_remove_dirent(s, "subdir0", 2, &dirent, true) != -1) {
    ERROR("%s Get did not fail for removed dirent\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

  // Get should still succeed for the previously last dirent in the subdirectory
  if (get_remove_dirent(s, "file1.txt", 2, &dirent, true) == -1) {
    ERROR("%s Get failed for previously last dirent in subdirectory\n", test);
    test_failed = 1;
    goto directory_clean_up;
  }

directory_clean_up:
  if (test_failed) {
    nk_vc_printf("Failed Directory Layer Unit Tests\n");
  } else {
    nk_vc_printf("Survived Directory Layer Unit Tests\n");
  }

  return 0;
}
