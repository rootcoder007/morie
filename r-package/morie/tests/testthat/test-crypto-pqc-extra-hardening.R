# SPDX-License-Identifier: AGPL-3.0-or-later
#
# Regression tests for the three findings in the private report on the
# 5ed99481 snapshot (rmorie 1.2.4), all of which were still present at
# 1.5.4:
#
#   1. the invalid-secret-key error path read sig->length_secret_key
#      after OQS_SIG_free(sig);
#   2. an SLH-DSA name that did not resolve fell back to SPHINCS+, a
#      different scheme with identical key and signature sizes, so the
#      substitution was invisible at this API;
#   3. verification handed liboqs a public key of any length, and liboqs
#      reads the algorithm's fixed span from it.
#
# The tests call the .Call entry points directly rather than the
# morie_crypto_* wrappers, because the wrappers prefer rmoriebricklayer's
# native path and would never reach the liboqs code under test.
#
# Each fixed path is paired with a control that must still succeed, so a
# function that simply stopped working cannot pass as one that got safer.

skip_if_no_oqs <- function() {
  skip_if_not(isTRUE(morie_crypto_liboqs_available()),
              "liboqs not in this build")
}

test_that("the resolved SLH-DSA identity is SLH-DSA, never SPHINCS+", {
  skip_if_no_oqs()
  id <- .morie_slhdsa128s_algorithm_impl()
  expect_type(id, "character")
  expect_length(id, 1L)
  expect_false(is.na(id))
  # both accepted spellings name SLH-DSA; SPHINCS+ is a different scheme
  expect_false(grepl("SPHINCS", id, ignore.case = TRUE))
})

test_that("an invalid secret-key length is refused with no freed read", {
  skip_if_no_oqs()
  # no parameter set has a 10-byte secret key; before the fix the error
  # text was built from sig->length_secret_key after OQS_SIG_free()
  expect_error(.morie_slhdsa128s_sign_impl(raw(10), charToRaw("x")),
               "secret key must be")
  # the process is still consistent afterwards: a throw out of a C++
  # destructor or a corrupted allocator would show up here
  k <- .morie_slhdsa128s_keygen_impl()
  expect_true(is.raw(k$pk))
  expect_true(is.raw(k$sk))
})

test_that("verification rejects public keys of the wrong length", {
  skip_if_no_oqs()
  k <- .morie_slhdsa128s_keygen_impl()
  msg <- charToRaw("wrong-length key")
  sig <- .morie_slhdsa128s_sign_impl(k$sk, msg)
  bad <- list(raw(0), raw(1), k$pk[-1L], c(k$pk, as.raw(0)))
  for (pk in bad) {
    expect_false(isTRUE(.morie_slhdsa128s_verify_impl(pk, msg, sig)))
  }
  # control: the exact key still verifies
  expect_true(isTRUE(.morie_slhdsa128s_verify_impl(k$pk, msg, sig)))
})

test_that("verification rejects signatures of the wrong length", {
  skip_if_no_oqs()
  k <- .morie_slhdsa128s_keygen_impl()
  msg <- charToRaw("wrong-length signature")
  sig <- .morie_slhdsa128s_sign_impl(k$sk, msg)
  for (sg in list(raw(0), raw(1), sig[-1L], c(sig, as.raw(0)))) {
    expect_false(isTRUE(.morie_slhdsa128s_verify_impl(k$pk, msg, sg)))
  }
})

test_that("correctly sized material that is not the right one still fails", {
  skip_if_no_oqs()
  k <- .morie_slhdsa128s_keygen_impl()
  other <- .morie_slhdsa128s_keygen_impl()
  msg <- charToRaw("negative controls")
  sig <- .morie_slhdsa128s_sign_impl(k$sk, msg)
  # a well-formed key from another keypair must not verify this signature
  expect_false(isTRUE(.morie_slhdsa128s_verify_impl(other$pk, msg, sig)))
  # a well-formed signature over another message must not verify
  expect_false(isTRUE(.morie_slhdsa128s_verify_impl(
    k$pk, charToRaw("other message"), sig
  )))
  # one flipped byte in the signature must not verify
  tampered <- sig
  tampered[100L] <- as.raw(bitwXor(as.integer(tampered[100L]), 1L))
  expect_false(isTRUE(.morie_slhdsa128s_verify_impl(k$pk, msg, tampered)))
})

test_that("an empty message signs and verifies", {
  skip_if_no_oqs()
  k <- .morie_slhdsa128s_keygen_impl()
  empty <- raw(0)
  sig <- .morie_slhdsa128s_sign_impl(k$sk, empty)
  expect_true(isTRUE(.morie_slhdsa128s_verify_impl(k$pk, empty, sig)))
  # control: the empty-message signature is not a wildcard
  expect_false(isTRUE(.morie_slhdsa128s_verify_impl(
    k$pk, charToRaw("x"), sig
  )))
})

test_that("HQC refuses a public key of the wrong length", {
  skip_if_no_oqs()
  expect_error(.morie_hqc128_encaps_impl(raw(4)), "public key must be")
  k <- .morie_hqc128_keygen_impl()
  expect_true(is.raw(k$pk))
})

test_that("HQC encapsulates and decapsulates to the same secret", {
  skip_if_no_oqs()
  k <- .morie_hqc128_keygen_impl()
  e <- .morie_hqc128_encaps_impl(k$pk)
  expect_identical(.morie_hqc128_decaps_impl(k$sk, e$ct), e$shared_secret)
  # control: two encapsulations are independent
  e2 <- .morie_hqc128_encaps_impl(k$pk)
  expect_false(identical(e$ct, e2$ct))
  expect_false(identical(e$shared_secret, e2$shared_secret))
})

test_that("HQC decapsulation of a tampered ciphertext gives another secret", {
  skip_if_no_oqs()
  k <- .morie_hqc128_keygen_impl()
  e <- .morie_hqc128_encaps_impl(k$pk)
  ct <- e$ct
  ct[10L] <- as.raw(bitwXor(as.integer(ct[10L]), 1L))
  ss <- .morie_hqc128_decaps_impl(k$sk, ct)
  # implicit rejection: a wrong ciphertext must not yield the real secret
  expect_false(identical(ss, e$shared_secret))
  expect_length(ss, length(e$shared_secret))
})

test_that("morie_crypto_pqc_algorithms() reports what resolved", {
  out <- morie_crypto_pqc_algorithms()
  expect_named(out, c("slhdsa", "hqc"))
  expect_type(out$slhdsa, "character")
  expect_type(out$hqc, "character")
  if (isTRUE(morie_crypto_liboqs_available())) {
    expect_false(is.na(out$slhdsa))
    expect_false(is.na(out$hqc))
  }
})

test_that("the backend option is honoured and never falls back silently", {
  old <- options(morie.pqc_backend = NULL)
  on.exit(options(old), add = TRUE)

  # auto is the default, and it must equal whichever backend is usable here
  expect_true(morie_crypto_pqc_backend() %in% c("liboqs", "native"))

  if (isTRUE(morie_crypto_liboqs_available())) {
    options(morie.pqc_backend = "liboqs")
    expect_identical(morie_crypto_pqc_backend(), "liboqs")
  }

  options(morie.pqc_backend = "native")
  if (requireNamespace("rmoriebricklayer", quietly = TRUE)) {
    expect_identical(morie_crypto_pqc_backend(), "native")
  } else {
    expect_error(morie_crypto_pqc_backend(), "needs rmoriebricklayer")
  }

  # a typo is said out loud and treated as auto, not ignored
  options(morie.pqc_backend = "nonsense")
  expect_warning(morie_crypto_pqc_backend(), "must be one of")
})
