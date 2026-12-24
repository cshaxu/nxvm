#include "lib/types/memory_interface.h"
#include "lib/base/sha256_interface.h"

struct lib_base_sha256 {
    lib_u32 h[8];
    lib_u64 bytes;
    lib_u8 block[64];
    lib_u32 used;
};

static lib_u32 lib_base_sha256_rotate(lib_u32 n, lib_u32 bits)
{ return (n >> bits) | (n << (32u - bits)); }

static void lib_base_sha256_hash_block(lib_base_sha256 *hash)
{
    static const lib_u32 k[64] = {
        0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
        0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
        0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
        0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
        0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
        0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
        0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
        0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
    };
    lib_u32 w[64], a,b,c,d,e,f,g,h;
    lib_u32 i;
    for (i = 0; i < 16; ++i) {
        const lib_u8 *p = hash->block + i * 4u;
        w[i] = ((lib_u32)p[0] << 24) | ((lib_u32)p[1] << 16) |
            ((lib_u32)p[2] << 8) | p[3];
    }
    for (; i < 64; ++i) {
        lib_u32 x = w[i-15], y = w[i-2];
        w[i] = w[i-16] + (lib_base_sha256_rotate(x,7)^lib_base_sha256_rotate(x,18)^(x>>3)) +
            w[i-7] + (lib_base_sha256_rotate(y,17)^lib_base_sha256_rotate(y,19)^(y>>10));
    }
    a=hash->h[0]; b=hash->h[1]; c=hash->h[2]; d=hash->h[3];
    e=hash->h[4]; f=hash->h[5]; g=hash->h[6]; h=hash->h[7];
    for (i = 0; i < 64; ++i) {
        lib_u32 t1 = h + (lib_base_sha256_rotate(e,6)^lib_base_sha256_rotate(e,11)^lib_base_sha256_rotate(e,25)) +
            ((e&f)^((~e)&g)) + k[i] + w[i];
        lib_u32 t2 = (lib_base_sha256_rotate(a,2)^lib_base_sha256_rotate(a,13)^lib_base_sha256_rotate(a,22)) +
            ((a&b)^(a&c)^(b&c));
        h=g; g=f; f=e; e=d+t1; d=c; c=b; b=a; a=t1+t2;
    }
    hash->h[0]+=a; hash->h[1]+=b; hash->h[2]+=c; hash->h[3]+=d;
    hash->h[4]+=e; hash->h[5]+=f; hash->h[6]+=g; hash->h[7]+=h;
}

lib_status lib_base_sha256_create(lib_base_sha256 **out_hash)
{
    *out_hash = LIB_NULL;
    lib_base_sha256 *hash = lib_allocate(sizeof(*hash));
    if (hash == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    *hash = (lib_base_sha256){{0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,
        0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19},0,{0},0};
    *out_hash = hash;
    return LIB_STATUS_OK;
}

lib_status lib_base_sha256_update(lib_base_sha256 *hash, const lib_u8 *bytes, lib_size count)
{
    hash->bytes += count;
    while (count != 0) {
        lib_size n = 64u - hash->used;
        if (n > count) n = count;
        lib_memory_copy(hash->block + hash->used, bytes, n);
        hash->used += (lib_u32)n; bytes += n; count -= n;
        if (hash->used == 64) { lib_base_sha256_hash_block(hash); hash->used = 0; }
    }
    return LIB_STATUS_OK;
}

static void lib_base_sha256_hash_end(lib_base_sha256 *h, lib_u8 digest[32])
{
    lib_u64 bits = h->bytes * 8u;
    lib_u32 i;
    h->block[h->used++] = 0x80;
    if (h->used > 56) {
        lib_memory_set(h->block + h->used, 0, 64u - h->used);
        lib_base_sha256_hash_block(h); h->used = 0;
    }
    lib_memory_set(h->block + h->used, 0, 56u - h->used);
    for (i=0; i<8; ++i) h->block[63u-i] = (lib_u8)(bits >> (i*8u));
    lib_base_sha256_hash_block(h);
    for (i=0; i<32; ++i)
        digest[i] = (lib_u8)(h->h[i/4] >> (24u-(i%4)*8u));
}

lib_status lib_base_sha256_finish(lib_base_sha256 *hash, lib_u8 out_digest[LIB_BASE_SHA256_BYTES])
{
    if (out_digest) lib_base_sha256_hash_end(hash, out_digest);
    lib_release(hash);
    return LIB_STATUS_OK;
}
