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

#include "wtfs_checkdisk.h"

// Prints any discrepancies between two bitmaps
// Returns 0 if they match, -1 otherwise
static int compare_bitmap(struct wtfs_state *fs, uint32_t bitmap_block_num,
                          uint8_t *bitmap_copy, bool is_inode) {
  // Read in real bitmap from state
  uint8_t bitmap[fs->super.s_block_size];
  if (read_block(fs, bitmap_block_num, bitmap) == -1) {
    ERROR("Error reading bitmap\n");
  }

  char *block_or_inode = is_inode ? "inode" : "data block";
  char *inode_or_dirent = is_inode ? "a dirent" : "an inode";

  int failed = 0;

  // Iterate through bitmap and copy
  for (int bit = 0; bit < fs->super.s_block_size * 8; bit++) {
    int byte_index = bit / 8;
    int bit_index = bit % 8;

    int expected = get_bit_from_byte(bitmap[byte_index], bit_index);
    int observed = get_bit_from_byte(bitmap_copy[byte_index], bit_index);

    // nk_vc_printf("Index: %d\tObserved: %d, Expected %d\n", bit, observed,
    // expected);

    // Print string describing mismatch
    if (observed != expected) {
      nk_vc_printf(
          "Bit %d marked %s in %s bitmap, but %s %s pointed to by %s\n", bit,
          expected == 0 ? "free" : "in use", block_or_inode, block_or_inode,
          observed == 1 ? "is" : "is not", inode_or_dirent);
      failed = -1;
    }
  }

  return failed;
}

// Marks given index in bitmap as 1 or 0 depending on value
static int mark_spot_in_bitmap(struct wtfs_state *fs, uint8_t *bitmap,
                               int index, int value) {
  int byte_index = index / 8;
  int bit_index = index % 8;

  uint8_t relevant_byte = bitmap[byte_index];

  if (value == 1 && get_bit_from_byte(relevant_byte, bit_index) == value) {
    nk_vc_printf("Bit %d is already marked allocated in this bitmap copy: the "
                 "same inode or block was reached twice.\n",
                 index);
    return -1;
  }

  bitmap[byte_index] = set_bit_in_byte(relevant_byte, bit_index, value);
  return 0;
}

/*
PROVIDED (CS 3281): mark_blocks_in_file() is complete. Read it, but do
not change it. It marks every block that belongs to one file in the copy of
the data block bitmap: the data blocks and, in large mode, the indirect blocks
and the doubly indirect block. Note how a disk block number becomes a bitmap
index: block number - DATABLOCK_START_SECTOR.
*/
static int mark_blocks_in_file(struct wtfs_state *fs, struct inode *inode,
                               uint8_t *db_bitmap_copy) {

  /*
  - Get the size of the file (in bytes)
  - Calculate the number of blocks the file occupies
  - If the inode is empty, just return early
  */
  int size_bytes = inode_get_size(inode);
  int size_blocks = CEIL_DIV(size_bytes, fs->super.s_block_size);

  if (size_bytes == 0) {
    return 0;
  }

  /*
  - For each data block in the file, get the physical block number for that
  block on disk and mark it as allocated in our bitmap copy
  */
  for (int i = 0; i < size_blocks; i++) {
    int phys_block_num = get_physical_block_num(fs, inode, i);

    if (phys_block_num == -1) {
      ERROR("Error getting physical block num from inode\n");
      return -1;
    }

    if (mark_spot_in_bitmap(fs, db_bitmap_copy,
                            phys_block_num - DATABLOCK_START_SECTOR, 1) == -1) {
      return -1;
    }
  }

  /*
  - One special consideration is if files are in large mode
  - get_physical_block_num can't return the physical block number for
  indirect/doubly indirect blocks because they're not technically data blocks of
  the file: they hold other data block numbers instead
  - So we need to manually check how many indirect blocks exist (and, based on
  that, whether or not a doubly indirect one exists) and manually retrieve those
  block numbers
  */
  if (inode->i_mode & ILARG) {
    // Calculate the number of indirect blocks needed to store all the data
    // blocks
    int size_indirect_blocks = CEIL_DIV(size_blocks, 256);

    // Mark all indirect blocks stored directly in the inode's i_addr array
    for (int i = 0; i < MIN(size_indirect_blocks, 7); i++) {
      if (mark_spot_in_bitmap(fs, db_bitmap_copy,
                              inode->i_addr[i] - DATABLOCK_START_SECTOR,
                              1) == -1) {
        return -1;
      }
    }

    // If a doubly indirect block is in use, mark it and all the indirect blocks
    // it contains
    if (size_indirect_blocks > 7) {
      // doubly indirect block
      if (mark_spot_in_bitmap(fs, db_bitmap_copy,
                              inode->i_addr[7] - DATABLOCK_START_SECTOR,
                              1) == -1) {
        return -1;
      }

      // read doubly indirect block
      uint16_t indirect_block_nums[256];
      if (read_block(fs, inode->i_addr[7], indirect_block_nums) == -1) {
        ERROR("Error reading doubly indirect block\n");
        return -1;
      }

      // mark all indirect blocks within the doubly indirect block
      for (int i = 0; i < size_indirect_blocks - 7; i++) {
        if (mark_spot_in_bitmap(fs, db_bitmap_copy,
                                indirect_block_nums[i] - DATABLOCK_START_SECTOR,
                                1) == -1) {
          return -1;
        }
      }
    }
  }

  return 0;
}

/*
Helper for traverse_inodes: Recursively traverses the files/directories
contained in a given inode Marks all data blocks and inodes it encounters as
allocated in the bitmap copies

TASK 1 (CS 3281): this is the function you complete (four TODOs).
*/
static int traverse_inode_contents(struct wtfs_state *fs, struct inode *inode,
                                   uint32_t inum, uint8_t *inode_bitmap_copy,
                                   uint8_t *db_bitmap_copy) {
  /*
  - Mark the inode as allocated in the appropriate bitmap
  - Remember that inode numbers are 1-indexed, but the bitmap is 0-indexed
  */
  // TODO
  if (mark_spot_in_bitmap(fs, inode_bitmap_copy, inum - 1, 1) == -1) {
    return -1;
  }

  /*
  Use our helper to mark all of the file/directory's data blocks as allocated
  */
  // TODO
  if (mark_blocks_in_file(fs, inode, db_bitmap_copy) == -1) {
    return -1;
  }

  /*
  - If this is a file mode inode, we're done.
  - If this is a directory mode inode, we need to recurse over each of the
  files/directories it contains
  */
  if (((inode->i_mode & IFMT) == IFDIR) && inode_get_size(inode) > 0) {
    // Determine how many blocks are used by the inode and how many total
    // dirents it contains
    int dir_size_bytes = inode_get_size(inode);
    int dir_size_blocks = CEIL_DIV(dir_size_bytes, fs->super.s_block_size);
    int dir_size_dirents = dir_size_bytes / sizeof(struct dirent);

    // Determine how many dirents are in each block (which may be different for
    // the last block if it's not completely full)
    int num_dirents_per_block = fs->super.s_block_size / sizeof(struct dirent);
    int num_dirents_last_block = dir_size_dirents % num_dirents_per_block;
    if (num_dirents_last_block == 0) {
      num_dirents_last_block = num_dirents_per_block;
    }

    int last_block_index = (dir_size_bytes - 1) / fs->super.s_block_size;

    // Declare dirent array and inode struct to be used when reading dirents
    // from disk
    struct dirent entries[num_dirents_per_block];
    struct inode cur_entry_inode;

    for (int block_index = 0; block_index <= last_block_index; block_index++) {
      int num_dirents_this_block = block_index == last_block_index
                                       ? num_dirents_last_block
                                       : num_dirents_per_block;

      // Read in a block of directory entries
      // TODO
      if (read_file_block(fs, inum, block_index, entries) == -1) {
        return -1;
      }

      for (int dir_index = 0; dir_index < num_dirents_this_block; dir_index++) {
        // For each dirent, read inode and recurse
        // TODO
        uint32_t entry_inum = entries[dir_index].d_inumber;

        if (read_inode(fs, entry_inum, &cur_entry_inode) == -1) {
          return -1;
        }

        if (traverse_inode_contents(fs, &cur_entry_inode, entry_inum, inode_bitmap_copy, db_bitmap_copy) == -1) {
          return -1;
        }

      }
    }
  }

  return 0;
}

// Traverses inode tree, marking inodes/data blocks as present in bitmap copies
static int traverse_inodes(struct wtfs_state *fs, uint8_t *inode_bitmap_copy,
                           uint8_t *db_bitmap_copy) {
  struct inode inode;

  if (read_inode(fs, ROOT_INUMBER, &inode) == -1) {
    ERROR("Error reading root inode\n");
    return -1;
  }

  return traverse_inode_contents(fs, &inode, ROOT_INUMBER, inode_bitmap_copy,
                                 db_bitmap_copy);
}

int wtfs_checkdisk_shell_wrapper(char *buf, void* priv) {
  wtfs_checkdisk(buf, priv);

  // always return zero to show that the shell command worked
  return 0;
}

int wtfs_checkdisk(char *buf, void *priv) {
  int test_failed = 0;
  nk_vc_printf("Running WTFS checkdisk!\n");

  // Get fs state
  struct wtfs_state *fs = NULL;
  uint8_t *bootblock = NULL;
  uint8_t *inode_bitmap_copy = NULL;
  uint8_t *db_bitmap_copy = NULL;
  if (get_state(&fs)) {
    test_failed = 1;
    goto clean_up;

    nk_vc_printf("Failed to get state\n");
  }

  // Check boot block
  bootblock = (uint8_t *)malloc(BLOCK_SIZE);
  if (bootblock == NULL) {
    ERROR("Error allocating memory for bootblock\n");
    test_failed = 1;
    goto clean_up;
  }

  if (read_block(fs, BOOTBLOCK_SECTOR, bootblock) == -1) {
    ERROR("Error reading bootblock\n");
    test_failed = 2;
    goto clean_up;
  }

  uint16_t magic_num = (bootblock[1] << 8) | bootblock[0];
  if (magic_num != BOOTBLOCK_MAGIC_NUM) {
    ERROR("Bootblock magic number is incorrect\n");
    test_failed = 2;
    goto clean_up;
  }

  for (int i = 4; i < fs->super.s_block_size; i++) {
    if (bootblock[i] != 0) {
      test_failed = 2;
      goto clean_up;
    }
  }

  nk_vc_printf("Boot block is ok\n");

  // Check superblock
  struct wtfs_superblock *super = &fs->super;
  if (super == NULL) {
    ERROR("Error allocating memory for superblock\n");
    test_failed = 1;
    goto clean_up;
  }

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

  nk_vc_printf("Superblock is ok\n");

  // Create blank bitmaps
  inode_bitmap_copy = (uint8_t *)malloc(fs->super.s_block_size);
  if (inode_bitmap_copy == NULL) {
    ERROR("Error allocating memory for inode_bitmap_copy\n");
    test_failed = 1;
    goto clean_up;
  }
  memset(inode_bitmap_copy, 0, fs->super.s_block_size);

  db_bitmap_copy = (uint8_t *)malloc(fs->super.s_block_size);
  if (db_bitmap_copy == NULL) {
    ERROR("Error allocating memory for db_bitmap_copy\n");
    test_failed = 1;
    goto clean_up;
  }
  memset(db_bitmap_copy, 0, fs->super.s_block_size);

  // Traverse inodes
  if (traverse_inodes(fs, inode_bitmap_copy, db_bitmap_copy) == -1) {
    test_failed = 1;
    goto clean_up;
  }

  // Check inode bitmap
  if (compare_bitmap(fs, INODE_BITMAP_SECTOR, inode_bitmap_copy, true) == -1) {
    ERROR("Inode bitmap is corrupted\n");
    test_failed = 1;
    goto clean_up;
  }

  nk_vc_printf("Inode bitmap is ok\n");

  // Check data block bitmap
  if (compare_bitmap(fs, DATA_BLOCK_BITMAP_SECTOR, db_bitmap_copy, false) ==
      -1) {
    ERROR("Data block bitmap is corrupted\n");
    test_failed = 1;
    goto clean_up;
  }

  nk_vc_printf("Data block bitmap is ok\n");

clean_up:
  if (test_failed != 2) {
    free(bootblock);
    free(inode_bitmap_copy);
    free(db_bitmap_copy);
  }

  if (test_failed) {
    nk_vc_printf("Checkdisk failed\n");
    return -1;
  } else {
    nk_vc_printf("Checkdisk succeeded!\n");
    return 0;
  }
}
