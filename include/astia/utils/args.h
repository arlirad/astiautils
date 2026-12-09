#pragma once

#include <getopt.h>

#include "export.h"

/* Operand walker for utilities with a small option set: everything after
 * "--" is an operand, and each utility decides what an option looks like. */
typedef struct {
    int    argc;
    char** argv;
    int    index;
    int    options;
} cu_args;

ASTIA_UTILS_API void cu_args_init(cu_args* args, int argc, char** argv);

ASTIA_UTILS_API const char* cu_args_next(cu_args* args);

ASTIA_UTILS_API int cu_arg_is(const char* value, const char* short_name,
                              const char* long_name);

/* GNU getopt permutes: options may follow operands.  The Astia getopt stops at
 * the first non-option, so move the options (and the "--" terminator) ahead of
 * the operands in place, keeping the relative order of both groups.  An
 * option's separate argument travels with it, which needs the same OPTSTRING
 * and LONG_OPTIONS the utility passes to getopt_long. */
ASTIA_UTILS_API void cu_permute_arguments(int argc, char** argv, const char* optstring,
                                         const struct option* long_options);
