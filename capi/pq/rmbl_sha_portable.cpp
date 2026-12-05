/* SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * SHA-2, HMAC and MGF1 for the post-quantum cores, taken from
 * rmoriebricklayer's src/rmbl_core.cpp, src/rmbl_digest.cpp and
 * src/rmbl_mgf1.cpp by capi/pq/extract-sha.py.
 *
 * Those files include R.h and wrap every function in an SEXP entry point, none
 * of which the Python build uses; the functions themselves touch no R object.
 *
 * Do not edit. Regenerate with the script.
 */

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "rmbl_ct.h"

/* shax dispatches on output length and is written above the definitions it
 * calls, so the two it reaches are declared here. */
extern "C" {
void rmbl_sha256_raw(const unsigned char *data, size_t len, unsigned char out[32]);
void rmbl_sha512_raw(const unsigned char *data, size_t len, unsigned char out[64]);
void rmbl_sha512_midstate(const unsigned char block[128], uint64_t state_out[8]);
void rmbl_sha512_finish(const uint64_t state_in[8], size_t prefix_blocks,
                        const unsigned char *tail, size_t taillen,
                        unsigned char out[64]);
}

namespace {


struct sha256_ctx {
    uint8_t  data[64];
    uint32_t datalen;
    uint64_t bitlen;
    uint32_t state[8];
};

#define ROTR(a,b) (((a) >> (b)) | ((a) << (32 - (b))))
#define CHs(x,y,z)  (((x) & (y)) ^ (~(x) & (z)))
#define MAJs(x,y,z) (((x) & (y)) ^ ((x) & (z)) ^ ((y) & (z)))
#define EP0(x)  (ROTR(x,2)  ^ ROTR(x,13) ^ ROTR(x,22))
#define EP1(x)  (ROTR(x,6)  ^ ROTR(x,11) ^ ROTR(x,25))
#define SIG0(x) (ROTR(x,7)  ^ ROTR(x,18) ^ ((x) >> 3))
#define SIG1(x) (ROTR(x,17) ^ ROTR(x,19) ^ ((x) >> 10))

const uint32_t kSha[64] = {
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
    0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
};

void sha256_transform(sha256_ctx *ctx, const uint8_t data[64]) {
    uint32_t a,b,c,d,e,f,g,h,t1,t2,m[64];
    int i, j;
    for (i = 0, j = 0; i < 16; i++, j += 4)
        m[i] = ((uint32_t)data[j] << 24) | ((uint32_t)data[j+1] << 16) |
               ((uint32_t)data[j+2] << 8) | ((uint32_t)data[j+3]);
    for (; i < 64; i++)
        m[i] = SIG1(m[i-2]) + m[i-7] + SIG0(m[i-15]) + m[i-16];

    a = ctx->state[0]; b = ctx->state[1]; c = ctx->state[2]; d = ctx->state[3];
    e = ctx->state[4]; f = ctx->state[5]; g = ctx->state[6]; h = ctx->state[7];

    for (i = 0; i < 64; i++) {
        t1 = h + EP1(e) + CHs(e,f,g) + kSha[i] + m[i];
        t2 = EP0(a) + MAJs(a,b,c);
        h = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
    }

    ctx->state[0] += a; ctx->state[1] += b; ctx->state[2] += c; ctx->state[3] += d;
    ctx->state[4] += e; ctx->state[5] += f; ctx->state[6] += g; ctx->state[7] += h;
    /* the message schedule is the block expanded: for HMAC it is k0 ^ ipad, a key in all but
     * name, and it stayed on the dead stack (review of 1.0.0, M8). Word stores: 64 per block */
    volatile uint32_t *vm = m;
    for (i = 0; i < 64; i++) vm[i] = 0;
}

void sha256_init(sha256_ctx *ctx) {
    ctx->datalen = 0; ctx->bitlen = 0;
    ctx->state[0] = 0x6a09e667; ctx->state[1] = 0xbb67ae85;
    ctx->state[2] = 0x3c6ef372; ctx->state[3] = 0xa54ff53a;
    ctx->state[4] = 0x510e527f; ctx->state[5] = 0x9b05688c;
    ctx->state[6] = 0x1f83d9ab; ctx->state[7] = 0x5be0cd19;
}

void sha256_update(sha256_ctx *ctx, const uint8_t *data, size_t len) {
    /* In bulk. The byte-at-a-time form this replaces cost a bounds test
     * and a branch per byte, which the post-quantum signature schemes
     * pay tens of millions of times per signature. */
    if (ctx->datalen > 0) {
        const size_t want = 64u - ctx->datalen;
        const size_t take = (len < want) ? len : want;
        std::memcpy(ctx->data + ctx->datalen, data, take);
        ctx->datalen += static_cast<uint32_t>(take);
        data += take;
        len -= take;
        if (ctx->datalen == 64) {
            sha256_transform(ctx, ctx->data);
            ctx->bitlen += 512;
            ctx->datalen = 0;
        }
    }
    while (len >= 64) {
        sha256_transform(ctx, data);
        ctx->bitlen += 512;
        data += 64;
        len -= 64;
    }
    if (len > 0) {
        std::memcpy(ctx->data, data, len);
        ctx->datalen = static_cast<uint32_t>(len);
    }
}

void sha256_final(sha256_ctx *ctx, uint8_t hash[32]) {
    uint32_t i = ctx->datalen;
    ctx->data[i++] = 0x80;
    if (ctx->datalen < 56) {
        while (i < 56) ctx->data[i++] = 0x00;
    } else {
        while (i < 64) ctx->data[i++] = 0x00;
        sha256_transform(ctx, ctx->data);
        std::memset(ctx->data, 0, 56);
    }
    ctx->bitlen += (uint64_t) ctx->datalen * 8;
    ctx->data[63] = (uint8_t)(ctx->bitlen);
    ctx->data[62] = (uint8_t)(ctx->bitlen >> 8);
    ctx->data[61] = (uint8_t)(ctx->bitlen >> 16);
    ctx->data[60] = (uint8_t)(ctx->bitlen >> 24);
    ctx->data[59] = (uint8_t)(ctx->bitlen >> 32);
    ctx->data[58] = (uint8_t)(ctx->bitlen >> 40);
    ctx->data[57] = (uint8_t)(ctx->bitlen >> 48);
    ctx->data[56] = (uint8_t)(ctx->bitlen >> 56);
    sha256_transform(ctx, ctx->data);

    for (i = 0; i < 8; i++) {
        hash[i*4]   = (uint8_t)(ctx->state[i] >> 24);
        hash[i*4+1] = (uint8_t)(ctx->state[i] >> 16);
        hash[i*4+2] = (uint8_t)(ctx->state[i] >> 8);
        hash[i*4+3] = (uint8_t)(ctx->state[i]);
    }
    /* the chaining value and the last block: done with, and secret when the input was */
    rmbl_ct::wipe(ctx, sizeof *ctx);
}



/* ---------------- SHA-512 (FIPS 180-4) ---------------- */

const uint64_t kSha512K[80] = {
    0x428a2f98d728ae22ULL, 0x7137449123ef65cdULL, 0xb5c0fbcfec4d3b2fULL,
    0xe9b5dba58189dbbcULL, 0x3956c25bf348b538ULL, 0x59f111f1b605d019ULL,
    0x923f82a4af194f9bULL, 0xab1c5ed5da6d8118ULL, 0xd807aa98a3030242ULL,
    0x12835b0145706fbeULL, 0x243185be4ee4b28cULL, 0x550c7dc3d5ffb4e2ULL,
    0x72be5d74f27b896fULL, 0x80deb1fe3b1696b1ULL, 0x9bdc06a725c71235ULL,
    0xc19bf174cf692694ULL, 0xe49b69c19ef14ad2ULL, 0xefbe4786384f25e3ULL,
    0x0fc19dc68b8cd5b5ULL, 0x240ca1cc77ac9c65ULL, 0x2de92c6f592b0275ULL,
    0x4a7484aa6ea6e483ULL, 0x5cb0a9dcbd41fbd4ULL, 0x76f988da831153b5ULL,
    0x983e5152ee66dfabULL, 0xa831c66d2db43210ULL, 0xb00327c898fb213fULL,
    0xbf597fc7beef0ee4ULL, 0xc6e00bf33da88fc2ULL, 0xd5a79147930aa725ULL,
    0x06ca6351e003826fULL, 0x142929670a0e6e70ULL, 0x27b70a8546d22ffcULL,
    0x2e1b21385c26c926ULL, 0x4d2c6dfc5ac42aedULL, 0x53380d139d95b3dfULL,
    0x650a73548baf63deULL, 0x766a0abb3c77b2a8ULL, 0x81c2c92e47edaee6ULL,
    0x92722c851482353bULL, 0xa2bfe8a14cf10364ULL, 0xa81a664bbc423001ULL,
    0xc24b8b70d0f89791ULL, 0xc76c51a30654be30ULL, 0xd192e819d6ef5218ULL,
    0xd69906245565a910ULL, 0xf40e35855771202aULL, 0x106aa07032bbd1b8ULL,
    0x19a4c116b8d2d0c8ULL, 0x1e376c085141ab53ULL, 0x2748774cdf8eeb99ULL,
    0x34b0bcb5e19b48a8ULL, 0x391c0cb3c5c95a63ULL, 0x4ed8aa4ae3418acbULL,
    0x5b9cca4f7763e373ULL, 0x682e6ff3d6b2b8a3ULL, 0x748f82ee5defb2fcULL,
    0x78a5636f43172f60ULL, 0x84c87814a1f0ab72ULL, 0x8cc702081a6439ecULL,
    0x90befffa23631e28ULL, 0xa4506cebde82bde9ULL, 0xbef9a3f7b2c67915ULL,
    0xc67178f2e372532bULL, 0xca273eceea26619cULL, 0xd186b8c721c0c207ULL,
    0xeada7dd6cde0eb1eULL, 0xf57d4f7fee6ed178ULL, 0x06f067aa72176fbaULL,
    0x0a637dc5a2c898a6ULL, 0x113f9804bef90daeULL, 0x1b710b35131c471bULL,
    0x28db77f523047d84ULL, 0x32caab7b40c72493ULL, 0x3c9ebe0a15c9bebcULL,
    0x431d67c49c100d4cULL, 0x4cc5d4becb3e42b6ULL, 0x597f299cfc657e2aULL,
    0x5fcb6fab3ad6faecULL, 0x6c44198c4a475817ULL
};

using rmbl_ct::rotr64;

struct sha512_ctx {
    uint8_t  buf[128];
    size_t   buflen;
    uint64_t bitlen_lo;
    uint64_t bitlen_hi;
    uint64_t h[8];
};

void sha512_compress(sha512_ctx *c, const uint8_t blk[128]) {
    /* the message schedule is the block itself, spread out: under HMAC it
     * is k0 ^ ipad, so it is wiped as the frame ends (review of 1.0.0, M8) */
    uint64_t w[80];
    rmbl_ct::Guard gw(w, sizeof w);
    for (int i = 0; i < 16; ++i) {
        w[i] = 0;
        for (int j = 0; j < 8; ++j) {
            w[i] = (w[i] << 8) | blk[i * 8 + j];
        }
    }
    for (int i = 16; i < 80; ++i) {
        const uint64_t s0 = rotr64(w[i - 15], 1) ^ rotr64(w[i - 15], 8) ^
                            (w[i - 15] >> 7);
        const uint64_t s1 = rotr64(w[i - 2], 19) ^ rotr64(w[i - 2], 61) ^
                            (w[i - 2] >> 6);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    uint64_t a = c->h[0], b = c->h[1], cc = c->h[2], d = c->h[3];
    uint64_t e = c->h[4], f = c->h[5], g = c->h[6], hh = c->h[7];
    for (int i = 0; i < 80; ++i) {
        const uint64_t S1 = rotr64(e, 14) ^ rotr64(e, 18) ^ rotr64(e, 41);
        const uint64_t ch = (e & f) ^ ((~e) & g);
        const uint64_t t1 = hh + S1 + ch + kSha512K[i] + w[i];
        const uint64_t S0 = rotr64(a, 28) ^ rotr64(a, 34) ^ rotr64(a, 39);
        const uint64_t mj = (a & b) ^ (a & cc) ^ (b & cc);
        const uint64_t t2 = S0 + mj;
        hh = g; g = f; f = e; e = d + t1;
        d = cc; cc = b; b = a; a = t1 + t2;
    }
    c->h[0] += a; c->h[1] += b; c->h[2] += cc; c->h[3] += d;
    c->h[4] += e; c->h[5] += f; c->h[6] += g; c->h[7] += hh;
}

void sha512_init(sha512_ctx *c) {
    c->buflen = 0;
    c->bitlen_lo = 0;
    c->bitlen_hi = 0;
    c->h[0] = 0x6a09e667f3bcc908ULL; c->h[1] = 0xbb67ae8584caa73bULL;
    c->h[2] = 0x3c6ef372fe94f82bULL; c->h[3] = 0xa54ff53a5f1d36f1ULL;
    c->h[4] = 0x510e527fade682d1ULL; c->h[5] = 0x9b05688c2b3e6c1fULL;
    c->h[6] = 0x1f83d9abfb41bd6bULL; c->h[7] = 0x5be0cd19137e2179ULL;
}

void sha512_update(sha512_ctx *c, const uint8_t *data, size_t len) {
    /* In bulk, for the same reason as SHA-256: a branch per byte is
     * what the hash-based signature schemes cannot afford. */
    const auto bump = [c]() {
        const uint64_t before = c->bitlen_lo;
        c->bitlen_lo += 1024;
        if (c->bitlen_lo < before) ++c->bitlen_hi;
    };
    if (c->buflen > 0) {
        const size_t want = 128u - c->buflen;
        const size_t take = (len < want) ? len : want;
        std::memcpy(c->buf + c->buflen, data, take);
        c->buflen += take;
        data += take;
        len -= take;
        if (c->buflen == 128) {
            sha512_compress(c, c->buf);
            bump();
            c->buflen = 0;
        }
    }
    while (len >= 128) {
        sha512_compress(c, data);
        bump();
        data += 128;
        len -= 128;
    }
    if (len > 0) {
        std::memcpy(c->buf, data, len);
        c->buflen = len;
    }
}

void sha512_final(sha512_ctx *c, uint8_t out[64]) {
    const uint64_t before = c->bitlen_lo;
    c->bitlen_lo += static_cast<uint64_t>(c->buflen) * 8ULL;
    if (c->bitlen_lo < before) ++c->bitlen_hi;

    size_t i = c->buflen;
    c->buf[i++] = 0x80;
    if (i > 112) {
        while (i < 128) c->buf[i++] = 0x00;
        sha512_compress(c, c->buf);
        i = 0;
    }
    while (i < 112) c->buf[i++] = 0x00;
    for (int j = 7; j >= 0; --j) {
        c->buf[i++] = static_cast<uint8_t>((c->bitlen_hi >> (j * 8)) & 0xff);
    }
    for (int j = 7; j >= 0; --j) {
        c->buf[i++] = static_cast<uint8_t>((c->bitlen_lo >> (j * 8)) & 0xff);
    }
    sha512_compress(c, c->buf);
    for (int k = 0; k < 8; ++k) {
        for (int j = 0; j < 8; ++j) {
            out[k * 8 + j] =
                static_cast<uint8_t>((c->h[k] >> (56 - j * 8)) & 0xff);
        }
    }
}

/* ---------------- CRC-32 (reflected 0xEDB88320) ---------------- */

uint32_t crc32_table[256];
bool crc32_ready = false;

void crc32_init_table(void) {
    for (uint32_t i = 0; i < 256; ++i) {
        uint32_t c = i;
        for (int k = 0; k < 8; ++k) {
            c = (c & 1u) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
        }
        crc32_table[i] = c;
    }
    crc32_ready = true;
}


}  // namespace

extern "C" {

void rmbl_sha256_midstate(const unsigned char block[64],
                          uint32_t state_out[8]) {
    sha256_ctx ctx;
    sha256_init(&ctx);
    sha256_transform(&ctx, block);
    std::memcpy(state_out, ctx.state, sizeof ctx.state);
    rmbl_ct::wipe(&ctx, sizeof ctx);
}

void rmbl_sha256_finish(const uint32_t state_in[8], size_t prefix_blocks,
                        const unsigned char *tail, size_t taillen,
                        unsigned char out[32]) {
    sha256_ctx ctx;
    sha256_init(&ctx);
    std::memcpy(ctx.state, state_in, sizeof ctx.state);
    ctx.bitlen = static_cast<uint64_t>(prefix_blocks) * 512u;
    ctx.datalen = 0;
    sha256_update(&ctx, tail, taillen);
    sha256_final(&ctx, (uint8_t *) out);
}

void rmbl_sha256_raw(const unsigned char *data, size_t len,
                     unsigned char out[32]) {
    sha256_ctx ctx;
    sha256_init(&ctx);
    sha256_update(&ctx, data, len);
    sha256_final(&ctx, (uint8_t *) out);
}

void rmbl_sha512_raw(const unsigned char *data, size_t len,
                     unsigned char out[64]) {
    sha512_ctx c;
    rmbl_ct::Guard gc(&c, sizeof c);
    sha512_init(&c);
    sha512_update(&c, data, len);
    sha512_final(&c, out);
}

void rmbl_sha512_midstate(const unsigned char block[128],
                          uint64_t state_out[8]) {
    sha512_ctx c;
    rmbl_ct::Guard gc(&c, sizeof c);
    sha512_init(&c);
    sha512_compress(&c, block);
    std::memcpy(state_out, c.h, sizeof c.h);
}

void rmbl_sha512_finish(const uint64_t state_in[8], size_t prefix_blocks,
                        const unsigned char *tail, size_t taillen,
                        unsigned char out[64]) {
    sha512_ctx c;
    rmbl_ct::Guard gc(&c, sizeof c);
    sha512_init(&c);
    std::memcpy(c.h, state_in, sizeof c.h);
    c.bitlen_lo = static_cast<uint64_t>(prefix_blocks) * 1024u;
    c.bitlen_hi = 0;
    c.buflen = 0;
    sha512_update(&c, tail, taillen);
    sha512_final(&c, out);
}

inline void shax(int outlen, const unsigned char *data, size_t len,
                 unsigned char *out) {
    if (outlen == 64) {
        rmbl_sha512_raw(data, len, out);
    } else {
        rmbl_sha256_raw(data, len, out);
    }
}

void rmbl_hmac_shax(int outlen, const unsigned char *key, size_t keylen,
                    const unsigned char *msg, size_t msglen,
                    unsigned char *out) {
    const size_t block = (outlen == 64) ? 128u : 64u;
    std::vector<unsigned char> k(block, 0);
    rmbl_ct::Guard gk(k.data(), k.size());
    if (keylen > block) {
        shax(outlen, key, keylen, k.data());
    } else if (keylen > 0) {
        std::memcpy(k.data(), key, keylen);
    }
    /* sized for the message before k ^ ipad is written: insert() into a
     * block-sized vector reallocated it and freed the first copy of the
     * padded key unwiped (review of 1.0.0, M8); the same for k ^ opad */
    std::vector<unsigned char> inner;
    inner.reserve(block + msglen);
    inner.resize(block);
    rmbl_ct::Guard gi(inner.data(), block);
    for (size_t i = 0; i < block; ++i) {
        inner[i] = static_cast<unsigned char>(k[i] ^ 0x36);
    }
    inner.insert(inner.end(), msg, msg + msglen);
    unsigned char ih[64];
    rmbl_ct::Guard gih(ih, sizeof ih);
    shax(outlen, inner.data(), inner.size(), ih);
    std::vector<unsigned char> outer;
    outer.reserve(block + 64);
    outer.resize(block);
    rmbl_ct::Guard go(outer.data(), block + static_cast<size_t>(outlen));
    for (size_t i = 0; i < block; ++i) {
        outer[i] = static_cast<unsigned char>(k[i] ^ 0x5c);
    }
    outer.insert(outer.end(), ih, ih + outlen);
    shax(outlen, outer.data(), outer.size(), out);
}

void rmbl_mgf1_shax(int hashlen, unsigned char *out, size_t outlen,
                    const unsigned char *seed, size_t seedlen) {
    const size_t hlen = (hashlen == 64) ? 64u : 32u;
    std::vector<unsigned char> buf(seed, seed + seedlen);
    buf.resize(seedlen + 4u);
    unsigned char h[64];
    size_t done = 0;
    for (uint32_t ctr = 0; done < outlen; ++ctr) {
        for (size_t i = 0; i < 4u; ++i) {
            buf[seedlen + i] =
                static_cast<unsigned char>(ctr >> (8u * (3u - i)));
        }
        shax(hashlen, buf.data(), buf.size(), h);
        const size_t take = (outlen - done) < hlen ? (outlen - done) : hlen;
        std::memcpy(out + done, h, take);
        done += take;
    }
}

}  /* extern "C" */
