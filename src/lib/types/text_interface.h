#ifndef LIB_TYPES_TEXT_INTERFACE_H
#define LIB_TYPES_TEXT_INTERFACE_H

#include "lib/types/scalar_interface.h"
#include <string.h>

#define lib_text_length strlen
#define lib_text_token strtok
#define lib_text_copy strcpy

static inline lib_i32 lib_text_compare(const char *left, const char *right)
{ return lib_compare_sign(strcmp(left, right)); }

static inline lib_i32 lib_text_compare_n(const char *left, const char *right,
    lib_size byte_count)
{ return lib_compare_sign(strncmp(left, right, byte_count)); }

static inline char *lib_text_find_character(const char *text, lib_i32 value)
{ return (char *)strchr(text, (int)value); }

static inline char *lib_text_find_substring(const char *text,
    const char *needle)
{ return (char *)strstr(text, needle); }

#endif
