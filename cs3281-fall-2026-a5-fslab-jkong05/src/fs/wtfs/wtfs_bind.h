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
#include <nautilus/shell.h>

#include "wtfs_path_layer.h"
#include "wtfs_util.h"

#ifndef WTFS_BIND_H
#define FS_WTFS_BIND_H

/**
 * @brief Reads from a given file (calls wtfs_read_write)
 *
 * @param state
 * @param path
 * @param buf
 * @param offset
 * @param num_bytes
 * @return ssize_t number of bytes read
 */
ssize_t wtfs_read(void *state, void *path, void *buf, off_t offset,
                  size_t num_bytes);

/**
 * @brief Writes to a given file (calls wtfs_read_write)
 *
 * @param state
 * @param path
 * @param buf
 * @param offset
 * @param num_bytes
 * @return ssize_t number of bytes written
 */
ssize_t wtfs_write(void *state, void *path, void *buf, off_t offset,
                   size_t num_bytes);

/**
 * @brief Creates a file (calls wtfs_create)
 *
 * @param state
 * @param path
 * @return file descriptor
 */
void *wtfs_create_file(void *state, char *path);

/**
 * @brief Creates a directory (calls wtfs_create)
 *
 * @param state
 * @param path
 * @return file descriptor
 */
int wtfs_create_dir(void *state, char *path);

/**
 * @brief Lists a directory. 
 *
 * We hand off the names of dirents that `nk_fs` will use to `stat` for sizes.
 * For each name we also prepend @param path for `stat` to work.
 *
 * @param state
 * @param path
 * @return NULL-terminated array of names of files/ dirents in the path.
 */
char **wtfs_list_dir(void *state, char *path);

extern struct nk_fs_int wtfs_inter;

#endif
