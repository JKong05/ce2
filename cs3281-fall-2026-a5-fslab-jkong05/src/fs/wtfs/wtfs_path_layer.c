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

#include "wtfs_path_layer.h"

// =========================================
// PATH LAYER
// =========================================

int get_inode_num_by_path(struct wtfs_state *fs, const char *pathname) {
  // make copy of pathname since strsep modifies its argument
  char *pathname_copy = (char *)malloc(strlen(pathname) + 1);
  strcpy(pathname_copy, pathname);
  pathname_copy[strlen(pathname)] = '\0';

  DEBUG("[get_inode_num_by_path] Looking for inode for path: %s\n",
        pathname_copy);

  char *path_name_copy_ptr =
      pathname_copy; // save original pointer for later for free
  pathname_copy += 1;

  // directory entry
  struct dirent dnt;
  struct dirent *dirent = &dnt;

  uint32_t inode_num = ROOT_INUMBER;

  char *name;

  // returns first string before delimiter, then truncates input to after that
  // delimiter
  while (pathname_copy != NULL && strlen(pathname_copy) > 0) {
    name = strsep(&pathname_copy, "/");

    DEBUG("Getting dirent for %s in inode %d\n", name, inode_num);
    int response = get_dirent(fs, name, inode_num, dirent);

    if (response == -1) {
      ERROR("Error getting directory entry %s with inode_num %d in "
            "get_inode_num_by_path\n",
            name, inode_num);
      free(path_name_copy_ptr);
      return -1;
    }

    DEBUG("[get_inode_num_by_path] got directory entry for: %s\n",
          dirent->d_name);

    inode_num = dirent->d_inumber;
  }

  DEBUG("[get_inode_num_by_path] found inode %d for path %s\n", inode_num,
        pathname);
  free(path_name_copy_ptr);
  return inode_num;
}

// Given a full path, returns an array of two strings: parent directory name and
// directory/file name mallocs returned array, so caller takes ownership of that
// allocated memory
static char **get_parent_dir_and_filename(char *path) {
  // Find index of last / in path
  char *last_slash_ptr = strrchr(path, '/');
  char *start_file_name = last_slash_ptr + 1;

  char **split_path = (char **)malloc(sizeof(char *) * 2);

  int len_parent_dir_path = last_slash_ptr - path;
  int len_file_name = strlen(path) - len_parent_dir_path - 1;

  if (len_parent_dir_path == 0) {
    // Case where parent dir is the root directory
    len_parent_dir_path = 1;
  }

  char *parent_dir_str = (char *)malloc(len_parent_dir_path * sizeof(char) + 1);
  char *file_name = (char *)malloc(len_file_name * sizeof(char) + 1);

  strncpy(parent_dir_str, path, len_parent_dir_path);
  parent_dir_str[len_parent_dir_path] = '\0';

  strncpy(file_name, start_file_name, len_file_name);
  file_name[len_file_name] = '\0';

  split_path[0] = parent_dir_str;
  split_path[1] = file_name;

  DEBUG("[get_parent_dir_and_filename] parent dir: %s, file name: %s\n",
        parent_dir_str, file_name);
  return split_path;
}

static void free_parent_dir_and_filename(char **split_path) {
  free(split_path[0]);
  free(split_path[1]);
  free(split_path);
}

void *wtfs_open(void *state, char *path) {
  struct wtfs_state *fs = (struct wtfs_state *)state;

  uint32_t inode_num = get_inode_num_by_path(fs, path);

  DEBUG("open of %s returned inode number %u\n", path, inode_num);

  return (void *)(uint64_t)inode_num;
}

void wtfs_close(void *state, void *file) {
  DEBUG("Closing file with inode num %d\n", (uint32_t)(uint64_t)file);
}

int wtfs_exists(void *state, char *path) {
  struct wtfs_state *fs = (struct wtfs_state *)state;
  char *filepath = path;

  int inum = get_inode_num_by_path(fs, filepath);

  return inum != -1;
}

void *wtfs_create(void *state, char *path, bool is_dir) {
  struct wtfs_state *fs = (struct wtfs_state *)state;

  // CS 3281 fix: a path that does not start with '/' used to crash the
  // kernel further down
  if (!path || path[0] != '/') {
    ERROR("Paths must start with /\n");
    return (void *)(uint64_t)-1;
  }

  char **split_path = get_parent_dir_and_filename(path);
  char *parent_dir_string = split_path[0];
  char *name = split_path[1];

  if (strcmp(name, "/") == 0) {
    ERROR("Cannot create sub-directory or file named /\n");
    free_parent_dir_and_filename(split_path);
    return (void *)(uint64_t)-1;
  }

  if (strlen(name) == 0) {
    ERROR("File/directory names must be at least 1 character or longer\n");
    free_parent_dir_and_filename(split_path);
    return (void *)(uint64_t)-1;
  }

  if (strlen(name) > 14) {
    ERROR("File/directory names must be 14 characters or less\n");
    free_parent_dir_and_filename(split_path);
    return (void *)(uint64_t)-1;
  }

  DEBUG("Finding inode for parent directory %s\n", parent_dir_string);

  int parent_inode_num = get_inode_num_by_path(fs, parent_dir_string);

  if (parent_inode_num == -1) {
    ERROR("Error getting inode num for parent directory\n");
    free_parent_dir_and_filename(split_path);
    return (void *)(uint64_t)-1;
  }

  // Create inode for new file
  int inode_num = alloc_inode(fs);

  if (inode_num == -1) {
    ERROR("Error allocating inode when creating %s\n",
          is_dir ? "directory" : "file");
    free_parent_dir_and_filename(split_path);
    return (void *)(uint64_t)-1;
  }

  struct inode inode;
  memset(&inode, 0, sizeof(struct inode));
  inode.i_mode = IALLOC;

  if (is_dir) {
    inode.i_mode |= IFDIR;
  }

  inode_set_size(&inode, 0);

  if (write_inode(fs, inode_num, &inode) == -1) {
    ERROR("Error writing new inode to disk\n");
    free_parent_dir_and_filename(split_path);
    return (void *)(uint64_t)-1;
  }

  // Create dirent for new file
  struct dirent dirent = {0};
  dirent.d_inumber = inode_num;

  strncpy(dirent.d_name, name, strlen(name));

  if (strlen(name) < 14) {
    dirent.d_name[strlen(name)] =
        '\0'; // add null terminator since there's room
  }

  DEBUG("Dirent name: %s\n", dirent.d_name);
  if (add_dirent(fs, parent_inode_num, &dirent) == -1) {
    ERROR("Error adding new directory entry to parent file\n");
    free_parent_dir_and_filename(split_path);
    return (void *)(uint64_t)-1;
  }

  free_parent_dir_and_filename(split_path);
  // return the inode number of the file/directory we just created
  return (void *)(uint64_t)inode_num;
}

int wtfs_stat_path(void *state, char *path, struct nk_fs_stat *st) {
  struct wtfs_state *fs = (struct wtfs_state *)state;

  int inum = get_inode_num_by_path(fs, path);

  if (inum == -1) {
    ERROR("Nonexistent path %s in stat_path\n", path);
    return -1;
  }

  return wtfs_stat(state, (void *)(uint64_t)inum, st);
}

int wtfs_remove(void *state, char *path) {
  struct wtfs_state *fs = (struct wtfs_state *)state;

  // Get inode for file
  int inum = get_inode_num_by_path(fs, path);

  if (inum == -1) {
    ERROR("Invalid path %s in remove\n", path);
    return -1;
  }

  if (inum == 1) {
    ERROR("Invalid path %s in remove: Cannot remove root directory\n", path);
    return -1;
  }

  struct inode inode;

  if (read_inode(fs, inum, &inode) == -1) {
    ERROR("Error reading inode with number %d\n", inum);
    return -1;
  }

  // If it's a directory, it has to be empty for us to remove it
  if ((inode.i_mode & IFMT) == IFDIR) {
    if (inode_get_size(&inode) > 0) {
      ERROR(
          "Unable to remove directory %s: Cannot remove non-empty directory\n",
          path);
      return -1;
    }
  }

  char **split_path = get_parent_dir_and_filename(path);
  char *parent_dir_string = split_path[0];
  char *name = split_path[1];

  DEBUG("Finding inode for parent directory %s\n", parent_dir_string);

  int parent_inode_num = get_inode_num_by_path(fs, parent_dir_string);

  if (parent_inode_num == -1) {
    ERROR("Error getting inode num for parent directory\n");
    free_parent_dir_and_filename(split_path);
    return -1;
  }

  // Remove directory entry from parent dir's data (write helper function for
  // this)
  if (remove_dirent(fs, name, parent_inode_num) == -1) {
    ERROR("Error removing directory entry in remove\n");
    free_parent_dir_and_filename(split_path);
    return -1;
  }

  // Truncate file size to 0 (frees all data blocks)
  if (truncate_file(fs, &inode, inum, 0) == -1) {
    ERROR("Error truncating file to 0 length\n");
    free_parent_dir_and_filename(split_path);
    return -1;
  }

  // Free inode
  if (free_inode(fs, inum) == -1) {
    ERROR("Error freeing inode with number %d in remove\n", inum);
    free_parent_dir_and_filename(split_path);
    return -1;
  }

  free_parent_dir_and_filename(split_path);
  return 0;
}
