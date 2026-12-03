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
 * Modified 2026 for Vanderbilt CS 3281 by Mohammad Kavousi.
 *
 * This is free software.  You are permitted to use,
 * redistribute, and modify it as specified in the file "LICENSE.txt".
 */

#include "wtfs_directory_layer.h"

// =========================================
// DIRECTORY LAYER
// =========================================

int add_dirent(struct wtfs_state *fs, uint32_t dirinumber,
               struct dirent *dir_entry) {
  // Read inode
  struct inode inode;
  DEBUG("[add_dirent_to_end] Getting inode number: %d\n", dirinumber);
  if (read_inode(fs, dirinumber, &inode) == -1) {
    ERROR("Error reading inode %d in add_dirent\n", dirinumber);
    return -1;
  }

  DEBUG("[add_dirent] read inode number: %d\n", dirinumber);

  // Expand directory file to make space for new entry
  int old_size = inode_get_size(&inode);
  int new_size = inode_get_size(&inode) + sizeof(struct dirent);
  if (truncate_file(fs, &inode, dirinumber, new_size) == -1) {
    ERROR("Error expanding directory file in add_dirent\n");
    return -1;
  }
  // Find last index (where we should put the new dirent)
  int size_bytes = old_size;
  int last_block_index = size_bytes / fs->super.s_block_size;
  int bytes_in_last_block = (size_bytes % fs->super.s_block_size);
  int next_free_index_in_block = bytes_in_last_block / sizeof(struct dirent);
  int num_dirents_per_block = fs->super.s_block_size / sizeof(struct dirent);

  // Read the last block in the directory file
  struct dirent dirents[num_dirents_per_block];
  if (read_file_block(fs, dirinumber, last_block_index, dirents) == -1) {
    ERROR("Error reading block of dirents\n");
    return -1;
  }

  // Add our new dirent to it
  dirents[next_free_index_in_block] = *dir_entry;

  // Write that updated block back to disk
  if (write_file_block(fs, &inode, last_block_index, dirents) == -1) {
    ERROR("Error writing block of dirents to file with inum %d\n", dirinumber);
    return -1;
  }

  return 0;
}

// Helper to get the last dirent in a given directory
static int get_last_dirent(struct wtfs_state *fs, uint32_t dirinumber,
                           struct dirent *dirent) {
  // Read inode
  struct inode inode;
  DEBUG("Getting inode number: %d\n", dirinumber);
  if (read_inode(fs, dirinumber, &inode) == -1) {
    ERROR("Error reading inode %d\n", dirinumber);
    return -1;
  }

  int size_bytes = inode_get_size(&inode);
  int num_dirents_total = size_bytes / sizeof(struct dirent);
  if (num_dirents_total == 0) {
    ERROR("Directory is empty\n");
    return -1;
  }

  int num_dirents_per_block = fs->super.s_block_size / sizeof(struct dirent);
  int last_block_index = (num_dirents_total - 1) / num_dirents_per_block;
  int last_dirent_index = (num_dirents_total - 1) % num_dirents_per_block;

  // Read the last block in the directory file
  struct dirent dirents[num_dirents_per_block];
  if (read_file_block(fs, dirinumber, last_block_index, dirents) == -1) {
    ERROR("Error reading block of dirents\n");
    return -1;
  }

  *dirent = dirents[last_dirent_index];

  return 0;
}

/*
  =========================================
  get_remove_dirent()

  PROVIDED (CS 3281): this function is complete. Read it, but do not
  change it.
  =========================================
*/
int get_remove_dirent(struct wtfs_state *fs, const char *name,
                      uint32_t dirinumber, struct dirent *dir_entry,
                      bool is_get) {

  /*
    Return early as a filename greater than 14 chars will never match any entry.
    If searching compares only the first 14 chars, an existing entry could be
    found for an invalid name. The best thing to do would be to error and return
    early here.
  */
  if (strlen(name) > 14) {
    ERROR("File names cannot be longer than 14 characters\n");
    return -1;
  }

  /*
    Read in the directory type inode.
  */
  struct inode dir_inode;
  if (read_inode(fs, dirinumber, &dir_inode) == -1) {
    ERROR("Error getting inode with number %d for directory\n", dirinumber);
    return -1;
  }

  /*
    Get the size of the directory type inode.
    Calculate how many dirents exist within this directory file.
    A failure (-1) is returned early if there is less than 1 dirent,
    since we won't be able to get or remove any dirents in this case.
  */
  int dir_size_bytes = inode_get_size(&dir_inode);
  int dir_size_dirents = dir_size_bytes / sizeof(struct dirent);
  if (dir_size_dirents < 1) {
    return -1;
  }

  /*
    Our goal now is to find the dirent matching the filename and either return a
    pointer to it or remove it completely from its dirent block. A simple way to
    approach this is a linear search through every block of dirents. Beware the
    number of dirents may differ in the last block of the file, so it is not necessarily a full block of dirents.

    For the get functionality, once the matching dirent is found, it is passed
    back to the caller through the *dir_entry parameter and success (0) is
    returned.

    Removal is slightly more involved. Since the way we add dirents is by
    appending them to the existing dirents in a dirent block, we won't find or
    use any gaps between dirents if they existed. To promote efficiency, we must
    keep dirents contiguous in a dirent block. We will do this by overwriting
    the target dirent with the last dirent in the directory. This ensures no gaps
    between dirents after removal. These changes should then be written back to
    disk and the directory file should then be truncated based on the size of
    the removal.

    The calculations made here:
    - The number of dirents in a block
    - The number of dirents in the last block of the directory file
    - The index of the last block

    A buffer of dirent structs is read into while iterating.
  */

  int num_dirents_per_block = fs->super.s_block_size / sizeof(struct dirent);
  int num_dirents_last_block = (dir_size_dirents % num_dirents_per_block == 0)
                                   ? num_dirents_per_block
                                   : (dir_size_dirents % num_dirents_per_block);
  int last_block_index = (dir_size_bytes - 1) / fs->super.s_block_size;

  struct dirent entries[num_dirents_per_block];

  for (int block_index = 0; block_index <= last_block_index; block_index++) {
    int num_dirents_curr_block = (block_index == last_block_index)
                                     ? num_dirents_last_block
                                     : num_dirents_per_block;

    // Read in a block of directory entries
    if (read_file_block(fs, dirinumber, block_index, entries) == -1) {
      ERROR("Error reading data block %d in directory inode %d in get_dirent\n",
            block_index, dirinumber);
      return -1;
    }

    for (int dir_index = 0; dir_index < num_dirents_curr_block; dir_index++) {
      if (is_get) {
        if (strncmp(entries[dir_index].d_name, name, 14) == 0) {
          *dir_entry = entries[dir_index]; // Set the dirent pointer to the
                                           // matching dirent
          return 0;
        }
      } else { // REMOVE
        if (strncmp(entries[dir_index].d_name, name, 14) == 0) {
          // Get the last dirent in the directory
          struct dirent last_dirent;
          if (get_last_dirent(fs, dirinumber, &last_dirent) == -1) {
            ERROR("Failed to get last dirent\n");
            return -1;
          }

          // Overwrite the dirent we want to remove with the last dirent
          entries[dir_index] = last_dirent;

          // Write block back to disk
          if (write_file_block(fs, &dir_inode, block_index, entries) == -1) {
            ERROR("Error writing dirent block back to disk\n");
            return -1;
          }

          // Shrink the directory by the size of a dirent, since the last dirent
          // is now an invalid duplicate
          if (truncate_file(fs, &dir_inode, dirinumber,
                            inode_get_size(&dir_inode) -
                                sizeof(struct dirent)) == -1) {
            ERROR("Failed to shrink directory when removing dirent\n");
            return -1;
          }

          return 0;
        }
      }
    }
  }

  // If we made it here, we never found a matching entry to get/remove, so error
  return -1;
}
