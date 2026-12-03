/*
 * This file is part of the Nautilus AeroKernel developed
 * by the Hobbes and V3VEE Projects with funding from the
 * United States National  Science Foundation and the Department of Energy.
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
 * Authors:  Natalie Hill <nataliehill2025@u.northwestern.edu>
 *           Jason Lu     <jasonlu2025@u.northwestern.edu>
 *
 * Modified 2026 for Vanderbilt CS 3281 by Mohammad Kavousi.
 *
 * This is free software.  You are permitted to use,
 * redistribute, and modify it as specified in the file "LICENSE.txt".
 */

#include "wtfs_bitmap_layer.h"

// =========================================
// BITMAP LAYER
// =========================================

int get_bit_from_byte(uint8_t byte, int index) {
  uint32_t bitnum = 7 - (uint32_t)index;
  return (byte & (1 << bitnum)) >> bitnum;
}

uint8_t set_bit_in_byte(uint8_t byte, int index, int value) {
  uint32_t bitnum = 7 - (uint32_t)index;

  if (value == 0) {
    return byte & ~(1 << bitnum);
  } else {
    return byte | (1 << bitnum);
  }
}

/*
  ==============================================================
  reserve_bit_in_bitmap()

  TASK 2 (CS 3281): this is the function you complete (two TODOs).
  ==============================================================
*/
int reserve_bit_in_bitmap(struct wtfs_state *fs, uint32_t bitmap_block_num) {
  /*
  - Read the given bitmap from disk into a local array
  */
  // TODO
  uint8_t bitmap[fs->super.s_block_size];

  if (read_block(fs, bitmap_block_num, bitmap) == -1) {
    return -1;
  }

  /*
  - Iterate through the copied bitmap checking each bit to see if it's a 0
  - That's the bit we'll reserve!
  - Set it to 1 to mark it as allocated and write the bitmap back to disk
  - Finally return the index of that bit
  */
  // TODO
  for (int i = 0; i < fs->super.s_block_size * 8; i++) {
    int byte_i = i / 8;
    int bit_i = i % 8;

    if (get_bit_from_byte(bitmap[byte_i], bit_i) == 0) {
      bitmap[byte_i] = set_bit_in_byte(bitmap[byte_i], bit_i, 1);

      if (write_block(fs, bitmap_block_num, bitmap) == -1) {
        return -1;
      }
      return i;
    }
  }

  /*
  If we checked the whole bitmap and didn't find any 0s, then we're out of
  space! So we return -1 to indicate that something's gone wrong
  */
  return -1;
}

int free_bit_in_bitmap(struct wtfs_state *fs, int index,
                       uint32_t bitmap_block_num) {
  uint8_t bitmap[fs->super.s_block_size];

  if (read_block(fs, bitmap_block_num, bitmap) == -1) {
    ERROR("Error reading bitmap\n");
    return -1;
  }

  int byte_index = index / 8;
  int bit_index = index % 8;

  // Set bit to 0 to mark block as free again
  uint8_t relevant_byte = bitmap[byte_index];
  bitmap[byte_index] = set_bit_in_byte(relevant_byte, bit_index, 0);

  // Write bitmap back to disk
  if (write_block(fs, bitmap_block_num, bitmap) == -1) {
    ERROR("Error writing bitmap back to disk\n");
    return -1;
  }

  return 0;
}

int alloc_block(struct wtfs_state *fs) {
  int reserved_bit_offset =
      reserve_bit_in_bitmap(fs, DATA_BLOCK_BITMAP_SECTOR);

  if (reserved_bit_offset == -1) {
    ERROR("No free space in bitmap for data block allocation\n");
    return -1;
  }

  uint32_t disk_block_number = reserved_bit_offset + DATABLOCK_START_SECTOR;

  uint8_t bytes[fs->super.s_block_size];
  memset(bytes, 0, fs->super.s_block_size);

  if (write_block(fs, disk_block_number, bytes) == -1) {
    ERROR("Failed to zero out newly allocated block %d\n", disk_block_number);
    return -1;
  }

  return disk_block_number;
}

int free_block(struct wtfs_state *fs, uint32_t blocknum) {
  DEBUG("[free_block] freeing block: %d\n", blocknum);

  // adjust to account for offset from start of disk where data blocks start
  uint32_t bitmap_blocknum = blocknum - DATABLOCK_START_SECTOR;
  if (free_bit_in_bitmap(fs, bitmap_blocknum, DATA_BLOCK_BITMAP_SECTOR) == -1) {
    ERROR("Error freeing spot in inode bitmap\n");
    return -1;
  }

  return 0;
}

int alloc_inode(struct wtfs_state *fs) {
  int reserved_bit_offset = reserve_bit_in_bitmap(fs, INODE_BITMAP_SECTOR);

  if (reserved_bit_offset == -1) {
    ERROR("No free space in bitmap for inode allocation\n");
    return -1;
  }

  DEBUG("[alloc_inode] allocated new inode with num: %d\n",
        reserved_bit_offset);

  return reserved_bit_offset + 1;
}

int free_inode(struct wtfs_state *fs, uint32_t inum) {
  DEBUG("[free_block] freeing inode: %d\n", inum);
  int inode_index = inum - 1; // inode nums are 1-indexed

  if (free_bit_in_bitmap(fs, inode_index, INODE_BITMAP_SECTOR) == -1) {
    ERROR("Error freeing spot in inode bitmap\n");
    return -1;
  }

  return 0;
}
