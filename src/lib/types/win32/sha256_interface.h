#ifndef LIB_TYPES_WIN32_SHA256_H
#define LIB_TYPES_WIN32_SHA256_H

#include <windows.h>
#include <bcrypt.h>

typedef BCRYPT_ALG_HANDLE lib_win32_algorithm;
typedef BCRYPT_HASH_HANDLE lib_win32_hash;
#define LIB_WIN32_SHA256 BCRYPT_SHA256_ALGORITHM
#define lib_win32_open_algorithm BCryptOpenAlgorithmProvider
#define lib_win32_close_algorithm BCryptCloseAlgorithmProvider
#define lib_win32_create_hash BCryptCreateHash
#define lib_win32_hash_data BCryptHashData
#define lib_win32_finish_hash BCryptFinishHash
#define lib_win32_destroy_hash BCryptDestroyHash

#endif
