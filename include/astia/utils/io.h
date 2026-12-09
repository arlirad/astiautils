#pragma once

#include <stddef.h>

#include "export.h"

#define CU_STDIN 0
#define CU_STDOUT 1
#define CU_STDERR 2

/* Read once, retrying EINTR; a short count is normal. */
ASTIA_UTILS_API long cu_read_some(int fd, void* buffer, size_t length);

/* Write the whole buffer, retrying short writes and EINTR. */
ASTIA_UTILS_API int cu_write_all(int fd, const void* data, size_t length);

ASTIA_UTILS_API int cu_puts(const char* text);
ASTIA_UTILS_API int cu_puts_fd(int fd, const char* text);

/* Report "NAME: DETAIL" on standard error and return 1. */
ASTIA_UTILS_API int cu_error(const char* name, const char* detail);

/* Close a descriptor the utility opened and fold a failure into its status.
 * Standard descriptors belong to the invoking process and must not be passed
 * here. */
ASTIA_UTILS_API int cu_close(int fd, const char* utility, const char* name);

/* Join PARENT and NAME with exactly one slash. */
ASTIA_UTILS_API char* cu_child_path(const char* parent, const char* name);
