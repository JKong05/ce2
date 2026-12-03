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
 * This is free software.  You are permitted to use,
 * redistribute, and modify it as specified in the file "LICENSE.txt".
 */

#include "wtfs_integration_tests.h"

/**
 * @brief Runs the unit tests for the bitmap layer.
 * Functions tested: reserve_bit_in_bitmap()
 *
 * @param buf
 * @param priv
 * @return int
 */
int wtfs_bitmap_layer_unit_tests(char *buf, void *priv);

/**
 * @brief Runs the unit tests for the inode layer.
 * Functions tested: add_block_to_inode()
 *
 * @param buf
 * @param priv
 * @return int
 */
int wtfs_inode_layer_unit_tests(char *buf, void *priv);

/**
 * @brief Runs the unit tests for the file layer.
 * Functions tested: truncate_file()
 *
 * @param buf
 * @param priv
 * @return int
 */
int wtfs_file_layer_unit_tests(char *buf, void *priv);

/**
 * @brief Runs the unit tests for the directory layer.
 * Functions tested: get_remove_dirent()
 *
 * @param buf
 * @param priv
 * @return int
 */
int wtfs_directory_layer_unit_tests(char *buf, void *priv);

/**
 * @brief Runs the WTFS checkdisk utility on ALL provided disk images for
 * testing NOTE: You can also run checkdisk on each disk image individually from
 * the Nautilus command line by running `>wtfs-reattach <disk image name
 * (without file extension)>` and then running checkdisk
 *
 * @param buf
 * @param priv
 * @return int
 */
int test_checkdisk(char *buf, void *priv);
