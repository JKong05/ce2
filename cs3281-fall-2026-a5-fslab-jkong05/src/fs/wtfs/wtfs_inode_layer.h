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
 * This is free software.  You are permitted to use,
 * redistribute, and modify it as specified in the file "LICENSE.txt".
 */

#include "wtfs_bitmap_layer.h"

#ifndef WTFS_INODE_H
#define WTFS_INODE_H

// =========================================
// INODE LAYER
// =========================================

/**
 * @brief Gets size field from inode
 *
 * @param inp
 * @return size
 */
size_t inode_get_size(struct inode *inp);

/**
 * @brief Sets size field of an inode
 *
 * @param inp
 * @param size
 * @return void
 */
void inode_set_size(struct inode *inp, size_t size);

/**
 * @brief Reads/writes a given inode from/to disk
 *
 * @param fs
 * @param inumber
 * @param inode If reading, empty struct where result will be stored. If
 * writing, inode you want to write to disk.
 * @param write flag indicating whether to read or write
 * @return int 0 on success, -1 on failure
 */
int read_write_inode(struct wtfs_state *fs, uint32_t inumber,
                     struct inode *inode, bool write);

// Macros to call read_write_inode
#define read_inode(fs, inumber, inode)                                         \
  read_write_inode(fs, inumber, inode, false)
#define write_inode(fs, inumber, inode)                                        \
  read_write_inode(fs, inumber, inode, true)

/**
 * @brief Given the logical index of a data block in a file, finds the physical
 * block number (the number of the actual block on disk)
 *
 * @param fs
 * @param inp pointer to inode for file
 * @param file_block_index Logical index of block within file (0-indexed)
 * @return int physical block number, or -1 on failure
 */
int get_physical_block_num(struct wtfs_state *fs, struct inode *inp,
                           size_t file_block_index);

/**
 * @brief Removes the last data block from a given inode and updates its size
 * field accordingly
 *
 *
 * @param fs
 * @param inp pointer to inode
 * @return int 0 on success, -1 on failure
 */
int remove_block_from_inode(struct wtfs_state *fs, struct inode *inp);

/**
 * @brief Adds a data block to a given inode
 *
 * NOTE: This function can only be called when the inode's size is aligned at a
 * block boundary (should be equal to the number of blocks in the file * block
 * size)
 *
 * @param fs
 * @param inp pointer to inode
 * @param block_num data block number to be added to inode
 * @param num_valid_bytes number (in range [1, block size]) of bytes that should
 * be valid in the new block (i.e. how much to add to the size of the file)
 * @return int 0 on success, -1 on failure
 */
int add_block_to_inode(struct wtfs_state *fs, struct inode *inp,
                       uint16_t block_num, int num_valid_bytes);

/**
 * @brief Given an inode, stores that inode's file length in the provided
 * nk_fs_stat struct
 *
 * @param fs
 * @param inp pointer to inode
 * @param st struct in which to store file size
 * @return int 0 on success, -1 on failure
 */
int wtfs_stat(void *state, void *file, struct nk_fs_stat *st);

#endif
