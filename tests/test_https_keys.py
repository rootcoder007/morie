# SPDX-License-Identifier: AGPL-3.0-or-later
"""A key never goes in clear text to another host (CWE-319): morie._https and its callers."""

from __future__ import annotations

import httpx
import pytest

from morie import _https, llm, llm_config
from morie.siu import llm as siu_llm

LOOPBACK = ["localhost:11434", "127.0.0.1:11434", "127.8.9.10:11434", "[::1]:11434", "::1"]
REMOTE = ["gpu-box:11434", "127.example.org", "localhost.evil.org", "httpbin.org", "192.168.1.20:11434"]


@pytest.fixture(autouse=True)
def _clean(monkeypatch, tmp_path):
    for v in (
        "MORIE_LLM_ALLOW_HTTP",
        "MORIE_LLM_API",
        "MORIE_LLM_BASE",
        "MORIE_LLM_KEY",
        "OLLAMA_HOST",
        "OLLAMA_BASE_URL",
        "OLLAMA_API_KEY",
        "OPENAI_BASE_URL",
        "OPENAI_API_KEY",
        "LLM_API_BASE_URL",
        "LLM_API_KEY",
    ):
        monkeypatch.delenv(v, raising=False)
    monkeypatch.setenv("XDG_CONFIG_HOME", str(tmp_path))  # no saved llm.json
    monkeypatch.setattr(_https, "_warned", False)


@pytest.mark.parametrize("h", LOOPBACK)
def test_schemeless_loopback_gets_http(h):
    assert _https.with_scheme(h) == "http://" + h
    assert siu_llm.resolve(api="ollama", base=h, key="k").base == "http://" + h


@pytest.mark.parametrize("h", REMOTE)
def test_schemeless_remote_gets_https(h):
    assert _https.with_scheme(h) == "https://" + h
    assert siu_llm.resolve(api="ollama", base=h, key="k").base == "https://" + h


def test_url_host():
    assert _https.url_host("http://u@[::1]:8080/v1") == "[::1]"
    assert _https.url_host("HTTP://User@GPU-Box:1/x?y#z") == "gpu-box"


def test_explicit_http_remote_with_key_is_refused(monkeypatch):
    monkeypatch.setenv("LLM_API_BASE_URL", "http://vllm:8000")
    monkeypatch.setenv("LLM_API_KEY", "sk-secret-3")
    with pytest.raises(ValueError, match="LLM_API_BASE_URL.*MORIE_LLM_ALLOW_HTTP=1") as e:
        siu_llm.resolve(api="openai")
    assert "sk-secret-3" not in str(e.value)
    with pytest.raises(ValueError, match="the base argument"):
        siu_llm.resolve(api="ollama", base="HTTP://user@gpu-box:11434", key="k")


def test_http_without_key_or_on_loopback_is_allowed(monkeypatch):
    assert siu_llm.resolve(api="openai", base="http://vllm:8000").base == "http://vllm:8000/v1"
    assert siu_llm.resolve(api="ollama", base="http://localhost:11434", key="k").base == "http://localhost:11434"
    assert siu_llm.resolve(api="ollama", base="http://[::1]:11434", key="k").base == "http://[::1]:11434"
    assert siu_llm.resolve(api="ollama", base="https://gpu-box:11434", key="k").base == "https://gpu-box:11434"


def test_override_sends_with_one_warning(monkeypatch):
    monkeypatch.setenv("MORIE_LLM_ALLOW_HTTP", "1")
    with pytest.warns(UserWarning, match="MORIE_LLM_ALLOW_HTTP=1"):
        b = siu_llm.resolve(api="openai", base="http://vllm:8000", key="k3")
    assert b.base == "http://vllm:8000/v1" and b.key == "k3"
    import warnings

    with warnings.catch_warnings():
        warnings.simplefilter("error")
        siu_llm.resolve(api="openai", base="http://vllm:8000", key="k3")  # once per process


def test_ollama_url(monkeypatch):
    monkeypatch.setenv("OLLAMA_HOST", "gpu-box:11434/")
    assert llm_config.ollama_url() == "https://gpu-box:11434"
    monkeypatch.setenv("OLLAMA_HOST", "localhost:11434")
    assert llm_config.ollama_url() == "http://localhost:11434"
    monkeypatch.setenv("OLLAMA_HOST", "http://gpu-box:11434")
    assert llm_config.ollama_url() == "http://gpu-box:11434"  # explicit http is kept (no key: allowed)


def test_ollama_key_over_http_is_refused_before_any_request(monkeypatch):
    def boom(*a, **k):
        raise AssertionError("no request may be made")

    monkeypatch.setattr(httpx, "get", boom)
    monkeypatch.setattr(httpx, "post", boom)
    monkeypatch.setattr(llm, "_ollama_tags_cached", llm._UNPROBED)
    monkeypatch.setenv("OLLAMA_HOST", "http://gpu-box:11434")
    monkeypatch.setenv("OLLAMA_API_KEY", "ok-12345678")
    with pytest.raises(ValueError, match="OLLAMA_HOST"):
        llm._ollama_tags()
    with pytest.raises(ValueError, match="MORIE_LLM_ALLOW_HTTP"):
        llm._request_completion("http://gpu-box:11434", "m", [{"role": "user", "content": "x"}], api_key="k")
