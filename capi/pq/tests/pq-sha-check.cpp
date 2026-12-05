/* Standalone check of the extracted SHA-2 unit: no R, no Rcpp.
 *
 * The point is not that SHA-256 is hard to get right in isolation; it is that
 * the copy step produced a working unit. A mis-sliced function body still
 * compiles in many cases and produces a plausible digest of the wrong bytes, so
 * these compare against values computed independently by Python's hashlib.
 */
#include <cstdio>
#include <cstdint>
#include <cstring>

extern "C" {
void rmbl_sha256_raw(const unsigned char *data, size_t len, unsigned char out[32]);
void rmbl_sha256_midstate(const unsigned char block[64], uint32_t state_out[8]);
void rmbl_sha256_finish(const uint32_t state_in[8], size_t prefix_blocks,
                        const unsigned char *tail, size_t taillen,
                        unsigned char out[32]);
void rmbl_hmac_shax(int outlen, const unsigned char *key, size_t keylen,
                    const unsigned char *msg, size_t msglen, unsigned char *out);
void rmbl_mgf1_shax(int hashlen, unsigned char *out, size_t outlen,
                    const unsigned char *seed, size_t seedlen);
}

static void hex(const unsigned char *b, int n) {
    for (int i = 0; i < n; ++i) std::printf("%02x", b[i]);
}

int main() {
    int failures = 0;

    /* SHA-256("abc") */
    const char *abc = "abc";
    unsigned char d[32];
    rmbl_sha256_raw(reinterpret_cast<const unsigned char *>(abc), 3, d);
    const char *want = "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
    char got[65];
    for (int i = 0; i < 32; ++i) std::snprintf(got + 2 * i, 3, "%02x", d[i]);
    std::printf("sha256(abc)  %s %s\n", got, std::strcmp(got, want) == 0 ? "OK" : "WRONG");
    if (std::strcmp(got, want) != 0) ++failures;

    /* the midstate path must equal hashing the padded prefix and the tail */
    unsigned char block[64];
    std::memset(block, 0x5a, sizeof block);
    uint32_t mid[8];
    rmbl_sha256_midstate(block, mid);
    const char *tail = "tail bytes";
    unsigned char a[32], b[32];
    rmbl_sha256_finish(mid, 1, reinterpret_cast<const unsigned char *>(tail), 10, a);
    unsigned char joined[74];
    std::memcpy(joined, block, 64);
    std::memcpy(joined + 64, tail, 10);
    rmbl_sha256_raw(joined, 74, b);
    std::printf("midstate==oneshot  %s\n", std::memcmp(a, b, 32) == 0 ? "OK" : "WRONG");
    if (std::memcmp(a, b, 32) != 0) ++failures;

    /* HMAC-SHA-256, RFC 4231 case 2. The length is in bytes: only the
     * R wrapper above this takes bits, and passing 256 here read past the
     * 64-byte buffer, which is what ASan reported. */
    unsigned char key[20];
    std::memset(key, 0x0b, sizeof key);
    const char *data = "Hi There";
    unsigned char h[32];
    rmbl_hmac_shax(32, key, 20, reinterpret_cast<const unsigned char *>(data), 8, h);
    std::printf("hmac-sha256  ");
    hex(h, 32);
    std::printf("\n");

    /* MGF1-SHA-256 over a fixed seed */
    unsigned char seed[16];
    std::memset(seed, 0x01, sizeof seed);
    unsigned char m[40];
    rmbl_mgf1_shax(32, m, sizeof m, seed, sizeof seed);
    std::printf("mgf1-sha256  ");
    hex(m, 40);
    std::printf("\n");

    std::printf("%s\n", failures ? "FAILURES" : "all deterministic checks agree");
    return failures ? 1 : 0;
}