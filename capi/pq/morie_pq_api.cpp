/* SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * Implementation of the C face: one instantiation of the SLH-DSA body and the
 * HQC-128 parameter set, wrapped in the calling convention declared in
 * morie_pq_api.h.
 */
#include <cstring>

#include "morie_pq_api.h"

#include "rmbl_ct.h"
#include "rmbl_slhdsa_core.h"
#include "rmbl_host.h"

/* SHA2-128s, the parameter set FIPS 205 fixes at 32/64/7856 bytes. */
#define SLH_NS slh128s
#define SLH_N 16
#define SLH_H 63
#define SLH_D 7
#define SLH_A 12
#define SLH_K 14
#define SLH_SHA2 1
#include "rmbl_slhdsa_body.h"

#include "rmbl_hqc_core.h"

namespace {

using HqcParams = rmbl_hqc::HQC1;
using HqcScheme = rmbl_hqc::Scheme<HqcParams>;

/* A parameter set that does not match the header is a compile error rather
 * than a caller's mystery, since these numbers travel in the ctypes binding. */
static_assert(slh128s::kPkBytes == MORIE_SLH_PK_BYTES, "pk size");
static_assert(slh128s::kSkBytes == MORIE_SLH_SK_BYTES, "sk size");
static_assert(slh128s::kSigBytes == MORIE_SLH_SIG_BYTES, "sig size");
static_assert(HqcParams::SS == MORIE_HQC_SS_BYTES, "hqc shared secret size");

}  // namespace

extern "C" {

int morie_slhdsa128s_keypair(unsigned char *pk, unsigned char *sk,
                             const unsigned char *seed) {
    if (!pk || !sk || !seed) return MORIE_PQ_BADARG;
    slh128s::seed_keypair(pk, sk, seed);
    return MORIE_PQ_OK;
}

int morie_slhdsa128s_sign(unsigned char *sig, const unsigned char *msg,
                          size_t msglen, const unsigned char *sk,
                          const unsigned char *opt_rand) {
    if (!sig || !sk || !opt_rand) return MORIE_PQ_BADARG;
    /* an empty message is a message; only a null pointer is refused */
    if (!msg && msglen != 0) return MORIE_PQ_BADARG;
    slh128s::sign(sig, msg, msglen, nullptr, 0, opt_rand, sk, nullptr, 0, false);
    return MORIE_PQ_OK;
}

int morie_slhdsa128s_verify(const unsigned char *sig, const unsigned char *msg,
                            size_t msglen, const unsigned char *pk) {
    if (!sig || !pk) return MORIE_PQ_BADARG;
    if (!msg && msglen != 0) return MORIE_PQ_BADARG;
    const int r = slh128s::verify(sig, slh128s::kSigBytes, msg, msglen,
                                  nullptr, 0, pk, nullptr, 0, false);
    return r == 0 ? MORIE_PQ_OK : MORIE_PQ_INVALID;
}

size_t morie_hqc128_ek_bytes(void) { return static_cast<size_t>(HqcParams::EK); }
size_t morie_hqc128_dk_bytes(void) { return static_cast<size_t>(HqcParams::DK); }
size_t morie_hqc128_ct_bytes(void) { return static_cast<size_t>(HqcParams::CT); }
size_t morie_hqc128_msg_bytes(void) { return static_cast<size_t>(HqcParams::K); }

int morie_hqc128_keypair(unsigned char *ek, unsigned char *dk,
                         const unsigned char *seed) {
    if (!ek || !dk || !seed) return MORIE_PQ_BADARG;
    HqcScheme::keygen(ek, dk, seed);
    return MORIE_PQ_OK;
}

int morie_hqc128_encaps(unsigned char *ct, unsigned char *ss,
                        const unsigned char *ek, const unsigned char *msg,
                        const unsigned char *salt) {
    if (!ct || !ss || !ek || !msg || !salt) return MORIE_PQ_BADARG;
    /* a malformed key has bits set past the code length; the core refuses it
     * and the caller gets the same answer it gets from a bad argument */
    if (!HqcScheme::ek_ok(ek)) return MORIE_PQ_BADARG;
    HqcScheme::encaps(ct, ss, ek, msg, salt);
    return MORIE_PQ_OK;
}

int morie_hqc128_decaps(unsigned char *ss, const unsigned char *dk,
                        const unsigned char *ct) {
    if (!ss || !dk || !ct) return MORIE_PQ_BADARG;
    if (!HqcScheme::dk_ok(dk)) return MORIE_PQ_BADARG;
    HqcScheme::decaps(ss, dk, ct);
    return MORIE_PQ_OK;
}

}  // extern "C"
