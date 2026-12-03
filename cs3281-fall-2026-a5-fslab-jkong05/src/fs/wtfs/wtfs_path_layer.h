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

#include "wtfs_directory_layer.h"

#ifndef WTFS_PATH_H
#define WTFS_PATH_H

// =========================================
// PATH LAYER
// =========================================

/**
 * @brief Finds the inode number associated with a given path
 *
 * @param fs
 * @param pathname path to file
 * @return int inode number, or -1 on failure
 */
int get_inode_num_by_path(struct wtfs_state *fs, const char *pathname);

/**
 * @brief Given the path to a file, finds its inode number and returns it as a
 * file descriptor
 *
 * @param state
 * @param path
 * @return file descriptor (inode num)
 */
void *wtfs_open(void *state, char *path);

/**
 * @brief Closes the file at the given path
 *
 * @param state
 * @param path
 */
void wtfs_close(void *state, void *file);

/**
 * @brief Given the path to a file, checks whether it exists or not
 *
 * @param state
 * @param path
 * @return int 1 if file exists, 0 otherwise
 */
int wtfs_exists(void *state, char *path);

/**
 * @brief Creates a file or directory with the given path
 *
 * @param state
 * @param path
 * @param is_dir
 * @return file descriptor (inode num)
 */
void *wtfs_create(void *state, char *path, bool is_dir);

/**
 * @brief Given the path to a file, stores its size in the given nk_fs_stat
 * struct
 *
 * @param state
 * @param path
 * @param st
 * @return int 0 on success, -1 otherwise
 */
int wtfs_stat_path(void *state, char *path, struct nk_fs_stat *st);

/**
 * @brief Removes the file or empty directory at the given path
 *
 * @param state
 * @param path
 * @return int 0 on success, -1 otherwise
 */
int wtfs_remove(void *state, char *path);

#endif
