#include "memory_interface.h"

#undef lib_c_fclose
#undef lib_c_fread
#undef lib_c_fwrite
#undef lib_c_ferror
#undef lib_c_fflush
#define lib_c_fclose lib_storage_test_memory_close
#define lib_c_fread lib_storage_test_memory_read
#define lib_c_fwrite lib_storage_test_memory_write
#define lib_c_ferror(stream) 0
#define lib_c_fflush(stream) ((void)(stream), 0)
#include "lib/storage/file.c"
