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
#include <stdint.h>

#ifndef WTFS_DEFINE_H
#define WTFS_DEFINE_H

/**
 * Disk layout
 * ----------------------------------------------
 * Block 0 - The bootblock. The first 16-bit word of this sector should be 0407.
 * Block 1 - The superblock
 * Block 4 - The start of the inode area of the disk.
 *    The s_isize field within the superblock tells how many blocks of
 *    inodes there are.
 * Block 4 + s_isize : The rest of the blocks on disk.
 */

#define BOOTBLOCK_SECTOR 0
#define SUPERBLOCK_SECTOR 1
#define INODE_BITMAP_SECTOR 2
#define DATA_BLOCK_BITMAP_SECTOR 3
#define INODE_START_SECTOR 4
#define DATABLOCK_START_SECTOR 260
#define ROOT_INUMBER 1 // **Inodes are 1 indexed**
#define BOOTBLOCK_MAGIC_NUM 0x0407
#define MAX_DIR_NAME_LENGTH 14

typedef int FileDescriptor;

// Directory entry
struct dirent {
  uint16_t d_inumber;

  /* The name corresponding to d_inumber; note: if the name is
   * MAX_DIR_NAME_LENGTH long, then there is no null terminating
   * character! */
  char d_name[MAX_DIR_NAME_LENGTH];
};

// Inode layout
struct inode {
  uint16_t i_mode;     // bit vector of file type and permissions
  uint8_t i_uid;       // owner
  uint8_t i_gid;       // group of owner
  uint32_t i_size;     // size of file
  uint16_t i_addr[8];  // block numbers for the file's data. For small
                       // files, these are the blocks of data. For
                       // large files these are indirect blocks,
                       // except for i_addr[7], which is a doubly
                       // indirect block. A block number of zero means
                       // "no such block".
  uint16_t i_atime[2]; // access time
  uint16_t i_mtime[2]; // modify time
};

/* modes */
#define IALLOC 0x8000 // file is used
#define IFMT 0x6000   // type of file
#define IFDIR 0x4000  // directory
#define IFCHR 0x2000  // character special
#define IFBLK 0x6000  // block special, 0 is regular
#define ILARG 0x1000  // large addressing algorithm
#define ISUID 0x800   // set user id on execution
#define ISGID 0x400   // set group id on execution
#define ISVTX 0x200   // save swapped text even after use
#define IREAD 0x100   // read, write, execute permissions
#define IWRITE 0x80
#define IEXEC 0x40

// Superblock layout
struct wtfs_superblock {
  uint16_t s_isize;      // size in blocks of I list (num blocks of inodes)
  uint16_t s_fsize;      // size in blocks of entire volume
  uint8_t s_flock;       // lock during free list manipulation
  uint8_t s_ilock;       // lock during I list manipulation
  uint8_t s_fmod;        // super block modified flag
  uint8_t s_ronly;       // mounted read-only flag
  uint16_t s_time[2];    // current date of last update
  uint16_t s_block_size; // size of a single block on disk
  uint8_t pad[498]; // aligns struct filsys to be 512 bytes in size (the block
                    // size!)
};

#endif
