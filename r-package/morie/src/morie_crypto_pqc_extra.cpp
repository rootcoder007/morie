// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Post-quantum families beyond lattices (module 22 extension, after
// the Red Hat PQC series): hash-based signatures (SLH-DSA, FIPS 205)
// and a code-based KEM (HQC, NIST's 2025 fourth-round selection). Same
// liboqs gating and calling conventions as the lattice primitives in
// morie_crypto_pqc.cpp (ML-KEM-768 / ML-DSA-65).
//
// Algorithm objects are constructed by name because liboqs renamed
// several of them. Only *spellings of the same scheme* are tried in
// order: a name that denotes a different construction is never
// substituted, because with equal key and signature sizes the
// substitution would be invisible at this API and would emit material
// that no conforming implementation accepts. The identifier that
// actually resolved is reported through .rmorie_*_algorithm_impl().

#include <Rcpp.h>
using Rcpp::RawVector;

#ifdef MORIE_HAVE_LIBOQS
#include <oqs/oqs.h>

namespace {

// An algorithm object together with the liboqs identifier that resolved
// it, so callers can see which construction a build selected instead of
// having to assume one.
struct ResolvedSig {
  OQS_SIG* sig;
  const char* name;
};

struct ResolvedKem {
  OQS_KEM* kem;
  const char* name;
};

// SLH-DSA-SHA2-128s under the two liboqs spellings that denote this
// algorithm: the FIPS 205 identifier used from 0.15 on, and the
// hyphenated spelling of 0.13-0.14. SPHINCS+ is deliberately absent. It
// is a different scheme (pre-FIPS-205 domain separation) with the same
// key and signature sizes, so falling back to it produces signatures
// that no SLH-DSA implementation verifies while nothing at this level
// reports the change. A liboqs without SLH-DSA gets an explicit error.
ResolvedSig new_slhdsa128s() {
  static const char* names[] = {
    "SLH_DSA_PURE_SHA2_128S",       // liboqs >= 0.15 (FIPS 205)
    "SLH-DSA-SHA2-128s"};           // liboqs 0.13 - 0.14
  for (const char* n : names) {
    if (OQS_SIG* s = OQS_SIG_new(n)) return ResolvedSig{s, n};
  }
  return ResolvedSig{nullptr, nullptr};
}

// HQC at level 1. Unlike the SLH-DSA pair above these names are not one
// algorithm under three spellings: HQC-1 is the 2025 revision, HQC-128
// the 2023 round-4 submission and HQC-RMRS-128 an earlier draft, and
// their key and ciphertext sizes differ. Resolution stays tolerant so
// that builds against older liboqs keep working, but the revision that
// resolved is returned (and warned about on the R side), so a caller is
// never left guessing which one a key belongs to.
ResolvedKem new_hqc128() {
  static const char* names[] = {
    "HQC-1",           // liboqs >= 0.15 (2025 revision)
    "HQC-128",         // liboqs 0.9 - 0.14 (2023 round 4)
    "HQC-RMRS-128"};   // earlier draft
  for (const char* n : names) {
    if (OQS_KEM* k = OQS_KEM_new(n)) return ResolvedKem{k, n};
  }
  return ResolvedKem{nullptr, nullptr};
}

// A zero-length R vector has no storage to point at, so the data
// pointer is NULL for an empty message; liboqs accepts NULL with a zero
// length. Everything else is length-checked against the algorithm
// before any pointer is taken (liboqs reads a fixed span from a public
// key or signature and is given no length to check).
inline const unsigned char* bytes_or_null(const RawVector& v) {
  return v.size() ? &v[0] : nullptr;
}

}  // namespace
#endif

#ifdef MORIE_OQS_UNLOADABLE
#define MORIE_NO_OQS_STOP                                              \
  Rcpp::stop("HQC needs liboqs. This build found liboqs, but a program " \
             "linked against it would not run, so it was left out: its " \
             "directory is not on the loader path, or two copies (e.g. " \
             "/usr/local and /usr) disagree. Remove one or fix the "    \
             "loader path, then reinstall.");                          \
  return R_NilValue;
#else
#define MORIE_NO_OQS_STOP                                              \
  Rcpp::stop("HQC needs liboqs, which this build of rmorie did not "  \
             "find (configure says why); install liboqs-devel / "      \
             "liboqs-dev / brew install liboqs and reinstall.");       \
  return R_NilValue;
#endif

// ---------------------------------------------------------------------
// SLH-DSA-SHA2-128s (hash-based signatures, FIPS 205)
// ---------------------------------------------------------------------

// [[Rcpp::export(name = ".morie_slhdsa128s_keygen_impl")]]
SEXP morie_crypto_slhdsa128s_keygen() {
#ifdef MORIE_HAVE_LIBOQS
  ResolvedSig r = new_slhdsa128s();
  if (r.sig == nullptr)
    Rcpp::stop("this liboqs build does not include SLH-DSA-SHA2-128s "
               "(SPHINCS+ is a different scheme and is not substituted "
               "for it); install a liboqs >= 0.13 or use the native "
               "implementation in rmoriebricklayer");
  RawVector pk(r.sig->length_public_key);
  RawVector sk(r.sig->length_secret_key);
  if (OQS_SIG_keypair(r.sig, &pk[0], &sk[0]) != OQS_SUCCESS) {
    OQS_SIG_free(r.sig);
    Rcpp::stop("OQS_SIG_keypair(SLH-DSA-128s) failed");
  }
  OQS_SIG_free(r.sig);
  return Rcpp::List::create(Rcpp::Named("pk") = pk,
                            Rcpp::Named("sk") = sk);
#else
  MORIE_NO_OQS_STOP
#endif
}

// [[Rcpp::export(name = ".morie_slhdsa128s_sign_impl")]]
SEXP morie_crypto_slhdsa128s_sign(SEXP sk_sxp, SEXP message_sxp) {
#ifdef MORIE_HAVE_LIBOQS
  RawVector sk(sk_sxp), msg(message_sxp);
  ResolvedSig r = new_slhdsa128s();
  if (r.sig == nullptr)
    Rcpp::stop("this liboqs build does not include SLH-DSA-SHA2-128s "
               "(SPHINCS+ is a different scheme and is not substituted "
               "for it); install a liboqs >= 0.13 or use the native "
               "implementation in rmoriebricklayer");
  // Read the size the message needs before the algorithm object is
  // released: after OQS_SIG_free() the struct is gone, so an error that
  // formats a length must use this copy (a use-after-free here is a
  // crash in R's error path, not a controlled rejection).
  const std::size_t sk_need = r.sig->length_secret_key;
  if ((std::size_t)sk.size() != sk_need) {
    OQS_SIG_free(r.sig);
    Rcpp::stop("secret key must be %d bytes (got %d)",
               (int)sk_need, (int)sk.size());
  }
  RawVector out(r.sig->length_signature);
  std::size_t sig_len = 0;
  if (OQS_SIG_sign(r.sig, &out[0], &sig_len, bytes_or_null(msg),
                   (std::size_t)msg.size(), &sk[0]) != OQS_SUCCESS) {
    OQS_SIG_free(r.sig);
    Rcpp::stop("OQS_SIG_sign(SLH-DSA-128s) failed");
  }
  OQS_SIG_free(r.sig);
  if (sig_len < (std::size_t)out.size()) {
    RawVector trimmed(sig_len);
    std::copy(out.begin(), out.begin() + sig_len, trimmed.begin());
    return trimmed;
  }
  return out;
#else
  MORIE_NO_OQS_STOP
#endif
}

// [[Rcpp::export(name = ".morie_slhdsa128s_verify_impl")]]
SEXP morie_crypto_slhdsa128s_verify(SEXP pk_sxp, SEXP message_sxp,
                                    SEXP signature_sxp) {
#ifdef MORIE_HAVE_LIBOQS
  RawVector pk(pk_sxp), msg(message_sxp), sg(signature_sxp);
  ResolvedSig r = new_slhdsa128s();
  if (r.sig == nullptr)
    Rcpp::stop("this liboqs build does not include SLH-DSA-SHA2-128s "
               "(SPHINCS+ is a different scheme and is not substituted "
               "for it); install a liboqs >= 0.13 or use the native "
               "implementation in rmoriebricklayer");
  // OQS_SIG_verify() takes no length for the public key and reads the
  // algorithm's fixed span from it, so a short or empty vector would be
  // an out-of-bounds read. Reject every other size before a pointer is
  // taken. As in rmoriebricklayer, unparseable input is "does not
  // verify", not an error: a verifier that distinguishes the two tells
  // a caller which part of its input was malformed.
  const std::size_t need_pk = r.sig->length_public_key;
  const std::size_t need_sg = r.sig->length_signature;
  bool ok = (std::size_t)pk.size() == need_pk &&
            (std::size_t)sg.size() == need_sg;
  if (ok) {
    ok = OQS_SIG_verify(r.sig, bytes_or_null(msg), (std::size_t)msg.size(),
                        &sg[0], (std::size_t)sg.size(),
                        &pk[0]) == OQS_SUCCESS;
  }
  OQS_SIG_free(r.sig);
  return Rcpp::wrap(ok);
#else
  MORIE_NO_OQS_STOP
#endif
}

// ---------------------------------------------------------------------
// HQC-128 (code-based KEM, NIST round-4 selection 2025)
// ---------------------------------------------------------------------

// [[Rcpp::export(name = ".morie_hqc128_keygen_impl")]]
SEXP morie_crypto_hqc128_keygen() {
#ifdef MORIE_HAVE_LIBOQS
  ResolvedKem r = new_hqc128();
  if (r.kem == nullptr)
    Rcpp::stop("this liboqs build does not include HQC");
  RawVector pk(r.kem->length_public_key);
  RawVector sk(r.kem->length_secret_key);
  if (OQS_KEM_keypair(r.kem, &pk[0], &sk[0]) != OQS_SUCCESS) {
    OQS_KEM_free(r.kem);
    Rcpp::stop("OQS_KEM_keypair(HQC-128) failed");
  }
  OQS_KEM_free(r.kem);
  return Rcpp::List::create(Rcpp::Named("pk") = pk,
                            Rcpp::Named("sk") = sk);
#else
  MORIE_NO_OQS_STOP
#endif
}

// [[Rcpp::export(name = ".morie_hqc128_encaps_impl")]]
SEXP morie_crypto_hqc128_encaps(SEXP pk_sxp) {
#ifdef MORIE_HAVE_LIBOQS
  RawVector pk(pk_sxp);
  ResolvedKem r = new_hqc128();
  if (r.kem == nullptr)
    Rcpp::stop("this liboqs build does not include HQC");
  // As in the signing path: copy the sizes out before releasing the
  // object, so the error is built from a live value.
  const std::size_t pk_need = r.kem->length_public_key;
  if ((std::size_t)pk.size() != pk_need) {
    OQS_KEM_free(r.kem);
    Rcpp::stop("public key must be %d bytes (got %d)",
               (int)pk_need, (int)pk.size());
  }
  RawVector ct(r.kem->length_ciphertext);
  RawVector ss(r.kem->length_shared_secret);
  if (OQS_KEM_encaps(r.kem, &ct[0], &ss[0], &pk[0]) != OQS_SUCCESS) {
    OQS_KEM_free(r.kem);
    Rcpp::stop("OQS_KEM_encaps(HQC-128) failed");
  }
  OQS_KEM_free(r.kem);
  return Rcpp::List::create(Rcpp::Named("ct") = ct,
                            Rcpp::Named("shared_secret") = ss);
#else
  MORIE_NO_OQS_STOP
#endif
}

// [[Rcpp::export(name = ".morie_hqc128_decaps_impl")]]
SEXP morie_crypto_hqc128_decaps(SEXP sk_sxp, SEXP ct_sxp) {
#ifdef MORIE_HAVE_LIBOQS
  RawVector sk(sk_sxp), ct(ct_sxp);
  ResolvedKem r = new_hqc128();
  if (r.kem == nullptr)
    Rcpp::stop("this liboqs build does not include HQC");
  const std::size_t sk_need = r.kem->length_secret_key;
  const std::size_t ct_need = r.kem->length_ciphertext;
  if ((std::size_t)sk.size() != sk_need ||
      (std::size_t)ct.size() != ct_need) {
    OQS_KEM_free(r.kem);
    Rcpp::stop("size mismatch: sk=%d (need %d), ct=%d (need %d)",
               (int)sk.size(), (int)sk_need,
               (int)ct.size(), (int)ct_need);
  }
  RawVector ss(r.kem->length_shared_secret);
  if (OQS_KEM_decaps(r.kem, &ss[0], &ct[0], &sk[0]) != OQS_SUCCESS) {
    OQS_KEM_free(r.kem);
    Rcpp::stop("OQS_KEM_decaps(HQC-128) failed");
  }
  OQS_KEM_free(r.kem);
  return ss;
#else
  MORIE_NO_OQS_STOP
#endif
}

// ---------------------------------------------------------------------
// Which construction a build selected (NA when liboqs is absent)
// ---------------------------------------------------------------------

// [[Rcpp::export(name = ".morie_slhdsa128s_algorithm_impl")]]
SEXP morie_crypto_slhdsa128s_algorithm() {
#ifdef MORIE_HAVE_LIBOQS
  ResolvedSig r = new_slhdsa128s();
  if (r.sig == nullptr) return Rf_ScalarString(NA_STRING);
  std::string n(r.name);
  OQS_SIG_free(r.sig);
  return Rcpp::wrap(n);
#else
  return Rf_ScalarString(NA_STRING);
#endif
}

// [[Rcpp::export(name = ".morie_hqc128_algorithm_impl")]]
SEXP morie_crypto_hqc128_algorithm() {
#ifdef MORIE_HAVE_LIBOQS
  ResolvedKem r = new_hqc128();
  if (r.kem == nullptr) return Rf_ScalarString(NA_STRING);
  std::string n(r.name);
  OQS_KEM_free(r.kem);
  return Rcpp::wrap(n);
#else
  return Rf_ScalarString(NA_STRING);
#endif
}
