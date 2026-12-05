# SPDX-License-Identifier: AGPL-3.0-or-later
"""SLH-DSA and HQC, through the compiled core.

These two schemes were the ones this package did not do. Its capsule code said
so plainly: bundles signed with SLH-DSA keys were verified by the R package and
"here their signature row fails with that said". The algorithms now live in the
compiled extension (``morie._core.pq``), taken from rmoriebricklayer's C++ cores
and proven against it in both directions, so Python no longer defers.

Why compiled rather than the pure Python this module's neighbours use: signing
SLH-DSA-SHA2-128s is millions of hashes, which is a second and a half in C and
would be minutes in Python. The pure-Python ML-KEM here is documented as ~100x
slower than reference and that is acceptable for a KEM; it is not acceptable for
a scheme whose whole design is hash calls.

Seeds and randomness are the caller's business, as they should be: pass a seed
to reproduce a key pair in a test, leave it out and it comes from ``os.urandom``.
"""

from __future__ import annotations

import os

__all__ = [
    "slhdsa_available",
    "slhdsa128s_keygen",
    "slhdsa128s_sign",
    "slhdsa128s_verify",
    "hqc128_keygen",
    "hqc128_encaps",
    "hqc128_decaps",
    "pq_sizes",
]


def _pq():
    """The compiled submodule, or a message that says which build is at fault."""
    try:
        from morie import _core
    except Exception as exc:  # pragma: no cover - depends on the build
        raise RuntimeError(
            "this morie has no compiled core, so SLH-DSA and HQC are unavailable; "
            "reinstall from a wheel or build the extension"
        ) from exc
    pq = getattr(_core, "pq", None)
    if pq is None:  # pragma: no cover - depends on the build
        raise RuntimeError(
            "this build of morie was compiled without the post-quantum core; "
            "rebuild with capi/pq on the source list"
        )
    return pq


def slhdsa_available() -> bool:
    """True when this build can do SLH-DSA and HQC."""
    try:
        _pq()
    except RuntimeError:
        return False
    return True


def pq_sizes() -> dict[str, int]:
    """The fixed sizes the parameter sets impose, as the core reports them."""
    p = _pq()
    return {
        "slhdsa128s_pk": p.SLH_PK_BYTES,
        "slhdsa128s_sk": p.SLH_SK_BYTES,
        "slhdsa128s_sig": p.SLH_SIG_BYTES,
        "hqc128_ek": p.HQC_EK_BYTES,
        "hqc128_dk": p.HQC_DK_BYTES,
        "hqc128_ct": p.HQC_CT_BYTES,
        "hqc128_ss": p.HQC_SS_BYTES,
    }


def slhdsa128s_keygen(seed: bytes | None = None) -> tuple[bytes, bytes]:
    """An SLH-DSA-SHA2-128s key pair, ``(public, secret)``.

    ``seed`` is the 48-byte ``SK.seed || SK.prf || PK.seed``; the same seed gives
    the same key pair, which is what tests and reproducible setups need.
    """
    p = _pq()
    if seed is None:
        seed = os.urandom(p.SLH_SEED_BYTES)
    if len(seed) != p.SLH_SEED_BYTES:
        raise ValueError(
            f"SLH-DSA seed must be {p.SLH_SEED_BYTES} bytes, got {len(seed)}"
        )
    return p.slhdsa128s_keygen(bytes(seed))


def slhdsa128s_sign(
    sk: bytes, message: bytes, opt_rand: bytes | None = None
) -> bytes:
    """Sign ``message`` with a 64-byte secret key.

    ``opt_rand`` is the ``optrand`` of FIPS 205: leave it out for a fresh random
    signature, pass it to make one reproducible.
    """
    p = _pq()
    if opt_rand is None:
        opt_rand = os.urandom(p.SLH_RAND_BYTES)
    if len(opt_rand) != p.SLH_RAND_BYTES:
        raise ValueError(
            f"SLH-DSA randomness must be {p.SLH_RAND_BYTES} bytes, got {len(opt_rand)}"
        )
    return p.slhdsa128s_sign(bytes(sk), bytes(message), bytes(opt_rand))


def slhdsa128s_verify(pk: bytes, message: bytes, signature: bytes) -> bool:
    """True only for a signature this key made over this message.

    A malformed key or signature answers False rather than raising: a verifier
    shown something that is not a key has not been given a key to check, and
    turning that into an exception hands the caller a reason to retry.
    """
    return bool(_pq().slhdsa128s_verify(bytes(pk), bytes(message), bytes(signature)))


def hqc128_keygen(seed: bytes | None = None) -> tuple[bytes, bytes]:
    """An HQC-128 key pair, ``(encapsulation key, decapsulation key)``."""
    p = _pq()
    if seed is None:
        seed = os.urandom(p.HQC_SEED_BYTES)
    if len(seed) != p.HQC_SEED_BYTES:
        raise ValueError(
            f"HQC seed must be {p.HQC_SEED_BYTES} bytes, got {len(seed)}"
        )
    return p.hqc128_keygen(bytes(seed))


def hqc128_encaps(
    ek: bytes, message: bytes | None = None, salt: bytes | None = None
) -> tuple[bytes, bytes]:
    """Encapsulate: ``(ciphertext, shared_secret)``.

    ``message`` and ``salt`` exist so a test can reproduce a ciphertext; in use
    they come from ``os.urandom``.
    """
    p = _pq()
    if message is None:
        message = os.urandom(p.HQC_MSG_BYTES)
    if salt is None:
        salt = os.urandom(p.HQC_SALT_BYTES)
    return p.hqc128_encaps(bytes(ek), bytes(message), bytes(salt))


def hqc128_decaps(dk: bytes, ciphertext: bytes) -> bytes:
    """The shared secret for a ciphertext, 32 bytes."""
    return _pq().hqc128_decaps(bytes(dk), bytes(ciphertext))