// win_shims/openssl/evp.h — a minimal EVP digest layer for the #371
// sha16 file-identity helper (the engine's ONLY openssl use on Windows).
// Implements the standard FIPS 180-4 SHA-256 so digests are byte-identical
// with the Linux openssl path — same algorithm, same 64-hex output; this is
// a real implementation of the hash, not a placeholder.
#ifndef MINIANDROID_WIN_SHIM_OPENSSL_EVP_H
#define MINIANDROID_WIN_SHIM_OPENSSL_EVP_H

#ifndef _WIN32
#error "win_shims/openssl/evp.h must only be used on Windows targets"
#endif

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <cstdlib>

#define EVP_MAX_MD_SIZE 64

namespace winshim_evp {

struct Sha256Ctx {
    uint32_t h[8];
    uint64_t bits;
    unsigned char block[64];
    unsigned block_len;
};

static const uint32_t K[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1,
    0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3,
    0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786,
    0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147,
    0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13,
    0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b,
    0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a,
    0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208,
    0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};

static inline uint32_t rotr(uint32_t x, int r) {
    return (x >> r) | (x << (32 - r));
}

static inline void sha256_compress(Sha256Ctx* c, const unsigned char* p) {
    uint32_t w[64];
    for (int i = 0; i < 16; ++i)
        w[i] = (uint32_t(p[i * 4]) << 24) | (uint32_t(p[i * 4 + 1]) << 16) |
               (uint32_t(p[i * 4 + 2]) << 8) | uint32_t(p[i * 4 + 3]);
    for (int i = 16; i < 64; ++i) {
        uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^
                      (w[i - 15] >> 3);
        uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^
                      (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    uint32_t a = c->h[0], b = c->h[1], d = c->h[3], e = c->h[4];
    uint32_t cc = c->h[2], f = c->h[5], g = c->h[6], hh = c->h[7];
    for (int i = 0; i < 64; ++i) {
        uint32_t S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
        uint32_t ch = (e & f) ^ (~e & g);
        uint32_t t1 = hh + S1 + ch + K[i] + w[i];
        uint32_t S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
        uint32_t maj = (a & b) ^ (a & cc) ^ (b & cc);
        uint32_t t2 = S0 + maj;
        hh = g; g = f; f = e; e = d + t1;
        d = cc; cc = b; b = a; a = t1 + t2;
    }
    c->h[0] += a; c->h[1] += b; c->h[2] += cc; c->h[3] += d;
    c->h[4] += e; c->h[5] += f; c->h[6] += g; c->h[7] += hh;
}

static inline Sha256Ctx* sha256_new() {
    Sha256Ctx* c = (Sha256Ctx*)malloc(sizeof(Sha256Ctx));
    if (!c) return NULL;
    c->h[0] = 0x6a09e667; c->h[1] = 0xbb67ae85;
    c->h[2] = 0x3c6ef372; c->h[3] = 0xa54ff53a;
    c->h[4] = 0x510e527f; c->h[5] = 0x9b05688c;
    c->h[6] = 0x1f83d9ab; c->h[7] = 0x5be0cd19;
    c->bits = 0; c->block_len = 0;
    return c;
}

static inline void sha256_update(Sha256Ctx* c, const void* data, size_t n) {
    const unsigned char* p = (const unsigned char*)data;
    c->bits += (uint64_t)n * 8;
    while (n) {
        size_t take = 64 - c->block_len;
        if (take > n) take = n;
        memcpy(c->block + c->block_len, p, take);
        c->block_len += (unsigned)take;
        p += take; n -= take;
        if (c->block_len == 64) {
            sha256_compress(c, c->block);
            c->block_len = 0;
        }
    }
}

static inline void sha256_final(Sha256Ctx* c, unsigned char out[32]) {
    unsigned char pad = 0x80;
    uint64_t bits = c->bits;
    sha256_update(c, &pad, 1);
    unsigned char z = 0;
    while (c->block_len != 56) sha256_update(c, &z, 1);
    unsigned char lenb[8];
    for (int i = 0; i < 8; ++i)
        lenb[i] = (unsigned char)(bits >> (56 - i * 8));
    // bits already advanced by the padding — compress the length block via
    // the raw block path (block_len == 56 now, 8 more bytes fill it).
    memcpy(c->block + 56, lenb, 8);
    sha256_compress(c, c->block);
    c->block_len = 0;
    for (int i = 0; i < 8; ++i) {
        out[i * 4] = (unsigned char)(c->h[i] >> 24);
        out[i * 4 + 1] = (unsigned char)(c->h[i] >> 16);
        out[i * 4 + 2] = (unsigned char)(c->h[i] >> 8);
        out[i * 4 + 3] = (unsigned char)(c->h[i]);
    }
}

}  // namespace winshim_evp

// ---- EVP-compat surface (the engine's exact call set) ----------------------
typedef winshim_evp::Sha256Ctx EVP_MD_CTX;
typedef winshim_evp::Sha256Ctx EVP_MD;

#define EVP_MAX_MD_SIZE 64

static inline EVP_MD_CTX* EVP_MD_CTX_new(void) {
    return winshim_evp::sha256_new();
}
static inline void EVP_MD_CTX_free(EVP_MD_CTX* c) { free(c); }
static inline const EVP_MD* EVP_sha256(void) { return NULL; }
static inline int EVP_DigestInit_ex(EVP_MD_CTX* c, const EVP_MD*, void*) {
    if (!c) return 0;
    winshim_evp::Sha256Ctx fresh;
    fresh.h[0] = 0x6a09e667; fresh.h[1] = 0xbb67ae85;
    fresh.h[2] = 0x3c6ef372; fresh.h[3] = 0xa54ff53a;
    fresh.h[4] = 0x510e527f; fresh.h[5] = 0x9b05688c;
    fresh.h[6] = 0x1f83d9ab; fresh.h[7] = 0x5be0cd19;
    fresh.bits = 0; fresh.block_len = 0;
    *c = fresh;
    return 1;
}
static inline int EVP_DigestUpdate(EVP_MD_CTX* c, const void* d, size_t n) {
    if (!c) return 0;
    winshim_evp::sha256_update(c, d, n);
    return 1;
}
static inline int EVP_DigestFinal_ex(EVP_MD_CTX* c, unsigned char* md,
                                     unsigned int* len) {
    if (!c || !md) return 0;
    winshim_evp::sha256_final(c, md);
    if (len) *len = 32;
    return 1;
}

#endif  // MINIANDROID_WIN_SHIM_OPENSSL_EVP_H
