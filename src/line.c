#include <astia/utils/line.h>

#include <stdlib.h>
#include <string.h>

#include <astia/utils/io.h>

void cu_line_reader_init(cu_line_reader* reader, int fd) {
    reader->fd            = fd;
    reader->chunk_offset  = 0;
    reader->chunk_length  = 0;
    reader->line          = 0;
    reader->line_capacity = 0;
    reader->line_length   = 0;
}

void cu_line_reader_destroy(cu_line_reader* reader) {
    free(reader->line);

    reader->line = 0;
}

static int cu_line_reserve(cu_line_reader* reader, size_t extra) {
    size_t needed = reader->line_length + extra + 1;

    if (needed <= reader->line_capacity)
        return 0;

    size_t next = reader->line_capacity == 0 ? 4096 : reader->line_capacity;

    while (next < needed) {
        next *= 2;
    }

    char* grown = (char*) realloc(reader->line, next);

    if (grown == 0)
        return -2;

    reader->line          = grown;
    reader->line_capacity = next;

    return 0;
}

int cu_read_line(cu_line_reader* reader) {
    reader->line_length = 0;

    for (;;) {
        if (reader->chunk_offset == reader->chunk_length) {
            long got = cu_read_some(reader->fd, reader->chunk, sizeof reader->chunk);

            if (got < 0)
                return -1;

            if (got == 0) {
                if (reader->line_length == 0)
                    return 0;

                break;
            }

            reader->chunk_offset = 0;
            reader->chunk_length = (size_t) got;
        }

        char* newline = memchr(reader->chunk + reader->chunk_offset, '\n',
                               reader->chunk_length - reader->chunk_offset);

        size_t take =
            newline != 0 ? (size_t) (newline - (reader->chunk + reader->chunk_offset)) + 1
                         : reader->chunk_length - reader->chunk_offset;

        int status = cu_line_reserve(reader, take);

        if (status != 0)
            return status;

        memcpy(reader->line + reader->line_length, reader->chunk + reader->chunk_offset,
               take);

        reader->line_length += take;
        reader->chunk_offset += take;

        if (newline != 0)
            break;
    }

    reader->line[reader->line_length] = '\0';

    return 1;
}
