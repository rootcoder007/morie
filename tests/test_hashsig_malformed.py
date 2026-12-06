# SPDX-License-Identifier: GPL-3.0-or-later
"""Hash-based signatures must refuse malformed signatures, not accept them.

Two defects were found by a stress run over the R package's ML-DSA verify and
then looked for in the tree. They are the same shape as the December 2026
report: a length that was assumed rather than checked.

lamport_verify() took n = len(pk) and compared the two sides inside
``all(... for i in range(n))``. An empty public key made that range empty, and
``all()`` of nothing is True, so an empty signature verified under an empty key.
A signature shorter than the key raised IndexError where the answer is no.

wots_verify() walked the signature list without checking its length, and
wots_sign() is a one-time signature: a shorter list is not a shorter message,
it is a different signature.

Every case here must answer False. A raise is a defect as much as a True is.
"""

from __future__ import annotations

import pytest

from morie.crypto._hashsig import (
    lamport_keygen,
    lamport_sign,
    lamport_verify,
    wots_keygen,
    wots_sign,
    wots_verify,
)


def test_lamport_refuses_an_empty_key_and_signature():
    # all() over an empty range is True: this used to verify.
    assert lamport_verify(b"message", [], []) is False


def test_lamport_refuses_a_signature_shorter_than_the_key():
    pk = [[b"a", b"b"], [b"c", b"d"]]
    assert lamport_verify(b"message", [b"x"], pk) is False
    assert lamport_verify(b"message", [], pk) is False


def test_lamport_refuses_a_signature_longer_than_the_key():
    pk = [[b"a", b"b"]]
    assert lamport_verify(b"message", [b"x", b"y"], pk) is False


def test_lamport_refuses_a_key_entry_that_is_not_a_pair():
    # a key entry with one half would index past it
    pk = [[b"a"], [b"c", b"d"]]
    assert lamport_verify(b"message", [b"x", b"y"], pk) is False


def test_lamport_still_accepts_a_real_signature_and_rejects_a_changed_message():
    sk, pk = lamport_keygen()
    sig = lamport_sign(b"hello", sk)
    assert lamport_verify(b"hello", sig, pk) is True
    assert lamport_verify(b"hellp", sig, pk) is False


def test_wots_refuses_an_empty_signature():
    assert wots_verify(b"message", [], []) is False


def test_wots_refuses_a_signature_of_the_wrong_length():
    _, pk = wots_keygen(n=32, w=16)
    assert wots_verify(b"message", [b"x"] * 3, pk, w=16, n=32) is False
    assert wots_verify(b"message", [b"x"] * 100, pk, w=16, n=32) is False


@pytest.mark.parametrize("n,w", [(32, 16), (32, 4)])
def test_wots_still_accepts_a_real_signature_and_rejects_a_changed_message(n, w):
    sk, pk = wots_keygen(n=n, w=w)
    sig = wots_sign(b"hello", sk, w=w, n=n)
    assert wots_verify(b"hello", sig, pk, w=w, n=n) is True
    assert wots_verify(b"hellp", sig, pk, w=w, n=n) is False
