# SPDX-License-Identifier: GPL-3.0-or-later
"""SLH-DSA and HQC through the compiled core.

These two schemes were absent from the Python package until 1.5.5: the capsule
code verified SLH-DSA bundles "by the R package and the action, not here". They
are now in ``morie._core.pq``, vendored from rmoriebricklayer, and this is what
holds that in place -- including the sizes, since a parameter set that is wrong
still signs and verifies happily against itself.

The tests skip rather than fail when the extension was built without the core,
because a source tree compiled before this change is not a broken package; the
CI job that builds the wheel is what notices a missing core.
"""

from __future__ import annotations

import pytest

from morie.crypto import (
    hqc128_decaps,
    hqc128_encaps,
    hqc128_keygen,
    pq_sizes,
    slhdsa128s_keygen,
    slhdsa128s_sign,
    slhdsa128s_verify,
    slhdsa_available,
)

pytestmark = pytest.mark.skipif(
    not slhdsa_available(), reason="this build has no compiled post-quantum core"
)

SEED = bytes(range(1, 49))


class TestSLHDSA:
    def test_the_sizes_are_the_ones_fips_205_fixes(self):
        s = pq_sizes()
        assert s["slhdsa128s_pk"] == 32
        assert s["slhdsa128s_sk"] == 64
        assert s["slhdsa128s_sig"] == 7856

    def test_a_signature_verifies_over_its_own_message(self):
        pk, sk = slhdsa128s_keygen(SEED)
        sig = slhdsa128s_sign(sk, b"a message")
        assert len(sig) == 7856
        assert slhdsa128s_verify(pk, b"a message", sig) is True
        assert slhdsa128s_verify(pk, b"a messag3", sig) is False

    def test_the_seed_reproduces_the_key_pair(self):
        a = slhdsa128s_keygen(SEED)
        b = slhdsa128s_keygen(SEED)
        assert a == b
        c = slhdsa128s_keygen(bytes(48))
        assert c[0] != a[0]

    def test_fixed_randomness_reproduces_the_signature(self):
        _pk, sk = slhdsa128s_keygen(SEED)
        one = slhdsa128s_sign(sk, b"m", opt_rand=bytes(16))
        two = slhdsa128s_sign(sk, b"m", opt_rand=bytes(16))
        assert one == two
        assert slhdsa128s_sign(sk, b"m") != one

    def test_a_tampered_signature_does_not_verify(self):
        pk, sk = slhdsa128s_keygen(SEED)
        sig = bytearray(slhdsa128s_sign(sk, b"m"))
        sig[5000] ^= 0x01
        assert slhdsa128s_verify(pk, b"m", bytes(sig)) is False

    @pytest.mark.parametrize("cut", [0, 1, 16, 31])
    def test_a_truncated_public_key_never_verifies(self, cut):
        pk, sk = slhdsa128s_keygen(SEED)
        sig = slhdsa128s_sign(sk, b"m")
        assert slhdsa128s_verify(pk[:cut], b"m", sig) is False

    def test_a_short_secret_key_is_refused(self):
        with pytest.raises(ValueError, match="64 bytes"):
            slhdsa128s_sign(b"\x00" * 10, b"m")

    def test_a_short_seed_is_refused(self):
        with pytest.raises(ValueError, match="48 bytes"):
            slhdsa128s_keygen(b"\x00" * 10)

    def test_the_empty_message_is_a_message(self):
        pk, sk = slhdsa128s_keygen(SEED)
        sig = slhdsa128s_sign(sk, b"")
        assert slhdsa128s_verify(pk, b"", sig) is True
        assert slhdsa128s_verify(pk, b"x", sig) is False


class TestHQC:
    def test_the_sizes_are_the_ones_the_parameter_set_defines(self):
        s = pq_sizes()
        assert s["hqc128_ek"] == 2241
        assert s["hqc128_dk"] == 2321
        assert s["hqc128_ct"] == 4433
        assert s["hqc128_ss"] == 32

    def test_encapsulation_and_decapsulation_agree(self):
        ek, dk = hqc128_keygen(bytes(32))
        ct, ss = hqc128_encaps(ek)
        assert len(ct) == 4433
        assert len(ss) == 32
        assert hqc128_decaps(dk, ct) == ss

    def test_a_different_key_does_not_recover_the_secret(self):
        ek, _dk = hqc128_keygen(bytes(32))
        _ek2, dk2 = hqc128_keygen(bytes([1]) * 32)
        ct, ss = hqc128_encaps(ek)
        assert hqc128_decaps(dk2, ct) != ss

    def test_a_short_key_is_refused(self):
        _ek, dk = hqc128_keygen(bytes(32))
        ct, _ss = hqc128_encaps(hqc128_keygen(bytes(32))[0])
        with pytest.raises(ValueError, match="2321"):
            hqc128_decaps(dk[:10], ct)

    def test_a_short_ciphertext_is_refused(self):
        _ek, dk = hqc128_keygen(bytes(32))
        with pytest.raises(ValueError, match="4433"):
            hqc128_decaps(dk, b"\x00" * 10)
