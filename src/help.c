#include <astia/utils/help.h>

#include <astia/utils/io.h>

#include <string.h>

int cu_is_help(const char* value) {
    return (value != 0 && strcmp(value, "-h") == 0) ||
           (value != 0 && strcmp(value, "--help") == 0);
}

int cu_is_version(const char* value) {
    return value != 0 && strcmp(value, "--version") == 0;
}

int cu_usage(const char* name, const char* synopsis) {
    cu_puts_fd(CU_STDERR, "usage: ");
    cu_puts_fd(CU_STDERR, name);

    if (synopsis[0] != '\0') {
        cu_puts_fd(CU_STDERR, " ");
        cu_puts_fd(CU_STDERR, synopsis);
    }

    cu_puts_fd(CU_STDERR, "\n");

    /* The standard utilities use EXIT_FAILURE for usage errors. */
    return 1;
}

int cu_help(const char* name, const char* synopsis, const char* details) {
    cu_puts_fd(CU_STDOUT, "Usage: ");
    cu_puts_fd(CU_STDOUT, name);

    if (synopsis[0] != '\0') {
        cu_puts_fd(CU_STDOUT, " ");
        cu_puts_fd(CU_STDOUT, synopsis);
    }

    cu_puts_fd(CU_STDOUT, "\n\n");
    cu_puts_fd(CU_STDOUT, details);
    cu_puts_fd(CU_STDOUT, "\n");

    return 0;
}

void cu_try_help(const char* name) {
    cu_puts_fd(CU_STDERR, "Try '");
    cu_puts_fd(CU_STDERR, name);
    cu_puts_fd(CU_STDERR, " --help' for more information.\n");
}

int cu_version(const char* name, const char* package, const char* version) {
    cu_puts_fd(CU_STDOUT, name);
    cu_puts_fd(CU_STDOUT, " (");
    cu_puts_fd(CU_STDOUT, package);
    cu_puts_fd(CU_STDOUT, ") ");
    cu_puts_fd(CU_STDOUT, version);
    cu_puts_fd(CU_STDOUT, "\n");

    return 0;
}

static size_t cu_option_prefix(const cu_option* option, char* buffer, size_t capacity) {
    size_t used = 0;

    if (option->short_name != 0) {
        if (used + 1 < capacity)
            buffer[used++] = '-';

        if (used + 1 < capacity)
            buffer[used++] = option->short_name;

        if (option->long_name != NULL) {
            if (used + 2 < capacity) {
                buffer[used++] = ',';
                buffer[used++] = ' ';
            }
        }
    }
    else if (option->long_name != NULL) {
        /* Align a long-only option under the long name of "-x, --name". */
        for (int space = 0; space < 4 && used + 1 < capacity; ++space) {
            buffer[used++] = ' ';
        }
    }

    if (option->long_name != NULL) {
        for (int dash = 0; dash < 2 && used + 1 < capacity; ++dash) {
            buffer[used++] = '-';
        }

        for (const char* cursor = option->long_name;
             *cursor != '\0' && used + 1 < capacity;) {
            buffer[used++] = *cursor++;
        }
    }

    if (option->argument != NULL) {
        char separator = option->long_name != NULL ? '=' : ' ';

        if (used + 1 < capacity)
            buffer[used++] = separator;

        for (const char* cursor = option->argument;
             *cursor != '\0' && used + 1 < capacity;) {
            buffer[used++] = *cursor++;
        }
    }

    buffer[used] = '\0';

    return used;
}

static int cu_print_options(const cu_option* options, size_t count) {
    size_t width = 0;

    for (size_t index = 0; index < count; ++index) {
        char   prefix[96];
        size_t length = cu_option_prefix(&options[index], prefix, sizeof prefix);

        if (length > width)
            width = length;
    }

    for (size_t index = 0; index < count; ++index) {
        char   prefix[96];
        size_t length = cu_option_prefix(&options[index], prefix, sizeof prefix);

        if (cu_puts_fd(CU_STDOUT, "  ") < 0 ||
            cu_write_all(CU_STDOUT, prefix, length) < 0)
            return -1;

        for (size_t pad = length; pad < width + 2; ++pad) {
            if (cu_puts_fd(CU_STDOUT, " ") < 0)
                return -1;
        }

        if (cu_puts_fd(CU_STDOUT, options[index].description) < 0 ||
            cu_puts_fd(CU_STDOUT, "\n") < 0)
            return -1;
    }

    return 0;
}

int cu_help_options(const char* name, const char* synopsis, const char* details,
                    const cu_option* options, size_t count) {
    cu_puts_fd(CU_STDOUT, "Usage: ");
    cu_puts_fd(CU_STDOUT, name);

    if (synopsis != NULL && synopsis[0] != '\0') {
        cu_puts_fd(CU_STDOUT, " ");
        cu_puts_fd(CU_STDOUT, synopsis);
    }

    cu_puts_fd(CU_STDOUT, "\n\n");

    if (details != NULL && details[0] != '\0') {
        cu_puts_fd(CU_STDOUT, details);
        cu_puts_fd(CU_STDOUT, "\n\n");
    }

    return cu_print_options(options, count) < 0 ? 1 : 0;
}

int cu_missing_operand(const char* name) {
    cu_puts_fd(CU_STDERR, name);
    cu_puts_fd(CU_STDERR, ": missing operand\n");
    cu_try_help(name);

    return 1;
}

int cu_missing_file_operand(const char* name) {
    cu_puts_fd(CU_STDERR, name);
    cu_puts_fd(CU_STDERR, ": missing file operand\n");
    cu_try_help(name);

    return 1;
}

int cu_missing_destination(const char* name, const char* operand) {
    cu_puts_fd(CU_STDERR, name);
    cu_puts_fd(CU_STDERR, ": missing destination file operand after '");
    cu_puts_fd(CU_STDERR, operand);
    cu_puts_fd(CU_STDERR, "'\n");
    cu_try_help(name);

    return 1;
}
