#ifndef NXVM_STORAGE_INTERFACE_H
#define NXVM_STORAGE_INTERFACE_H

/* Return lib_storage_file_read_owned buffers to their allocating image. */
void exe_nxvm_storage_release(void *bytes);

#endif
