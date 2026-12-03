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

#include "wtfs_inode_layer.h"

// =========================================
// INODE LAYER
// =========================================

size_t inode_get_size(struct inode *inp) { return inp->i_size; }

void inode_set_size(struct inode *inp, size_t size) { inp->i_size = size; }

int read_write_inode(struct wtfs_state *fs, uint32_t inumber,
                     struct inode *inode, bool write) {

  // Check that inumber is reasonable
  if (inumber > fs->super.s_isize * 16) {
    ERROR("[read_write_inode] Inumber %d is greater than number of inodes %d\n",
          inumber, fs->super.s_isize * 16);
    return -1;
  }
  if (inumber <= 0) {
    ERROR("[read_write_inode] Invalid inumber %d, must be >= 1\n", inumber);
    return -1;
  }

  // Find the block containing the inode and offset within that block
  int iindex = inumber - 1;
  int sector = INODE_START_SECTOR + iindex / 16;
  int offset = iindex % 16;

  // Read relevant block of inodes from disk
  struct inode inodes[16];
  if (read_block(fs, sector, inodes) == -1) {
    ERROR("Error reading inode block from disk\n");
    return -1;
  }

  if (write) {
    // Store our new inode in the right spot in the array
    inodes[offset] = *inode;

    // Write block of inodes back to disk
    if (write_block(fs, sector, inodes) == -1) {
      ERROR("Error writing inode block back to disk\n");
      return -1;
    }
  } else {
    *inode = inodes[offset];
  }

  return 0;
}

int get_physical_block_num(struct wtfs_state *fs, struct inode *inp,
                           size_t file_block_index) {
  // check if logical block index is valid for this inode
  if (file_block_index > inode_get_size(inp) / fs->super.s_block_size) {
    ERROR("Logical index %lu is greater than number of valid blocks in inode "
          "%d\n",
          file_block_index, inode_get_size(inp) / fs->super.s_block_size);
    return -1;
  }

  if ((inp->i_mode & ILARG) != 0) {
    // Large mode
    // 1791 (7*256 - 1) (last valid addr in singly indirect)
    // 67327 (last valid addr overall)
    // uint16_t
    if (file_block_index < 1792) { // singly indirect, could also check with
                                   // file_block_index/256 < 7
      int inode_addr_index = file_block_index / 256; // index within inode
      int offset =
          file_block_index %
          256; // offset of file data block num within block read from disk

      int sector = inp->i_addr[inode_addr_index];

      uint16_t block_nums[256];
      if (read_block(fs, sector, block_nums) == -1) {
        ERROR("Error reading indirect block, sector %d, in "
              "get_physical_block_num\n",
              sector);
        return -1;
      }

      return block_nums[offset];
    } else if (file_block_index < 67328) { // doubly indirect
      int double_indirect_sector = inp->i_addr[7];
      int indirect_block_num = file_block_index / 256 - 7;

      uint16_t double_indirect_block[256];
      if (read_block(fs, double_indirect_sector, double_indirect_block) == -1) {
        ERROR("Error reading doubly indirect block, sector %d, in "
              "get_physical_block_num\n",
              double_indirect_sector);
        return -1;
      }

      int indirect_block_sector = double_indirect_block[indirect_block_num];

      uint16_t indirect_block[256];

      if (read_block(fs, indirect_block_sector, indirect_block) == -1) {
        ERROR("Error reading singly indirect block, sector %d, in "
              "get_physical_block_num\n",
              indirect_block_sector);
        return -1;
      }

      int offset = file_block_index % 256;
      return indirect_block[offset];
    } else {
      ERROR("Impossible logical index\n");
      return -1;
    }
  } else {
    // Small mode (8 block numbers in the inode point to data blocks containing
    // the file data)
    if (file_block_index > 7) {
      ERROR("[get_physical_block_num] Logical index %d is greater than number "
            "of valid blocks in inode "
            "in small mode\n",
            file_block_index);
      return -1;
    }

    int block_num = inp->i_addr[file_block_index];

    return block_num;
  }

  ERROR("Should never reach here in get_physical_block_num\n");
  return -1;
}

// Given a buffer of block numbers, allocates a new indirect block,
// flushes it to disk, and returns that newly allocated block number
static int create_indirect_block(struct wtfs_state *fs,
                                 uint16_t block_nums[256]) {
  // Allocate new block for indirect block
  int indirect_block_num = alloc_block(fs);

  if (indirect_block_num == -1) {
    ERROR("Unable to allocate indirect block when expanding inode\n");
    return -1;
  }

  if (write_block(fs, indirect_block_num, block_nums) == -1) {
    ERROR("Error writing indirect block to disk\n");
    return -1;
  }

  return indirect_block_num;
}

int remove_block_from_inode(struct wtfs_state *fs, struct inode *inp) {
  // Cases:
  // Small mode and staying small (just zero inode slot)
  // Large mode and changing to small (free indirect, copy contents to inode)
  // Large mode removing first index of an indirect block (should free indirect
  // block and zero slot in inode) Large mode removing first index of indirect
  // block in doubly indirect block (should free indirect block and zero slot in
  // doubly indirect) Large mode removing first indext of first indirect block
  // in doubly indirect block (should free indirect and doubly indirect and zero
  // 8th slot in inode) Other large mode cases (just zeroing whatever the index
  // is in an indirect/doubly indirect's indirect block)

  // First, we update the size of the inode to remove all valid bytes in the
  // last block
  int last_block_size = inode_get_size(inp) % fs->super.s_block_size;
  if (last_block_size == 0) {
    last_block_size = fs->super.s_block_size;
  }
  inode_set_size(inp, inode_get_size(inp) - last_block_size);

  int new_size = inode_get_size(inp);
  int remove_index;

  if (new_size == 0) {
    remove_index = 0;
  } else {
    remove_index = (new_size - 1) / fs->super.s_block_size +
                   1; // subtract one from size because indexes are 0-indexed
                      // and size is 1-indexed
  }

  DEBUG("[remove_block_from_inode] Removing block %d frome inode with current size "
        "%d\n",
        remove_index, new_size);
  DEBUG("[remove_block_from_inode] Removing logical index: %d\n", remove_index);

  if ((inp->i_mode & ILARG) != 0) { // Inode is in large mode
    // Removing 9th block num means we should switch back to small mode
    if (remove_index <= 8) {
      if (remove_index != 8) {
        // If it's < 8, then we should have already switched back to small mode
        // previously so should never make it here
        ERROR("Something's gone very wrong\n");
        return -1;
      }

      // Read in the indirect block (can only be one at this point, in position
      // 0)
      int indirect_block_num = inp->i_addr[0];
      uint16_t block_nums[256];
      if (read_block(fs, indirect_block_num, block_nums) == -1) {
        ERROR("Error reading indirect block\n");
        return -1;
      }

      // Copy its valid contents (8 block nums) back into the inode's array
      for (int i = 0; i < 8; i++) {
        inp->i_addr[i] = block_nums[i];
      }

      // Switch the inode mode to small
      inp->i_mode &= ~ILARG;

      // Free the indirect block
      if (free_block(fs, indirect_block_num) == -1) {
        ERROR("Error freeing indirect block\n");
        return -1;
      }

      // The caller should write inode changes back to disk
      return 0;
    }
    // Removing something within the first 7 indirect blocks
    else if (remove_index < 1792) { // singly indirect, could also check with
                                    // file_block_index/256 < 7
      int indirect_block_num_index = remove_index / 256; // index within inode
      int offset = remove_index % 256; // offset of file data block num within
                                       // indirect block read from disk

      // If this is the first block num in the indirect block,
      // then we need to free the indirect block and zero out the right slot in
      // the inode
      if (offset == 0) {
        // Free the indirect block
        if (free_block(fs, inp->i_addr[indirect_block_num_index]) == -1) {
          ERROR("Error freeing indirect block\n");
          return -1;
        }

        // Zero out that slot in the inode
        inp->i_addr[indirect_block_num_index] = 0;

        return 0;
      }

      // Otherwise, we're removing something partway through an indirect block
      // So just zero out the right block num in the indirect block and write it
      // back to disk
      int indirect_block_num = inp->i_addr[indirect_block_num_index];

      uint16_t block_nums[256];
      int response = read_block(fs, indirect_block_num, block_nums);

      if (response == -1) {
        ERROR("Error reading indirect block in get_physical_block_num\n");
        return -1;
      }

      block_nums[offset] = 0;

      // Write block back to disk
      if (write_block(fs, indirect_block_num, block_nums) == -1) {
        ERROR("Error writing indirect block back to disk\n");
        return -1;
      }

      return 0;
    }
    // Removing something within the doubly indirect block
    else if (remove_index <
             67328) { // NOTE: We should limit by size of the system??
      // index of relevant indirect block num within doubly indirect block
      int indirect_block_num_index = remove_index / 256 - 7;

      // offset within indirect block at which to place new block num
      int offset = remove_index % 256;

      // Read the doubly indirect block
      int double_indirect_block_num = inp->i_addr[7];
      uint16_t indirect_block_nums[256];

      if (read_block(fs, double_indirect_block_num, indirect_block_nums) ==
          -1) {
        ERROR("Error reading doubly indirect block in "
              "get_physical_block_num\n");
        return -1;
      }

      // Removing the very first block num in the doubly indirect block
      // So we need to free the first indirect block in the doubly indirect
      // block and the doubly indirect block itself Then zero out the 8th slot
      // in the inode
      if (indirect_block_num_index == 0 && offset == 0) {
        // Free the first indirect block
        if (free_block(fs, indirect_block_nums[0]) == -1) {
          ERROR("Error freeing first indirect block in doubly indirect\n");
          return -1;
        }

        // Free the doubly indirect block
        if (free_block(fs, double_indirect_block_num) == -1) {
          ERROR("Error freeing doubly indirect block\n");
          return -1;
        }

        // Zero the last slot in the inode
        inp->i_addr[7] = 0;

        return 0;
      }
      // Removing a block num partway through the doubly indirect block
      // So modify it and write it back to disk
      else {
        // Removing the first block num in an indirect block
        // So need to free the indirect block and zero its place in the doubly
        // indirect block
        if (offset == 0) {
          // Free the indirect block
          if (free_block(fs, indirect_block_nums[indirect_block_num_index]) ==
              -1) {
            ERROR("Error freeing indirect block partway through doubly "
                  "indirect block\n");
            return -1;
          }

          // Zero out that slot in the doubly indirect block
          indirect_block_nums[indirect_block_num_index] = 0;

        }
        // Removing a block num partway through an indirect block
        else {
          int indirect_block_num =
              indirect_block_nums[indirect_block_num_index];

          // Read the relevant indirect block
          uint16_t block_nums[256];

          if (read_block(fs, indirect_block_num, block_nums) == -1) {
            ERROR("Error reading indirect block in get_physical_block_num\n");
            return -1;
          }

          // Put the new block num in the indirect block and write it back to
          // disk
          block_nums[offset] = 0;

          if (write_block(fs, indirect_block_num, block_nums) == -1) {
            ERROR("Error writing indirect block back to disk\n");
            return -1;
          }
        }

        // Write the updated doubly indirect block back to disk
        if (write_block(fs, double_indirect_block_num, indirect_block_nums) ==
            -1) {
          ERROR("Error writing doubly indirect block back to disk\n");
          return -1;
        }

        return 0;
      }
    } else {
      ERROR("Impossible logical index\n");
      return -1;
    }
  } else { // inode is in small mode
    if (remove_index < 8) {
      inp->i_addr[remove_index] = 0;
      return 0;
    }

    if (remove_index > 8) {
      ERROR("This shouldn't have happened, inode was in small node but logical "
            "index is %d\n",
            remove_index);
      return -1;
    }

    return 0;
  }
}

/*
  ==============================================================
  add_block_to_inode()

  TASK 3 (CS 3281): you write Cases 1a, 1b, 2b and 2c (marked TODO).
  Cases 2a, 3a and 3b, which handle the doubly indirect block, are
  PROVIDED: read them as worked examples, but do not change them.
  The case conditions, the index calculations and the final size update
  are provided as well.
  ==============================================================
*/
int add_block_to_inode(struct wtfs_state *fs, struct inode *inp,
                       uint16_t block_num, int num_valid_bytes) {
  /*
    First, check all our parameters are valid
  */

  if (block_num < DATABLOCK_START_SECTOR) {
    ERROR("[add_block_to_inode] Block number %d is invalid, must be a physical "
          "data block number\n",
          block_num);
    return -1;
  }

  // Check that num_valid_bytes is reasonable
  if (num_valid_bytes <= 0 || num_valid_bytes > fs->super.s_block_size) {
    ERROR("Between 1 and %d bytes of the new block may be valid. %d bytes not "
          "possible.\n",
          fs->super.s_block_size, num_valid_bytes);
    return -1;
  }

  // Check that the current size of the inode is aligned to a block boundary
  if (inode_get_size(inp) % fs->super.s_block_size != 0) {
    ERROR("[add_block_to_inode] Size of file must be aligned to block boundary "
          "when this function is called\n");
    return -1;
  }

  /*
    Calculate the number of data blocks currently in the file
    Note that we are now guaranteed to have a file size at a block boundary
    after the error check above
  */
  int cur_size = inode_get_size(inp);
  int num_data_blocks = cur_size / fs->super.s_block_size;
  int in_small_mode = (inp->i_mode & ILARG) == 0;

  /*
    Figure out the logical block index that this new block will be in the inode.
    The index for the NEW data block number is equal to the current number of
    data blocks, because we want to add the new number to the next empty slot.
  */
  int new_logical_index = num_data_blocks;

  /*
    ==============================================================
    Case 1: Small mode (<= 8 data blocks stored directly in inode)
    ==============================================================
  */
  if (in_small_mode) {
    /*
      -------------------------------------------------------------------------
      Case 1a: Out of room in small mode, transition to large mode and begin
      using singly indirect blocks
      -------------------------------------------------------------------------
    */
    if (num_data_blocks == 8) {

      /*
        Switch flag to large mode
      */
      // TODO
      inp->i_mode |= ILARG; // have to use |= because = removes file type

      /*
        Write all current block nums and the new one into a new indirect block
        Only block numbers move: copy the 8 block numbers held in the inode into
        the new indirect block, followed by the new one. No data block is copied.
      */
      // TODO
      uint16_t block_nums[256] = {0};

      for (int i = 0; i < 8; i++) {
        block_nums[i] = inp->i_addr[i];
      }

      block_nums[8] = block_num;

      int indirect_block_num = create_indirect_block(fs, block_nums);
      if (indirect_block_num == -1) {
        return -1;
      }

      /*
        Store the new indirect block num in the first slot of the inode
        And zero out the remaining slots now that those data block nums are
        stored in the indirect block
      */
      // TODO
      inp->i_addr[0] = indirect_block_num;
      for (int i = 1; i < 8; i++) {
        inp->i_addr[i] = 0;
      }
    }
    /*
      -------------------------------------------------------------------------
      Case: 1b: Space left in small mode, just add a new data block number to
      the inode's array
      -------------------------------------------------------------------------
    */
    else {
      // TODO
      inp->i_addr[new_logical_index] = block_num;
    }
  }
  /*
    Large mode
  */
  else {

    int max_num_blocks_before_doubly_indirect = 256 * 7;
    int max_num_blocks_in_doubly_indirect = 256 * 256;
    int max_num_blocks_in_file = max_num_blocks_in_doubly_indirect +
                                 max_num_blocks_before_doubly_indirect;
    /*
      ==============================================================
      Case 2: Large mode, but doesn't use doubly-indirect block
      ==============================================================
    */
    if (num_data_blocks <= max_num_blocks_before_doubly_indirect) {
      /*
        -----------------------------------------------------------------------
        Case 2a: Filled all 7 indirect blocks in inode, begin using doubly
        indirect block in 8th slot
        PROVIDED (CS 3281): read this case, do not change it
        -----------------------------------------------------------------------
      */
      if (num_data_blocks == max_num_blocks_before_doubly_indirect) {
        /*
          Since we're creating the doubly indirect block, we also need to create
          the first singly indirect block in it And our new data block number
          should go in the first spot in that singly indirect block
        */

        /*
          Create a new indirect block, and store the new data block num in
          the first slot
        */
        uint16_t block_nums[256] = {0};
        block_nums[0] = block_num;

        int indirect_block_num = create_indirect_block(fs, block_nums);

        if (indirect_block_num == -1) {
          ERROR("Error creating new indirect block\n");
          return -1;
        }

        /*
          Create a new doubly indirect block, and store the new singly
          indirect block num in the first slot
        */
        uint16_t indirect_block_nums[256] = {0};
        indirect_block_nums[0] = indirect_block_num;

        int doubly_indirect_block_num =
            create_indirect_block(fs, indirect_block_nums);

        if (doubly_indirect_block_num == -1) {
          ERROR("Error creating new doubly indirect block\n");
          return -1;
        }

        /*
          Store the doubly indirect block num in the last slot of the inode's
          array
        */
        inp->i_addr[7] = doubly_indirect_block_num;
      }
      /*
        -----------------------------------------------------------------------
        Case 2b: Existing singly indirect blocks full, add new data block to new
        singly indirect block
        -----------------------------------------------------------------------
      */
      else if (num_data_blocks % 256 == 0) {

        int indirect_block_num_index =
            new_logical_index / 256; // index on indirect block within inode

        // If this block num is going to go at the first position in an indirect
        // block, then we need to make a new indirect block to hold it
        // TODO
        uint16_t block_nums[256] = {0};
        block_nums[0] = block_num;

        int indirect_block_num = create_indirect_block(fs, block_nums);

        if (indirect_block_num == -1) {
          return -1;
        }

        // store the new indirect block num at the correct position in the inode
        // TODO
        inp->i_addr[indirect_block_num_index] = indirect_block_num;
      }
      /*
        -----------------------------------------------------------------------
        Case 2c: Space left in existing singly indirect block, add new data
        block to existing singly indirect block
        -----------------------------------------------------------------------
      */
      else {
        int indirect_block_num_index =
            new_logical_index / 256; // index of indirect block within inode
        int block_num_index =
            new_logical_index % 256; // offset of file data block num within
                                     // indirect block read from disk

        // Add the block partway through an existing indirect block
        // TODO
        int indirect_block_num = inp->i_addr[indirect_block_num_index];
        uint16_t block_nums[256];

        if (read_block(fs, indirect_block_num, block_nums) == -1) {
          return -1;
        }

        block_nums[block_num_index] = block_num;

        // write block back to disk
        // TODO
        if (write_block(fs, indirect_block_num, block_nums) == -1) {
          return -1;
        }
      }
    }

    /*
      ==============================================================
      Case 3: Large mode AND doubly indirect block in use
      PROVIDED (CS 3281): Cases 3a and 3b are complete, do not change them
      ==============================================================
    */
    else if (num_data_blocks < max_num_blocks_in_file) {

      // The doubly indirect block already exists, so get the number from the
      // inode and read it from disk
      int doubly_indirect_block_num = inp->i_addr[7];
      uint16_t indirect_block_nums[256];

      if (read_block(fs, doubly_indirect_block_num, indirect_block_nums) ==
          -1) {
        ERROR("Error reading doubly indirect block in "
              "add_block_to_inode\n");
        return -1;
      }

      int indirect_block_num_index = new_logical_index / 256 - 7;

      /*
        -----------------------------------------------------------------------
        Case 3a: Existing singly indirect blocks full, add new data block number
        to a new singly indirect block within doubly indirect block
        -----------------------------------------------------------------------
      */
      if ((num_data_blocks - max_num_blocks_before_doubly_indirect) % 256 ==
          0) {
        /*
          Make a new indirect block
        */
        uint16_t block_nums[256] = {0};
        block_nums[0] = block_num;

        int indirect_block_num = create_indirect_block(fs, block_nums);

        if (indirect_block_num == -1) {
          ERROR("Error creating new indirect block\n");
          return -1;
        }

        // store the new indirect block num at the correct position in the
        // doubly indirect block and write it back to disk
        indirect_block_nums[indirect_block_num_index] = indirect_block_num;
        if (write_block(fs, doubly_indirect_block_num, indirect_block_nums) ==
            -1) {
          ERROR("Error writing doubly indirect block back to disk\n");
          return -1;
        }
      }
      /*
        -----------------------------------------------------------------------
        Case 3b: Space left in existing singly indirect block within doubly
        indirect block, update existing singly indirect block with new data
        block number
        -----------------------------------------------------------------------
      */
      else {
        /*
          We're putting the new data block num within an existing indirect block
          So calculate the index of the last indirect block in the doubly
          indirect block And the index the data block num should go at in the
          singly indirect block
        */

        int indirect_block_num = indirect_block_nums[indirect_block_num_index];

        int block_num_index = new_logical_index % 256;

        /*
          - Read the relevant singly indirect block
          - Store the new data block num in it
          - Write the indirect block back to disk
        */
        uint16_t block_nums[256];

        if (read_block(fs, indirect_block_num, block_nums) == -1) {
          ERROR("Error reading indirect block in add_block_to_inode\n");
          return -1;
        }

        block_nums[block_num_index] = block_num;

        if (write_block(fs, indirect_block_num, block_nums) == -1) {
          ERROR("Error writing indirect block back to disk\n");
          return -1;
        }
      }
    }
    /*
      Otherwise, size is too big
    */
    else {
      ERROR("[add_block_to_inode] File size cannot be larger than %d\n",
            max_num_blocks_in_file);
      return -1;
    }
  }

  /*
    PROVIDED (CS 3281): the size of the inode is updated here for every case.
    Do not add num_valid_bytes to the size again inside your cases.
  */
  inode_set_size(inp, inode_get_size(inp) + num_valid_bytes);

  return 0;
}

int wtfs_stat(void *state, void *file, struct nk_fs_stat *st) {
  struct wtfs_state *fs = (struct wtfs_state *)state;
  uint32_t inum = (uint32_t)(uint64_t)file;

  struct inode inode;

  if (read_inode(fs, inum, &inode) == -1) {
    ERROR("Error getting inode with number %d in stat\n", inum);
    return -1;
  }

  st->st_size = inode_get_size(&inode);
  return 0;
}
