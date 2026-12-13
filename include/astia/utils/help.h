#pragma once

#include <stddef.h>

#include "export.h"

/* One row of a utility's option table for cu_help_options.  SHORT_NAME is 0
 * for a long-only option, LONG_NAME is NULL for a short-only one, and
 * ARGUMENT is the placeholder (already bracketed when optional) or NULL. */
typedef struct {
    char        short_name;
    const char* long_name;
    const char* argument;
    const char* description;
} cu_option;

ASTIA_UTILS_API int cu_is_help(const char* value);

ASTIA_UTILS_API int cu_is_version(const char* value);

/* Short "usage: NAME SYNOPSIS" on standard error; returns 1 like the
 * standard utilities. */
ASTIA_UTILS_API int cu_usage(const char* name, const char* synopsis);

ASTIA_UTILS_API int cu_help(const char* name, const char* synopsis, const char* details);

/* cu_help plus an aligned GNU-style option block rendered from OPTIONS. */
ASTIA_UTILS_API int cu_help_options(const char* name, const char* synopsis,
                                   const char* details, const cu_option* options,
                                   size_t count);

/* "Try 'NAME --help' for more information." on standard error. */
ASTIA_UTILS_API void cu_try_help(const char* name);

/* The standard missing-operand diagnostics: the message, then the help
 * hint.  Each returns 1, so a tool can `return cu_missing_operand (name)`. */
ASTIA_UTILS_API int cu_missing_operand(const char* name);
ASTIA_UTILS_API int cu_missing_file_operand(const char* name);
ASTIA_UTILS_API int cu_missing_destination(const char* name, const char* operand);

/* "NAME (PACKAGE) VERSION", e.g. cu_version ("ls", "Astia coreutils", "0.1"). */
ASTIA_UTILS_API int cu_version(const char* name, const char* package,
                              const char* version);
