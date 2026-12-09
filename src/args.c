#include <astia/utils/args.h>

#include <stdlib.h>
#include <string.h>

void cu_args_init(cu_args* args, int argc, char** argv) {
    args->argc    = argc;
    args->argv    = argv;
    args->index   = 1;
    args->options = 1;
}

const char* cu_args_next(cu_args* args) {
    while (args->index < args->argc) {
        const char* value = args->argv[args->index++];

        if (args->options && value[0] == '-' && value[1] == '-' && value[2] == '\0') {
            args->options = 0;

            continue;
        }

        return value;
    }

    return 0;
}

int cu_arg_is(const char* value, const char* short_name, const char* long_name) {
    return (short_name != 0 && strcmp(value, short_name) == 0) ||
           (long_name != 0 && strcmp(value, long_name) == 0);
}

void cu_permute_arguments(int argc, char** argv, const char* optstring,
                                 const struct option* long_options) {
    if (argc <= 2)
        return;

    char** ordered = malloc((size_t) argc * sizeof(char*));
    int*   kind    = malloc((size_t) argc * sizeof(int));

    if (ordered == NULL || kind == NULL) {
        free(ordered);
        free(kind);

        return;
    }

    const char* short_options = optstring;

    while (*short_options == ':' || *short_options == '+' || *short_options == '-') {
        ++short_options;
    }

    int after_terminator = 0;

    kind[0] = 0;

    for (int index = 1; index < argc; ++index) {
        char* argument = argv[index];

        if (after_terminator || argument[0] != '-' || argument[1] == '\0') {
            kind[index] = 0;

            continue;
        }

        kind[index] = 1;

        if (argument[1] == '-') {
            if (argument[2] == '\0') {
                after_terminator = 1;

                continue;
            }

            const char* equals = strchr(argument + 2, '=');

            size_t length =
                equals != NULL ? (size_t) (equals - argument - 2) : strlen(argument + 2);
            int needs = 0;

            if (equals == NULL && long_options != NULL) {
                for (int entry = 0; long_options[entry].name != NULL; ++entry) {
                    if (strlen(long_options[entry].name) == length &&
                        strncmp(long_options[entry].name, argument + 2, length) == 0) {
                        needs = long_options[entry].has_arg == required_argument;

                        break;
                    }
                }
            }

            if (needs && index + 1 < argc)
                kind[++index] = 2;

            continue;
        }

        for (int position = 1; argument[position] != '\0'; ++position) {
            const char* spec = strchr(short_options, argument[position]);

            if (spec == NULL || spec[1] != ':')
                continue;

            if (argument[position + 1] == '\0' && index + 1 < argc)
                kind[++index] = 2;

            break;
        }
    }

    size_t next = 0;

    ordered[next++] = argv[0];

    for (int index = 1; index < argc; ++index) {
        if (kind[index] != 0)
            ordered[next++] = argv[index];
    }

    for (int index = 1; index < argc; ++index) {
        if (kind[index] == 0)
            ordered[next++] = argv[index];
    }

    for (int index = 1; index < argc; ++index) {
        argv[index] = ordered[index];
    }

    free(ordered);
    free(kind);
}
