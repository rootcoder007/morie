// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Model-free panel tests: a caller-supplied chat function stands in for ANY
// model, so the whole Mixture-of-Agents pipeline (health check, readers,
// barrier, auditor chain, value extraction) runs with no server. Also checks
// backend resolution from the environment. Non-zero exit on failure.
#include <atomic>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <string>

#include "siu/audit.hpp"
#include "siu/llm.hpp"
#include "siu/nlohmann/json.hpp"

using nlohmann::json;
namespace sa = siu::audit;

int main() {
    std::atomic<int> readers{0}, auditors{0}, health{0};
    siu::llm::Backend fake;
    fake.chat = [&](const std::string& model, const std::string& prompt) -> std::string {
        if (prompt.rfind("Reply with the word OK.", 0) == 0) {
            ++health;
            return model == "dead" ? "" : "OK";
        }
        if (prompt.find("You are the AUDITOR") != std::string::npos) {
            ++auditors;
            return "<think>checking</think>{\"police_service\": \"Barrie Police Service\"}";
        }
        ++readers;
        return "{\"police_service\": {\"value\": \"Barrie\", \"quote\": \"Barrie Police\", \"confidence\": \"high\"}}";
    };
    fake.thread_safe = false;

    sa::PanelConfig c1;
    c1.mode = sa::Mode::kSingle;
    c1.reader_models = {"dead", "m1"};
    c1.backend = fake;
    json r1 = json::parse(sa::run_panel("report", "{}", c1));
    assert(r1["police_service"] == "Barrie");  // mode 1: the reader's value
    assert(readers == 1 && auditors == 0 && health == 2);

    readers = auditors = health = 0;
    sa::PanelConfig c4;
    c4.mode = sa::Mode::kThreePlusAudit;
    c4.reader_models = {"m1", "m2"};
    c4.auditor_models = {"a1", "a2"};
    c4.backend = fake;
    json r4 = json::parse(sa::run_panel("report", "{}", c4));
    assert(r4["police_service"] == "Barrie Police Service");  // auditor chain wins
    assert(readers == 3 && auditors == 2 && health == 4);

    readers = auditors = health = 0;
    c4.health_check = false;
    c4.backend.thread_safe = true;  // concurrent readers through std::async
    c4.num_readers = 5;
    sa::run_panel("report", "{}", c4);
    assert(readers == 5 && health == 0);

    bool threw = false;
    try {
        sa::PanelConfig bad;
        bad.reader_models = {"dead"};
        bad.backend = fake;
        sa::run_panel("report", "{}", bad);
    } catch (const std::runtime_error&) {
        threw = true;
    }
    assert(threw);  // no healthy reader

    setenv("MORIE_LLM_API", "openai", 1);
    unsetenv("MORIE_LLM_BASE");
    unsetenv("OPENAI_BASE_URL");
    setenv("OPENAI_API_KEY", "sk-test", 1);
    unsetenv("MORIE_LLM_KEY");
    siu::llm::Backend e = siu::llm::resolve(siu::llm::Backend{});
    assert(e.api == "openai" && e.base == "http://localhost:8080/v1" && e.key == "sk-test");
    siu::llm::Backend o;
    o.api = "ollama";
    o.base = "gpu-box:11434/";
    setenv("OLLAMA_API_KEY", "k2", 1);
    o = siu::llm::resolve(o);
    assert(o.base == "https://gpu-box:11434" && o.key == "k2");  // no scheme, remote: https
    siu::llm::Backend r;
    r.api = "openai";
    r.base = "https://openrouter.ai/api";
    assert(siu::llm::resolve(r).base == "https://openrouter.ai/api/v1");
    r.base = "http://localhost:1234/v1/";
    assert(siu::llm::resolve(r).base == "http://localhost:1234/v1");
    unsetenv("OPENAI_API_KEY");
    unsetenv("MORIE_LLM_ALLOW_HTTP");
    setenv("LLM_API_BASE_URL", "http://vllm:8000", 1);
    setenv("LLM_API_KEY", "k3", 1);
    // an explicit http:// remote with a key: refused, and the message names the variable
    threw = false;
    try {
        siu::llm::resolve(siu::llm::Backend{});
    } catch (const std::runtime_error& ex) {
        const std::string m = ex.what();
        threw = m.find("LLM_API_BASE_URL") != std::string::npos &&
                m.find("MORIE_LLM_ALLOW_HTTP=1") != std::string::npos && m.find("k3") == std::string::npos;
    }
    assert(threw);
    setenv("MORIE_LLM_ALLOW_HTTP", "1", 1);  // the override sends it, with one warning
    siu::llm::Backend g = siu::llm::resolve(siu::llm::Backend{});
    assert(g.base == "http://vllm:8000/v1" && g.key == "k3");
    assert(!siu::llm::take_http_warning().empty());
    siu::llm::resolve(siu::llm::Backend{});
    assert(siu::llm::take_http_warning().empty());  // once
    unsetenv("MORIE_LLM_ALLOW_HTTP");
    unsetenv("LLM_API_KEY");
    unsetenv("MORIE_LLM_KEY");
    assert(siu::llm::resolve(siu::llm::Backend{}).base == "http://vllm:8000/v1");  // no key: http stays
    unsetenv("LLM_API_BASE_URL");

    // scheme-less: https for a remote host, http on this machine
    siu::llm::Backend s;
    s.api = "ollama";
    for (const char* h : {"localhost:11434", "127.0.0.1:11434", "127.8.9.10:11434", "[::1]:11434", "::1", "0.0.0.0:11434", "[::]:11434"}) {
        s.base = h;
        assert(siu::llm::resolve(s).base == std::string("http://") + h);
    }
    for (const char* h : {"gpu-box:11434", "127.example.org", "localhost.evil.org", "httpbin.org"}) {
        s.base = h;
        assert(siu::llm::resolve(s).base == std::string("https://") + h);
    }
    // loopback with a key over http is fine; a remote https with a key is fine
    s.key = "k4";
    s.base = "http://localhost:11434";
    assert(siu::llm::resolve(s).base == "http://localhost:11434");
    s.base = "http://[::1]:11434";
    assert(siu::llm::resolve(s).base == "http://[::1]:11434");
    s.base = "https://gpu-box:11434";
    assert(siu::llm::resolve(s).base == "https://gpu-box:11434");
    s.base = "HTTP://user@gpu-box:11434";  // scheme case and userinfo do not get past the check
    threw = false;
    try {
        siu::llm::resolve(s);
    } catch (const std::runtime_error& ex) {
        threw = std::string(ex.what()).find("the base argument") != std::string::npos;
    }
    assert(threw);
    assert(siu::llm::url_host("http://u@[::1]:8080/v1") == "[::1]");
    threw = false;
    try {
        siu::llm::Backend x;
        x.api = "grpc";
        siu::llm::resolve(x);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw);
    std::puts("all llm/panel tests passed");
    return 0;
}
