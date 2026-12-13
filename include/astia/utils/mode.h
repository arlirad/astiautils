#pragma once

#include <sys/stat.h>

#include "export.h"

#define CU_SETUID 04000
#define CU_SETGID 02000
#define CU_STICKY 01000
#define CU_PERMS 07777

/* Parse an octal or symbolic MODE, the way chmod(1) and mkdir -m do.
 * CURRENT is the base for the relative symbolic operations and DIRECTORY
 * says whether X applies.  Returns 0 and stores the result, or -1 when the
 * text is not a valid mode. */
ASTIA_UTILS_API int cu_parse_mode(const char* value, mode_t current, int directory,
                                 mode_t* result);
