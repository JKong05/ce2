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
#include "wtfs_inode_layer.h"

#ifndef WTFS_FILE_H
#define WTFS_FILE_H

// =========================================
// FILE LAYER
// =========================================

/**
 * @brief Reads a data block from a given file into a buffer
 *
 * @param fs
 * @param inumber inode number of file to read from
 * @param file_block_index logical index of block within file (0-indexed)
 * @param buf buffer to read data block into
 * @return int number of valid bytes read, or -1 on failure
 */
int read_file_block(struct wtfs_state *fs, uint32_t inumber,
                    int file_block_index, void *buf);

/**
 * @brief Writes a buffer to a block in a given file
 *
 * @param fs
 * @param inode pointer to inode
 * @param file_block_index logical index of block within file (0-indexed)
 * @param buf 512 byte buffer to write to file block
 * @return int 0 on success, -1 on failure
 */
int write_file_block(struct wtfs_state *fs, struct inode *inode,
                     int file_block_index, void *buf);

/**
 * @brief Reads or writes the specified number of bytes from the given file at
 * the offset
 *
 * @param state
 * @param file file descriptor
 * @param buf if writing, buffer to write to the file. if reading, empty buffer
 * to be filled with file data
 * @param offset offset to start reading/writing at
 * @param num_bytes number of bytes to read/write
 * @param write true if writing, false if reading
 * @return ssize_t number of bytes written/read, or -1 on any error
 */
ssize_t wtfs_read_write(void *state, void *file, void *buf, off_t offset,
                        size_t num_bytes, bool write);

/**
 * @brief Shrinks or expands the given file to the specified length
 *
 * @param state
 * @param inode pointer to an inode
 * @param inum corresponding inode number of inode
 * @param len desired size of file
 * @return 0 on success, -1 otherwise
 */
int truncate_file(struct wtfs_state *fs, struct inode *inode, uint32_t inum,
                  off_t len);

// WARNING: You are strongly advised NOT to use the below function.
//          This exists to satisfy the Nautilus FS interface, but will read its
//          own copy of the inode from disk and therefore invalidate whatever
//          version you may have cached in memory if you call it from another
//          internal function.
/**
 * @brief Shrinks or expands the given file to the specified length
 * NOTE: This is just a wrapper, it fetches the right inode from disk and calls
 * truncate
 *
 * @param state
 * @param file file descriptor
 * @param len desired size of file
 * @return 0 on success, -1 otherwise
 */
int wtfs_truncate(void *state, void *file, off_t len);

#endif