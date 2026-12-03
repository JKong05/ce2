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

#include "wtfs_bind.h"
#include "wtfs_util.h"

/**
 * @brief Runs the WTFS checkdisk utility.
 *
 * @param buf
 * @param priv
 * @return int
 */
int wtfs_checkdisk(char *buf, void *priv);

/**
 * @brief Runs the WTFS checkdisk utility as a shell command.
 *
 * @param buf
 * @param priv
 * @return int
 */
int wtfs_checkdisk_shell_wrapper(char *buf, void *priv);

