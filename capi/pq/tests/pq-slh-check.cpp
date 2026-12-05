/* SLH-DSA-SHA2-128s from the vendored bricklayer core, with no R anywhere.
 *
 * This is the proof that the code moved across intact: fixed parameters, one
 * keygen, one signature, a verify that must pass, and a verify of the same
 * signature over a different message that must fail. The sizes are asserted
 * because a wrong parameter set still signs and verifies happily against
 * itself, and the byte counts are the only thing that tells them apart.
 */
#include <cstdio>
#include <cstring>
#include <cstdint>

#include "rmbl_ct.h"
#include "rmbl_slhdsa_core.h"
/* ::rmbl::check_interrupt lives here; the body uses it inside its own
 * namespace, so it has to be defined at global scope first */
#include "rmbl_host.h"

#define SLH_NS slh128s
#define SLH_N 16
#define SLH_H 63
#define SLH_D 7
#define SLH_A 12
#define SLH_K 14
#define SLH_SHA2 1
#include "rmbl_slhdsa_body.h"

/* the seed is 3n = 48 bytes: SK.seed || SK.prf || PK.seed */
static void make_seed(unsigned char seed[48]) {
    for (int i = 0; i < 48; ++i) seed[i] = static_cast<unsigned char>(i + 1);
}

static void dump(const char *path, const unsigned char *b, size_t n) {
    FILE *f = std::fopen(path, "wb");
    if (!f) { std::printf("cannot write %s\n", path); return; }
    std::fwrite(b, 1, n, f);
    std::fclose(f);
}

int main(int argc, char **argv) {
    unsigned char seed[48];
    unsigned char pk[slh128s::kPkBytes];
    unsigned char sk[slh128s::kSkBytes];
    unsigned char sig[slh128s::kSigBytes];
    unsigned char opt_rand[16];
    std::memset(opt_rand, 0, sizeof opt_rand);

    make_seed(seed);
    std::printf("sizes  pk=%d sk=%d sig=%d\n", slh128s::kPkBytes,
                slh128s::kSkBytes, slh128s::kSigBytes);

    slh128s::seed_keypair(pk, sk, seed);
    std::printf("keygen ok, pk[0..3]=%02x%02x%02x%02x\n", pk[0], pk[1], pk[2], pk[3]);

    const unsigned char msg[] = "the same message in both packages";
    std::printf("signing...\n");
    std::fflush(stdout);
    slh128s::sign(sig, msg, sizeof msg - 1, nullptr, 0, opt_rand, sk,
                  nullptr, 0, false);
    std::printf("sig[0..3]=%02x%02x%02x%02x\n", sig[0], sig[1], sig[2], sig[3]);

    const int ok = slh128s::verify(sig, slh128s::kSigBytes, msg, sizeof msg - 1,
                                   nullptr, 0, pk, nullptr, 0, false);
    const unsigned char other[] = "the same message in both packages!";
    const int bad = slh128s::verify(sig, slh128s::kSigBytes, other, sizeof other - 1,
                                    nullptr, 0, pk, nullptr, 0, false);
    std::printf("verify(own)=%d (0 is valid)  verify(other)=%d (-1 is invalid)\n", ok, bad);

    unsigned char sig2[slh128s::kSigBytes];
    slh128s::sign(sig2, msg, sizeof msg - 1, nullptr, 0, opt_rand, sk,
                  nullptr, 0, false);
    std::printf("deterministic with fixed opt_rand: %s\n",
                std::memcmp(sig, sig2, slh128s::kSigBytes) == 0 ? "yes" : "no");

    /* the core answers as C does: 0 valid, -1 invalid, which is the opposite
     * of the TRUE/FALSE the R wrapper returns */
    /* the interoperability artefacts: bricklayer must accept this signature */
    if (argc > 1) {
        char a[512], b2[512], c[512];
        std::snprintf(a, sizeof a, "%s/pk.bin", argv[1]);
        std::snprintf(b2, sizeof b2, "%s/sig.bin", argv[1]);
        std::snprintf(c, sizeof c, "%s/msg.bin", argv[1]);
        dump(a, pk, slh128s::kPkBytes);
        dump(b2, sig, slh128s::kSigBytes);
        dump(c, msg, sizeof msg - 1);
        std::printf("wrote pk.bin, sig.bin, msg.bin to %s\n", argv[1]);
    }

    const int good = (ok == 0) && (bad == -1) &&
                     slh128s::kPkBytes == 32 && slh128s::kSkBytes == 64 &&
                     slh128s::kSigBytes == 7856;
    std::printf("%s\n", good ? "SLH-DSA-SHA2-128s works without R" : "FAILED");
    return good ? 0 : 1;
}