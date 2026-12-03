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

#include <limits.h>
#include <stdbool.h>

#include "wtfs_access.h"

#ifndef WTFS_BITMAP_H
#define WTFS_BITMAP_H

/**
 * @brief Gets a bit from a byte (byte is indexed like an array of bits)
 *
 * @param byte
 * @param index
 * @return int
 */
int get_bit_from_byte(uint8_t byte, int index);

/**
 * @brief Sets a bit in a byte to a value (byte is indexed like an array of
 * bits)
 *
 * @param byte
 * @param index
 * @param value
 * @return int
 */
uint8_t set_bit_in_byte(uint8_t byte, int index, int value);

/**
 * @brief Allocates a data block (and zeroes it out on disk)
 *
 * @param fs
 * @return int number of block allocated, or -1 if no free blocks available/any
 * other failure
 */
int alloc_block(struct wtfs_state *fs);

/**
 * @brief Frees a data block
 *
 * @param fs
 * @param blocknum
 * @return int 0 on success, -1 on failure
 */
int free_block(struct wtfs_state *fs, uint32_t blocknum);

/**
 * @brief Allocates an inode
 *
 * @param fs
 * @return int number of inode allocated, or -1 if no free inode space available
 */
int alloc_inode(struct wtfs_state *fs);

/**
 * @brief Frees an inode
 *
 * @param fs
 * @param inum
 * @return int 0 on success, -1 on failure
 */
int free_inode(struct wtfs_state *fs, uint32_t inum);

/**
 * @brief Reserves the next free bit in a bitmap
 *
 * @param fs
 * @param bitmap_block_num
 * @return int index of reserved bit offset in associated bitmap
 */
int reserve_bit_in_bitmap(struct wtfs_state *fs, uint32_t bitmap_block_num);

/**
 * @brief Frees the bit at the specified index in a bitmap
 *
 * @param fs
 * @param index
 * @param bitmap_block_num
 * @return int 0 on success, -1 on failure
 */
int free_bit_in_bitmap(struct wtfs_state *fs, int index,
                       uint32_t bitmap_block_num);

#endif
