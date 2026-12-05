# SPDX-License-Identifier: GPL-3.0-or-later
"""Malformed input to the post-quantum primitives.

The security report of December 2026 was written against the R package, where a
verification path took a public key without checking its length and a freed
object was read to build an error message. The Python package has neither of
those objects -- it is pure Python and owns no cipher-state to free -- but it has
the same two surfaces: a function that accepts bytes, and a table that maps a
level to a parameter set. These tests hold both to the standard the R side now
meets: exact lengths, refusals that name the size, and no signature that
verifies under a key it was not made for.

They use the public API on purpose. A test that reaches into a private module
passes against the tree it was written in and fails against every user's
install, which is the opposite of what a security test is for.
"""

from __future__ import annotations

import pytest

from morie.crypto import (
    mldsa_keygen,
    mldsa_sign,
    mldsa_verify,
    mlkem768_decaps,
    mlkem768_encaps,
    mlkem768_keygen,
)

MLKEM_PK = 1184
MLKEM_SK = 2400
MLKEM_CT = 1088
MLDSA_PK = {44: 1312, 65: 1952, 87: 2592}


@pytest.fixture(scope="module")
def mlkem_pair():
    return mlkem768_keygen()


@pytest.fixture(scope="module")
def signed():
    pk, sk = mldsa_keygen(65)
    return pk, sk, mldsa_sign(b"hello", sk)


class TestMLKEMLengths:
    """FIPS 203 fixes these sizes; a shorter buffer is not a smaller key."""

    def test_the_sizes_are_the_ones_the_standard_names(self, mlkem_pair):
        pk, sk = mlkem_pair
        assert len(pk) == MLKEM_PK
        assert len(sk) == MLKEM_SK
        ct, ss = mlkem768_encaps(pk)
        assert len(ct) == MLKEM_CT
        assert len(ss) == 32

    def test_a_short_ciphertext_is_refused_not_read(self, mlkem_pair):
        _pk, sk = mlkem_pair
        with pytest.raises(ValueError, match="1088"):
            mlkem768_decaps(sk, b"\x00" * 10)

    def test_a_short_secret_key_is_refused(self):
        ct, _ss = mlkem768_encaps(mlkem768_keygen()[0])
        with pytest.raises(ValueError, match="2400"):
            mlkem768_decaps(b"\x00" * 10, ct)

    def test_a_short_public_key_is_refused(self):
        with pytest.raises(ValueError, match="1184"):
            mlkem768_encaps(b"\x00" * 10)

    def test_a_ciphertext_of_the_wrong_long_length_is_refused(self, mlkem_pair):
        _pk, sk = mlkem_pair
        with pytest.raises(ValueError):
            mlkem768_decaps(sk, b"\x00" * (MLKEM_CT + 1))

    def test_a_valid_length_garbage_ciphertext_still_returns_a_key(self, mlkem_pair):
        """Implicit rejection is the standard's answer, not an error.

        FIPS 203 says decapsulation of a ciphertext that does not decrypt
        returns a pseudorandom key rather than failing, so this asserts the
        behaviour instead of calling it a defect.
        """
        _pk, sk = mlkem_pair
        assert len(mlkem768_decaps(sk, b"\x00" * MLKEM_CT)) == 32


class TestMLDSALengths:
    """FIPS 204, and a verifier must answer false rather than read past the end."""

    def test_a_good_signature_verifies_only_over_its_own_message(self, signed):
        pk, _sk, sig = signed
        assert mldsa_verify(b"hello", sig, pk) is True
        assert mldsa_verify(b"hellO", sig, pk) is False

    @pytest.mark.parametrize("cut", [0, 1, 16, 32, MLDSA_PK[65] - 1])
    def test_a_truncated_public_key_never_verifies(self, signed, cut):
        pk, _sk, sig = signed
        # the value that matters is not "an error was raised" but "it did not
        # say yes", because a verifier that answers true here accepts a forgery
        assert mldsa_verify(b"hello", sig, pk[:cut]) is False

    @pytest.mark.parametrize("cut", [0, 1, 16, 100])
    def test_a_truncated_signature_never_verifies(self, signed, cut):
        pk, _sk, sig = signed
        assert mldsa_verify(b"hello", sig[:cut], pk) is False

    def test_a_zero_key_of_the_right_length_does_not_verify(self, signed):
        _pk, _sk, sig = signed
        assert mldsa_verify(b"hello", sig, b"\x00" * MLDSA_PK[65]) is False

    def test_a_short_secret_key_is_refused(self):
        with pytest.raises(ValueError):
            mldsa_sign(b"hello", b"\x00" * 10)


class TestNoSilentSubstitution:
    """A parameter set is what the caller asked for or an error, never another.

    This is the Python form of the report's second finding, where a request for
    one scheme was answered with a different one.
    """

    @pytest.mark.parametrize("level,size", sorted(MLDSA_PK.items()))
    def test_each_level_gives_its_own_key_size(self, level, size):
        pk, _sk = mldsa_keygen(level)
        assert len(pk) == size

    @pytest.mark.parametrize("level", [0, -1, 1, 99, 128])
    def test_an_unknown_level_is_refused(self, level):
        with pytest.raises(ValueError, match="44, 65 or 87"):
            mldsa_keygen(level)

    def test_the_levels_are_distinguishable_by_their_keys(self):
        sizes = {len(mldsa_keygen(lv)[0]) for lv in MLDSA_PK}
        assert sizes == set(MLDSA_PK.values())
