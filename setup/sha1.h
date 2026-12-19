/* sha1.h - SHA-1, after Steve Reid's public-domain implementation. */
#pragma once
#include <stdint.h>
#include <string.h>
typedef struct { uint32_t s[5]; uint64_t n; unsigned char b[64]; } SHA1_CTX;
#define SHA1_ROL(v, b) (((v) << (b)) | ((v) >> (32 - (b))))
static void sha1_block(uint32_t s[5], const unsigned char *p)
{
    uint32_t w[80], a = s[0], b = s[1], c = s[2], d = s[3], e = s[4];
    for (int i = 0; i < 16; i++) w[i] = (uint32_t)p[i * 4] << 24 | (uint32_t)p[i * 4 + 1] << 16 | (uint32_t)p[i * 4 + 2] << 8 | p[i * 4 + 3];
    for (int i = 16; i < 80; i++) w[i] = SHA1_ROL(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
    for (int i = 0; i < 80; i++) {
        uint32_t f, k;
        if (i < 20) { f = (b & c) | (~b & d); k = 0x5A827999; }
        else if (i < 40) { f = b ^ c ^ d; k = 0x6ED9EBA1; }
        else if (i < 60) { f = (b & c) | (b & d) | (c & d); k = 0x8F1BBCDC; }
        else { f = b ^ c ^ d; k = 0xCA62C1D6; }
        uint32_t t = SHA1_ROL(a, 5) + f + e + k + w[i];
        e = d; d = c; c = SHA1_ROL(b, 30); b = a; a = t;
    }
    s[0] += a; s[1] += b; s[2] += c; s[3] += d; s[4] += e;
}
static void sha1_init(SHA1_CTX *c)
{
    c->s[0] = 0x67452301; c->s[1] = 0xEFCDAB89; c->s[2] = 0x98BADCFE; c->s[3] = 0x10325476; c->s[4] = 0xC3D2E1F0; c->n = 0;
}
static void sha1_update(SHA1_CTX *c, const unsigned char *p, size_t len)
{
    size_t have = (size_t)(c->n & 63); c->n += len;
    if (have) { size_t take = 64 - have < len ? 64 - have : len; memcpy(c->b + have, p, take); p += take; len -= take; have += take; if (have == 64) sha1_block(c->s, c->b); else return; }
    while (len >= 64) { sha1_block(c->s, p); p += 64; len -= 64; }
    memcpy(c->b, p, len);
}
static void sha1_final(SHA1_CTX *c, unsigned char out[20])
{
    uint64_t bits = c->n * 8; unsigned char pad = 0x80, z = 0, len[8];
    for (int i = 0; i < 8; i++) len[i] = (unsigned char)(bits >> (56 - 8 * i));
    sha1_update(c, &pad, 1);
    while ((c->n & 63) != 56) sha1_update(c, &z, 1);
    sha1_update(c, len, 8);
    for (int i = 0; i < 20; i++) out[i] = (unsigned char)(c->s[i / 4] >> (24 - 8 * (i % 4)));
}
