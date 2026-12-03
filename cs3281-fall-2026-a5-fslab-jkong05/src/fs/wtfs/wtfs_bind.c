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

#include "wtfs_bind.h"

void *wtfs_create_file(void *state, char *path) {
  return wtfs_create(state, path, false);
}

int wtfs_create_dir(void *state, char *path) {
  return (uint64_t)wtfs_create(state, path, true);
}

ssize_t wtfs_read(void *state, void *path, void *buf, off_t offset,
                  size_t num_bytes) {
  return wtfs_read_write(state, path, buf, offset, num_bytes, false);
}

ssize_t wtfs_write(void *state, void *path, void *buf, off_t offset,
                   size_t num_bytes) {
  return wtfs_read_write(state, path, buf, offset, num_bytes, true);
}

int nk_fs_wtfs_attach(char *devname, char *fsname, int readonly) {
  struct nk_block_dev *dev = nk_block_dev_find(devname);
  uint64_t flags = readonly ? NK_FS_READONLY : 0;

  if (!dev) {
    ERROR("Cannot find device %s\n", devname);
    return -1;
  }

  struct wtfs_state *s = malloc(sizeof(*s));
  if (!s) {
    ERROR("Cannot allocate space for fs %s\n", fsname);
    return -1;
  }

  memset(s, 0, sizeof(*s));
  s->dev = dev;

  if (nk_block_dev_get_characteristics(dev, &s->chars)) {
    ERROR("Cannot get characteristics of device %s\n", devname);
    free(s);
    return -1;
  }

  DEBUG("Device %s has block size %lu and numblocks %lu\n", dev->dev.name,
        s->chars.block_size, s->chars.num_blocks);

  // Store superblock in fs state
  if (read_superblock(s)) {
    ERROR("Cannot read superblock for fs %s on device %s\n", fsname, devname);
    free(s);
    return -1;
  }

  DEBUG("[nk_fs_wtfs_attach] Block size: %d\n", s->super.s_block_size);
  DEBUG("[nk_fs_wtfs_attach] Num blocks inodes: %d\n", s->super.s_isize);

  s->fs = nk_fs_register(fsname, flags, &wtfs_inter, s);

  if (!s->fs) {
    ERROR("Unable to register filesystem %s\n", fsname);
    free(s);
    return -1;
  }

  INFO("filesystem %s on device %s is attached (%s)\n", fsname, devname,
       readonly ? "readonly" : "read/write");

  return 0;
}

int nk_fs_wtfs_detach(char *fsname) {
  struct nk_fs *fs = nk_fs_find(fsname);
  if (!fs) {
    ERROR("Cannot find filesystem %s\n", fsname);
    return -1;
  } else {
    return nk_fs_unregister(fs);
  }
}

char **wtfs_list_dir(void *state, char *path) {
  struct wtfs_state *fs = state;

  int dir_inum = get_inode_num_by_path(fs, path);
  if (dir_inum == -1) {
    ERROR("Cannot find directory %s\n", path);
    return NULL;
  }

  struct inode dir_inode;
  if (read_inode(fs, dir_inum, &dir_inode) == -1) {
    ERROR("Cannot read inode %d for directory %s\n", dir_inum, path);
    return NULL;
  }

  int dir_size = inode_get_size(&dir_inode);
  int num_dirents = dir_size / sizeof(struct dirent);

  // empty directory
  if (num_dirents == 0) {
    char **names = malloc(sizeof(char *));
    if (!names) return NULL;
    names[0] = NULL;
    return names;
  }

  char **names = malloc(sizeof(char *) * (num_dirents + 1));
  if (!names) {
    ERROR("Cannot allocate memory for directory listing\n");
    return NULL;
  }

  int num_dirents_per_block = fs->super.s_block_size / sizeof(struct dirent);
  struct dirent dirents[num_dirents_per_block];
  int name_index = 0;

  for (int block_index = 0; block_index < CEIL_DIV(num_dirents, num_dirents_per_block); block_index++) {
    // bad dirent block
    if (read_file_block(fs, dir_inum, block_index, dirents) == -1) {
      ERROR("Error reading directory block %d\n", block_index);
      for (int i = 0; i < name_index; i++) {
        free(names[i]);
      }
      free(names);
      return NULL;
    }

    int dirents_in_block = num_dirents_per_block;
    if (block_index == CEIL_DIV(num_dirents, num_dirents_per_block) - 1) {
      // last block
      int remainder = num_dirents % num_dirents_per_block;
      if (remainder != 0) {
        dirents_in_block = remainder;
      }
    }

    // copy each dirent name prepending path as stat expects
    for (int i = 0; i < dirents_in_block; i++) {
      size_t plen = strlen(path);
      size_t nlen = strnlen(dirents[i].d_name, MAX_DIR_NAME_LENGTH);

      names[name_index] = malloc(plen + nlen + 1);

      if (!names[name_index]) {
        ERROR("Cannot allocate memory for directory entry name\n");
        for (int j = 0; j < name_index; j++) {
          free(names[j]);
        }
        free(names);
        return NULL;
      }

      memcpy(names[name_index], path, plen);
      memcpy(names[name_index] + plen, dirents[i].d_name, nlen);

      names[name_index][plen + nlen] = '\0';
      name_index++;
    }
  }

  names[num_dirents] = NULL;

  return names;
}

struct nk_fs_int wtfs_inter = {
    .stat_path = wtfs_stat_path,
    .create_file = wtfs_create_file,
    .create_dir = wtfs_create_dir,
    .exists = wtfs_exists,
    .remove = wtfs_remove,
    .open_file = wtfs_open,
    .stat = wtfs_stat,
    .trunc_file = wtfs_truncate,
    .close_file = wtfs_close,
    .read_file = wtfs_read,
    .write_file = wtfs_write,
    .list_directory = wtfs_list_dir,
};
