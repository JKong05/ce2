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
 * Authors: Natalie Hill <nataliehill2025@u.northwestern.edu>
 *          Jason Lu     <jasonlu2025@u.northwestern.edu>
 *
 * This is free software.  You are permitted to use,
 * redistribute, and modify it as specified in the file "LICENSE.txt".
 */

#include "wtfs_access.h"

char *rw[2] = {"read", "write"};

int read_write_superblock(struct wtfs_state *fs, bool write) {

  int rc;

  DEBUG("%s-ing superblock (offset=%u, size=%u) on fs %s, bs=%u, dev_off=%lu, "
        "dev_num=%lu\n",
        rw[write], SUPERBLOCK_SECTOR, fs->super.s_block_size, fs->fs->name,
        fs->chars.block_size, SUPERBLOCK_SECTOR, fs->super.s_block_size);

  if (write) {
    rc = nk_block_dev_write(fs->dev, SUPERBLOCK_SECTOR, 1, &fs->super,
                            NK_DEV_REQ_BLOCKING, 0, 0);
  } else {
    rc = nk_block_dev_read(fs->dev, SUPERBLOCK_SECTOR, 1, &fs->super,
                           NK_DEV_REQ_BLOCKING, 0, 0);
  }

  if (rc) {
    ERROR("Failed to %s superblock due to device error\n", rw[write]);
    return -1;
  }

  return 0;
}

int read_write_block(struct wtfs_state *fs, uint32_t block_num, void *srcdest,
                     bool write) {

  uint32_t block_size = fs->super.s_block_size;
  uint64_t dev_offset =
      FLOOR_DIV(block_num * block_size,
                fs->chars.block_size); // physical offset to start reading from
  uint64_t dev_num = FLOOR_DIV(
      block_size, fs->chars.block_size); // number of physical blocks to read

  // For future reference, chars.block_size should remain 512 Bytes in a
  // non-ramdisk configuration (theoretically doesn't have to be, but let's not
  // introduce any new sources of problems :D)

  int rc;

  DEBUG("%sing block %u on fs %s / dev %s, bs=%u, dev_off=%lu, dev_num=%lu\n",
        rw[write], block_num, fs->fs->name, fs->dev->dev.name, block_size,
        dev_offset, dev_num);

  if (write) {
    rc = nk_block_dev_write(fs->dev, dev_offset, dev_num, srcdest,
                            NK_DEV_REQ_BLOCKING, 0, 0);
  } else {
    rc = nk_block_dev_read(fs->dev, dev_offset, dev_num, srcdest,
                           NK_DEV_REQ_BLOCKING, 0, 0);
  }

  if (rc) {
    ERROR("Failed to %s block %lu due to device error\n", rw[write], block_num);
    return -1;
  }

  return fs->super.s_block_size;
}