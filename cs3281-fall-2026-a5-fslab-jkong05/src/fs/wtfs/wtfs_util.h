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
 * Modified 2026 for Vanderbilt CS 3281 by Mohammad Kavousi.
 *
 * This is free software.  You are permitted to use,
 * redistribute, and modify it as specified in the file "LICENSE.txt".
 */
#include "wtfs_define.h"
#include "wtfs_path_layer.h"

#ifndef WTFS_UTIL_H
#define WTFS_UTIL_H

#define BLOCK_SIZE 512

/**
 * @brief Get the state object.
 * NOTE: If wtfs_reattach is not called after this, whatever disk is already
 * loaded will remain there. After a fresh boot that is the disk NK boots with
 * (ramdisk0), an empty WTFS image.
 *
 * @param s
 * @return int
 */
int get_state(struct wtfs_state **s);

/**
 * @brief Reattach rootfs to the provided device.
 *
 * @param fs
 * @param d
 */
int wtfs_reattach(struct wtfs_state *fs, char *d);

/**
 * @brief Reattach rootfs to the provided device. This is the shell command
 * and uses `get_state(...)` to fetch `wtfs_state` and pass it to
 * `wtfs_reattach(...)`.
 *
 * @param buf Takes in a disk image name
 * @param priv
 * @return int
 */
int nk_wtfs_reattach(char *buf, void *priv);

/**
 * @brief Pretty prints all valid inodes in the file system.
 *
 * @param fs wtfs_state
 */
void print_inodes(struct wtfs_state *fs);

/**
 * @brief Pretty prints a visual of the directory/file hierarchy.
 *
 * @param fs wtfs_state
 */
void print_directory_structure(struct wtfs_state *fs);

/**
 * @brief Utility to check a bitmap bit against an expected bit.
 *
 * @param bitmap
 * @param bitmap_block_num Used for error message.
 * @param bit 1 or 0.
 * @param expected 1 or 0.
 * @return int
 */
int check_bitmap_bit(uint8_t *bitmap, int bitmap_block_num, int bit,
                     int expected);

/**
 * @brief Utility to check an inode against an expected inode.
 *
 * @param fs
 * @param inum
 * @param expected
 * @param print
 * @return int
 */
int check_inode(struct wtfs_state *fs, int inum, struct inode *expected,
                int print);

/**
 * @brief Utilty to check a dirent block against an expected dirent block.
 *
 * @param fs
 * @param block_num
 * @param dirent_index
 * @param expected
 * @param print
 * @return int
 */
int check_dirent_block(struct wtfs_state *fs, int block_num, int dirent_index,
                       struct dirent *expected, int print);

/**
 * @brief Utility to check a dirent against an expected dirent.
 *
 * @param dirent
 * @param expected
 * @param print
 * @return int
 */
int check_dirent(struct dirent *dirent, struct dirent *expected, int print);

/**
 * @brief Utility to check an indirect block against an expected indirect block.
 *
 * @param fs
 * @param block_num
 * @param expected
 * @param print
 * @return int
 */
int check_indirect_block(struct wtfs_state *fs, int block_num,
                         uint16_t *expected, int print);

/**
 * @brief Checks a datablock against an expected datablock.
 *
 * @param fs
 * @param block_num
 * @param expected
 * @param print
 * @return int
 */
int check_data_block(struct wtfs_state *fs, int block_num, void *expected,
                     int print);

/**
 * @brief Pretty prints the allocated inodes
 *
 * @return int
 */
int print_nk_wtfs_inodes();

/**
 * @brief Pretty prints the inode and data block bitmaps.
 *
 * @return int
 */
int print_nk_wtfs_bitmaps();

/**
 * @brief Pretty prints the directory structure in a tree like format.
 *
 * @return int
 */
int print_nk_wtfs_directory_structure();

/**
 * @brief Pretty prints the contents of an indirect block.
 *
 * @param buf Takes in a block number
 * @param priv
 * @return int
 */
int print_nk_wtfs_indirect_block(char *buf, void *priv);

/**
 * @brief Prints the first n bytes of a file. (Remember that paths are absolute
 * and must start with the root /)
 *
 * @param buf Takes in a file path and n bytes
 * @param priv
 * @return int
 */
int print_nk_wtfs_file(char *buf, void *priv);

/**
 * @brief Pretty prints the contents of a dirent block.
 *
 * @param buf Takes in a block number
 * @param priv
 * @return int
 */
int print_nk_wtfs_dir_block(char *buf, void *priv);

#endif
