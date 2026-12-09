# A key never goes in clear text to another host (CWE-319): the R twin of the C++
# core's check_key_url and morie's Python morie._https.

test_that("a URL without a scheme gets https, or http on this machine", {
  for (h in c("localhost:11434", "127.0.0.1:11434", "127.8.9.10:11434", "[::1]:11434", "::1")) {
    expect_identical(.morie_url_scheme(h), paste0("http://", h))
  }
  for (h in c("gpu-box:11434", "127.example.org", "localhost.evil.org", "httpbin.org")) {
    expect_identical(.morie_url_scheme(h), paste0("https://", h))
  }
  expect_identical(.morie_url_host("http://u@[::1]:8080/v1"), "[::1]")
  withr::local_envvar(OLLAMA_HOST = "gpu-box:11434/", OLLAMA_BASE_URL = NA)
  expect_identical(.morie_llm_ollama_base(), "https://gpu-box:11434")
  withr::local_envvar(OLLAMA_HOST = "localhost:11434")
  expect_identical(.morie_llm_ollama_base(), "http://localhost:11434")
})

test_that("a key over plain http to another host is refused, naming the setting", {
  withr::local_envvar(MORIE_LLM_ALLOW_HTTP = NA)
  expect_error(.morie_url_key_check("http://vllm:8000/v1", TRUE, "MORIE_LLM_BASE_URL"),
               "http://vllm \\(set by MORIE_LLM_BASE_URL\\).*MORIE_LLM_ALLOW_HTTP=1")
  expect_error(.morie_url_key_check("HTTP://user@vllm:8000", TRUE, "x"), "http://vllm")
  expect_true(.morie_url_key_check("http://vllm:8000/v1", FALSE, "x"))      # no key: LAN Ollama
  expect_true(.morie_url_key_check("http://localhost:11434", TRUE, "x"))
  expect_true(.morie_url_key_check("http://127.0.0.1:11434", TRUE, "x"))
  expect_true(.morie_url_key_check("http://[::1]:11434", TRUE, "x"))
  expect_true(.morie_url_key_check("https://vllm:8000", TRUE, "x"))
  expect_true(.morie_has_key_header("Authorization: Bearer k"))
  expect_false(.morie_has_key_header(c("content-type: application/json")))
  # the request is refused before it is made
  called <- FALSE
  testthat::local_mocked_bindings(.morie_http_post_with_status = function(...) {
    called <<- TRUE
    list(status_code = 200L, body = "{}")
  })
  expect_error(morie_llm_request_completion("http://vllm:8000", "m", list(), api_key = "sk-secret-1"),
               "set by base_url")
  expect_false(called)
})

test_that("MORIE_LLM_ALLOW_HTTP=1 sends it, with one warning per session", {
  withr::local_envvar(MORIE_LLM_ALLOW_HTTP = "1")
  old <- .morie_llm_cache$http_warned
  .morie_llm_cache$http_warned <- NULL
  withr::defer(.morie_llm_cache$http_warned <- old)
  expect_warning(.morie_url_key_check("http://vllm:8000", TRUE, "x"), "MORIE_LLM_ALLOW_HTTP=1")
  expect_silent(.morie_url_key_check("http://vllm:8000", TRUE, "x"))
})
