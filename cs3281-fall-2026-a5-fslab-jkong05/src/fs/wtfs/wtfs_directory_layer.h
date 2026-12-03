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

#include "wtfs_file_layer.h"

#ifndef WTFS_DIRECTORY_H
#define WTFS_DIRECTORY_H

// =========================================
// DIRECTORY LAYER
// =========================================

/**
 * @brief Adds a dirent to the directory with the given inode num
 *
 * @param fs
 * @param dirinumber Inode number of directory
 * @param dir_entry The dirent to be added to the directory
 * @return int 0 on success, -1 on failure
 */
int add_dirent(struct wtfs_state *fs, uint32_t dirinumber,
               struct dirent *dir_entry);

/**
 * @brief Gets or removes a directory entry from a given directory
 *
 * @param fs
 * @param name name of dirent to get or remove (assumes <= 14 characters)
 * (unused for add)
 * @param dirinumber inode number of directory
 * @param dir_entry If getting, empty dirent where result will be stored. If
 * adding, dirent to add to directory.
 * @param op get, add, or remove
 * @return int 0 on success, -1 on failure (including no matching dirent found
 * for read/remove)
 */
int get_remove_dirent(struct wtfs_state *fs, const char *name,
                      uint32_t dirinumber, struct dirent *dir_entry,
                      bool is_get);

// Macros to call get_remove_dirent
#define get_dirent(fs, name, dirinumber, dir_entry)                            \
  get_remove_dirent(fs, name, dirinumber, dir_entry, true)
#define remove_dirent(fs, name, dirinumber)                                    \
  get_remove_dirent(fs, name, dirinumber, (struct dirent *)NULL, false)

#endif