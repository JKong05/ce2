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
#include "wtfs_util.h"
#include <fs/wtfs/wtfs.h>

static struct wtfs_state *_DISK_IMG_START = NULL;

/*
  This function returns the state of the root filesystem. The first time, it
  moves the disk that NK boots with (ramdisk0) into newly malloc'd memory. That
  disk is an empty WTFS image; call wtfs_reattach() to use another image.
*/
int get_state(struct wtfs_state **s) {
  char *fsname = "rootfs";

  struct nk_fs *fs = nk_fs_find(fsname);
  if (!fs) {
    ERROR("Cannot find filesystem %s\n", fsname);
    return -1;
  }

  *s = (struct wtfs_state *)fs->state;

  struct wtfs_state *fs_state = *s;
  struct ramdisk_state *ramdisk_state = fs_state->dev->dev.state;

  // Only override the ramdisk backing store for ramdisk devices.
  if (strncmp(fs_state->dev->dev.name, "ramdisk", 7) == 0) {
    // don't malloc again if we've already got space allocated
    // nk_vc_printf("_DISK_IMG_START: %d\n", _DISK_IMG_START);
    if (_DISK_IMG_START == NULL) {
      // nk_vc_print("mallocing memory for disk image\n");
      _DISK_IMG_START = malloc(ramdisk_state->len);
      if (_DISK_IMG_START == NULL) {
        // the disk stays on the image that is built into the kernel
        ERROR("Unable to allocate memory for disk image\n");
        return -1;
      }
      // CS 3281 fix: start from the empty disk image that is built into the
      // kernel. The new memory used to stay uninitialised, so every command
      // that was typed before an image was loaded worked on garbage.
      memcpy(_DISK_IMG_START, ramdisk_state->data, ramdisk_state->len);
    }

    ramdisk_state->data = _DISK_IMG_START;
  }

  if (ramdisk_state->data == NULL) {
    ERROR("Unable to allocate memory for disk image\n");
    return -1;
  }

  return 0;
}

int wtfs_reattach(struct wtfs_state *fs, char *d) {
  // CS 3281 fix: check the image name before detaching the current root
  // filesystem. A mistyped name used to leave NK without one until reboot.
  if (!nk_block_dev_find(d)) {
    ERROR("No disk image named %s; the loaded image is unchanged\n", d);
    return -2;
  }

  struct nk_fs *old_fs = nk_fs_find("rootfs");
  if (old_fs) {
    if (nk_fs_wtfs_detach("rootfs")) {
      ERROR("Could not detach rootfs!\n");
      return -3;
    }
  }

  if (nk_fs_wtfs_attach(d, "rootfs", 0)) {
    ERROR("Could not attach rootfs!\n");
    return -2;
  }

  if (fs) {
    struct nk_fs *new_fs = nk_fs_find("rootfs");
    if (!new_fs) {
      ERROR("Could not find new rootfs!\n");
      return -1;
    }

    // fs is the existing one we copy over the new fs' state alloced by attach
    // and free it
    struct wtfs_state *new_state = (struct wtfs_state *)new_fs->state;
    if (new_state && new_state != fs) {
      *fs = *new_state;
      new_fs->state = fs;
      free(new_state);
    }
  }
  return 0;
}

int nk_wtfs_reattach(char *buf, void *priv) {
  struct wtfs_state *fs = NULL;
  if (get_state(&fs)) {
    ERROR("Failed to get state\n");
    return -3;
  }

  // Get the second argument as the disk image name
  char *d = strtok(buf, " ");
  d = strtok(NULL, " ");

  if (!d) {
    ERROR("Invalid arguments\n");
    return -2;
  }

  if (wtfs_reattach(fs, d)) {
    // CS 3281: wtfs_reattach() has printed the reason; returning 0 keeps the
    // shell from adding a misleading "Don't understand" line
    return 0;
  }

  INFO("REATTACHED DISK IMAGE: %s\n", d);

  return 0;
}

int check_bitmap_bit(uint8_t *bitmap, int bitmap_block_num, int bit,
                     int expected) {
  int byte_index = bit / 8;
  int bit_index = bit % 8;

  int cur_bit = get_bit_from_byte(bitmap[byte_index], bit_index);

  if (cur_bit != expected) {
    ERROR("Bit %d in sector %d bitmap is %d, expected %d\n", bit,
          bitmap_block_num, cur_bit, expected);
    return -1;
  }

  return 0;
}

int check_inode(struct wtfs_state *fs, int inum, struct inode *expected,
                int print) {
  struct inode *inode = (struct inode *)malloc(sizeof(struct inode));
  if (inode == NULL) {
    ERROR("Error allocating memory for inode\n");
    return -1;
  }

  if (read_inode(fs, inum, inode) == -1) {
    ERROR("Error reading inode %d in check_inode\n", inum);
    free(inode);
    return -1;
  }
  if (print) {
    INFO("Inode %d:\n", inum);
    INFO("i_mode: %x\n", inode->i_mode);
    INFO("i_uid: %d\n", inode->i_uid);
    INFO("i_gid: %d\n", inode->i_gid);
    INFO("i_size: %d\n", inode->i_size);
    INFO("i_addr: \n");
    for (int i = 0; i < 8; i++) {
      INFO("[%d]: %d\n", i, inode->i_addr[i]);
    }
    INFO("i_atime: %x %x\n", inode->i_atime[0], inode->i_atime[1]);
    INFO("i_mtime: %x %x\n", inode->i_mtime[0], inode->i_mtime[1]);
  }

  if (memcmp(inode, expected, sizeof(struct inode)) != 0) {
    ERROR("Inode %d does not match expected inode\n", inum);
    free(inode);
    return -1;
  }

  free(inode);
  return 0;
}

int check_dirent_block(struct wtfs_state *fs, int block_num, int dirent_index,
                       struct dirent *expected, int print) {
  struct dirent *dirents = (struct dirent *)malloc(BLOCK_SIZE);
  if (dirents == NULL) {
    ERROR("Error allocating memory for dirents\n");
    return -1;
  }
  if (read_block(fs, block_num, dirents) == -1) {
    ERROR("Error reading block %d in check_dirent_block\n", block_num);
    free(dirents);
    return -1;
  }
  if (print) {
    INFO("Block %d:\n", block_num);
    for (size_t i = 0; i < BLOCK_SIZE / sizeof(struct dirent); i++) {
      INFO("Dirent %d: inumber: %d, name: %s\n", i, dirents[i].d_inumber,
           dirents[i].d_name);
    }
    INFO("\n");
    for (size_t i = 0; i < sizeof(struct dirent); i++) {
      if (((unsigned char *)&dirents[dirent_index])[i] !=
          ((unsigned char *)expected)[i]) {
        INFO("Difference at byte %zu: expected 0x%.2x, got 0x%.2x\n", i,
             ((unsigned char *)expected)[i],
             ((unsigned char *)&dirents[dirent_index])[i]);
      }
    }
  }
  if (memcmp(&dirents[dirent_index], expected, sizeof(struct dirent)) != 0) {
    ERROR("Dirent at index %d in block %d does not match expected dirent\n",
          dirent_index, block_num);
    free(dirents);
    return -1;
  }

  free(dirents);
  return 0;
}

int check_indirect_block(struct wtfs_state *fs, int block_num,
                         uint16_t *expected, int print) {
  uint16_t *block = (uint16_t *)malloc(BLOCK_SIZE);
  if (block == NULL) {
    ERROR("Error allocating memory for block\n");
    return -1;
  }
  if (read_block(fs, block_num, block) == -1) {
    ERROR("Error reading block %d in check_indirect_block\n", block_num);
    free(block);
    return -1;
  }
  if (print) {
    INFO("Block %d:\n", block_num);
    for (size_t i = 0; i < BLOCK_SIZE / sizeof(uint16_t); i++) {
      INFO("[%d]: %d\n", i, block[i]);
    }
    INFO("\n");
  }
  if (memcmp(block, expected, BLOCK_SIZE) != 0) {
    ERROR("[Check indirect] Block %d does not match expected block\n",
          block_num);
    free(block);
    return -1;
  }
  free(block);
  return 0;
}

int check_dirent(struct dirent *dirent, struct dirent *expected, int print) {
  if (print) {
    INFO("Dirent: inumber: %d, name: %s\n", dirent->d_inumber, dirent->d_name);
    INFO("Expected: inumber: %d, name: %s\n", expected->d_inumber,
         expected->d_name);
  }
  if (memcmp(dirent, expected, sizeof(struct dirent)) != 0) {
    ERROR("Dirent does not match expected dirent\n");
    return -1;
  }
  return 0;
}

int check_data_block(struct wtfs_state *fs, int block_num, void *expected,
                     int print) {
  uint8_t *block = (uint8_t *)malloc(BLOCK_SIZE);
  if (block == NULL) {
    ERROR("Error allocating memory for block\n");
    return -1;
  }
  if (read_block(fs, block_num, block) == -1) {
    ERROR("Error reading block %d in check_data_block\n", block_num);
    free(block);
    return -1;
  }
  if (print) {
    INFO("Block %d:\n", block_num);
    for (int i = 0; i < BLOCK_SIZE; i += 16) {
      INFO("%d %d %d %d %d %d %d %d | %d %d %d %d %d %d %d %d \n", block[i],
           block[i + 1], block[i + 2], block[i + 3], block[i + 4], block[i + 5],
           block[i + 6], block[i + 7], block[i + 8], block[i + 9],
           block[i + 10], block[i + 11], block[i + 12], block[i + 13],
           block[i + 14], block[i + 15]);
    }
    INFO("\n");
  }
  if (memcmp(block, expected, BLOCK_SIZE) != 0) {
    ERROR("Block %d does not match expected block\n", block_num);
    free(block);
    return -1;
  }
  free(block);
  return 0;
}

static void print_structure_recurse(struct wtfs_state *fs,
                                    struct inode *dir_inode, int dirinumber,
                                    int num_tabs) {
  int dir_size_bytes = inode_get_size(dir_inode);
  int dir_size_dirents = dir_size_bytes / sizeof(struct dirent);
  int dir_size_blocks = CEIL_DIV(dir_size_bytes, fs->super.s_block_size);

  int num_dirents_per_block = fs->super.s_block_size / sizeof(struct dirent);
  int num_dirents_last_block = dir_size_dirents % num_dirents_per_block;

  if (num_dirents_last_block == 0) {
    num_dirents_last_block = num_dirents_per_block;
  }

  struct dirent entries[num_dirents_per_block];
  struct inode cur_entry_inode;

  char tab_string[num_tabs + 1];
  for (int i = 0; i < num_tabs; i++) {
    tab_string[i] = '\t';
  }
  tab_string[num_tabs] = '\0';

  int is_dir = 0;

  char name_string[15];
  name_string[14] = '\0';

  for (int block_index = 0; block_index < dir_size_blocks; block_index++) {
    int num_dirents_this_block = block_index == dir_size_blocks - 1
                                     ? num_dirents_last_block
                                     : num_dirents_per_block;

    // Read in a block of directory entries
    if (read_file_block(fs, dirinumber, block_index, entries) == -1) {
      ERROR("Error reading data block %d in directory inode %d in "
            "print_structure_recurse\n",
            block_index, dirinumber);
    }

    for (int dir_index = 0; dir_index < num_dirents_this_block; dir_index++) {
      // If valid dirent, read this entry's inode
      if (entries[dir_index].d_inumber != 0) {
        if (read_inode(fs, entries[dir_index].d_inumber, &cur_entry_inode) ==
            -1) {
          ERROR("Error reading inode %d in print_structure_recurse\n",
                entries[dir_index].d_inumber);
        }

        // Check if it's a directory
        is_dir = ((cur_entry_inode.i_mode & IFMT) == IFDIR) ? 1 : 0;

        // Print the inode number and name
        strncpy(name_string, entries[dir_index].d_name, 14);
        INFO("%s%d %s%s \tBlock num containing entry:%d\n", tab_string,
             entries[dir_index].d_inumber, name_string, is_dir ? "/" : "",
             get_physical_block_num(fs, dir_inode, block_index));

        // If it's a directory and has contents, recurse
        if (is_dir && inode_get_size(&cur_entry_inode) > 0) {
          print_structure_recurse(fs, &cur_entry_inode,
                                  entries[dir_index].d_inumber, num_tabs + 1);
        }
      }
    }
  }
}

void print_directory_structure(struct wtfs_state *fs) {
  struct inode root_inode;
  if (read_inode(fs, ROOT_INUMBER, &root_inode) == -1) {
    ERROR("Error reading root inode in print_directory_structure\n");
  }

  print_structure_recurse(fs, &root_inode, 1, 1);
}

static void print_directory_block(struct wtfs_state *fs, int block_num) {
  struct dirent entries[fs->super.s_block_size / sizeof(struct dirent)];

  int response = read_block(fs, block_num, entries);
  DEBUG("Num bytes read in print_directory_block: %d\n", response);

  if (response == -1) {
    ERROR("Error reading data block %d\n", block_num);
  }

  // response = num valid bytes in block, so calculate num valid dirents in this
  // block
  int num_dirents_this_block = fs->super.s_block_size / sizeof(struct dirent);

  for (int i = 0; i < num_dirents_this_block; i++) {
    INFO("Dirent %d ----------------\n", i);
    INFO("\tinumber: %d\n", entries[i].d_inumber);
    INFO("\tName: %s\n", entries[i].d_name);
  }
}

static void print_indirect_block(struct wtfs_state *fs, int block_num) {
  uint16_t block_nums[256];

  if (read_block(fs, block_num, block_nums) == -1) {
    ERROR("Failed to read indirect block in print_indirect_block\n");
  }

  INFO("Indirect block %d:\n", block_num);
  for (int i = 0; i < 256; i++) {
    INFO("[%d] %d\n", i, block_nums[i]);
  }
}

static void print_inode(struct wtfs_state *fs, int inode_num) {
  struct inode inode;

  read_inode(fs, inode_num, &inode);

  char *block_type_indicator;
  // Print it nicely
  INFO("Inode %d ----------------\n", inode_num);
  INFO("\tMode: %s | %s\n",
       ((inode.i_mode & IFMT) == IFDIR) ? "Directory" : "File",
       inode.i_mode & ILARG ? "Large" : "Small");
  INFO("\tSize: %d\n", inode_get_size(&inode));
  INFO("\tData:\n");
  for (int i = 0; i < 8; i++) {
    if ((inode.i_mode & ILARG) && inode.i_addr[i] != 0) {
      block_type_indicator = i < 7 ? "*" : "**";
    } else {
      block_type_indicator = "";
    }
    INFO("\t\t[%d]: %d %s\n", i, inode.i_addr[i], block_type_indicator);
  }
}

void print_inodes(struct wtfs_state *fs) {
  // Get inode bitmap
  uint8_t bitmap[fs->super.s_block_size];
  if (read_block(fs, INODE_BITMAP_SECTOR, bitmap) == -1) {
    ERROR("Error reading bitmap in alloc_block\n");
  }

  struct inode cur_inode;
  memset(&cur_inode, 0, sizeof(struct inode));
  // For each in-use inode, print it and its inode number
  int cur_bit;
  int cur_inum;
  char *block_type_indicator;

  INFO("* indicates indirect block, ** indicates doubly indirect block\n");

  // Iterate through each byte in the bitmap
  for (int byte_index = 0; byte_index < fs->super.s_block_size; byte_index++) {
    // Iterate through each bit in that byte
    for (int bit_index = 0; bit_index < 8; bit_index++) {
      cur_bit = get_bit_from_byte(bitmap[byte_index], bit_index);

      if (cur_bit == 1) {
        // Get the inode (inode numbers are 1-indexed)
        cur_inum = byte_index * 8 + bit_index + 1;

        if (read_inode(fs, cur_inum, &cur_inode) == -1) {
          ERROR("Error getting inode (inum: %d)\n", cur_inum);
        }

        // Print it nicely
        INFO("Inode %d ----------------\n", cur_inum);
        INFO("\tMode: %s | %s\n",
             ((cur_inode.i_mode & IFMT) == IFDIR) ? "Directory" : "File",
             cur_inode.i_mode & ILARG ? "Large" : "Small");
        INFO("\tSize: %d\n", inode_get_size(&cur_inode));
        INFO("\tData:\n");
        for (int i = 0; i < 8; i++) {
          if ((cur_inode.i_mode & ILARG) && cur_inode.i_addr[i] != 0) {
            block_type_indicator = i < 7 ? "*" : "**";
          } else {
            block_type_indicator = "";
          }
          INFO("\t\t[%d]: %d %s\n", i, cur_inode.i_addr[i],
               block_type_indicator);
        }
      }
    }
  }
}

static void print_bitmap(struct wtfs_state *fs, int bitmap_block_num) {
  uint8_t *bitmap = (uint8_t *)malloc(fs->super.s_block_size);
  if (bitmap == NULL) {
    ERROR("Error allocating memory for bitmap\n");
  }

  if (read_block(fs, bitmap_block_num, bitmap) == -1) {
    ERROR("Error reading bitmap in print_bitmap\n");
    free(bitmap);
  }

  for (int byte_index = 0; byte_index < fs->super.s_block_size;
       byte_index += 8) {
    if (byte_index < 10) {
      nk_vc_printf("  [%d]:", byte_index);
    } else if (byte_index < 100) {
      nk_vc_printf(" [%d]:", byte_index);
    } else {
      nk_vc_printf("[%d]:", byte_index);
    }

    for (int byte = byte_index; byte < byte_index + 8; byte++) {
      nk_vc_printf("%d%d%d%d%d%d%d%d  ", get_bit_from_byte(bitmap[byte], 0),
                   get_bit_from_byte(bitmap[byte], 1),
                   get_bit_from_byte(bitmap[byte], 2),
                   get_bit_from_byte(bitmap[byte], 3),
                   get_bit_from_byte(bitmap[byte], 4),
                   get_bit_from_byte(bitmap[byte], 5),
                   get_bit_from_byte(bitmap[byte], 6),
                   get_bit_from_byte(bitmap[byte], 7));
    }
    nk_vc_printf("\n");
  }

  free(bitmap);
}

// Print the first n bytes of a file. Remember paths must be absolute.
static void print_file(struct wtfs_state *fs, char *path, int n) {
  // Open the file and get the inum
  void *inum = wtfs_open(fs, path);
  if ((uint64_t)inum == -1) {
    ERROR("Error opening file %s\n", path);
    return;
  }

  nk_vc_printf("Printing %d bytes of \"%s\" with inum: %d\n", n, path,
               (uint64_t)inum);

  // Check if n is greater than the file size
  struct nk_fs_stat st;
  if (wtfs_stat_path(fs, path, &st) == -1) {
    ERROR("Error getting file size\n");
    return;
  }
  if (st.st_size < n) {
    n = st.st_size;
  }

  // Read the first n bytes of the file
  char buf[n];
  ssize_t bytes_read = wtfs_read_write(fs, inum, buf, 0, n, 0);
  if (bytes_read == -1) {
    ERROR("Error reading file %s\n", path);
    return;
  }

  // Print the bytes
  INFO("======First %d bytes of file %s======\n", n, path);

  for (int i = 0; i < n; i++) {
    INFO("Byte [%d]: %c\n", i, buf[i]);
  }

  INFO("======File printing finished======\n");

  // Close the file
  wtfs_close(fs, inum);
}

// ===========================================================================
/**
 * Externally accessible debugging functions
 */
// ===========================================================================

// ========================================
// PRINT INODES
// ========================================

int print_nk_wtfs_inodes() {
  struct wtfs_state *s = NULL;
  if (get_state(&s)) {
    ERROR("Failed to get state\n");
    return -1;
  }

  INFO("PRINTING INODES ==========================\n");
  print_inodes(s);
  INFO("END PRINTING INODES ==========================\n");

  return 0;
}

// ========================================
// PRINT BITMAPS
// ========================================

int print_nk_wtfs_bitmaps() {
  struct wtfs_state *s = NULL;
  if (get_state(&s)) {
    ERROR("Failed to get state\n");
    return -1;
  }

  INFO("PRINTING INODE BITMAP ==========================\n");
  print_bitmap(s, INODE_BITMAP_SECTOR);
  INFO("END PRINTING INODE BITMAP ==========================\n");

  INFO("PRINTING DATA BLOCK BITMAP ==========================\n");
  print_bitmap(s, DATA_BLOCK_BITMAP_SECTOR);
  INFO("END PRINTING DATA BLOCK BITMAP ==========================\n");

  return 0;
}

// ========================================
// PRINT DIRECTORY STRUCTURE
// ========================================

int print_nk_wtfs_directory_structure() {
  struct wtfs_state *s = NULL;
  if (get_state(&s)) {
    ERROR("Failed to get state\n");
    return -1;
  }

  INFO("PRINTING DIRECTORY STRUCTURE =================================\n");
  print_directory_structure(s);
  INFO("END PRINTING DIRECTORY STRUCTURE =================================\n");

  return 0;
}

// ========================================
// PRINT INDIRECT BLOCK
// ========================================

int print_nk_wtfs_indirect_block(char *buf, void *priv) {
  struct wtfs_state *s = NULL;
  if (get_state(&s)) {
    ERROR("Failed to get state\n");
    return -1;
  }

  char *cmd = strtok(buf, " "); // First token (command name)
  char *block_num_str = strtok(NULL, " ");

  DEBUG("block_num: %s\n", block_num_str);

  if (!block_num_str) {
    ERROR("Invalid arguments\n");
    return -1;
  }

  int block_num = atoi(block_num_str);
  if (block_num < 260) {
    ERROR("Invalid block number\n");
    return -1;
  }

  INFO("PRINTING INDIRECT BLOCK ======================\n");
  print_indirect_block(s, block_num);
  INFO("END PRINTING INDIRECT BLOCK ==================\n");

  return 0;
}

// ========================================
// PRINT FILE
// ========================================

int print_nk_wtfs_file(char *buf, void *priv) {

  struct wtfs_state *s = NULL;
  if (get_state(&s)) {
    ERROR("Failed to get state\n");
    return -1;
  }

  // Get the second argument as the path
  // Get third argument as the number of bytes to read
  char *path = strtok(buf, " ");
  path = strtok(NULL, " ");
  char *num_bytes_str = strtok(NULL, " ");

  if (!path || !num_bytes_str) {
    ERROR("Invalid arguments\n");
    return -1;
  }

  // Convert num_bytes_str to int
  int num_bytes = atoi(num_bytes_str);
  if (num_bytes <= 0) {
    ERROR("Invalid number of bytes to read\n");
    return -1;
  }

  INFO("PRINTING FILE ==========================\n");
  print_file(s, path, num_bytes);
  INFO("END PRINTING FILE ==========================\n");

  return 0;
}

// ========================================
// PRINT DIRECTORY BLOCK
// ========================================
int print_nk_wtfs_dir_block(char *buf, void *priv) {

  struct wtfs_state *s = NULL;
  if (get_state(&s)) {
    ERROR("Failed to get state\n");
    return -1;
  }

  // Get the second argument as the block num
  // char *path = strtok(buf, " ");
  // path = strtok(NULL, " ");
  char *block_num_str = strtok(buf, " "); // Skip the first arg
  block_num_str = strtok(NULL, " ");

  if (!block_num_str) {
    ERROR("Invalid arguments, block num required\n");
    return -1;
  }

  // Convert block_num_str to int
  int block_num = atoi(block_num_str);
  if (block_num < 260) {
    ERROR("Invalid data block num\n");
    return -1;
  }

  INFO("PRINTING DIRECTORY BLOCK ==========================\n");
  INFO("Directory: %s\n", block_num_str);
  print_directory_block(s, block_num);
  INFO("END PRINTING DIRECTORY BLOCK ==========================\n");

  return 0;
}
