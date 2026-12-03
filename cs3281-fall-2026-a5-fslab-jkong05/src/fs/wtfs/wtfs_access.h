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

#include <fs/wtfs/wtfs.h>
#include <nautilus/blkdev.h>
#include <nautilus/dev.h>
#include <nautilus/fs.h>
#include <nautilus/nautilus.h>
#include <stdbool.h>

#include "../../../include/dev/ramdisk.h"
#include "wtfs_define.h"

#ifndef WTFS_ACCESS_H
#define WTFS_ACCESS_H

#define FLOOR_DIV(x, y) ((x) / (y))
#define CEIL_DIV(x, y) (((x) / (y)) + !!((x) % (y)))
#define DIVIDES(x, y) (((x) % (y)) == 0)
#define MAX(x, y) ((x) > (y) ? (x) : (y))
#define MIN(x, y) ((x) < (y) ? (x) : (y))

#if NAUT_CONFIG_DEBUG_WTFS_FILESYSTEM_DRIVER
#define DEBUG(fmt, args...) DEBUG_PRINT("wtfs: " fmt, ##args)
#else
#define DEBUG(fmt, args...)
#endif

#define INFO(fmt, args...) INFO_PRINT("wtfs: " fmt, ##args)
#define ERROR(fmt, args...) ERROR_PRINT("wtfs: " fmt, ##args)

struct wtfs_state {
  struct nk_block_dev_characteristics chars;
  struct nk_block_dev *dev;
  struct nk_fs *fs;
  struct wtfs_superblock super;
};

/**
 * @brief Reads/writes superblock on disk
 *
 * @param fs state
 * @param write write flag
 * @return int 0 on success, -1 otherwise
 */
int read_write_superblock(struct wtfs_state *fs, bool write);

// Macros to call read_write_superblock
#define read_superblock(fs) read_write_superblock(fs, false)
#define write_superblock(fs) read_write_superblock(fs, true)

/**
 * @brief Reads or writes to a block on disk
 *
 * @param fs state
 * @param block_num physical block number on disk
 * @param srcdest buffer to read or write into a block
 * @param write write flag
 * @return number of bytes read or written, or -1 on error
 */
int read_write_block(struct wtfs_state *fs, uint32_t block_num, void *srcdest,
                     bool write);

// Macros to call read_write_block
#define read_block(fs, block_num, dest)                                        \
  read_write_block(fs, block_num, dest, false)
#define write_block(fs, block_num, src)                                        \
  read_write_block(fs, block_num, src, true)

#endif
