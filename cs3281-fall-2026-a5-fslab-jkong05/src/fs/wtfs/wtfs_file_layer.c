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

#include "wtfs_file_layer.h"

// =========================================
// FILE LAYER
// =========================================

int read_file_block(struct wtfs_state *fs, uint32_t inumber,
                    int file_block_index, void *buf) {
  // Read relevant inode
  struct inode inode;
  if (read_inode(fs, inumber, &inode) == -1) {
    ERROR("Error getting inode %d in read_file_block\n", inumber);
    return -1;
  }

  // calculate how many blocks are in this file
  // and get the size of the last block
  int file_size = inode_get_size(&inode);
  int last_block_size = file_size % fs->super.s_block_size;
  int num_blocks;

  if (last_block_size == 0) {
    num_blocks = file_size / fs->super.s_block_size;
    last_block_size = fs->super.s_block_size;
  } else {
    num_blocks = file_size / fs->super.s_block_size + 1;
  }

  // Get physical block number on disk from logical block number
  int disk_block_num = get_physical_block_num(fs, &inode, file_block_index);

  if (disk_block_num == -1) {
    ERROR("Error getting physical block num from inode on index %d in "
          "read_file_block\n",
          file_block_index);
    return -1;
  }

  // Read block from disk into buf
  int bytes_read = read_block(fs, disk_block_num, buf);

  if (bytes_read == -1) {
    ERROR("Error reading data block %d\n", disk_block_num);
    return -1;
  }

  // if we just read the last block, the number of valid bytes might be less
  // than fs->super.s_block_size
  if (file_block_index == num_blocks - 1) {
    return last_block_size;
  }

  return bytes_read;
}

int write_file_block(struct wtfs_state *fs, struct inode *inode,
                     int file_block_index, void *buf) {
  int phys_block_num = get_physical_block_num(fs, inode, file_block_index);

  if (phys_block_num == -1) {
    ERROR("Error getting physical block num from logical block num %d\n",
          file_block_index);
    return -1;
  }

  DEBUG("[write_file_block] before write to disk, block num: %d\n",
        phys_block_num);
  int num_bytes_written = write_block(fs, phys_block_num, buf);
  if (num_bytes_written == -1) {
    ERROR("Error writing block to disk in write_file_block\n");
    return -1;
  }

  return num_bytes_written;
}

ssize_t wtfs_read_write(void *state, void *file, void *buf, off_t offset,
                        size_t num_bytes, bool write) {
  struct wtfs_state *fs = (struct wtfs_state *)state;
  uint32_t inum = (uint32_t)(uint64_t)file;

  struct inode inode;

  // Get the inode for the file
  if (read_inode(fs, inum, &inode) == -1) {
    ERROR("Error getting inode %d in wtfs_nk_read_write\n", inum);
    return -1;
  }

  // Check for valid read range/whether we need to expand the file (if writing)
  if (((size_t)offset >= inode_get_size(&inode)) && !write) {
    DEBUG("starting read past end of file returns 0\n");
    return 0;
  }

  if (offset + num_bytes > inode_get_size(&inode)) {
    // If writing, just expand file
    if (write) {
      DEBUG("Expanding file for write\n");
      if (truncate_file(fs, &inode, inum, offset + num_bytes) == -1) {
        ERROR("Error expanding file before write\n");
        return -1;
      }
    }
    // If reading, reduce read range to what will fit inside file
    else {
      num_bytes = inode_get_size(&inode) - offset;
      DEBUG("Reducing num_bytes to %d\n", num_bytes);
    }
  }

  uint64_t bytes = 0;

  int first_block_index = offset / fs->super.s_block_size; // floor division
  // subtract 1 from num_bytes bc we're interested in the last index that we'll
  // read
  int last_block_index = (offset + num_bytes - 1) / fs->super.s_block_size;

  // handle edge case of both offset and num_bytes = 0
  if (last_block_index < 0) {
    last_block_index = 0;
  }

  DEBUG("[wtfs_nk_read_write] offset: %d\n", offset);

  DEBUG("[wtfs_nk_read_write] First block: %d, Last block: %d\n",
        first_block_index, last_block_index);

  int start_offset =
      offset %
      fs->super
          .s_block_size; // offset within the first block to start reading from
  int num_end_bytes =
      (offset + num_bytes) %
      fs->super.s_block_size; // num bytes we want to read from the last block

  if (num_end_bytes == 0) {
    num_end_bytes = fs->super.s_block_size;
  }

  uint8_t block_buf[fs->super.s_block_size];
  for (int i = first_block_index; i <= last_block_index; i++) {
    if (read_file_block(fs, inum, i, block_buf) == -1) {
      if (i == first_block_index) {
        ERROR("Error reading partial first block %d on inum %d in "
              "wtfs_nk_read_write\n",
              i, inum);
        return -1;
      } else if (i == last_block_index) {
        ERROR("Error reading partial last block %d on inum %d in "
              "wtfs_nk_read_write\n",
              i, inum);
        return -1;
      } else {
        ERROR("Error reading block %d on inum %d in wtfs_nk_read_write\n", i,
              inum);
        return -1;
      }
    }

    // Handle case of a read/write less than a block in size
    if (i == first_block_index && first_block_index == last_block_index) {
      if (write) {
        DEBUG("Writing %d bytes\n", num_bytes);
        memcpy(block_buf + start_offset, buf, num_bytes);
      } else {
        DEBUG("Reading %d bytes: %s\n", num_bytes, block_buf);
        memcpy(buf, block_buf + start_offset, num_bytes);
      }
      bytes += num_bytes;
    }
    // otherwise it's a > 1 block read/write
    else if (i == first_block_index) {
      if (write) {
        DEBUG("Writing %d bytes to first block, starting at offset: %d\n",
              fs->super.s_block_size - start_offset, start_offset);
        memcpy(block_buf + start_offset, buf,
               fs->super.s_block_size - start_offset);
      } else {
        DEBUG("Reading %d bytes from first block: %s\n",
              fs->super.s_block_size - start_offset, block_buf);
        memcpy(buf, block_buf + start_offset,
               fs->super.s_block_size - start_offset);
      }
      buf += fs->super.s_block_size -
             start_offset; // move destination pointer to end of what we just
                           // copied in
      bytes += fs->super.s_block_size - start_offset;
    } else if (i == last_block_index) {
      if (write) {
        DEBUG("Writing %d bytes to last block\n", num_end_bytes);
        memcpy(block_buf, buf, num_end_bytes);
      } else {
        DEBUG("Reading %d bytes from last block: %s\n", num_end_bytes,
              block_buf);
        memcpy(buf, block_buf, num_end_bytes);
      }
      bytes += num_end_bytes;
    } else { // full block, just copy the whole thing over
      DEBUG("%s from a middle block\n", write ? "Writing" : "Reading");
      if (write) {
        memcpy(block_buf, buf, fs->super.s_block_size);
      } else {
        memcpy(buf, block_buf, fs->super.s_block_size);
      }
      buf += fs->super.s_block_size;
      bytes += fs->super.s_block_size;
    }

    // If writing, need to flush current block_buf back to disk
    if (write) {
      if (write_file_block(fs, &inode, i, block_buf) == -1) {
        ERROR("Error writing block to disk during file write\n");
        return -1;
      }
    }
  }

  if (bytes != num_bytes) {
    ERROR("Uh oh, expected to %s %d bytes but only %s %d bytes\n",
          write ? "write" : "read", num_bytes, write ? "wrote" : "read", bytes);
    return -1;
  }

  return bytes;
}

/*
  =========================================
  truncate_file()

  PROVIDED (CS 3281): this function is complete. Read it, but do not
  change it. To grow a file it calls alloc_block(), which runs your
  reserve_bit_in_bitmap(), and your add_block_to_inode().
  =========================================
*/
int truncate_file(struct wtfs_state *fs, struct inode *inode, uint32_t inum,
                  off_t len) {
  /*
   * Check that len is valid (not bigger than the maximum possible file size)
   * Max data blocks in a file is constained by the data block bitmap.
   * 4096 total available data blocks in the file system,
   * -1 directory entries block (root directory),
   * -7 indirect blocks,
   * -1 doubly indirect block,
   * -9 indirect blocks (within the doubly indirect),
   * = 4078 data blocks:
   *    with 7*256 pointed to from indirect blocks,
   *    with 8*256 + 238 pointed to from the doubly indirect through 9 indirect blocks.
   */
  if (len > 4078 * fs->super.s_block_size) {
    ERROR("Max file size is %d, cannot expand file to larger than that.\n",
          4078 * fs->super.s_block_size);
    return -1;
  }

  /*
  - Do some math to determine the current and desired size of the file in blocks
    and how many bytes are in/should be in the last block of the file
  */
  int cur_size_bytes = inode_get_size(inode);
  int cur_size_blocks = CEIL_DIV(cur_size_bytes, fs->super.s_block_size);
  int cur_last_block_size = cur_size_bytes % fs->super.s_block_size;
  if (cur_last_block_size == 0) {
    cur_last_block_size = fs->super.s_block_size;
  }

  int new_size_bytes = len;
  int new_size_blocks = CEIL_DIV(new_size_bytes, fs->super.s_block_size);
  int new_last_block_size = new_size_bytes % fs->super.s_block_size;
  if (new_last_block_size == 0) {
    new_last_block_size = fs->super.s_block_size;
  }

  DEBUG("[wtfs_truncate] changing size of file from %d to %d bytes\n",
        cur_size_bytes, new_size_bytes);
  DEBUG("[wtfs_truncate] last_block_size: %d\n", new_last_block_size);

  /*
  If we're expanding the file, there are two cases to consider:
    1. The size is increasing past the end of the current last block, so we need
  to allocate more blocks to the file.
      - First, if the existing last block of the file isn't full, increment the
        size of the inode to include that whole last block
      - Then, for each new block we need to:
        - Allocate a new data block on disk (blocks are zeroed out automatically)
        - Add that block number to the file's inode

    2. The size is not increasing past the end of the current last block
      - Since no new blocks are being allocated, we can simply update the size
  field of the inode
  */

  if (new_size_bytes > cur_size_bytes) {     // expand the file
    if (new_size_blocks > cur_size_blocks) { // need to allocate new block(s)
      // If the existing last block of the file isn't full, increment the size
      // to include that whole last block
      if (cur_last_block_size != fs->super.s_block_size) {
        inode_set_size(inode, cur_size_bytes + fs->super.s_block_size -
                                  cur_last_block_size);
      }

      int new_block_num;
      for (int i = cur_size_blocks; i < new_size_blocks; i++) {
        // Allocate a new data block (alloc_block also handles zeroing it out)
        new_block_num = alloc_block(fs);

        if (new_block_num == -1) {
          ERROR("Unable to allocate new block in truncate\n");
          return -1;
        }

        // Figure out how many bytes in the new block should be valid
        int new_valid_bytes = 0;
        if (i == new_size_blocks - 1) { // last block might not be a full block of valid bytes
          new_valid_bytes = new_last_block_size;
        } else { // for full blocks, size will have increased by block size
          new_valid_bytes = fs->super.s_block_size;
        }

        // update inode with new data block num
        if (add_block_to_inode(fs, inode, new_block_num, new_valid_bytes) ==
            -1) {
          ERROR("Unable to add new block to inode in truncate\n");
          return -1;
        }

        DEBUG("[wtfs_truncate] Added block %d to inode %d, new length: %d\n",
              new_block_num, inum, inode_get_size(inode));
      }
    } else { // don't need to allocate any new blocks so just update the size
      // update inode to reflect new size
      inode_set_size(inode, new_size_bytes);
    }

    /*
    If we're shrinking the file, we may need to remove data blocks from it.
    We remove data blocks from a file starting at the end, so for each one we
    remove we:
      - Free the last data block in the file
      - Remove that data block from the file's inode

    However, unless len is divisible by the block size, we'll also have to
    reduce the size within the last block of the file:
      - Zero out any newly invalid bytes in the last block (if there is still a last block!)
      - Set the inode's size field accordingly
    */

  } else if (new_size_bytes < cur_size_bytes) { // shrink the file
    DEBUG("[wtfs_truncate] Shrinking file from %d to %d bytes\n",
          cur_size_bytes, new_size_bytes);
    DEBUG("[wtfs_truncate] (from %d to %d blocks)\n", cur_size_blocks,
          new_size_blocks);
    // Free blocks outside new length
    for (int i = cur_size_blocks - 1; i >= 0 && i >= new_size_blocks; i--) {
      int block_num = get_physical_block_num(fs, inode, i);

      if (block_num == -1) {
        ERROR("Error getting physical block num from inode\n");
        return -1;
      }

      if (free_block(fs, block_num) == -1) {
        ERROR("Unable to free block in truncate\n");
        return -1;
      }

      // Zero out the newly invalid block num in the inode
      // This also takes care of changing inode mode/size and freeing indirect
      // or doubly indirect blocks if necessary
      if (remove_block_from_inode(fs, inode) == -1) {
        ERROR("Failed to zero out block num in inode\n");
        return -1;
      }
    }

    // Zero out bytes in last block (only if there is a last block remaining!)
    if (new_size_blocks > 0) {
      uint8_t last_block[fs->super.s_block_size];
      if (read_file_block(fs, inum, new_size_blocks - 1, last_block) == -1) {
        ERROR("Error reading last block of inode %d when shrinking file\n",
              inum);
        return -1;
      }

      memset(last_block + new_last_block_size, 0,
             fs->super.s_block_size - new_last_block_size);
      DEBUG(
          "[wtfs_truncate] zeroing %d allocated bytes starting from offset %d\n",
          fs->super.s_block_size - new_last_block_size,
          last_block + new_last_block_size);

      // write last block back to disk
      if (write_file_block(fs, inode, new_size_blocks - 1, last_block) == -1) {
        ERROR("Error writing partially zeroed last block back to file\n");
        return -1;
      }
      inode_set_size(inode, new_size_bytes);
    }
  }

  /*
  - As a final way of checking our work, we make sure the size of the inode now
  matches the desired size that was passed in
  - Then we write the file's inode back to disk
  */

  // Check size field of the inode is correct after all the updates
  if (inode_get_size(inode) != (size_t)len) {
    ERROR("Uh oh, expected file size to be %d bytes now, but instead it's %d "
          "bytes\n",
          len, inode_get_size(inode));
    return -1;
  }

  // Flush inode changes to disk
  if (write_inode(fs, inum, inode) == -1) {
    ERROR("Failed to write updated inode back to disk\n");
    return -1;
  }

  return 0;
}

int wtfs_truncate(void *state, void *file, off_t len) {
  struct wtfs_state *fs = (struct wtfs_state *)state;
  int inum = (int)(uint64_t)file;

  struct inode inode;

  if (read_inode(fs, inum, &inode) == -1) {
    ERROR("Error getting inode in truncate\n");
    return -1;
  }

  if (truncate_file(fs, &inode, inum, len) == -1) {
    ERROR("Error truncating file\n");
    return -1;
  }

  return 0;
}
