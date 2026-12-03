/*
 * This file is part of the Nautilus AeroKernel developed
 * by the Hobbes and V3VEE Projects with funding from the
 * United States National Science Foundation and the Department of Energy.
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

#include "wtfs_unit_tests.h"

// ========================================
// SHELL COMMAND REGISTRATION
// ========================================

static struct shell_cmd_impl integration_test = {
    .cmd = "wtfs-test-integration",
    .help_str = "wtfs-test-integration                  {Run WTFS Integration Tests}",
    .handler = wtfs_integration,
};
nk_register_shell_cmd(integration_test);

static struct shell_cmd_impl check_disk = {
    .cmd = "wtfs-run-checkdisk",
    .help_str = "wtfs-run-checkdisk                     {Run WTFS CheckDisk on loaded image}",
    .handler = wtfs_checkdisk_shell_wrapper,
};
nk_register_shell_cmd(check_disk);

static struct shell_cmd_impl test_check_disk = {
    .cmd = "wtfs-test-checkdisk",
    .help_str = "wtfs-test-checkdisk                    {Run WTFS CheckDisk Tests}",
    .handler = test_checkdisk,
};
nk_register_shell_cmd(test_check_disk);

static struct shell_cmd_impl bitmap_test = {
    .cmd = "wtfs-test-unit-bitmap",
    .help_str = "wtfs-test-unit-bitmap                  {WTFS Bitmap Layer Unit Test}",
    .handler = wtfs_bitmap_layer_unit_tests,
};
nk_register_shell_cmd(bitmap_test);

static struct shell_cmd_impl inode_test = {
    .cmd = "wtfs-test-unit-inode",
    .help_str = "wtfs-test-unit-inode [case]            {WTFS Inode Layer Unit Test}",
    .handler = wtfs_inode_layer_unit_tests,
};
nk_register_shell_cmd(inode_test);

static struct shell_cmd_impl file_test = {
    .cmd = "wtfs-test-unit-file",
    .help_str = "wtfs-test-unit-file                    {WTFS File Layer Unit Test}",
    .handler = wtfs_file_layer_unit_tests,
};
nk_register_shell_cmd(file_test);

static struct shell_cmd_impl directory_test = {
    .cmd = "wtfs-test-unit-directory",
    .help_str = "wtfs-test-unit-directory               {WTFS Directory Layer Unit Test}",
    .handler = wtfs_directory_layer_unit_tests,
};
nk_register_shell_cmd(directory_test);

static struct shell_cmd_impl test_print_inodes = {
    .cmd = "wtfs-print-inodes",
    .help_str = "wtfs-print-inodes                      {Print WTFS inodes}",
    .handler = print_nk_wtfs_inodes,
};
nk_register_shell_cmd(test_print_inodes);

static struct shell_cmd_impl test_print_bitmaps = {
    .cmd = "wtfs-print-bitmaps",
    .help_str = "wtfs-print-bitmaps                     {Print WTFS bitmaps}",
    .handler = print_nk_wtfs_bitmaps,
};
nk_register_shell_cmd(test_print_bitmaps);

static struct shell_cmd_impl test_print_directory_structure = {
    .cmd = "wtfs-print-directory-structure",
    .help_str = "wtfs-print-directory-structure         {Print WTFS directory structure}",
    .handler = print_nk_wtfs_directory_structure,
};
nk_register_shell_cmd(test_print_directory_structure);

static struct shell_cmd_impl test_print_indirect_block = {
    .cmd = "wtfs-print-indirect-block",
    .help_str = "wtfs-print-indirect-block block_num    {Print given WTFS indirect block}",
    .handler = print_nk_wtfs_indirect_block,
};
nk_register_shell_cmd(test_print_indirect_block);

static struct shell_cmd_impl test_print_file = {
    .cmd = "wtfs-print-file",
    .help_str = "wtfs-print-file path num_bytes         {Print bytes from WTFS file at path}",
    .handler = print_nk_wtfs_file,
};
nk_register_shell_cmd(test_print_file);

static struct shell_cmd_impl test_print_dir_block = {
    .cmd = "wtfs-print-directory-block",
    .help_str = "wtfs-print-directory-block block_num   {Print given WTFS directory block}",
    .handler = print_nk_wtfs_dir_block,
};
nk_register_shell_cmd(test_print_dir_block);

static struct shell_cmd_impl test_wtfs_reattach = {
    .cmd = "wtfs-reattach",
    .help_str = "wtfs-reattach image_name               {Reattach WTFS rootfs by image name}",
    .handler = nk_wtfs_reattach,
};
nk_register_shell_cmd(test_wtfs_reattach);

// alias for backward compatibility
static struct shell_cmd_impl test_load_disk_image = {
    .cmd = "wtfs-load-disk-image",
    .help_str = "wtfs-load-disk-image image_name        {Load WTFS disk image by name}",
    .handler = nk_wtfs_reattach,
};
nk_register_shell_cmd(test_load_disk_image);
