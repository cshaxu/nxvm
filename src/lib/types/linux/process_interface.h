#ifndef LIB_TYPES_LINUX_PROCESS_H
#define LIB_TYPES_LINUX_PROCESS_H

#include <limits.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include "lib/types/os_scalar_interface.h"

#define LIB_LINUX_SSIZE_MAX SSIZE_MAX
#define lib_linux_readlink readlink
#define lib_linux_dlopen dlopen
#define lib_linux_dlsym dlsym
#define LIB_LINUX_RTLD_LOCAL RTLD_LOCAL
#define LIB_LINUX_RTLD_NOW RTLD_NOW
#define lib_linux_fstat fstat
#define lib_linux_regular S_ISREG
#define lib_linux_open(path, flags) open(path, flags)
#define lib_linux_close(fd) close(fd)
#define LIB_LINUX_O_PATH O_PATH
#define LIB_LINUX_O_NOFOLLOW O_NOFOLLOW
#define LIB_LINUX_O_CLOEXEC O_CLOEXEC
typedef struct stat lib_linux_stat;

#endif
