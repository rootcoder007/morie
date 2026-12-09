/* SPDX-License-Identifier: MIT OR Apache-2.0 WITH LLVM-exception */
/* Copyright 2026 Vansh Singh Ruhela (rootcoder007) */
/* Tests of oqsfree.yml: ruleid marks a use the rule must find, ok one it
 * must not. */
#include <stddef.h>
#include <stdio.h>
#include <oqs/oqs.h>

void stop(const char *fmt, size_t n);

/* rmorie before 1.5.5: the error message read the freed object */
void bad_sign(OQS_SIG *sig, size_t skn) {
  if (skn != sig->length_secret_key) {
    OQS_SIG_free(sig);
    // ruleid: liboqs-use-after-free
    stop("secret key must be %zu bytes", sig->length_secret_key);
  }
}

void bad_kem(OQS_KEM *kem) {
  OQS_KEM_free(kem);
  // ruleid: liboqs-use-after-free
  size_t n = kem->length_ciphertext;
  (void)n;
}

void good_sign(OQS_SIG *sig, size_t skn) {
  if (skn != sig->length_secret_key) {
    size_t want = sig->length_secret_key;
    OQS_SIG_free(sig);
    // ok: liboqs-use-after-free
    stop("secret key must be %zu bytes", want);
  }
}
