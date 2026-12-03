#pragma once

#include <nautilus/nautilus.h>

#define  INFO(fmt, args...) INFO_PRINT("littlefs: " fmt, ##args)
#if NAUT_CONFIG_DEBUG_LITTLEFS_FILESYSTEM_DRIVER
#define DEBUG(fmt, args...) DEBUG_PRINT("littlefs: " fmt, ##args)
#else
#define DEBUG(fmt, args...)
#endif
#define ERROR(fmt, args...) ERROR_PRINT("littlefs: " fmt, ##args)
#define  WARN(fmt, args...) INFO_PRINT("WARN (%s:%d) " fmt, __FILE__,__LINE__,##args)
#define TRACE(fmt, args...) INFO_PRINT("TRACE (%s:%d) " fmt, __FILE__,__LINE__,##args)

