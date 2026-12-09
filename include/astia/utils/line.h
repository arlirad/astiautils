#pragma once

#include <stddef.h>

#include "export.h"

/* Buffered line reader over a descriptor.  The struct is part of the ABI:
 * callers stack-allocate it and drive it through the functions below. */
typedef struct {
    int    fd;
    char   chunk[4096];
    size_t chunk_offset;
    size_t chunk_length;
    char*  line;
    size_t line_capacity;
    size_t line_length;
} cu_line_reader;

ASTIA_UTILS_API void cu_line_reader_init(cu_line_reader* reader, int fd);

ASTIA_UTILS_API void cu_line_reader_destroy(cu_line_reader* reader);

/* Read the next line (terminator included) into READER->LINE.
 * Return 1 for a line, 0 at end of file, -1 on a read error and -2 when out
 * of memory. */
ASTIA_UTILS_API int cu_read_line(cu_line_reader* reader);
