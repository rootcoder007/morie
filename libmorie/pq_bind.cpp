// SPDX-License-Identifier: AGPL-3.0-or-later
//
// The post-quantum bindings: SLH-DSA (FIPS 205) and HQC, exposed as
// morie._core.pq.
//
// The algorithms are bricklayer's C++ cores, vendored under capi/pq and proven
// against the R package in both directions -- a signature made here verifies
// there and one made there verifies here. This file is the Python face: it
// checks sizes before handing a pointer to C, and it raises rather than
// returning a silently wrong answer, which is the behaviour the malformed
// input tests hold it to.
//
// Every size is checked against the exact value the parameter set defines, not
// a minimum. A short key is not a smaller key, and a verifier that reads one
// anyway is the defect the December 2026 report described.

#include <nanobind/nanobind.h>

#include <cstring>
#include <string>

#include "morie_pq_api.h"

namespace nb = nanobind;
using namespace nb::literals;

namespace {

[[noreturn]] void wrong_size(const char *what, std::size_t got, std::size_t want) {
    throw nb::value_error((std::string(what) + " must be " + std::to_string(want) +
                           " bytes, got " + std::to_string(got)).c_str());
}

void need(const nb::bytes &b, std::size_t want, const char *what) {
    if (b.size() != want) wrong_size(what, b.size(), want);
}

const unsigned char *u8(const nb::bytes &b) {
    return reinterpret_cast<const unsigned char *>(b.c_str());
}

nb::bytes as_bytes(const unsigned char *p, std::size_t n) {
    return nb::bytes(reinterpret_cast<const char *>(p), n);
}

nb::tuple slhdsa128s_keygen(const nb::bytes &seed) {
    need(seed, MORIE_SLH_SEED_BYTES, "SLH-DSA seed");
    unsigned char pk[MORIE_SLH_PK_BYTES];
    unsigned char sk[MORIE_SLH_SK_BYTES];
    if (morie_slhdsa128s_keypair(pk, sk, u8(seed)) != MORIE_PQ_OK) {
        throw nb::value_error("SLH-DSA key generation failed");
    }
    return nb::make_tuple(as_bytes(pk, sizeof pk), as_bytes(sk, sizeof sk));
}

nb::bytes slhdsa128s_sign(const nb::bytes &sk, const nb::bytes &msg,
                          const nb::bytes &opt_rand) {
    need(sk, MORIE_SLH_SK_BYTES, "SLH-DSA secret key");
    need(opt_rand, MORIE_SLH_RAND_BYTES, "SLH-DSA randomness");
    unsigned char sig[MORIE_SLH_SIG_BYTES];
    const int rc = morie_slhdsa128s_sign(
        sig, reinterpret_cast<const unsigned char *>(msg.c_str()), msg.size(),
        u8(sk), u8(opt_rand));
    if (rc != MORIE_PQ_OK) throw nb::value_error("SLH-DSA signing failed");
    return as_bytes(sig, sizeof sig);
}

bool slhdsa128s_verify(const nb::bytes &pk, const nb::bytes &msg,
                       const nb::bytes &sig) {
    // A wrong-sized key or signature is "not verified", not an exception: a
    // verifier shown a malformed input answers false, and raising here would
    // let a caller treat "unparseable" as "retry".
    if (pk.size() != MORIE_SLH_PK_BYTES) return false;
    if (sig.size() != MORIE_SLH_SIG_BYTES) return false;
    const int rc = morie_slhdsa128s_verify(
        u8(sig), reinterpret_cast<const unsigned char *>(msg.c_str()),
        msg.size(), u8(pk));
    return rc == MORIE_PQ_OK;
}

nb::tuple hqc128_keygen(const nb::bytes &seed) {
    need(seed, MORIE_HQC_SEED_BYTES, "HQC seed");
    // a std::string is the buffer that gets written to: nb::bytes is immutable
    // and writing through its c_str() would be undefined behaviour
    std::string ek(morie_hqc128_ek_bytes(), '\0');
    std::string dk(morie_hqc128_dk_bytes(), '\0');
    if (morie_hqc128_keypair(reinterpret_cast<unsigned char *>(ek.data()),
                             reinterpret_cast<unsigned char *>(dk.data()),
                             u8(seed)) != MORIE_PQ_OK) {
        throw nb::value_error("HQC key generation failed");
    }
    return nb::make_tuple(nb::bytes(ek.data(), ek.size()),
                          nb::bytes(dk.data(), dk.size()));
}

nb::tuple hqc128_encaps(const nb::bytes &ek,
                                              const nb::bytes &msg,
                                              const nb::bytes &salt) {
    need(ek, morie_hqc128_ek_bytes(), "HQC encapsulation key");
    need(msg, morie_hqc128_msg_bytes(), "HQC message");
    need(salt, MORIE_HQC_SALT_BYTES, "HQC salt");
    std::string ct(morie_hqc128_ct_bytes(), '\0');
    std::string ss(MORIE_HQC_SS_BYTES, '\0');
    const int rc = morie_hqc128_encaps(
        reinterpret_cast<unsigned char *>(ct.data()),
        reinterpret_cast<unsigned char *>(ss.data()),
        u8(ek), u8(msg), u8(salt));
    if (rc != MORIE_PQ_OK) {
        throw nb::value_error(
            "the HQC encapsulation key is malformed (bits set past the code length)");
    }
    return nb::make_tuple(nb::bytes(ct.data(), ct.size()),
                          nb::bytes(ss.data(), ss.size()));
}

nb::bytes hqc128_decaps(const nb::bytes &dk, const nb::bytes &ct) {
    need(dk, morie_hqc128_dk_bytes(), "HQC decapsulation key");
    need(ct, morie_hqc128_ct_bytes(), "HQC ciphertext");
    std::string ss(MORIE_HQC_SS_BYTES, '\0');
    const int rc = morie_hqc128_decaps(
        reinterpret_cast<unsigned char *>(ss.data()), u8(dk), u8(ct));
    if (rc != MORIE_PQ_OK) {
        throw nb::value_error(
            "the HQC decapsulation key is corrupt: its seeds do not derive from each other");
    }
    return nb::bytes(ss.data(), ss.size());
}

}  // namespace

void register_pq(nb::module_ &m) {
    nb::module_ pq = m.def_submodule(
        "pq", "Post-quantum signatures and key encapsulation (SLH-DSA, HQC).");

    pq.attr("SLH_SEED_BYTES") = static_cast<int>(MORIE_SLH_SEED_BYTES);
    pq.attr("SLH_PK_BYTES") = static_cast<int>(MORIE_SLH_PK_BYTES);
    pq.attr("SLH_SK_BYTES") = static_cast<int>(MORIE_SLH_SK_BYTES);
    pq.attr("SLH_SIG_BYTES") = static_cast<int>(MORIE_SLH_SIG_BYTES);
    pq.attr("SLH_RAND_BYTES") = static_cast<int>(MORIE_SLH_RAND_BYTES);
    pq.attr("HQC_SEED_BYTES") = static_cast<int>(MORIE_HQC_SEED_BYTES);
    pq.attr("HQC_SALT_BYTES") = static_cast<int>(MORIE_HQC_SALT_BYTES);
    pq.attr("HQC_SS_BYTES") = static_cast<int>(MORIE_HQC_SS_BYTES);
    pq.attr("HQC_EK_BYTES") = static_cast<int>(morie_hqc128_ek_bytes());
    pq.attr("HQC_DK_BYTES") = static_cast<int>(morie_hqc128_dk_bytes());
    pq.attr("HQC_CT_BYTES") = static_cast<int>(morie_hqc128_ct_bytes());
    pq.attr("HQC_MSG_BYTES") = static_cast<int>(morie_hqc128_msg_bytes());

    pq.def("slhdsa128s_keygen", &slhdsa128s_keygen, "seed"_a,
           "SLH-DSA-SHA2-128s key pair from a 48-byte seed.");
    pq.def("slhdsa128s_sign", &slhdsa128s_sign, "sk"_a, "msg"_a, "opt_rand"_a,
           "Sign with a 64-byte secret key; opt_rand makes it reproducible.");
    pq.def("slhdsa128s_verify", &slhdsa128s_verify, "pk"_a, "msg"_a, "sig"_a,
           "True if the signature is valid under this key.");
    pq.def("hqc128_keygen", &hqc128_keygen, "seed"_a,
           "HQC-128 key pair from a 32-byte seed.");
    pq.def("hqc128_encaps", &hqc128_encaps, "ek"_a, "msg"_a, "salt"_a,
           "Encapsulate: returns (ciphertext, shared secret).");
    pq.def("hqc128_decaps", &hqc128_decaps, "dk"_a, "ct"_a,
           "Recover the shared secret from a ciphertext.");
}