# SPDX-License-Identifier: AGPL-3.0-or-later
"""A key never travels in clear text to another host (CWE-319).

The same rule as the C++ core (``siu::llm::check_key_url``) and the R package
(``.morie_url_key_check``): a URL without a scheme gets ``https://``, or
``http://`` on this machine (``localhost``, 127.0.0.0/8, ``::1``); an
``http://`` URL of another host is refused when a key goes with it, unless
``MORIE_LLM_ALLOW_HTTP=1``, which sends it with one warning per process.
Without a key, ``http://`` stays allowed (an Ollama on the LAN).

Examples
--------
>>> with_scheme("gpu-box:11434"), with_scheme("localhost:11434")
('https://gpu-box:11434', 'http://localhost:11434')
>>> is_loopback("http://[::1]:8080/v1"), is_loopback("http://127.0.0.1.evil.org")
(True, False)
"""

from __future__ import annotations

import os
import re
import warnings

__all__ = ["check_key_url", "is_loopback", "url_host", "with_scheme"]

_warned = False


def url_host(url: str) -> str:
    """The host of a URL, lower-cased (``http://u@[::1]:8080/v1`` -> ``[::1]``)."""
    h = re.sub(r"^[A-Za-z][A-Za-z0-9+.-]*://", "", url)
    h = re.split(r"[/?#]", h, maxsplit=1)[0]
    h = h.rsplit("@", 1)[-1]
    if h.startswith("["):
        h = h[: h.find("]") + 1] if "]" in h else ""
    elif h != "::1":
        h = h.split(":", 1)[0]
    return h.lower()


def is_loopback(url: str) -> bool:
    """True for localhost, 127.0.0.0/8 (dotted quad), ::1, and 0.0.0.0 / [::] (OLLAMA_HOST of a server on every interface)."""
    h = url_host(url)
    return h in ("localhost", "::1", "[::1]", "0.0.0.0", "[::]") or re.fullmatch(r"127(\.[0-9]+){3}", h) is not None


def with_scheme(url: str) -> str:
    """``url`` as it is when it names a scheme, else ``https://`` (``http://`` for loopback) + url."""
    if "://" in url:
        return url
    return ("http://" if is_loopback(url) else "https://") + url


def check_key_url(url: str, key: str | None, source: str) -> None:
    """Raise ``ValueError`` when ``key`` would go over plain http to another host.

    ``source`` names the setting that gave the URL, for the message. ``MORIE_LLM_ALLOW_HTTP=1``
    sends it anyway, with one ``UserWarning`` per process.
    """
    global _warned
    if not key or not url.lower().startswith("http://") or is_loopback(url):
        return
    if os.environ.get("MORIE_LLM_ALLOW_HTTP", "") != "1":
        raise ValueError(
            f"refusing to send the API key in clear text to http://{url_host(url)} (set by {source}): "
            "use an https:// address, or set MORIE_LLM_ALLOW_HTTP=1 to send it anyway"
        )
    if not _warned:
        _warned = True
        warnings.warn(
            "MORIE_LLM_ALLOW_HTTP=1: the API key is sent in clear text over plain http to a host "
            "that is not this machine",
            UserWarning,
            stacklevel=3,
        )
