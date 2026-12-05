/* SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * The C face of the post-quantum cores, for the Python build.
 *
 * Everything here is a thin wrapper: the algorithms are bricklayer's, vendored
 * in this directory and proven against the R package in both directions. What
 * this file adds is a calling convention a ctypes binding can use --
 * fixed-size output buffers, caller-supplied randomness, and an int return
 * rather than an R condition.
 *
 * Return values follow the cores: MORIE_PQ_OK on success, MORIE_PQ_INVALID for
 * "the signature is not valid" (a normal answer, not a failure), and
 * MORIE_PQ_BADARG for input of the wrong size, which is a caller bug.
 */
#ifndef MORIE_PQ_API_H
#define MORIE_PQ_API_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MORIE_PQ_OK 0
#define MORIE_PQ_INVALID (-1)
#define MORIE_PQ_BADARG (-2)

/* SLH-DSA-SHA2-128s (FIPS 205). */
#define MORIE_SLH_SEED_BYTES 48   /* SK.seed || SK.prf || PK.seed */
#define MORIE_SLH_PK_BYTES 32
#define MORIE_SLH_SK_BYTES 64
#define MORIE_SLH_SIG_BYTES 7856
#define MORIE_SLH_RAND_BYTES 16

/* HQC-128. The seed is 32 bytes; the message and salt are what key
 * encapsulation takes, and are supplied by the caller so the operation can be
 * reproduced in a test. */
#define MORIE_HQC_SEED_BYTES 32
#define MORIE_HQC_SALT_BYTES 16
#define MORIE_HQC_SS_BYTES 32

int morie_slhdsa128s_keypair(unsigned char *pk, unsigned char *sk,
                             const unsigned char *seed);
int morie_slhdsa128s_sign(unsigned char *sig, const unsigned char *msg,
                          size_t msglen, const unsigned char *sk,
                          const unsigned char *opt_rand);
int morie_slhdsa128s_verify(const unsigned char *sig, const unsigned char *msg,
                            size_t msglen, const unsigned char *pk);

/* HQC key and ciphertext sizes depend on the parameter set, so they are asked
 * for rather than hard-coded in the caller. */
size_t morie_hqc128_ek_bytes(void);
size_t morie_hqc128_dk_bytes(void);
size_t morie_hqc128_ct_bytes(void);
size_t morie_hqc128_msg_bytes(void);

int morie_hqc128_keypair(unsigned char *ek, unsigned char *dk,
                         const unsigned char *seed);
int morie_hqc128_encaps(unsigned char *ct, unsigned char *ss,
                        const unsigned char *ek, const unsigned char *msg,
                        const unsigned char *salt);
int morie_hqc128_decaps(unsigned char *ss, const unsigned char *dk,
                        const unsigned char *ct);

#ifdef __cplusplus
}
#endif

#endif
