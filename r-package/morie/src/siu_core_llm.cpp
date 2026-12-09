// SPDX-License-Identifier: AGPL-3.0-or-later
#include "siu/llm.hpp"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstdlib>
#include <initializer_list>
#include <stdexcept>

#include "siu/http.hpp"
#include "siu/nlohmann/json.hpp"

using nlohmann::json;

namespace siu::llm {
namespace {

std::string env(const char* name) {
    const char* v = std::getenv(name);
    return v ? std::string(v) : std::string();
}

std::string first_env(std::initializer_list<const char*> names, std::string* which = nullptr) {
    for (const char* n : names) {
        std::string v = env(n);
        if (!v.empty()) {
            if (which) *which = n;
            return v;
        }
    }
    return "";
}

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::tolower(c); });
    return s;
}

std::atomic<bool> g_http_warned{false};  // the one-time MORIE_LLM_ALLOW_HTTP warning was queued
std::atomic<bool> g_http_pending{false};  // ... and not yet taken by the host (R or the CLI)

}  // namespace

std::string url_host(const std::string& url) {
    const size_t p = url.find("://");
    std::string h = url.substr(p == std::string::npos ? 0 : p + 3);
    h = h.substr(0, h.find_first_of("/?#"));
    const size_t at = h.rfind('@');
    if (at != std::string::npos) h = h.substr(at + 1);
    if (!h.empty() && h[0] == '[') {
        const size_t e = h.find(']');
        h = e == std::string::npos ? std::string() : h.substr(0, e + 1);
    } else if (h != "::1") {
        h = h.substr(0, h.find(':'));
    }
    return lower(h);
}

bool is_loopback(const std::string& url) {
    const std::string h = url_host(url);
    // 0.0.0.0 and [::] are what OLLAMA_HOST holds when the server listens on
    // every interface: read by a client they mean this machine
    if (h == "localhost" || h == "::1" || h == "[::1]" || h == "0.0.0.0" || h == "[::]") return true;
    // 127.0.0.0/8, dotted quad only
    if (h.rfind("127.", 0) != 0 || h.find_first_not_of("0123456789.") != std::string::npos) return false;
    return std::count(h.begin(), h.end(), '.') == 3 && h.find("..") == std::string::npos && h.back() != '.';
}

std::string with_scheme(const std::string& base) {
    if (base.find("://") != std::string::npos) return base;
    return (is_loopback(base) ? "http://" : "https://") + base;
}

void check_key_url(const std::string& url, const std::string& key, const std::string& source) {
    if (key.empty() || lower(url).rfind("http://", 0) != 0 || is_loopback(url)) return;
    const std::string host = url_host(url);
    if (env("MORIE_LLM_ALLOW_HTTP") != "1") {
        throw std::runtime_error("refusing to send the API key in clear text to http://" + host + " (set by " +
                                 source + "): use an https:// address, or set MORIE_LLM_ALLOW_HTTP=1 to send it anyway");
    }
    if (!g_http_warned.exchange(true)) g_http_pending = true;
}

std::string take_http_warning() {
    if (!g_http_pending.exchange(false)) return "";
    return "MORIE_LLM_ALLOW_HTTP=1: the API key is sent in clear text over plain http to a host that is not "
           "this machine";
}

Backend resolve(Backend b) {
    if (b.api.empty()) b.api = env("MORIE_LLM_API");
    if (b.api.empty()) b.api = "ollama";
    if (b.api != "ollama" && b.api != "openai") {
        throw std::invalid_argument("api must be \"ollama\" or \"openai\"");
    }
    std::string source = "the base argument";
    if (b.base.empty()) {
        b.base = env("MORIE_LLM_BASE");
        source = "MORIE_LLM_BASE";
    }
    if (b.base.empty()) {
        b.base = b.api == "ollama" ? first_env({"OLLAMA_HOST", "OLLAMA_BASE_URL"}, &source)
                                   : first_env({"OPENAI_BASE_URL", "LLM_API_BASE_URL"}, &source);
    }
    if (b.base.empty()) {
        b.base = b.api == "ollama" ? "http://localhost:11434" : "http://localhost:8080/v1";
    }
    // No scheme: https, except on this machine (a local Ollama or llama.cpp
    // server speaks plain http). "http" + host used to become http:// for
    // every host, so a key went out in clear text (CWE-319).
    b.base = with_scheme(b.base);
    while (!b.base.empty() && b.base.back() == '/') b.base.pop_back();
    // OpenAI-style servers are addressed at .../v1 (https://api.openai.com,
    // http://host:8080, https://openrouter.ai/api all become .../v1).
    if (b.api == "openai" && (b.base.size() < 3 || b.base.compare(b.base.size() - 3, 3, "/v1") != 0)) {
        b.base += "/v1";
    }
    if (b.key.empty()) {
        b.key = b.api == "ollama" ? first_env({"MORIE_LLM_KEY", "OLLAMA_API_KEY"})
                                  : first_env({"MORIE_LLM_KEY", "OPENAI_API_KEY", "LLM_API_KEY"});
    }
    check_key_url(b.base, b.key, source);
    return b;
}

std::vector<std::string> list_models(const Backend& b0) {
    std::vector<std::string> out;
    if (b0.chat) return out;
    const Backend b = resolve(b0);
    try {
        if (b.api == "ollama") {
            const json body = json::parse(http::get(b.base + "/api/tags", 10, b.key));
            for (const auto& m : body.value("models", json::array())) {
                if (m.contains("name")) out.push_back(m["name"].get<std::string>());
                else if (m.contains("model")) out.push_back(m["model"].get<std::string>());
            }
        } else {
            const json body = json::parse(http::get(b.base + "/models", 10, b.key));
            for (const auto& m : body.value("data", json::array())) {
                if (m.contains("id")) out.push_back(m["id"].get<std::string>());
            }
        }
    } catch (...) {
    }
    return out;
}

std::string chat(const Backend& b0, const std::string& model, const std::string& prompt) {
    if (b0.chat) return b0.chat(model, prompt);
    const Backend b = resolve(b0);
    const json messages = json::array({{{"role", "user"}, {"content", prompt}}});
    if (b.api == "ollama") {
        const json req = {{"model", model},
                          {"stream", false},
                          {"options", {{"temperature", b.temperature}}},
                          {"messages", messages}};
        const json body = json::parse(
            http::post_json(b.base + "/api/chat", req.dump(), b.key, b.timeout_s));
        return body.value("message", json::object()).value("content", std::string());
    }
    const json req = {{"model", model},
                      {"stream", false},
                      {"temperature", b.temperature},
                      {"messages", messages}};
    const json body = json::parse(
        http::post_json(b.base + "/chat/completions", req.dump(), b.key, b.timeout_s));
    const json& choices = body.contains("choices") ? body["choices"] : json::array();
    if (!choices.is_array() || choices.empty()) return "";
    const json& msg = choices[0].contains("message") ? choices[0]["message"] : json::object();
    return msg.contains("content") && msg["content"].is_string() ? msg["content"].get<std::string>()
                                                                   : std::string();
}

}  // namespace siu::llm
