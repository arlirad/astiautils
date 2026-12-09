#include <astia/utils/io.h>

#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

long cu_read_some(int fd, void* buffer, size_t length) {
    for (;;) {
        long got = read(fd, buffer, (unsigned long) length);

        if (got < 0 && errno == EINTR)
            continue;

        return got;
    }
}

int cu_write_all(int fd, const void* data, size_t length) {
    const char* bytes = (const char*) data;

    while (length != 0) {
        long written = write(fd, bytes, (unsigned long) length);

        if (written < 0 && errno == EINTR)
            continue;

        if (written == 0) {
            errno = EPIPE;

            return -1;
        }

        if (written < 0)
            return -1;

        bytes += written;
        length -= (size_t) written;
    }

    return 0;
}

int cu_puts(const char* text) {
    return cu_write_all(CU_STDOUT, text, strlen(text));
}

int cu_puts_fd(int fd, const char* text) {
    return cu_write_all(fd, text, strlen(text));
}

int cu_error(const char* name, const char* detail) {
    cu_write_all(CU_STDERR, name, strlen(name));
    cu_write_all(CU_STDERR, ": ", 2);
    cu_write_all(CU_STDERR, detail, strlen(detail));
    cu_write_all(CU_STDERR, "\n", 1);

    return 1;
}

int cu_close(int fd, const char* utility, const char* name) {
    if (close(fd) == 0)
        return 0;

    cu_puts_fd(CU_STDERR, utility);
    cu_puts_fd(CU_STDERR, ": ");
    cu_puts_fd(CU_STDERR, name);
    cu_puts_fd(CU_STDERR, ": close failed\n");

    return 1;
}

char* cu_child_path(const char* parent, const char* name) {
    size_t parent_length = strlen(parent);
    size_t name_length   = strlen(name);
    int    slash         = parent_length != 0 && parent[parent_length - 1] != '/';

    char* result = malloc(parent_length + (size_t) slash + name_length + 1);

    if (result == 0)
        return 0;

    memcpy(result, parent, parent_length);

    if (slash)
        result[parent_length++] = '/';

    memcpy(result + parent_length, name, name_length + 1);

    return result;
}
