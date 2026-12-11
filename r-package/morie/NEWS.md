# morie 1.5.7 - 2026-12-10

* The package compiles again where libcurl is older than 7.66 (RHEL 8 and its rebuilds): the parallel SIU fetch used `curl_multi_poll()`.
* The apt and dnf repository (https://apt.rmorie.com/) is signed with post-quantum keys through noqtis, and the RSA key is gone: a system set up earlier runs the README's install commands once more.
* No change in behaviour. Comments, docstrings and the help pages of three internal functions (`.morie_neldermead()`, `morie_pretprep()`, `morie_trkassign()`) are reworded.
* Version kept in step with rmorie 1.5.7.

# morie 1.5.6 - 2026-12-09

* An LLM server address given without a scheme (`MORIE_LLM_BASE`, `OPENAI_BASE_URL`, `LLM_API_BASE_URL`, `OLLAMA_HOST`, `OLLAMA_BASE_URL`, the `ollama.url` setting, or the `base` argument of `morie_llm_backend()` and the SIU panel) was given `http://`, so an API key set beside it went to that host in clear text (CWE-319). Such an address now gets `https://`, except on this machine (`localhost`, 127.0.0.0/8, `::1`, and `0.0.0.0` or `[::]`, which is what `OLLAMA_HOST` holds when the Ollama server listens on every interface), where local Ollama and llama.cpp servers keep working over `http://`. The same rule is applied by the native SIU core, the R helpers and the Python package.
* A key is no longer sent over an explicit `http://` address of another host: the call stops with an error that names the setting to fix (for example `LLM_API_BASE_URL`). `MORIE_LLM_ALLOW_HTTP=1` sends it anyway, with one warning per session. Without a key, `http://` is used as before (an Ollama server on the local network). The check covers the native SIU core (`morie_llm_backend()`, `morie_llm_models()`, `morie_llm_chat()`, the panel and the `siu` command), the Ollama and OpenAI-compatible requests behind the `morie_llm_*()` and SIU extraction functions, the CKAN client's `api_key` (the portal and each resource address) and the MorphoSource key (`MORPHOSOURCE_API_URL` and the download address the service returns). `tests/testthat/test-llm-https.R` and `tools/siu-cli/tests/test_llm.cpp` hold the cases.
* The Python package had the same defect in `morie.siu.llm.resolve()` and `morie.llm_config.ollama_url()`, and sent keys over plain `http://` from `morie.llm` (Ollama and your own endpoint), the Perseus relay client, the CKAN client and the MorphoSource helpers. All of them follow the rule above, through the new `morie._https`; `tests/test_https_keys.py` holds the cases.
* The defect dates from the native SIU core (1.3.2); the R helper that added `http://` to a bare `OLLAMA_HOST` is older.

# morie 1.5.5 - 2026-12-03

* The bundled R package's liboqs SLH-DSA and HQC wrappers no longer substitute a different construction, read a freed algorithm object, or hand liboqs a public key without checking its length. `morie_crypto_slhdsa_verify()` rejects a public key or signature that is not the algorithm's own size, instead of passing a pointer whose fixed span liboqs then reads (short or empty key material was an out-of-bounds read and a crash). An invalid secret-key length is reported from a size captured before `OQS_SIG_free()`, not from the freed struct; the HQC encapsulation path had the same post-free read. A liboqs without SLH-DSA now says so rather than falling back to SPHINCS+, which is a different scheme (pre-FIPS-205 domain separation) with identical key and signature sizes, so a build that fell back produced signatures that no SLH-DSA implementation verified while nothing reported the change. New `morie_crypto_pqc_algorithms()` reports the identifier each PQC entry point actually resolved, and an HQC revision older than HQC-1 warns once instead of passing for it. The pure-Python implementations in `morie.crypto` are not affected: they raise on a wrong-size key rather than reading past one.
* The Python package answered `TRUE` to a malformed signature. `lamport_verify()` compared inside `all(... for i in range(len(pk)))`; an empty public key made that range empty, and `all()` of nothing is `True`, so an empty signature verified under an empty key. A signature shorter than the key raised `IndexError` where the answer is no. `wots_verify()` raised `IndexError` on a signature shorter than the key and silently ignored one that was longer. Both refuse such input now; the honest and tampered cases are unchanged. Held by `tests/test_hashsig_malformed.py`.
* The bundled R package carried two of the same defects as the rmorie files it is copied from: an unguarded `memcpy(&out[0], ...)` for a zero-length plaintext, and an unguarded `&signature[0]` in ML-DSA verify. Both are guarded now.
* These were found by sweeping for the pattern rather than only the lines in the report, and they predate 1.5.5.
* Version kept in step with the Python package (1.5.5).
* Thanks to Liheng Ji (Ant Group and Tsinghua University) for the report of these three issues, found in a review of the 1.2.4 source; all three were still present in 1.5.4.

# morie 1.5.4

* `morie_read_parquet()` and `morie_write_parquet()` are brought up to rmoriedata 0.4.3's copy of the same code. The reader checks every read against the file: a damaged or truncated file stops with an error that starts with `parquet:` (it could stop with base-R errors such as "subscript out of bounds", loop on a footer claiming 2^56 entries, or overflow the stack), and page CRCs, page sizes, value counts and row counts are checked, with caps on rows and page size (options `rmoriedata.parquet_max_rows` and `rmoriedata.parquet_max_page_bytes`). It reads GZIP and ZSTD pages as well as Snappy, ZSTD through a Zstandard decoder in the package written from RFC 8878 (no dictionaries), so files written with `compression = "zstd"` by nanoparquet, arrow or DuckDB read with no other package; Snappy is decoded in C. Duplicate column names are kept apart with a warning. LIST columns are read as before. The writer writes GZIP by default (`compression = "snappy"` or `NULL` as before; its Snappy now compresses), keeps `NaN`, stores a CRC with every page, and refuses, naming the column, duplicate names, strings that are not valid UTF-8, list, complex, raw, `difftime`, `integer64`, matrix and data frame columns, dates and times out of Parquet's range or infinite, and pages over 2^31 - 1 bytes. Dates and times are written down to the whole day and millisecond as R prints them.
* Version kept in step with the Python package (1.5.4).

# morie 1.5.3 - 2026-11-01

* The SQL cache is SQLite only: morie no longer uses 'duckdb' (removed from Suggests). 'duckdb' 2.0.0
  has no CRAN binary for Intel Macs, so every check there compiled it from source for over an hour.
  The default cache (Parquet or .rds files) is unchanged; `morie_db_connect()` and `db_path =` open a
  SQLite file, and a `.duckdb` path left by an older version is named in an error instead of being
  opened. A DuckDB connection you open yourself can still be passed as `con =`.
* Version kept in step with the Python package (1.5.3).

# morie 1.5.2 - 2026-10-30

* The CKAN datastore readers (`morie_datasets_cpads(mode = "datastore_search")`,
  `morie_datasets_toronto_open_ckan_resource()`, `morie_datasets_montreal_ckan_resource()`,
  `morie_arsau_fetch_sidecar()` and the Toronto neighbourhood fetch) sent one request and kept
  its rows. A datastore serves at most its own cap a request, whatever `limit` asks (1,000 rows
  on open.canada.ca since late 2026, 32,000 on Toronto's and Montreal's), so a larger `limit`
  came back cut to the first page. They now read on with `offset` to `limit` rows or the total
  the datastore reports.
* Version kept in step with the Python package (1.5.2), which fixes the
  `morie` command in the .deb and .rpm packages.

# morie 1.5.1 - 2026-10-20

* The doubly robust difference in differences for repeated cross-sections (`morie_did_doubly_robust()`)
  gave a wrong influence function and so a wrong standard error: the comparison group's pre-period
  outcome regression entered with the wrong sign. It now takes the sign of Sant'Anna and Zhao (2020,
  Appendix B), as DRDID 1.4.0 corrected; point estimates are unchanged. The R arm also takes rmorie
  1.5.1's data capsules (`morie_capsule_*()`), the stat-bridge verify fix and the `gsrch` fix, and
  pins rmoriebricklayer v1.0.2 in `Remotes` (v1.0.0 there conflicted with rmoriedata's pin).
* Its version follows the Python package, which adds data capsules (`morie.capsule`). They sign
  with ML-DSA (`ML-DSA-44`, `ML-DSA-65`, `ML-DSA-87`) and XMSS (`xmss-sha256`) keys as well as
  `hmac`, in rmoriebricklayer's key, signature and attestation formats
  (`morie capsule keygen`, `morie capsule sign --scheme ...`): `cpsbndlvrf()` verifies bundles
  signed by morie and morie verifies bundles signed by `cpsbndl()`. An XMSS key shares
  rmoriebricklayer's used-index record, so neither signs an index the other has used.
* `morie_llm_login()` passes `accept_terms`, `affiliation`, `purpose`, `restricted` and the
  `supervisor_*` arguments to rmoriebricklayer 1.0.0 under its names (`accter`, `affil`, ...);
  they were refused as unused arguments.
* `morie_download()` returns the path, and errors when the live file and the Wayback Machine
  both fail (it returned `TRUE` or `FALSE`, and `FALSE` silently). `attempt_wayback = TRUE` looks
  a snapshot up; it switched the fallback off, so the CKAN file route never reached the archive.
* `morie_emissions_verify()` documents that any other file in the directory fails the
  `no_unlisted_files` check, and `morie_emissions_start()` points to `rmoriebricklayer::pqckg()`
  (there is no `pqc_keygen()`).

# morie 1.5.0 - 2026-10-19

* Needs rmoriebricklayer 1.0.0 and rmoriedata 0.4.0, and calls them by their new short names
  (`rmoriebricklayer::siuprs()`, `rmoriedata::mdload()` and so on).
* The citation gives the author's given names in full ("Ruhela VS").

# morie 1.4.5 - 2026-10-16

* When open.canada.ca is down, the survey PUMFs (CPADS, the Canadian Cannabis Survey, CSADS,
  CSUS) still load: the file URL of each resource is pinned, so the live file and then its
  Wayback Machine snapshot are tried without the portal's metadata API, and after that the
  data.rmorie.com mirror, used only when it matches the SHA-256 recorded for the original
  (2026-10-16: the portal timed out and its datastore answered 504).

# morie 1.4.4 - 2026-10-16

* A new data key needs the data access terms accepted first: `morie_llm_login()` (through
  rmoriebricklayer 0.5.14) shows the terms, asks `Do you accept ...? [y/N]`, and then asks for your
  name, organisation and why you need the data; the restricted tables also need a supervisor,
  department chair, director or coordinator. Pass them as arguments (`accept_terms = TRUE`,
  `name = `, `purpose = `, ...) or answer at the console.

# morie 1.4.3 - 2026-10-09

* Live progress in the long-running work, through rmoriebricklayer 0.5.13's
  `bricklayer_progress()`: the bootstraps (`morie_boot()`, `morie_boot_run()`, `morie_tsboot()`,
  `morie_bootstrap_sample()`), the honest causal forest and its bootstrap, the random forests,
  the DML cross-fitting (`morie_otis_irm_dml()`, `morie_dml_clustered()`,
  `morie_caus_dml_partial_lin()`), `super_learner()`, `morie_otis_aipw_superlearner()` and the
  ten-estimator OTIS run. The bar shows only when someone is watching (an interactive session,
  or `options(morie.progress = TRUE)`), after the work has run for a moment; nested work shows
  one bar, and `options(morie.quiet = TRUE)` silences it.
* Needs rmoriebricklayer 0.5.13 (its live progress bars and the language-model layer this
  release is built on) and rmoriedata 0.3.6; CI installs rmoriebricklayer from its v0.5.13
  tag, not a branch.
* Language models are not hosted any more: bring your own. In Python, `morie ask`, `chat`,
  `percy`, `models`, `config` and `doctor` (and `morie.llm.ask()`) use your own OpenAI-compatible
  server, then the first provider whose key is set (OpenAI, Anthropic, Google Gemini,
  OpenRouter, Groq, Together, Fireworks, DeepSeek, Mistral, xAI, Cerebras, Perplexity, Hugging
  Face, OpenCode Zen, Cohere, NVIDIA; `morie.providers`), then an Ollama server; Anthropic and
  Gemini are spoken natively. Keys and models are saved privately with
  `morie config set <provider>.key|.model` in the `llm.json` rmoriebricklayer's `rmbl config`
  reads too, and `morie config setup` asks for a provider, its key and its model. A provider
  with a key and no model says how to name one; `route = "hosted"` says the tier is retired.
  The R arm follows rmorie (through rmoriebricklayer's routes).
* `morie login` is for the curated tables at data.rmorie.com only, signing in at the data
  service's own `/auth`; every downloaded table is checked against the SHA-256 the manifest
  lists, and a restricted table (ICPSR, NCVS 38604, a2aj) says where to accept its terms. The
  bundled signed services document is the 2026-10-14 one (no language-model block in use).

* Every estimator now runs on the package's own code; the reference packages are used only by
  tests that check the numbers (the opt-in `backend =` of `morie_taphonomy_bhm()` and
  `morie_causal_weighting()`'s methods beyond glm/ps/cbps/ebal are the two exceptions you ask
  for by name). Newly native, each with tests against the package it replaces:
  `morie_roc_auc_score()` (pROC's thresholds and AUC), `morie_decision_tree_split()` (rpart's
  CART, surrogates included), `anova_table()` Type II/III (car::Anova), `morie_grid_search_cv()`
  and `morie_random_search_cv()` (caret's folds, draws and scores, with native lm, glm, ridge
  and glmnet learners), `morie_effects_emmeans()`, `_predictions()`, `_comparisons()`,
  `_slopes()` and `_tidy()` (emmeans, marginaleffects and broom for lm and glm),
  `morie_causal_impact()` (a Bayesian structural time series by Gibbs sampling, with
  CausalImpact's priors and summary), `morie_eg_coint()`, `morie_johansen_cointegration()` and
  `morie_ts_stationarity()` (urca's ADF, Johansen and a new KPSS), `morie_regime_switching()`
  (MSwM's EM), `storey_q()`, `estimate_pi0()` and the p-value combiners (qvalue, poolr),
  `jackknife()` and `morie_rsample_bootstraps()`, the superlearners' random forest, the
  Aldrich-McKelvey and blackbox scalings (basicspace), `morie_logit_separation()`'s LP
  (lpSolve), `morie_matching_estimate_propensity(model = "gbm")` (gbm with bag.fraction = 1),
  DBSCAN in the TPS clustering and rendering functions (dbscan, including points exactly eps
  apart), `gam_smoother()` (mgcv), and the pseudoinverse in the geron learners (MASS).
  Before, several of these gave different results depending on which packages were installed,
  and some stopped when one was missing. The fairness GAN functions no longer require torch,
  which they never used.
* Changed results and shapes: `morie_rsample_bootstraps()` returns a `morie_bootstraps` data
  frame; `morie_effects_emmeans()` a data frame shaped like emmeans' summary;
  `morie_regime_switching()` returns the log-likelihood (not its negative) and n smoothed
  probabilities; `storey_q()` estimates pi0 over a lambda grid by default, as qvalue does;
  `n_effective_tests()` rounds down as poolr does; the CV searches report the chosen
  candidate's score (the regression score was the worst one before).
* DBSCAN's neighbour search uses a grid of eps-sized cells in one to three dimensions:
  30,000 points cluster in about a second instead of half a minute.
* New native estimators, written in R with no outside package: `morie_lmm()` (linear mixed
  models as `lme4::lmer`, with `nlme::lme`'s `random =` form and containment degrees of
  freedom), `morie_glmm()` (binomial and Poisson GLMMs by the Laplace approximation, as
  `lme4::glmer`), `morie_gam()` (thin plate and cubic regression splines with GCV, UBRE or
  REML smoothness selection, as `mgcv::gam`), `morie_rq()` (quantile regression by
  Frisch-Newton interior point or Barrodale-Roberts, with nid, iid, kernel and bootstrap
  standard errors, as `quantreg::rq`) and `morie_nls()` (Gauss-Newton and Levenberg-Marquardt,
  as `stats::nls`). Each has `print`, `summary`, `coef`, `vcov`, `fitted`, `residuals` and
  `logLik` methods, and tests that check it against the reference package when that is
  installed. Mixed models factor one small block per group level (a Schur complement
  handles a second grouping factor) instead of a dense n x n matrix, so a model that took
  14 s with the previous dense code takes about 1 s; a two-smooth GAM on 10,000 rows takes
  under a second.
* Install routes: rmoriebricklayer and rmoriedata now come from r-universe everywhere
  (README, INSTALLATION.md, the Sphinx install pages, `install.sh`, and `morie r-install`).
  The docs said they were on CRAN, where both lag several releases, and `install.sh`
  installed them from there. Every `install.packages()` call names `repos`, because under
  `Rscript` there is no mirror chooser and a bare call stops with "trying to use CRAN
  without setting a mirror". The GitHub fallbacks use `upgrade = "always"`, so an older
  companion already installed is replaced instead of kept.
* The R routes lead with pak (download progress, compiler output hidden unless a build
  fails, named packages upgraded to the current release); `install.packages()` and remotes
  stay as the fallback, which `install.sh` and `morie r-install` take on their own when pak
  cannot be installed. On macOS, CRAN's R uses r-universe's binaries; Homebrew's R builds
  from source.
* This package's README no longer offers `install.packages("morie")` from r-universe,
  which publishes no `morie` package; it installs from source or from GitHub at the tag.
* `morie_llm_detect_provider()` no longer picks an Ollama server with nothing pulled:
  `morie_llm_probe_ollama()` is TRUE only when the server answers and has a model (one
  pulled, or `OLLAMA_MODEL` set), so the automatic route goes on to the next route instead
  of to an Ollama that can only fail. The same fix landed in rmoriebricklayer and in
  morie's Python side.

# morie 1.4.2 - 2026-10-08

* Atmospheric dispersion, after rmoriebricklayer 0.5.10's stress test (the formulas are
  shared): `AdvectionDiffusion2d()` documented a stability criterion that was false (cfl
  below 1 and diffusion number below 1); the explicit upwind-plus-FTCS scheme needs
  `|u dt/dx| + |v dt/dy| + 2 (kx dt/dx^2 + ky dt/dy^2) <= 1`, and a run outside it reached
  10^10 from a unit pulse while reporting itself stable. The bound is returned as
  `stability_number` and `stable`; a call outside it is taken in enough sub-steps of a
  smaller `dt` to satisfy it (reported as `substeps` and `dt`, with a warning), so the field
  is a solution over the same physical time rather than an explosion.
* Physical guards throughout the dispersion functions: emission rates, masses, heights and
  distances non-negative, wind speed, travel time and grid steps positive, `n_images` a
  whole number (2.5 was truncated silently), the stack hotter than the air for Briggs' rise
  (a cooler stack returned NaN), `x0` and `y0` single numbers (a vector doubled `mean_x`),
  a warning when the release is above the mixing height. `GaussianPlume(q = -100)` returned a
  negative concentration, `u = 0` returned Inf, `GaussianPuff(t = -100)` a negative one and
  `PgSigmas(-500)` a negative sigma.
* Emissions tracking places a run offline: after `MORIE_COUNTRY_ISO` and the geolocation
  lookup, and whenever the lookup is skipped (`MORIE_EMISSIONS_OFFLINE`) or fails, the
  system time zone is mapped to its country through the IANA zone tables (every zone of
  `zone.tab` plus every alias in `backward`, 549 names) and then the locale's territory,
  before falling back to the world average. Two-letter codes are mapped to the energy
  table's three-letter codes through the full ISO 3166 list instead of a hand-picked map of
  thirty countries.

# morie 1.4.1 - 2026-10-07

* Tests: the Wayback fallback test pinned the reachability probe as well as the
  snapshot lookup. It asserted the "no snapshot" message and so failed whenever the
  machine running it could not reach archive.org (the 1.4.0 CI runners). Both
  messages are now asserted with the probe mocked; no test touches the network.
* `pull --out DIR`, a directory: says "cannot write DIR: it is a directory" without R's
  "not a regular file" warning ahead of it; a file it cannot open is reported once, by
  the error that names the cause.

# morie 1.4.0 - 2026-10-03

* **Security: `morie_crypto_hybrid_encrypt()` and `morie crypto (R) encrypt` now keep files private.**
  The R package still wrote the 1.3.x container, whose wrapping key was derived from the KEM ciphertext
  and the public key alone (the shared secret was computed and discarded), so anyone holding the
  file and the PUBLIC key could open it. The wrapping key now comes from
  `HKDF(shared_secret || kem_ct || pk)` behind the 1.4.0 marker `MORIEHYB 0x02`, the same bytes
  morie writes: rmorie and morie open each other's files, and a 1.3.x file still opens, with a
  warning to encrypt it again. Files encrypted with rmorie 1.3.x or an earlier 1.4.0 build should
  be encrypted again. `morie_crypto_hybrid_container_version()` tells the two apart.
* `morie crypto (R) keygen --output DIR` writes marked key files (`MORIEPK`/`MORIESK`, as morie) and
  the secret key owner-only (mode 600; it was world-readable), and refuses to replace an existing
  secret key without `--force`. `decrypt --key` takes a `.moriesk` file as well as a keystore name
  (a key pair from `keygen --output` could not decrypt anything); `encrypt` and `decrypt` take
  `--out` and refuse to overwrite an existing file without `--force`; the wrong kind of key file,
  a missing one and a 1.3.x public key are each refused with their own message.
* `morie_mrm_estimate_causal_effect()`'s consensus standard error is the weighted mean of the
  estimators' standard errors. It pooled them as independent studies (`sqrt(1 / sum(w))`), but all
  four run on the same rows, so the interval was about half as wide as it should be: in 300
  simulated data sets (n = 500, true effect 0.8) its 95% interval covered the truth 70% of the time
  (morie's run); it now covers 96%.
* `morie_matching_att_matched()` counts a control matched to several treated units once per pair
  squared (Abadie and Imbens 2006), not once per pair: with matching with replacement its interval
  covered the truth 83% of the time in the same simulation; it now covers 93% (95% in morie). With
  every control used once the standard error is unchanged.
* Citations without a title now carry the publisher's title, and the citation gate also catches a
  reference written "Author (year), \emph{Journal} ...", which it had missed.
* `morie_mrm_estimate_causal_effect()`'s matching estimate matches with replacement and takes the
  ATT from the matched pairs. Without replacement, when controls were no more numerous than treated
  units, nearly every control was used and nothing was balanced: on a simulated design with true
  effect 0.8 it returned the unadjusted difference, 1.13, while IPW, AIPW and DML gave 0.85; it now
  gives 0.92, the same ATT and standard error as the Python package to ten decimals.
* SIU `police_service` is the service of the subject officials, read from the director's analysis
  (the package's SIU core, as in rmoriebricklayer 0.5.5), not the force that notified the SIU.
* Research: four new problems join the Lean-backed programme, each with its R function and
  tests. `morie_meta_random_effects()` and `morie_meta_dl_bias()` (pooling evaluations:
  the DerSimonian-Laird truncation is biased upward under homogeneity and the random-effects
  variance is never below the fixed-effect one, `Research.P13`); `morie_logit_separation()`
  (complete or quasi-complete separation makes the logistic likelihood climb without a
  maximiser, the Baldus proportionality-review logit, `Research.P5`);
  `morie_bounds_confidence()` (Imbens-Manski intervals for partially identified sentencing
  effects, `Research.P11`); `morie_cheeger_bound()` (the conductance of a hot-spot set
  bounds the spectral gap of the street graph, `Research.P3`). The Python package carries
  every research function at parity.

* Research: seven more problems join the Lean-backed programme, each with its R
  function and tests: Duncan-Davis bounds (`morie_ecological_bounds()`,
  `Research.P12`), monotone treatment selection (`morie_sentence_effect_mts()`,
  `Research.P11`), the extinction probability of a near-repeat chain
  (`morie_contagion_extinction()`, `Research.P10`), judge-leniency designs and what the
  Wald ratio identifies (`morie_judge_iv()`, `morie_judge_iv_population()`,
  `Research.P14`), the Oaxaca-Blinder decomposition of a sentencing gap with both
  references and the interaction (`morie_disparity_decomposition()`, `Research.P15`),
  Little's law on a court docket (`morie_court_backlog()`, `Research.P16`) and the
  incapacitation identity with its marginal year (`morie_incapacitation()`,
  `Research.P17`), and selective labels for release rules (`morie_selective_labels()`,
  `Research.P18`), and regression to the mean at selected hot spots
  (`morie_regression_to_mean()`, `Research.P19`).

* Datasets: the fourteen Health Infobase tables (CPADS, CSADS, CSUS) download from
  the portal and fall back to the copy at data.rmorie.com (`hib/...` keys); the three
  OTIS research environments are fetched from data.rmorie.com as R objects
  (`morie_load_dataset("otisfin")` returns the environment); the Ontario correctional
  institution locations join the catalog as `otisloc`. The message for a missing
  own file now says what it means.

# morie 1.3.9 - 2026-10-01

* Command line, from a hostile QA pass: the launcher works under R 4.6 (which
  keeps `--args` in `commandArgs()`); `rmorie pull` keeps what it fetches under
  the user cache directory, so later `run-module`, `pipeline` and `selftest`
  runs use the real PUMF; `run-module` without `--output-dir` writes under
  `morie-output/NAME`; `VERB --help` describes the verb instead of running it;
  `verify` checks CSV tables; `ask` exits 1 when no provider answered and names
  a model nobody serves; `login --token` refuses a key the gateway rejects;
  `doctor` distinguishes a rejected key from an unreachable gateway;
  `analyze` exits 1 on an error payload; `sample --n` and missing files are
  reported in words; `edit` no longer creates a file when there is no editor.
* Statistics: `morie_chi_square_test()` gains `correct =` (Yates is now a
  documented choice; Cramer's V uses the uncorrected statistic);
  `morie_linear_regression_ols()` treats a constant column you supply as the
  intercept and keeps standard errors aligned; `morie_matching_nearest_neighbor()`
  warns that 1:1 matching without replacement estimates the ATT on the
  matchable subset when controls are scarce (pass `replace = TRUE`);
  `morie_estimate_aipw()` defaults to `outcome_model = "auto"` (logistic for a
  binary outcome) in both arms; the `causal-estimators` module reports
  influence-function and bootstrap standard errors instead of values about
  165 times too small; AIPW, Kaplan-Meier and the E-value refuse missing or
  invalid input in words. The package's JSON class is `morie_json`, so loading
  jsonlite no longer prints an S3 override notice.

* Every download draws a live progress bar (percent, size, rate) on a
  terminal and prints milestone lines in a log: the catalog files, bootstrap
  weights, StatCan tables, Wayback copies and the curated tables at
  data.rmorie.com. `options(morie.quiet = TRUE)` silences it; the command line
  turns it on, R sessions show it when interactive.

* `morie_hosted_manifest()`, `morie_hosted_datasets()`,
  `morie_load_hosted_dataset()`: the curated tables at data.rmorie.com,
  opened by the stored MORIE key; `morie_load_dataset()`, `morie_list_datasets()`
  and `rmorie pull` accept their `db/table` keys. `rmorie pull --all`
  downloads the whole catalog; `--dataset KEY` on `run-module`,
  `run-modules` and `pipeline`.
* `.cpads_default_csv()` falls back to rmoriedata's synthetic CPADS PUMF when
  the real one is not checked out; `selftest` skips only when neither exists; the
  first-paper template ships; ASCII-only sources; lint-clean lines.

# morie 1.3.8 - 2026-10-01

## Command line: every Python verb has an R twin

* `explain`, `inspect`, `verify`, `profile-dataset`, `sample`, `run-modules`,
  `pipeline`, `emissions`, `verify-pollution`, `percy` / `agent`, `chat`,
  `selftest`, `tutorial`, `generate-template`, `update`, `crypto`, `ingest`,
  `download-bootstrap`, `exec`, `edit`, `percysuits`. `verify-earth-engine`
  says it lives on the Python side.

## Pollution -> health

* `morie_envhealth_crf_pm25()` / `_no2()`, `morie_envhealth_attributable_fraction()`,
  `morie_envhealth_mortality_displaced()`, `morie_envhealth_burden()`,
  `morie_envhealth_sensitivity()`, `morie_envhealth_equity()`,
  `morie_envhealth_burden_by_fsa()` and `morie_verify_pollution()`: the
  Python `morie.envhealth` module, formula for formula, with the citations.

## Compute emissions with provenance

* `morie_emissions_start()` / `_stop()` / `_track()`: the CodeCarbon method
  (TDP x utilisation + RAM, IEA grid intensity via
  `morie_emissions_carbon_intensity()`), a C++ background thread sampling the
  kernel's CPU counters, the same `emissions.csv` layout as the Python
  package, and a bricklayer capsule per run (`emissions_manifest.json` plus a
  signed `capsule_bundle.json`) that `morie_emissions_verify()` checks.
  `rmorie pipeline` tracks and seals its runs.

# morie 1.3.7 - 2026-10-01

## Command line

* New verbs: `list-modules`, `run-module NAME [--output-dir DIR] [--cpads
  FILE]`, `list-datasets`, `pull KEY [--out FILE.csv]`, `cheatsheet`, and
  `provider set --base-url URL --key KEY [--model NAME] | show | unset`.
  `morie_module_names()` lists the CPADS modules.

## Your own model

* `morie_llm_provider_set()`, `morie_llm_provider_show()` and
  `morie_llm_provider_unset()` attach any OpenAI-compatible endpoint; the
  setting lives in the credentials file shared with the Python package and the
  provider chain and `models` use it. `LLM_API_BASE_URL`, `LLM_API_KEY` and
  `MORIE_API_MODEL` take precedence.

# morie 1.3.6 - 2026-10-01

* Version lockstep with the Python package's 1.3.6 hotfix. No change to the R
  package.

# morie 1.3.5 - 2026-10-01

## CRAN follow-ups

* No example line renders wider than 100 characters; the
  `morie_load_dataset()` example reads the built-in copy first, and the
  Hawkes examples fit 400 and 500 events. `research/` stays in the repository
  and out of the tarball.

## Continuous integration

* The command-line tests run under covr. testthat runs in one process under
  covr and on Windows, where a parallel worker died with an access
  violation. On R-universe's R-oldrel macOS x86_64 runner the test files run
  inside a 10-minute budget (`MORIE_TEST_BUDGET_SECONDS`) so the check fits
  its 60-minute cap; every other platform runs the whole suite.

# morie 1.3.4 - 2026-09-30

## See what you can ask

* `morie_llm_hosted_models()` returns the models the hosted tier offers
  your key, with the default `morie_llm_ask()` would use as an attribute.
* `rmorie models` prints that list (default marked) and the local Ollama
  server's models; `rmorie doctor` names them on its hosted line; `rmorie
  ask --model NAME PROMPT` picks one for a single call.

## Bayesian optimisation

* `morie_bayoptr()` could stop with "non-finite value supplied by optim":
  far from any improvement the expected-improvement closed form rounds to
  a subnormal of either sign and optim's L-BFGS-B line search choked on
  it. EI and PI are now exactly zero below the double minimum, and a
  polish that fails leaves the unpolished candidate in the race instead
  of ending the run. The documented example returns the same optimum as
  the Python arm.

## SIU manifest and README

* `morie_siu_index(lang = "en")` and `lang = "fr"` returned an error: the
  shipped `siu_drid_manifest.csv.gz` carried the column as `X_language`
  (written through `check.names = TRUE` in an earlier build) while the
  code reads `_language`. The shipped file is regenerated with the
  rmoriedata header and the reader normalises the old name; the manifest
  holds 2,532 English and 2,217 French reports.
* The README's SIU examples define `df` (`morie_siu_reports()`, the
  reviewed corpus from rmoriedata) before using it, quote the real
  language counts, and say what the outputs-manifest example expects.
* `morie_siu_audit_columns()` drops blank and `NA` case numbers before
  auditing: 628 of the 5,157 reviewed reports carry no parsed case number,
  so sampling the corpus used to spend audit calls on empty strings.
* `morie_llm_ask()` without a reachable model now explains how to enable
  one, including the hosted tier (`morie_llm_login()`, `rmorie login`),
  instead of listing Python commands.

# morie 1.3.3 - 2026-09-30

## Release hygiene

* The hosted-model fallback test
  allows its (mocked) probe under `R CMD check`, which parks network
  probes by default. 1.3.2 was tagged before its check finished and was
  never submitted to CRAN; 1.3.3 is that release with the two fixes.

# morie 1.3.2 - 2026-09-30

## Hosted LLM tier

* `morie_llm_ask()` falls back to the MORIE hosted tier at
  `https://llm.rmorie.com` when no local Ollama answers. Sign in once with
  `morie_llm_login()` (GitHub device flow), `morie_llm_login(email = )`
  (a 6-digit code sent to the address), `morie_llm_login(email = ,
  to_email = TRUE)` (the key itself mailed to the verified inbox) or
  `morie_llm_login(token = )` (a key obtained elsewhere, probed once).
  `morie_llm_logout()` forgets it. The key lives owner-only in
  `$XDG_CONFIG_HOME/morie/credentials.json`, shared with the Python
  package; `MORIE_HOSTED_KEY`, `MORIE_HOSTED_BASE_URL` (`"off"` disables
  the tier; an empty value also does on POSIX) and `MORIE_HOSTED_MODEL`
  override it. When the gateway no longer lists the requested model the
  first model it does list is used, so a model retired upstream cannot
  turn every request into an error. `morie_llm_probe_hosted()` reports
  the tier; the probes consult their cache before touching the network.

## Command line inside the package

* `morie_cli()` dispatches `login`, `logout`, `doctor`, `ask`, `analyze`,
  `version` and `help`; `inst/bin/rmorie` is the launcher and
  `install_cli()` links it onto your PATH (an `rmorie.cmd` wrapper on
  Windows). `rmorie login --email you@example.com --to-email` and
  `rmorie login --token` mirror the R functions above.

## Policing, public safety and search

* Police operations research: the hypercube queueing model
  (`HypercubeQueue()`) and the square-root law of patrol travel distance
  (`SquareRootLaw()`).
* Search theory for search and rescue: lateral range curves, probability
  of detection under the inverse-cube and other sweep models, and the
  optimal circular search (`LateralRange()`, `SearchPod()`,
  `OptimalCircularSearch()`).
* Calls-for-service staffing: Erlang C, staffing requirements at a target
  service level, shift schedules, relief factors and the Wilson-Weiss
  obligated-time model (`ErlangC()`, `StaffingRequirement()`,
  `ShiftSchedule()`, `ReliefFactor()`).
* CrimeStat journey-to-crime, the circle hypothesis, risk terrain
  modelling, the Crime Severity Index, combat models, Massey-Denton
  segregation indices and 2SFCA / Gaussian accessibility.
* The native SIU core with the model-agnostic reading panel and the `siu`
  CLI; SIU case-to-decision summaries are Kaplan-Meier; the Lakner
  stock/flow measures in the MRM.

## Spatial statistics

* Weights and lattice autocorrelation: contiguity, regime and block
  weights, lag and error operators, rho bounds, Geary's C, Getis-Ord G and
  local G*, local and bivariate Moran, Lee's L, join counts, Moran
  eigenvector filtering, correlograms, permutation tests and
  semivariograms (the earlier placeholder versions of these families were
  replaced by the real methods).
* Spatial regression: SAR, SEM, SDM, SAC and SLX diagnostic front ends
  (Jacobians, LM and Rao score tests, impacts, bootstraps), spatial Durbin
  ML, S2SLS, GS2SLS and KP-HET, the spatial J-test, spatial quantile
  regression, spatial probit and logit by GHK simulated ML, spatial-lag
  Poisson, NB, ZIP and ZINB with impacts and overdispersion tests,
  fixed- and random-effects spatial panels with a dynamic ARX, Bayesian
  SAR samplers, GWR, multiscale GWR with corrected inference, GTWR and
  Gaussian hidden Markov models.
* Kriging and simulation: Bayesian, area-to-point, nonstationary, GA,
  empirical Bayesian, probability, filtered and indicator kriging;
  cokriging through the linear model of coregionalisation in any
  dimension; Vecchia, NNGP, tapered, sparse-GP and fixed-rank kriging;
  space-time variograms, kriging and cokriging including the Porcu
  quasi-arithmetic and diffusion covariances; sequential Gaussian and
  indicator simulation, turning bands, LU/Cholesky, spectral and
  circulant-embedding fields, p-field, SNESIM, FILTERSIM and direct
  sampling; nested covariance model selection.
* Point processes: log-Gaussian Cox, Thomas and area-interaction
  processes, Berman-Turner fits, Abramson intensity, space-time K, L, G
  and J functions, mark correlation and variogram tests, Ripley's
  translation correction, Voronoi residuals, STARMA space-time models
  with forecasts and portmanteau tests, space-time G*, tensor and wavelet
  decompositions.
* Spatial machine learning and epidemiology: spatial cross-validation,
  penalised, quantile, forest, boosting, SVM and stacked spatial
  learners; GCN, SGC and GAT layers; FPCA and persistence landscapes;
  spatial GLMMs by Laplace; BYM2, Leroux, CUSUM, prospective scan,
  ecological regression, wombling, kernel relative risk, spatial SIR,
  frailty and cure models; Fay-Herriot and BHF small-area EBLUPs.
* Geometry, grids and sampling: SKATER, REDCAP, AZP and max-p
  regionalisation, Delaunay and 3-D Voronoi, alpha shapes, natural
  neighbour interpolation, marching-squares contours and bands, polygon
  overlay, projections and datum transformations, square, hexagonal and
  Coons grids, random, hexagonal, adaptive-cluster and declustered
  sampling designs, spatial block and stationary bootstraps.

## Political science

* R arms for the fifteen spatial voting models; roll-call cohesion and
  party influence; logistic and EM ideal points (`emIRT::binIRT`) and a
  Philox Gibbs sampler for the CJR model; the W-NOMINATE fit and the
  BLACKBOXT transpose scaling; majority tournaments (Condorcet, top cycle,
  uncovered set, Banks set, Copeland, Borda), the exact yolk, agenda
  setting, power indices, nucleolus and kernel; party competition
  (Hotelling-Downs, valence, entry, bargaining, committees, PUNE),
  voter utility and vote probability models, polarisation measures,
  optimal cutting lines, the Gelman-King incumbency advantage, seat
  allocation, issue salience and panel binary choice.

## Optimisation and operations research

* BFGS, L-BFGS-B (Byrd, Lu, Nocedal and Zhu), Nelder-Mead, sequential
  quadratic and linear programming, and twelve population metaheuristics
  on Philox streams; linear assignment, TSP, p-median, p-centre, maximal
  and set covering, facility location, transportation, Clarke-Wright and
  time-window, multi-depot, pickup-delivery, periodic and
  stochastic-demand routing, the Chinese postman, constrained quadratic
  utility maximisation and the VCG mechanism.

## Statistics from the bookshelf

* Hastie, Tibshirani and Friedman: ridge, lasso, LAR and forward
  stagewise, PCR, regression trees, gradient and K-class boosting,
  AdaBoost, additive models, MARS, projection pursuit, hierarchical
  mixtures of experts, flexible and mixture discriminant analysis, curds
  and whey, supervised principal components, archetypes, principal
  curves, product-density ICA, graphical models and the Ising MLE, with
  the model-assessment chapters.
* Wilcox robust methods, the Bilder categorical-data book (complete),
  Hedderich, the Morin probability results, MacKay's coding results,
  Rangayyan's physiological signal processing, Schabenberger-Gotway,
  Wasserman, Gibbons, twenty-three closed-form distribution families,
  the power-analysis modules rebuilt on exact power functions,
  acceptance sampling, Bonett-Wright sample sizes, Kenward-Roger,
  parametric AFT models, RMST and weighted log-rank tests, panel
  diagnostics (Pesaran CD, Wooldridge, Baltagi-Li, Conley HAC), the
  serial-correlation linear mixed model, robust LDA, Rosenbaum
  amplification and design sensitivity, the truncated-product and submax
  tests.

## Causal inference against the reference packages

* Matching balance equals cobalt and the Abadie-Imbens SE equals
  Matching; sensitivity analysis equals EValue, sensemakr, konfound and
  tipr; TWFE and event-study DiD equal fixest; staggered DiD aggregation
  is `did::aggte`; synthetic DiD is synthdid's estimator; fuzzy DiD is
  the Wald-DiD 2SLS; the wild cluster bootstrap follows boottest; RD
  bandwidths, bias correction and the density test equal rdrobust and
  rddensity; IV standard errors, GMM, Anderson-Rubin and IV probit match
  ivreg; honest sensitivity is the Rambachan-Roth set; the Kitagawa
  instrument-validity test and the CLR precision correction are real.

## Other estimators verified against R

* GEE, ICC, repeated-measures and unbalanced two-way ANOVA, Lin's CCC,
  Dunnett, Fleiss and partial correlations, survey estimators and the
  design-based GLM, JK1 and JKn replicate weights, raking calibration,
  `boot::boot.ci` intervals, DeLong's AUC interval, `cox.zph`,
  concordance tie rules, Hommel and q-value pi0, influence measures, PPS
  sampling, SMO support-vector machines, Little's MCAR test and Rubin
  pooling, and upper-tail p-values taken from `lower.tail = FALSE`
  throughout.

## Clustering, networks and symbolic computation

* Affinity propagation, CLARANS, CURE, DIANA, CHAMELEON, DENCLUE, FLAME,
  growing neural gas and consensus clustering; Leiden rewritten to Traag
  et al. (2019), Girvan-Newman, Infomap, walktrap and label propagation;
  a CDCL SAT solver, DPLL(T) and linear-chain CRFs; symbolic regression
  with a Pareto front, symbolic calculus and the Risch algorithm, Jordan
  form and Galois groups.

## Environmental, earth and life sciences

* Climate indices and atmospheric dispersion, hydrology, forestry,
  FRAGSTATS landscape metrics, soil processes, the marine module,
  multispectral imaging, Berkeley Earth averaging, species distribution
  and home range, wildlife ecology and animal movement; SMILES and SMARTS
  chemistry with drug-likeness and PAINS filters, DSSP, MUSCLE alignment,
  read assembly and disorder prediction.

## Criminology research program

* The open-problems ledger (`research/LEDGER.md`: the dark figure of
  crime, contagion and branching ratios of self-exciting crime processes,
  ecological correlation, the recording map behind downgrade-and-caution
  rises, sentencing bounds under contamination, concentration, fairness
  and deterrence) is implemented as `morie_*` functions with
  Philox-seeded simulations that the Python arm replays exactly, and the
  identification results are machine-checked in Lean 4 under
  `research/lean/` (176 theorems), next to the MRP proofs of the VSR
  paper (38 theorems).

## Tests behind every export

* Every one of the 5,031 documented exports has a test that recomputes
  its value in the test body; placeholder implementations that returned
  fabricated numbers were replaced with the real methods, family by
  family, and the few that remain raise an error naming the missing
  method. The coverage job runs the tests and the examples on separate
  runners.

## Windows

* `Replaypack()` writes its canonical text through a binary connection so
  the bytes on disk equal the digested text on every platform. The
  hosted-tier off switch works on Windows (`"off"`), where an empty
  environment variable is dropped.

## Security

* The OllamaFreeAPI provider tier was removed: it sent prompts to anonymous
  volunteer Ollama servers found through a public registry. Its place in the
  chain is taken by the hosted tier above, which is authenticated and
  rate-limited, and the chain is now Ollama, hosted, Gemini, an
  OpenAI-compatible endpoint, OpenAI, then the local fallback.

## Parameters that were accepted and not read

An AST scan over the package found defaulted arguments never referenced
in their bodies. Those documented as no-ops are unchanged; the rest now
act: `cramers_v()` carries a noncentral chi-square interval at
`confidence`, `random_effects_meta()` implements `method = "PM"` and
`"REML"`, `link_test()` fits `model_type = "logistic"`,
`morie_rdd_plot_data()` returns the local fits (`cutoff`, `p_local`,
`bandwidth`, `kernel`), `morie_rdd_sharp()` bootstraps by `cluster`,
`morie_rdd_bandwidth_rot()` reports both sides of `cutoff`,
`morie_weights_greg()` iterates to `max_iter`,
`morie_matching_att_matched()` weights by the named column,
`morie_matching_abadie_imbens_se()` divides the reuse count by
`n_matches`, `morie_brunner_munzel()`, `morie_iv_anderson_rubin()`,
`Landmark()` and `Aftfit()` use `alpha`, the ingest helpers send
`user_agent`, `morie_bayes_lm()` honours `stop_on_convergence`, and
`morie_spatial_voting_aldrich_mckelvey()` refuses `n_dims != 1` instead
of ignoring it.

## Two-proportion test

`mrm_twoprop_test()` with no events (or nothing but events) in both arms
returns chi-square 0 with p = 1 and warns, instead of NaN from
`chisq.test()`. This is morie's own convention (the limit of two
identical arms), the same one the Python arm adopted in 1.3.2, so the
two arms agree again on degenerate tables.

## Examples

Every example that needs a Suggests package is guarded on
`requireNamespace()`, as in rmorie (158 examples; a check cell without
CausalImpact failed on `morie_causal_impact()`).

## Missing values

`morie_fairness_gini()` is `NA` with a warning and an "undefined"
interpretation when a value is missing or non-finite (it returned 0,
"relatively evenly spread"). `morie_tox_left_censor_impute()` no longer
counts `NA` as below the detection limit: it stays `NA`, is left out of
`fraction_censored`, and is reported as `n_missing`. Same change in the
Python arm.

## Spatial voting

Every `basicspace` call (`morie_spatial_voting_aldrich_mckelvey()`,
`morie_spatial_voting_blackbox()`, `morie_spatial_voting_bayesian_am()`)
is gated on a double matrix with at least two rows and two columns:
basicspace 0.25's Fortran writes past its arrays on a single-row or
single-column input and the process dies later (valgrind). Thin inputs
take the native path.
`morie_spatial_voting_aldrich_mckelvey()` reaches basicspace as documented:
it passed `missing = NA`, which basicspace rejects, so every call had
taken the fallback. **Its numbers change**: the stimulus positions are
now basicspace's, standardised to mean 0 and sd 1. On data with structure
to recover the two engines agree closely (stimuli correlate about 0.97,
intercepts 1.00) but not exactly; on structureless noise they do not
agree at all (0.04), as nothing constrains either. The respondent
intercepts and slopes are the per-respondent regression of the
placements on those positions on either engine, so they are defined for
every respondent; basicspace reports them only against a self-placement,
which this function does not take, and a 1-7 scale had given all-`NA`
respondent parameters. Non-finite stimuli from basicspace fall back to
the native solver.

## Clustering

`predict.morie_cluster()` computes the n x k distances to the centroids
directly. It built the full (n + k)^2 distance matrix and kept n x k of
it: 6 s and 2.8 GB at n = 10,000 for a 4 ms job, and out of memory at
n = 20,000. `morie_cluster()` gains `iter_max` for the k-means iteration
cap.

# morie 1.3.1 - 2026-09-21

## Canadian legal data: A2AJ and CanLII clients

Seven `morie_ingest_a2aj_*()` functions cover the A2AJ Canadian Legal
Data corpus (about 226,000 court and tribunal decisions and 27,000
statutes and regulations, maintained by Access to Algorithmic Justice at
Osgoode Hall and Toronto Metropolitan University): `_coverage()` lists
what the corpus holds, `_search()` and `_fetch()` wrap the REST API,
`_download()` and `_load()` bring one court's Parquet file from Hugging
Face into a data.frame, `_citation_edges()` turns the cited-cases field
into an edge list, and `_gaps()` tabulates the courts the corpus does not
carry. Every record carries its `upstream_license`.

Eight `morie_ingest_canlii_*()` functions wrap CanLII's REST API for
those gaps (the Human Rights Tribunal of Ontario, the BC Human Rights
Tribunal, the Ontario Superior Court, Alberta, Quebec and the remaining
provinces): databases, per-court decision lists with date filters, one
decision's metadata, the citator (cited cases, citing cases, cited
legislation), and the legislation browse; `_case_id()` derives CanLII's
identifiers from a neutral citation. A free key is read from
`CANLII_API_KEY`.

The native Parquet reader now decodes three-level `LIST` columns (one
vector per row, `NULL` for a null list), which is how the A2AJ citation
network fields are stored; other nesting is still refused rather than
silently mis-counted. The `mrm-dataset-fetchers` vignette gains a
section on both sources.

## Fixes

* Twelve roxygen blocks in the R sources carried two `@examples`
  sections, so their Rd pages ran every example twice.

# morie 1.3.0 - 2026-09-20

## Design and measurement for small or under-enumerated subpopulations

Fifteen functions, in the Python arm and in the vendored R arm, for studies
whose target group is a small share of the frame, is reached by a design that
is not simple random sampling, or is imperfectly identified by the frame
itself. The three problems compound, and the package previously covered only
the estimators, not the planning. Every value is verified against rmorie 1.3.0
to 1e-10.

Sample size and design: `morie_sample_size_proportion()` composes the finite
population correction, a design effect and a non-response inflation in that
order; `morie_sample_size_domain()` answers the question the estimators could
not, namely how large the whole sample must be for the subgroup to reach a
stated precision, dividing by both the subgroup share of the frame and the
rate at which the frame identifies it. `morie_deff_cluster()` and
`morie_neff_cluster()` give the clustering component of the design effect,
which multiplies with the weight component from `morie_design_effect()`.
`morie_oversample_factor()` returns the selection multiplier for a target
composition together with the weight-induced design effect it creates, so the
two are planned together rather than in sequence. `morie_screen_design()`
costs a two-phase screen for a rare group. `morie_alloc_optimal()` allocates
across strata with unequal per-unit costs, reducing to `Neyman()` when costs
are equal.

Weighting: `morie_rake()` performs iterative proportional fitting to known
margins, reporting convergence rather than assuming it.

Identification error: `morie_misclass_correct()` and `morie_misclass_count()`
implement the Rogan-Gladen correction, which recovers a prevalence from an
observed one when the classifier has known sensitivity and specificity. Where
group membership is recorded administratively rather than self-reported,
sensitivity below one biases every rate computed on the recorded counts.

Measurement equivalence: `morie_dif_sample_size()` sizes a differential item
functioning comparison, whose power is governed by the smaller group;
`morie_dif_delta_mh()` puts a Mantel-Haenszel odds ratio on the ETS delta
scale with its A/B/C classification; `morie_invariance_compare()` runs the
nested configural/metric/scalar sequence on chi-square, CFI and RMSEA;
`morie_irt_theta_se()` and `morie_irt_marginal_reliability()` report score
precision, which is worth reporting by group for the same reason DIF is.

New R vignette `subpopulation-design`, including the governance framework the
arithmetic sits inside.

## R arm dependencies

The R arm's DESCRIPTION now declares every package the vendored code calls.
`here` stays optional, and `cmdstanr`, which is not on CRAN, is no longer
declared where pak cannot resolve it.

# morie 1.2.5 - 2026-09-18

* `agent()` quotes every argument it hands to the CLI. Unquoted, a
  parenthesis in the task was a shell syntax error, a space split the task
  in two and a `;` ran the rest as a command. `task`, `model` and
  `backend` are validated, and a stub binary on `PATH` now exercises the
  branch the tests never reached.

Synced from rmorie 1.2.4's fixes of 2026-09-16 and 2026-09-17.

* `morie_safe_relabel()`, `morie_decode_labelled()`, `morie_transfer_verify()`
  and `morie_relabel_forensics()`: relabel by name only, decode labelled
  imports by code, verify an SPSS/Stata/SAS import against the source
  program's code book and frequency table, and name the mechanical step
  (alphabetical positional relabel, rotation, ...) that reproduces an
  observed permutation. The OHRC 2023 correction's four-way rotation is the
  documented case and the test fixture.

* `morie_marginals_verify()` and `morie_transfer_verify()` gain `strict`;
  with `strict = FALSE` a mismatch comes back as `ok = FALSE` with the
  `permutation` and `message` instead of an error, so
  `morie_relabel_forensics()` is reachable from the public path.
  `morie_audit_categories()` now flags leading/trailing (incl. non-breaking)
  whitespace, whitespace-variant duplicates, empty-string labels,
  missing-value sentinels stored as labels, and a reference level that is
  any of those. The identity permutation is reported as no permutation.
  The shared C++ `cor_pearson` is centred and clamped to [-1, 1].
* The greedy one-dimensional matcher refuses NA or NaN scores, a NaN
  caliper and a ratio below one instead of handing them to the sort,
  where a NaN comparator is undefined behaviour and corrupted the heap
  under the degenerate-input sweep.
* Two more process-killers from the degenerate-input sweep are R errors
  now: `morie_kernel_pca()` and `morie_spectral_cluster()` check the
  feature matrix before kernlab's C code sees it (an empty list or a
  zero-row matrix used to segfault), and `morie_install_extras()` refuses
  empty or missing package names instead of handing them to
  `install.packages()`.

## Every rmorie change since 9 September is here

The R arm had not followed rmorie since the 9 September merge. Its
sixty-seven commits since then are now reflected function by function:
269 function bodies replaced and 67 added across 69 files (the Gauss-Legendre
rule by Newton iteration, the propinf, abcgp, abcnnt, sarima, muzero, dqnv,
groebn, frwil, plcbsc and lbfgsm repairs, the Lakner stock/flow module,
scale-aware L-BFGS stopping with a preconditioner, sixty-five validation
messages that carried Python's `%r`, and the rest), with the tests that
rmorie added for them. Twenty-four helpers that only survived as dead
duplicates of their renamed successors are gone.

## Twenty-one modules that only rmorie had

`morie_lm()`, `morie_ml_*()`, `morie_ts_*()`, `morie_spatial*()`,
`morie_eda_*()`, `morie_distribution()`, `morie_cluster()`, the
`morie_taphonomy_*()` and `morie_tox_*()` families, `mrm_otis_stock_flow()`,
the nonparametric, RDD, spatial and statistics extenders, the Datasette
ingest, the agent and bricklayer bridges, the execution guard and the CLI
entry points now ship in this arm too, with their tests, and the optional
packages they reach for are declared in Suggests.

## Exports aligned with rmorie

Nine dot-prefixed helpers that had leaked into the export list
(`.hill_mle`, `.gh_pairwise_sq`, the `.siu_*` loaders and LLM bridges)
are internal again, and the bare aliases `morie_offlrl` and
`morie_sarima` are no longer exported: rmorie exports neither, and the
documented entry points are `offlrl()` and the public wrappers of the
SARIMA fitter. Two hundred and thirty-six exports arrive with the ported
modules.

## Three-way parity, verified

`ledger/wave3/run3.sh` now covers the sixteen September modules (`Bndcvr`
through `Rdmcbw`), `morie_lbfgsm()` and `mrm_otis_stock_flow()`: the
Python arm, this arm and rmorie agree on every recorded quantity to twelve
digits with falsifiable anchors.

## Functions that seed the RNG now leave the caller's stream alone

Two hundred and thirty-nine functions called `set.seed()` internally and
twenty-five called `morie_det_rng()` on their `deterministic_seed` path,
leaving the session's random stream replaced. Every site now seeds for the
rest of that call only and restores the caller's stream (or its absence)
on exit; seeded results are unchanged. `morie_det_rng()` itself still
seeds the session, which is its documented purpose.

## The compiled mean no longer overflows where base R does not

`morie::core::mean()` in `src/morie_core.h` summed naively (`rep(1e308, 3)`
gave `Inf`; `rep(1e120, 3)` was off by 1.4e104). It now uses base R's
extended-precision sum plus corrective pass with a running mean as the
fallback when the sum overflows on finite input; the header is identical
to rmoriebricklayer 0.5.1's. `morie_mean_cpp()` and `morie_var_cpp()` gain
`shared`: the bricklayer kernel when 0.5.1 or newer resolves, the vendored
copy otherwise.

## Non-finite propensity scores no longer abort optimal matching

Both exact optimal matching kernels refuse NaN or Inf scores with an error
naming the element instead of hitting a libstdc++ sort assertion.

## Undefined effect sizes and bootstraps warn

`morie_cohens_d()` warns on a zero or missing denominator;
`morie_bootstrap_ci()` warns on fewer than two observations.

# morie 1.2.2 - 2026-09-08

## The Rd manual builds again

The same Rd defects fixed in rmorie 1.2.2 were present here, and stopped
`R CMD Rd2pdf` from producing a manual:

* An apostrophe inside `\code{}` opens an R-style quoted string in Rd, so
  a transpose or a derivative swallowed the closing brace. 90 spans in
  `man/` and 38 in roxygen are now escaped as `\'`.
* `\[` and `\]` are not Rd escapes: 181 `\eqn`/`\deqn` blocks in `man/`
  and 184 in `R/` reached LaTeX as nested display-math delimiters, plus
  351 and 1,137 further lines elsewhere.
* 22 literal angle-bracket placeholders were emitted as raw HTML tags,
  and RFC 7464's record separator was a control byte that had decayed to
  U+FFFD, which pdflatex cannot typeset.

`R CMD Rd2pdf` now builds the full manual with no LaTeX errors.

Version stays locked to rmorie.

# morie 1.2.1 - 2026-09-08

## CRAN compliance: \dontrun becomes \donttest

CRAN's rule is that `\dontrun` marks an example the user *cannot* run --
missing software, an API key -- and that everything else belongs in
`\donttest`, because `\dontrun` prints a "# Not run:" warning that
misleads the reader. 182 example blocks were wrapped in `\dontrun` purely
because they reach the network, which is not a reason CRAN accepts: they
are runnable, they are already guarded with `try()`, and they degrade
cleanly offline. They are now `\donttest`.

`\dontrun` is kept in the handful of places it is correct: the Vertex
token/Gemini calls, the StatCan and NIBRS ingests that need an API key,
and `install_extras()`, which installs packages.

CI keeps its speed through `_R_CHECK_DONTTEST_EXAMPLES_: false` rather
than through misleading markup -- `--as-cran` executes `\donttest`, and
on a GitHub runner the network examples crawl against throttled services
until the job times out. CRAN's own machines decide for themselves; the
full example sweep runs on the test machine.

# morie 1.2.0 - 2026-09-08

## Native specializations: the dependency-light release

Locked to rmorie 1.2.0. Every estimator that delegated to a heavy runtime
dependency now has a native implementation, cross-validated against the
package it replaces. pandas, numpy, scipy, scikit-learn and statsmodels
no longer appear in a single import statement in src/ or tests/, and the
supply-chain lock shrank from 1,261 lines to 68 as a result. The
reference implementations that remain (DoubleML, matplotlib) are
cross-validation and plotting only, and live in requirements-parity.in
outside the lock.


## Wave 3: every ledger module implemented three-way

* The 567-module wave-3 ledger reports zero template stubs: each module
  has a Python arm, a morie R arm and an rmorie R arm, executed on
  identical inputs and compared key by key at twelve digits, with
  falsifiable anchors checked in every arm. 49 suites, 23,270 quantities,
  0 differing (2026-08-16).
* Nineteen modules are deliberately held with a written reason each
  (architecture-with-trained-weights, fabricated-by-construction, or a
  primary source that does not state the rule); none is shipped as a stub.

## Native JSON codec, complete (2026-09-02)

* `morie_jsonlt_*` is now jsonlite's whole public surface, written in base
  R and pinned to jsonlite byte-for-byte by `tests/testthat/test-jsonlt-parity.R`
  whenever jsonlite is installed (1,742 grid cases, 0 differences): every
  `toJSON()` option including `rownames`, `keep_vec_names`, `json_verbatim`,
  `always_decimal`, `time_format`, `UTC`, `no_dots`; jsonlite's number
  formatting (`num_to_char` / `modp_dtoa2` rounding, `digits = NA` and
  `I(n)`); the `fromJSON()` simplifier (record lists, matrices and
  higher arrays, `$date`, `_row`, `"NA"`-string vectors, `bigint_as_char`);
  yajl-layout `prettify()` / `minify()`; `validate()`; `serializeJSON()` /
  `unserializeJSON()` for every storage mode; `base64_enc/dec` (+url);
  `read_json` / `write_json` / `parse_json`; ndjson `stream_in` /
  `stream_out`; `rbind_pages`.
* The package's own readers route through this codec (`.morie_from_json`,
  `.s03json_*`), so no code path needs jsonlite at run time; jsonlite stays
  in Suggests for the parity test only.

## Native hash family (digest's surface, 2026-09-02)

* `morie_digest()`, `morie_hmac()`, `morie_make_raw()`, `morie_digest2int()`,
  `morie_sha1()` (with every class method) and `morie_aes()` reproduce the
  digest package's API and bytes: MD5, SHA-1, SHA-224/256/384/512, CRC-32,
  CRC-32C, xxHash32/64, MurmurHash3 x86_32 and Jenkins one-at-a-time in
  `src/morie_digest.cpp`, written from their specifications; AES-128/192/256
  in ECB/CBC/CFB/CTR. `serialize()` header skipping, `length`/`skip`
  windows, `raw = TRUE`, `seed`, `file = TRUE` and the error modes follow
  digest exactly. `tests/testthat/test-digest-parity.R` checks the
  published test vectors always and every routine against digest itself
  when it is installed. spookyhash, blake3 and xxh3 are not provided (no
  specification to implement from) and say so when requested.

## Documentation reconciliation (2026-09-01)

* `man/` and `NAMESPACE` are generated from the `R/` roxygen again. The
  docs marathon had written about 2,300 `\examples{}` blocks straight into
  `.Rd` files and hand-appended exports to `NAMESPACE`; both were lifted
  back into the sources (`@examples` on the function's block, exports
  only from `@export`), so `roxygenise()` reproduces the tree exactly.
* 25 human-written roxygen blocks had been orphaned above helper
  functions and were silently merged into the next helper's page (roxygen
  joins every `#'` line between two expressions). They are re-attached to
  the functions they document (`morie_estimate_aipw()`, `morie_mtr2sx()`,
  `morie_haldane()`, `.fit_propensity()` and others); the stray export
  names that the merge produced are gone.
* Documentation for the compiled entry points lives in `R/rcpp_docs.R`
  (documentation-only stubs); `R/RcppExports.R` is pure generated glue
  again, so `Rcpp::compileAttributes()` no longer deletes any docs.
* `morie` no longer pulls in 'jsonlite' or 'digest' through
  rmoriebricklayer: rmoriebricklayer 0.3.8 hashes with its compiled
  SHA-256 core and reads/writes JSON with a native codec. The stale
  `requireNamespace("jsonlite")` guard in `morie_fetch_tps()` is removed.

## Documentation marathon

* Every function definition in `R/` now has roxygen, an `.Rd` page and a
  `\value`; 0 unparseable pages, 0 `checkRd` findings. `@param` text is
  derived from the body and quotes its evidence. Executable `\examples`
  were added in execution-gated batches; network loaders use
  `\donttest{}` with real arguments. Gaps that remain are counted, not
  hidden.

## Fixed (found by executing paths that had never run)

* `changepoint_rjmcmc()`: the uniform stream returned the same number
  forever (rmorie), the birth/death slices used descending colons at
  k = 0, the interval search stopped one edge short, and the reverse-move
  probability indexed one entry low (log 0, births never accepted). The
  sampler is now byte-identical across the two R arms and mirrors the
  Python arm: same stream, same k posterior.
* `morie_survnnr_fit()`: backprop took an outer product against a nested
  list; the input activation was stored as `list(list(a))`.
* `mqtmpl` `method = "em"`: was a Haley-Knott regression on a genotype
  probability that ignored each individual's flanking markers (every row
  identical, LOD all NA). Now the Lander-Botstein EM the Python arm
  implements, per-individual backcross probabilities, cM positions;
  the three arms agree to 1e-10 on a shared anchor.
* Native Parquet reader: an OPTIONAL BYTE_ARRAY column read its own
  definition levels as its first string (`"d\001"`) and dropped its last
  row; the schema's repetition type now decides and 1-bit RLE/bit-packed
  levels are decoded and spliced (nulls become `NA`).
* `VERSION_INVENTORY.csv` regenerated (the drift check would have failed).

* Python `mqtmpl`: every Haldane call now converts centiMorgan positions to Morgans (the HMM, imputation and EM paths all passed cM to a Morgans-only function).

# morie 1.1.6 - 2026-07-22

## Patch release: republish with the 07-22 hardening baked in

PyPI wheels for 1.1.5 were correct, but the 1.1.5 sdist snapshot predated
the same-day hardening commits, so its bundled r-package sources were
stale. 1.1.6 republishes all artifacts from the fixed tree.

* StatCan WDS loaders: guard malformed/HTML responses, surface embargo
  messages ("The product is not released yet"), accept `v`-prefixed
  vector IDs with a clean error for non-numeric input.
* Shared TPS datetime parser `.morie_tps_parse_datetime()`: explicit
  per-format passes (ISO 8601 incl. `T`/millis/`Z`, US `m/d/Y` with and
  without `AM/PM` times). Fixes mixed-format vectors losing ISO entries
  (`as.POSIXct` with no format throws when any element fails, R >= 4.3)
  and the sample-CSV crash on Debian.
* `.morie_dataset_http_post_json()`: non-JSON service error pages now
  raise a clear error with a response snippet instead of a jsonlite
  lexical error.
* `morie_datasets_statcan_full_csv_url()`: HTML outage responses report
  `status=NULL` cleanly instead of crashing on `$` of an atomic vector.
* New tests cover every branch above (codecov patch 100%); the fzmrl
  generated test now asserts the mean residual life at the median, not
  the mean.
* `CITATION.cff` version resynced (had lagged at 1.1.4).

# morie 1.1.5 - 2026-07-22

* Open-path parity with rmorie: SIU corpus-first loading + keyless NIBRS
  fallback (Python and r-package), bundled NIBRS synthetic fixture, year
  validation before corpus-first.
* Family version locks: rmoriebricklayer >= 0.3.5, rmoriedata >= 0.2.5;
  rmoriedata moved Suggests -> Imports (auto-installs the panel-reviewed
  SIU corpus).
* Generated fn-suite: fixed the undefined-y defect across all 551 stubs
  and the 18 fn-sampled failures (wrong test constants, stale registry
  category); full branch coverage for the open-path parity port.

# morie 1.1.4 - 2026-07-15

## Modules 14-17 (quasi-experimental front-ends, weighting, modern DiD, crim methods)

* Unified entry points `morie_did()` (auto Callaway-Sant'Anna dispatch
  with a Goodman-Bacon contamination warning), `morie_iv_2sls()`
  (Staiger-Stock weak-instrument refusal gate + Anderson-Rubin set),
  and `morie_rdd()` (manipulation test + placebo cutoffs bundled).
* The `morie_weight_*` propensity-weighting family (WeightIt
  replacement) including native CBPS and a SuperLearner-NNLS stack.
* `morie_did_sun_abraham()` / `morie_did_borusyak()` /
  `morie_did_did2s()` modern staggered-DiD estimators.
* `morie_crim_etas()` / `morie_crim_hawkes_multivariate()` /
  `morie_crim_near_repeat()` / `morie_crim_risk_terrain()`.
* Canonical replication fixtures (LaLonde, Basque, Lee 2008,
  CigarettesSW) under `inst/extdata/quasiex/` with replication tests
  and the cross-module composition test.

## Native causal-inference engines

The matching, DML, CATE, and DAG stacks now run on native
implementations instead of wrapping third-party packages:

* Matching: nearest-neighbour, Mahalanobis, exact, CEM, optimal,
  genetic, and cardinality matching (`morie_matching_*`), replacing
  the MatchIt/Matching/optmatch code paths.
* Double machine learning: native PLR/IRM estimators plus
  `morie_dml_clustered()` for cluster-robust inference; `DoubleML` is
  no longer required at runtime (Python keeps it as the optional
  `morie[doubleml]` extra).
* CATE: R-learner causal forest and T/S/X/DR meta-learners via
  `morie_estimate_cate(meta_learner = )`, replacing grf.
* Causal DAG toolkit: `morie_dag()`, `morie_dag_identify()`
  (backdoor identification via d-separation), `morie_dag_estimate()`,
  `morie_dag_refute()` (placebo/random-common-cause/subset checks),
  and `morie_mrm_dags()` bundled MRM structures — a native DoWhy
  replacement, cross-validated against dagitty.
* Design-based GLM: native svyglm-equivalent backend for the IPW
  workflow.

Every engine is cross-validated against the package it replaces in
`tests/`; see the new *native-engines* vignette for a walkthrough.

## Real outputs from figures / tables / meta-synthesis

The three reporting modules generated nothing outside the author's
machine (they copied pre-rendered artifacts from a local migration
tree). They now build all 13 figures, `table1.html`, and the
methods/results markdown from the run's own data and the CSVs earlier
modules wrote, and fail loudly if nothing can be produced.

## Fixes

* Bundled NYPD/CPD fixtures are real 400-row open-data slices
  (NYC `8h9b-rp9u`/`qgea-i56i`, Chicago `dpt3-jri9`); tests updated.
* Docs: the full 23/23 pipeline requires the Suggests package
  `survey` (+ optional `smotefamily`); source installs do not pull
  Suggests automatically.

# morie 1.1.2 - 2026-07-11

## NYPD + CPD analysis aggregators

Adds the missing single-call analysis suites for two policing subjects that
had loaders + fairness/predpol analyses but no aggregator (parity with
`morie_otis_all_analyses` / `morie_siu_all_analyses`):

* `morie_cpd_all_analyses()` (Chicago) — crimes by type, predpol area
  concentration (`morie_predpol_aggregate_areas`), temporal trend, and arrest
  race disparity (`morie_fairness_disparate_impact`). Offline on bundled
  Chicago fixtures.
* `morie_nypd_all_analyses()` (New York) — arrests by offense/borough,
  complaints by suspect race, and a felony-charge disparate-impact by
  `perp_race`. Offline on bundled NYPD samples.

These are the R backends the `rmorie-cli` `analyze nypd|cpd` verb dispatches
to via `cli_main`. Python parity ships alongside as
`morie.cpd_all_analyze` / `morie.nypd_all_analyze` (`analyze_all()`), with the
sample fixtures bundled under `morie/data/` for offline use.

# morie 1.1.1 - 2026-07-11

## Security hardening — trust boundaries on the high-impact surfaces

Every powerful surface now defaults to safe behaviour and gates the risky
path behind a single named, off-by-default environment knob. No public API
changed; these are new opt-in flags. See the "Trust model" section of the
README and `morie doctor` (which now reports each knob's state).

* **Kill-switch coverage** — the `tui` R and shell REPL paths now honour
  `MORIE_NO_EXEC=1` (the Python path already did); `polyglot` was already
  fully gated.
* **`pt2gguf`** — the `torch.load(weights_only=False)` escalation now logs a
  clear warning when it fires and is routed through the central guard; the
  restricted tokenizer unpickler and `weights_only=True` default are unchanged.
* **`bin/morie`** — the `ESML_RC` shell config is no longer auto-sourced
  unless `MORIE_ALLOW_RC=1`; `cron add`/`remove` require `MORIE_ALLOW_CRON=1`;
  the Ollama installer fetches to a temp file and prints its SHA256, executing
  only under `MORIE_ALLOW_REMOTE_INSTALL=1`; `backup restore` refuses archives
  containing absolute or `..` paths.  **These three are default behaviour
  changes** (previously always-on), documented as advanced-only.
* **Debug UI** — env-var display now masks tokens/secrets and credential-bearing
  URLs, not just `*KEY*` names.
* **Scan scope** — CodeQL, Socket, and pre-commit configs now exclude vendored /
  generated / archive artifacts; numpy and plotly install wheels-only so their
  vendored sdist trees are never resolved or scanned.

# morie 1.1.0 - 2026-07-09

## Packaging + docs fixes (version locked with rmorie 1.1.0)

* README logo now uses an absolute raw.githubusercontent.com URL so it
  renders on PyPI (project descriptions cannot resolve repo-relative
  image paths; the 1.0.5 PyPI page showed a broken image).
* No code changes; released to carry the corrected long description to
  PyPI and to stay version-locked with rmorie 1.1.0 (which shipped CI
  hardening for its docs-site build).

# morie 1.0.5 - 2026-07-09

## R-side parity with rmorie 1.0.5 + hex logo (version re-locked with rmorie)

* Ported the figure-export suite: `morie_tps_figures()` (Hawkes,
  SARIMA, Langevin, Fokker-Planck panels from the public TPS portal)
  and `morie_otis_figures()` (five OTIS exploratory figures rendered
  offline from the bundled b01 sample).
* Statistical-physics figures actually write now: all eight
  `morie_tps_*` statphysics functions take `fig_dir =` and emit real
  PNGs (previously the save_fig report was a stub with no png() call),
  backed by the new portable dataset bridges
  `morie_tps_load_tps_dataset()` / `morie_tps_load_tps()`.
* Stochastic date extractor parses TPS month-name `OCC_MONTH` and
  ArcGIS epoch-millisecond `OCC_DATE`; the Hawkes fitter spreads
  same-day ties (fixes the degenerate `omega -> Inf`).
* New hex logo (`r-package/morie/man/figures/logo.png`, generated
  reproducibly by `data-raw/hex_logo.R`) on the README.
* Full "Data on Inmates in Ontario" authorship chain recorded in the
  OTIS provenance docs (Service Management and Oversight Branch;
  Ministry of the Solicitor General; Business Intelligence and
  Insights Branch; source system OTIS).

# morie 1.0.3 - 2026-07-09

## New pipeline modules

* `otis-analysis` is now implemented: OTIS restrictive-confinement
  descriptives, alert-state combination encoding, cross-fitted DML
  (mental-health alert -> consecutive segregation days), and
  year-by-region trends, run on the bundled b01 sample
  (data.ontario.ca, OGL-Ontario). Outputs `otis_descriptives.csv`,
  `otis_alert_combos.csv`, `otis_dml_results.csv`, `otis_trends.csv`.
* `mapq-psychometrics` is now implemented: MAPQII reliability (alpha,
  omega, split-half per subscale), 4-factor loadings, and DML
  (gender -> Knowledge Scale) on a deterministic synthetic MAPQII
  panel (the real TKARONTOMAPQ survey is not redistributable).
  Outputs `mapq_reliability.csv`, `mapq_factor_loadings.csv`,
  `mapq_dml_results.csv`.
* `morie_list_morie_modules()` and the pipeline now cover the full
  23-module surface; the R-pipeline integration CI asserts 23/23.

# morie 1.0.2 - 2026-07-09

## Bug fixes

* Fixed the Python->R bridge: the packaged `run_modules.R` shim now
  ships with the wheel and the bridge resolves the project root
  correctly from installed locations.
* `future` added to `Suggests`; DoubleML fits run under a sequential
  guard that restores the caller's plan on exit.
* New `r-pipeline-integration` CI job runs `morie pipeline --all` on
  the rmoriedata CPADS fixture.

# morie 1.0.1 - 2026-07-08

## Supply-chain hardening

* New `morie._exec_guard` centralises every dynamic-execution sink.
  LLM-generated code is AST-validated (import whitelist, no dunder
  access, restricted builtins) before it runs; the agent's shell tool
  now executes without a shell (`shell=False`, shlex-tokenized, binary
  allowlist) instead of `shell=True`.
* `MORIE_NO_EXEC=1` disables all dynamic execution (agent, `morie exec`,
  the polyglot REPL, and the TUI console) for CI and shared hosts.
* The agent's `execute_code` tool is now guarded-Python-only; it no
  longer exposes the multi-language polyglot engine to model output.
* `pt2gguf` loads checkpoints with `weights_only=True` and reads
  tokenizer pickles through a restricted unpickler (opt back in to the
  legacy path with `MORIE_TRUST_CHECKPOINT=1`).
* Boolean/Monte-Carlo expression evaluators use an AST-validated
  `safe_eval_expr` in place of raw `eval()`.
* Dropped the `lxml` dependency (BeautifulSoup now uses the stdlib
  `html.parser`), removing its native-code and eval alerts from the
  install tree.
* Dropped the `stamina` dependency (and its transitive `tenacity`): the
  single SIU-scraper retry now uses a small stdlib decorator with the
  same exponential-backoff-plus-jitter behaviour.

# morie 1.0.0 - 2026-07-08

## First alpha

* Version bumped 0.9.9 -> 1.0.0 (first alpha), kept in step with the `rmorie`
  R package.
* New modules: cluster-robust double machine learning (`morie_dml_clustered`)
  and spatiotemporal Hawkes (`morie_hawkes_st_*`). Forensic toxicology
  (`tox_*`) ships on the Python side (it builds on taphonomy, R-side in
  `rmorie`).

# morie 0.9.9 - 2026-06-27

## Version lock with the rmorie ecosystem

* Version bumped 0.9.8 -> 0.9.9, kept in step with the `rmorie` R package
  (morie and rmorie versions are now locked equal).
* Groundwork for routing `rmoriebricklayer` and `rmoriedata` through the
  shared C/C++ backend (in progress).

# morie 0.9.8 - 2026-06-26

## Packaging: ~91% smaller wheel (~79 MB -> ~7 MB; ~73k files -> ~270)

* The ~36k per-callable `morie.fn` implementation modules and ~36k
  `describe_<short>.md` guides now ship as two compressed archives --
  `_fnsrc.json.xz` (solid lzma; imported via a small on-disk cache built
  once on first `morie.fn` use) and `describe_docs.json.xz` -- instead of
  ~73,000 loose files. The wheel drops from ~79 MB to ~7 MB and from
  ~73,000 files to ~270, so `pip install morie` downloads and unpacks far
  faster (the 73k-file unpack was the dominant cost).
* No API or behaviour change: `morie.fn.<name>` and
  `morie.fn.describe("<name>")` resolve exactly as before; callables are
  still lazy-loaded, so only the ones you call are compiled. The sdist /
  dev tree keep the loose files and the loaders fall back to them.

# morie 0.9.6 - 2026-06-26

## CI: drop fwildclusterboot (pak recursive Remotes unreliable) (3MMM.40c)

* Removed `fwildclusterboot` from Suggests and removed the
  `.morie_did_have_fwildboot()` helper + the
  `if (.morie_did_have_fwildboot()) { fwildclusterboot::boottest(...) }`
  branch in `morie_did_wild_cluster_bootstrap()`. The function
  now goes straight to the base-R Rademacher/Webb wild-cluster
  bootstrap (which already existed as the fallback and mirrors
  the Python implementation; no math change for any caller).
* Reason: pak's resolver does not reliably recurse through a
  Remote's own Remotes. 3MMM.40 added `s3alfisc/fwildclusterboot`
  and 3MMM.40b added `s3alfisc/summclust`, but the resolver still
  reported `summclust: Can't find package called summclust` -- so
  the recursive-Remote pattern is structurally fragile. Following
  the same "drop optional CRAN-archived/GitHub-only deps" pattern
  used for `rdd` in 3MMM.40.
* `Remotes:` now lists only `synth-inference/synthdid`, which has
  no GitHub-only transitive Imports.

# morie 0.9.5.11 - 2026-05-25

## CI: pak resolver -- transitive Remote for summclust (3MMM.40b)

* Added `s3alfisc/summclust` to DESCRIPTION `Remotes:`.
  `fwildclusterboot` Imports `summclust`, which is also
  GitHub-only (never on CRAN). 3MMM.40 added the
  fwildclusterboot Remote but pak's recursive resolver still
  failed one level deeper because it does not auto-recurse
  through a Remote's own DESCRIPTION. summclust's Imports
  (utils, dreamerr, MASS, collapse, generics, cli, rlang) are
  all on CRAN, so the chain terminates here.

# morie 0.9.5.10 - 2026-05-25

## R CMD check ERROR fixes (3MMM.39)

* `R/datasets.R` (6 sites): dropped the invalid `n = 2L` argument
  from `strsplit()`. Base R's `strsplit()` has no `n=`; the call
  silently ignored it on most R versions but errors on R-devel.
* `R/dataset_load_by_key.R`: removed the spurious
  `max_features = max_features` argument from the
  `morie_datasets_ontario_ckan_by_key()` dispatch. That function's
  formals are only `(dataset_key, offline, resource_id)` -- passing
  the unused formal caused a hard error in the dispatcher example.
* `R/ingest_statcan.R`: replaced the non-existent
  `cansim::set_cansim_api_key(api_key)` call with the documented
  mechanism. `cansim` has no such helper in any current CRAN
  release; it reads `CANSIM_API_KEY` from the environment.
  `morie_ingest_statcan_cansim()` now mirrors a user-supplied
  `STATCAN_API_KEY` into `CANSIM_API_KEY` when only the morie alias
  is set.
* `R/spatial_voting.R::mlsmu6`: added `is.finite(prev_stress)` guard
  for the convergence check. `prev_stress` starts as `Inf`, so
  iter 1's `abs(Inf - stress) / max(Inf, 1e-12) = NaN` triggered
  `"missing value where TRUE/FALSE needed"` and broke the
  `\examples{}` block. The first iteration now skips the
  convergence check cleanly; iter 2+ uses real values.
* Added a proper roxygen block for `morie_dataset_portal_catalog()`
  (only the `@export` tag was present; the docstring upstream was
  attached to the sibling `_clear_cache` helper).
* `man/morie_dataset_portal_catalog.Rd` and
  `man/morie_entheo_clone_dmt_imaging.Rd` regenerated.

## CI: `setup-r-dependencies` pak resolver unblocked (3MMM.40)

* Dropped `rdd` from Suggests. CRAN archived it in 2024 and pak
  could no longer resolve it. The only morie callsite
  (`morie_rdd_mccrary()`) used it as a fallback when `rddensity`
  wasn't installed; `rddensity` itself is on CRAN and in Suggests,
  so the `rdd` branch was effectively dead code in any realistic
  configuration.
* Added `Remotes: s3alfisc/fwildclusterboot, synth-inference/synthdid`
  so pak can fetch the two remaining GitHub-only Suggests when
  building the lockfile. Both upstream repositories are verified
  live (HTTP 200 from `api.github.com/repos/...`).

# morie 0.9.5.9 - 2026-05-24

## Correctness recovery: math typesetting restored

Phase 3LLL reverses the destructive `\eqn{LATEX}` -> `\code{LATEX}` swap
shipped in commit f399ec41a (Phase 3KKK1+2). That swap eliminated the
"Lost-braces" warning but at the cost of stripping LaTeX math
typesetting from the PDF/HTML manual and turning every greek letter,
`\hat`, `\sum`, `\frac`, etc. into an "unknown macro" warning at
`R CMD check`.

The proper Rd-compliant fix is the two-argument form:

    \eqn{LATEX}{ASCII fallback}      # inline
    \deqn{LATEX}{ASCII fallback}     # display

Every affected line (104 R files) now uses this form, preserving PDF
math while satisfying the Rd parser. Driven by `fix_rd_math.py`, a
LaTeX->ASCII transformer covering the common Greek alphabet,
operators (`\sum`, `\int`, `\hat`, `\bar`, `\frac`, `\sqrt`), and
relation symbols.

## Auto-install helper for optional dependencies

New `morie_install_extras()` lets users install the ~50 optional
`Suggests:` packages in one call. CRAN policy forbids
`install.packages()` at `.onLoad()` time, so morie ships an opt-in
helper instead. Three modes:

    morie_install_extras()                       # missing only (default)
    morie_install_extras("all", ask = FALSE)     # everything, CI-safe
    morie_install_extras(c("hawkes", "sf"))      # named subset

The helper also probes for the C system libraries `libcurl`,
`libsodium`, and `liboqs` and prints platform-specific install hints
when any are missing. System libraries must be installed BEFORE
re-installing morie so the configure-time probes link the C/C++
backends against them.

# morie 0.9.5.8 - 2026-05-24

## Bulk open-data catalog explosion

Cross-portal `morie_dataset_portal_catalog()` grows from ~1,044
rows to **9,242 rows across 14 portals**. Every Socrata / CKAN /
ArcGIS Hub / Opendatasoft portal morie touches now has its full
public catalog bundled offline.

### Phase 3GGG -- 6-portal bulk harvest

* **3GGG1**: NYC OpenData -- 2851 entities (2395 datasets + 294
  maps + 162 filters/charts/hrefs/stories).
* **3GGG2**: Chicago Open Data -- 1856 entities.
* **3GGG3**: Toronto Open Data CKAN -- 540 packages.
* **3GGG4**: Calgary (933) + Edmonton (2027) Socrata.
* **3GGG5**: Ottawa Open Data Hub -- 287 datasets (via OGC
  `startindex=` pagination, not Socrata `offset=`).
* Replaced the per-portal crime-adjacent subset catalogs from
  3EEE2/3FFF3 with the bulk variants (no API change -- the small
  curated catalogs are still callable via the older loader names
  for backwards compat).
* New generic Socrata-by-id wrappers:
  `morie_datasets_nyc_socrata_by_id()` +
  `morie_datasets_chicago_socrata_by_id()` (mirror the 3FFF3
  Calgary/Edmonton pattern). `morie_datasets_load_by_key()` routes
  chicago + nyc_opendata sources through them; `max_features` now
  threads as the SODA `$limit`.

### Phase 3HHH -- full catalogs for the last two portals

* **3HHH1**: Montreal Open Data CKAN full bulk -- 401 packages
  (up from the 23-row Loi/Justice/Securite subset from 3EEE1).
* **3HHH2**: Vancouver Opendatasoft v2.1 full bulk -- 190 datasets
  with enriched schema (publisher, theme, license, records_count
  added to the 3CCC4 fixture).

### Catalog totals

```
calgary_opendata      933    nyc_opendata          2861
chicago              1864    ontario_ckan            38
edmonton_opendata    2027    ottawa_opendata        287
montreal_opendata     401    statcan_ccjs            10
nyc_nypd                8    toronto_opendata       540
tps_arcgis_hub         71    tps_psdp                11
vancouver_opendata    190    vpd_geodash              1
                                                  -------
                                                     9242
```

Bundled fixture footprint: ~3.4 MB of catalog metadata; per-row
unwound this is the metadata equivalent of every NYC dataset
descriptor + every CKAN package summary + every Hub item -- offline
queryable via `morie_datasets_browse(keyword=...)`.

---

# morie 0.9.5.7 - 2026-05-24

## Cross-portal open-data infrastructure

Major sprint adding 14 open-data portals + a unified browse/load
interface. The cross-portal `morie_dataset_portal_catalog()`
now spans 9 cities + 1 federal source + ~800 dataset entries
across 4 different API protocols.

### Phase 3CCC -- NYC + TPS deep coverage

* **3CCC1**: NYPD `law_code` resolver. New
  `morie_datasets_nyc_nypd_law_books()` (46-row statute book ->
  human name + jurisdiction dict; PL, VTL, CPL, ABC, AC, COR, AM,
  PHL, ED, GB, GCI, HTH, PAR, LOC, FOA, RR, TAX, RPA, RP, PRL,
  TWN, ...) + `morie_parse_nypd_law_code()` vectorised regex
  parser. Added as 4th resolver in
  `morie_datasets_nyc_nypd_resolved()`.
* **3CCC2**: NYC multi-boundary loader bundle -- 5 new fixtures
  (school districts / council districts / community districts /
  NTAs 2020 / ZCTAs) + `morie_datasets_nyc_boundaries_catalog()`
  unified index.
* **3CCC3**: TPS Hub resolved-joins analyzer
  (`morie_datasets_tps_psdp_resolved()`) -- division + hood158 +
  hood140 + NIA + psdp_class 5-way join, mirrors the Chicago /
  NYPD `_resolved()` patterns. Plus
  `morie_datasets_tps_police_divisions()` (16 post-amalgamation
  TPS divisions).
* **3CCC4**: cross-portal `morie_dataset_portal_catalog()` -- 7
  initial portals, 336 datasets, uniform schema (dataset_key,
  source, id, api_modes, loader, dict_url, n_rows_bundled). Added
  Vancouver Open Data (Opendatasoft v2.1, 190 datasets). Folded
  SODA3-auth note into the SODA3 helper docstring per
  Socrata support article 34730618169623.

### Phase 3DDD -- Canadian municipal + federal coverage

* **3DDD1**: 5 Vancouver crime-adjacent civic loaders -- graffiti
  (100 / 7683), noise control areas (3), homeless shelters (17),
  property use inspection districts (23), fire halls (20).
* **3DDD2**: VPD GeoDASH crime loader. T&Cs gate auto-download,
  so morie ships a stratified 550-row sample (50 x 11 TYPE
  categories) + bundled legal disclaimer + user-`zip_path =` mode
  for the full 915k-row feed.
* **3DDD3**: Statistics Canada CCJS / CODR WDS REST API.
  10-cube registry covering federal crime + corrections;
  `morie_datasets_statcan_cube_metadata()` +
  `morie_datasets_statcan_vectors()` +
  `morie_datasets_statcan_full_csv_url()` wrappers.
* **3DDD4**: `morie_datasets_browse()` + `morie_datasets_summary()`
  -- filter the cross-portal catalog by keyword / portal /
  api_mode / loader regex with AND-composable predicates.

### Phase 3EEE -- Montreal + expanded Toronto/Vancouver + dispatcher

* **3EEE1**: Montreal Open Data CKAN -- 23-row Loi/Justice/
  Securite catalog + SIM (fire/EMS) interventions flagship loader
  with 349-row stratified bundled sample + 170-row
  INCIDENT_TYPE_DESC dict + generic CKAN dispatcher.
* **3EEE2**: Toronto Open Data CKAN beyond TPS Hub -- 208-row
  crime-adjacent catalog + ambulance stations + TPS ASR misc
  aggregates + generic CKAN dispatcher.
* **3EEE3**: Vancouver Open Data deeper coverage -- 4 more
  fixtures (community centres, food markets, disability parking,
  public art).
* **3EEE4**: `morie_datasets_load_by_key()` -- single dispatcher
  resolving any catalog dataset_key to its loader across all
  portals.

### Phase 3FFF -- dispatcher hardening + prairie cities

* **3FFF1**: CKAN `package_show` -> first-CSV resource
  auto-resolution. MTL + TO generic CKAN keys now Just Work
  through `morie_datasets_load_by_key()`.
* **3FFF2**: `mode = c("auto","soda2","soda3","odata")` +
  `app_token` args on the dispatcher; routes through SODA3 for
  Socrata-backed sources, silently ignored elsewhere.
* **3FFF3**: Calgary + Edmonton + Ottawa loaders. Calgary +
  Edmonton are Socrata (data.calgary.ca, data.edmonton.ca);
  Ottawa is ArcGIS Hub (open.ottawa.ca, dispatches through the
  existing 3SS+ generic ArcGIS pipeline). Crime-adjacent catalogs
  + per-dataset bundled fixtures + generic Socrata-by-id
  dispatchers.

### Catalog totals (across 14 portals)

```
chicago             8     ontario_ckan       38
nyc_nypd            8     vancouver_opendata 190
nyc_opendata       10     vpd_geodash         1
tps_arcgis_hub     71     statcan_ccjs       10
tps_psdp           11     montreal_opendata  23
                          toronto_opendata  208
                          calgary_opendata  157
                          edmonton_opendata 195
                          ottawa_opendata   106
```

Total ~ 1044 catalog rows.

---

# morie 0.9.5.6 - 2026-05-23

Formula corrections (affect Python AND R sibling identically):

* `iv.morie_iv_wald` / `iv.wald_estimator` Wald-LATE delta-method SE
  previously omitted the Cov(num, den) term, biasing the SE under
  realistic Y-D correlation. Now includes `- 2*(num/den^3) *
  cov(y, d) / n` per-stratum aggregation.
* `dsp_waveform.morie_dsp_higuchi_fd` / `_waveform.higuchi_fd`
  fractal dimension previously summed M-1 differences instead of M
  (Higuchi 1988 eq 1 specifies floor((N-m)/k) summands). Fixed by
  using M+1 indices so diff() yields M terms.

R-side feature additions:

* 4 new RcppArmadillo C++ kernel files (`src/morie_hawkes.cpp`,
  `morie_dsp.cpp`, `morie_matching.cpp`, `morie_spatial.cpp`)
  exposing 14 // [[Rcpp::export]] symbols.
* R wrappers in `R/{tps_hawkes_advanced,dsp_filters,matching,
  spatial_voting}.R` now dispatch to the C++ kernels when the
  compiled .so is loaded, falling back to pure-R otherwise.
* DESCRIPTION: `LinkingTo: Rcpp, RcppArmadillo` (was: Rcpp).

Other fixes carried from the 5-layer review on 2026-05-22 (all
Python-parity-verified before applying):

* `R/survival.R` `.validate_te` now returns `ok` mask; KM/HR/concordance
  callers re-align `group`/`risk_score` by mask instead of `seq_along`.
* `R/iv.R` JIVE projects only the endogenous columns (was: every
  column including intercept and exogenous controls), matching
  `src/morie/iv.py:1604-1613`.
* `R/did.R` `morie_did_aggregate_gt_att` SE uses `k = cell count`
  (was: `nrow(g)`, equivalent only when nrow(g)==1).
* `R/did.R` `morie_did_test_parallel_trends` returns
  `joint_chi2 + joint_df`, keeps `joint_f_stat` as alias.
* `R/inference.R` Clopper-Pearson exact CI handles `successes==0`
  and `successes==n` edges instead of calling `qbeta(., 0, .)`.
* `R/weights.R` `morie_weights_brr` warns on odd-size strata.
* `R/spatial_voting.R` Hare 2018 + King 2003 citation corrections.
* `R/tps_statphysics.R` Helbing 2010 venue corrected (NJP not PNAS).

Earlier from 2026-05-22 marathon (already in 0.9.5.6 in tree):

* Cox-Snell residuals use per-row `y[,"status"]` not scalar `nevent`.
* JKn replicate weights rewritten to Wolter 2007 form (one PSU per
  replicate, scale survivors by n_h/(n_h-1)); aggregator uses
  `((n_h-1)/n_h)*sum_{i in h} diffs_sq_i`.
* Mann-Whitney effect size `r = Z/sqrt(n1+n2)` (was: `n1*n2`).
* Li-Ji `n_effective_tests` sums fractional part for all eigenvalues.
* Sampling proportional alloc keeps stratum names so weights aren't NA.
* Abadie-Imbens SE splits by treatment, denom is `n_treated^2`.
* tps_statphysics inspection-game payoff matrix transposed back to
  match Python convention.

# morie 0.9.5.6 - 2026-05-22

R-side `describe()` parity closure. Patch release that closes one
of the two parity gaps named in v0.9.5.4: the pedagogical
narratives that the Python sibling exposes via `morie.describe()`
are now available on the R side via `morie_describe()` and the
string-only variant `morie_describe_by_name()`.

**R API additions**:

* `morie_describe(callable)` — takes a function object OR a
  character scalar (with or without the `morie_` prefix). Prints
  the pedagogical narrative for the named callable.
* `morie_describe_by_name(name)` — string-only variant.

**Bundled data**:

* `inst/extdata/describe_corpus.Rds` — a single xz-compressed Rds
  (~1.6 MB on disk) containing 36,433 named character entries.
  Names are the callable mnemonics (the 4-7 character forms);
  values are the markdown narrative bodies sourced from
  `src/morie/fn/describe_<name>.md`. The Rds is loaded once per
  session and cached in a package-private environment.

**Build tooling**:

* `tools/bundle-describe-files.R` — re-runs the Python-to-R sync
  when `src/morie/fn/describe_*.md` changes. Run from the repo
  root with `Rscript tools/bundle-describe-files.R`.

**Tests**:

* `tests/testthat/test-describe.R` — 17 tests covering lookup,
  prefix stripping, `.md` extension stripping, unknown-name
  diagnostics, type-rejection, function-object capture via
  `substitute()`, and cache identity across calls. All pass on
  the development build.

**Remaining parity gap**:

* `morie.crypto` educational primitives ship on the Python side
  only; a native R + Rcpp port (ML-KEM, Dilithium, NTRU,
  McEliece, ECC, hybrid PQC) is planned for v1.0.0. Calling into
  the Python side via `reticulate` is not added in v0.9.5.5; the
  scope was set at the native-R port path, which is a larger
  arc and the natural place for a v1.0.0 milestone.

# morie 0.9.5.4 - 2026-05-21

Doob → MRM chi-square rename. Patch release with deprecation aliases;
no breaking changes for existing user code.

**Naming**:

* The internal name 'Doob chi-square family' is renamed 'MRM
  chi-square family' across all morie code, Sphinx docs
  (architecture, mrm_modules, siuiap), and the rootcoder007
  profile README. The Sprott-Doob-Iftene author-pair citation
  in `papers/` is preserved; the `src/morie/sprott_doob.py` and
  `src/morie/doob_trends.py` author-named modules are also
  preserved.

**Python API (with deprecation aliases)**:

* `morie.otis_all_analyze.analyze_c_doob_chi2()` -> `analyze_c_chi2()`
* `morie.otis_all_analyze.analyze_d_doob_chi2()` -> `analyze_d_chi2()`

  Old names still work but emit `DeprecationWarning`. They will
  be removed in a future release; update callers at your
  convenience.

**R side**: no R API changes; the R chi-square family was already
renamed in v0.9.5 (vignette `chi-square-and-anova.Rmd`).

# morie 0.9.5.4 - 2026-05-21

Patch release over 0.9.5.2.

* Declare `pkgload` in `Suggests:`. The `pkgload` skip-guard added
  in 0.9.5.2's `test-cov-fallbacks.R` used `pkgload::dev_packages()`
  without declaring the package in DESCRIPTION's `Suggests:`,
  producing a `'::' or ':::' import not declared from: 'pkgload'`
  WARNING under `R CMD check`. No user-visible functional change;
  the warning is informational, but it should not have shipped in
  0.9.5.2.
* 0.9.5.2 has been yanked from PyPI as a consequence of the above
  WARNING and to keep the public release record clean.

# morie 0.9.5.4 - 2026-05-21

* **HTML validation fix.** `morie_siu_sanity_check`'s description
  used `date_*_iso` and `number_of_*` as inline text, which
  roxygen2's markdown mode rendered as nested `\emph{\emph{...}}`
  in the generated Rd and as nested `<em>` in the HTML manual.
  win-builder flagged this as an HTML validation NOTE. Wrapping
  the identifiers in backticks (now rendered as `\verb{...}`)
  resolves it.
* All other fixes are inherited from 0.9.5.1: see entry below.

# morie 0.9.5.1 - 2026-05-21

CRAN Policy: full cache-leak fix (supersedes 0.9.5 which was
uploaded to win-builder with incomplete cache-isolation).

* `morie_db_connect()` default cache-dir flipped from
  `tools::R_user_dir("morie", "cache")` to a session-scoped
  `tempdir()` subdirectory; matches the convention already set
  for `morie_fetch_siu()` and `morie_fetch_tps()` in 0.9.5. Now
  no morie function writes outside `tempdir()` unless the user
  explicitly opts in by passing `db_path = morie_cache_dir(...)`
  or `cache_dir = morie_cache_dir(...)`.
* New `morie_cache_clear(subdir, confirm)` user-facing function
  for actively-managing the persistent cache (CRAN Policy
  requirement for `R_user_dir` caches).
* `morie_cache_dir(subdir)` is now exported with a `subdir`
  argument so users can compose per-subsystem persistent paths.
* 3 `morie_cache_*` examples (`store`, `load`, `list`) now use
  explicit `db_path = tempfile()` so `R CMD check` never writes
  outside `tempdir()`.
* `morie_check_plugin_license` error-path example moved from
  `\donttest{}` to `\dontrun{}` (intentionally errors when
  passed an incompatible SPDX).
* `morie_fetch` placeholder-URL example moved from
  `\donttest{}` to `\dontrun{}` (example.org doesn't host CSV;
  the URL is a documentation placeholder).
* Two `crimsl.utoronto.ca` references in `R/mandela.R` and
  `R/morie-package.R` rewritten as plain-text references; the
  U of T web server returns 403 to win-builder's IP even though
  the URLs are publicly reachable from browsers.
* New `inst/WORDLIST` listing real technical terms (AIPW, ATC,
  ATT, CATE, Hawkes, MRM, etc.) so the win-builder
  spell-checker no longer flags them.

# morie 0.9.5 — 2026-05-21

Documentation + CI hardening (added 2026-05-21 to the v0.9.5
release branch alongside the SIU + rename work):

* **New SIU vignette** (`vignettes/siu-pipeline.Rmd`) — end-to-end
  walkthrough of `morie_fetch_siu()`, `morie_siu_audit_case()`,
  `morie_siu_anomaly_check()`, `morie_siu_compare()`,
  `morie_siu_llm_extract()`, `morie_siu_translate()`, and the
  canonical-override system. 14 vignettes total now.
* **Chi-square vignette correction.** `vignettes/chi-square-and-anova.Rmd`
  previously called the MRM chi-square family the "Doob $\chi^{2}$
  family", which incorrectly singled out one of the three named
  authors (Sprott, Doob, Iftene) of the source contingency tables.
  Renamed to "MRM chi-square family". The Sprott / Doob / Iftene
  author citation to the source tables is unchanged.
* **`_pkgdown.yml` shipped** — a minimal pkgdown configuration so
  contributors can build a local documentation site with
  `pkgdown::build_site()`. The file is `.Rbuildignore`d so it
  doesn't ship in the CRAN tarball.
* **README rewrite** (top-level + R-package) to reflect v0.9.5
  reality: 559 morie-prefixed exports (not 87), the SIU subsystem,
  free-first AI helpers (Ollama default), language-aware DRID
  manifest, canonical-override system, polite-by-default fetcher,
  and the green 6-cell R CMD check matrix.
* **pkgcheck workflow: `inconsolata` LaTeX font installed.**
  pkgcheck's internal rcmdcheck builds the PDF manual, which
  needs `inconsolata.sty`. Without it pkgcheck reported a spurious
  "R CMD check found 1 warning" against a package that has 0
  warnings in the dedicated `r-cmd-check.yml` matrix. The
  pkgcheck job now installs tinytex + inconsolata before running.

lintr / goodpractice cleanups:

* The Hawkes C++ likelihood functions now use `T_horizon` instead
  of `T` for the time-horizon parameter, so the auto-generated
  `R/RcppExports.R` no longer trips R linters that flag `T` as a
  potential `TRUE` shadow. The math convention is preserved in the
  C++ docstrings; only the parameter NAME changed.
* `setwd()` in `morie_run_workflow_step()` replaced with
  `withr::local_dir()` (goodpractice no-setwd linter).
* 352+ exported functions renamed to the `morie_*` prefix so they
  no longer collide with same-named functions in other CRAN
  packages. Examples: `chi_square_test` → `morie_chi_square_test`,
  `kmeans_clustering` → `morie_kmeans_clustering`, etc. Names that
  were already morie-specific cryptic abbreviations (agset, brdgr,
  fzhdc, …) are unchanged.

SIU harvester: polite by default, manifest-aware, retry-aware, and
auditable against the original published reports.

* **Persistent HTML cache + per-case audit.** `morie_fetch_siu(cache_html
  = TRUE)` saves every fetched report and news-release page under
  `<cache_dir>/html/` (gzipped, ~80-100 MB for a full sweep). The
  saved HTML is the canonical ground truth for every row in the
  emitted CSV: any later question of the form "did the parser get
  this field right?" is decidable by reading the cached page for
  that case. `morie_siu_audit_case(case_number)` returns the
  parser's 1-row data frame, the raw report and news HTML, and
  HTML-stripped plain text for both, all from cache when available.
* **`morie_siu_compare()`** — line up the parser's output for a
  case against a user-supplied external table (column map and case
  key are caller-controlled) and show the surrounding report HTML
  excerpt for each disagreement. No external source is treated as
  authoritative; the function exists so the user can adjudicate
  parser-vs-external mismatches against the actual published
  report. The published report HTML is the only ground truth morie
  recognises for SIU fields.
* **Free by default.** The LLM helpers now default to
  \code{model = c("ollama", "gemini")} -- a free local Ollama
  model first, with paid Gemini as fallback only if Ollama is
  unavailable. Users who install Ollama and pull a free Gemma /
  Qwen / Llama / Functiongemma variant
  (\code{ollama pull gemma3:4b}) get the full second-coder /
  audit / anomaly-check stack at \$0 ongoing cost. \code{OLLAMA_HOST}
  defaults to \code{http://localhost:11434} when unset, so the
  zero-config path is just "install ollama, pull a model, done".
* **AI second-coder (Gemini / Claude / Ollama).**
  `morie_siu_llm_extract(case_number, model = "gemini")` sends the
  cached report HTML through a large-language-model endpoint and
  returns the same 64-column row format as the C++ parser, so it
  drops straight into `morie_siu_compare(external = ...)` for an
  independent diff. `model` accepts a character vector for
  fail-over, e.g. `c("gemini", "ollama")` uses the paid Gemini
  endpoint when available and silently falls back to a local /
  free Ollama-compatible model otherwise. Credentials are read
  from `GOOGLE_API_KEY` / `ANTHROPIC_API_KEY` / `OLLAMA_HOST`;
  nothing is hard-coded.
* **`morie_siu_translate_fr_to_en()`** — self-improving SIU.
  For SIU cases that exist only in French (no English-language
  paired drid; ~1-2 per year of SIU output), translate the
  narrative_summary, news_release_summary, news_release_title and
  relevant_legislation into English via a local Ollama model
  (default $0 cost, no API key needed) and persist each
  translation as a canonical override via
  \code{morie_siu_record_correction()}. Idempotent (skips
  already-translated cases) and self-improving (every run leaves
  morie better at returning English content for French-only
  reports). Maintainers can promote the resulting overrides into
  the shipped \code{inst/extdata/siu_canonical_overrides.csv.gz}
  so all users get the English text on the next package update.
* **French police-service acronyms.** The modal-service detector
  now also recognises SPT (Service de Police de Toronto), PPO
  (Police provinciale de l'Ontario), SPRH (Halton), SPRY (York),
  SPRP (Peel), SPRD (Durham), SPRN (Niagara), SPRW (Waterloo),
  SPO (Ottawa), SPL (London), SPH (Hamilton), SPW (Windsor), SPG
  (Guelph), SPK (Kingston) and maps each to the canonical English
  name. Closes the remaining French-only-case gap; 12-TFD-104 in
  the 2012 corpus now reports \code{Toronto Police Service}
  correctly.
* **99.955% format-clean on the full 2,218-case corpus.**
  Empirical measurement via `morie_siu_sanity_check()` on the
  freshly-harvested SIU.csv: 2,217 / 2,218 rows have zero format
  issues; the lone remaining case is a 2012 French-only report
  (12-TFD-104) without an English-paired drid. The earlier
  95.45% baseline ate four further fixes: (a) Unicode apostrophe
  / quote / dash normalisation in `lower_ascii()` so the title-
  finder matches "Director's report" (U+2019) cleanly, (b)
  "Overview" as a section_4 fallback for 2014 reports that
  retitled "The Investigation", (c) French "L'enquête" / "Aperçu"
  fallbacks for French-only reports, (d) full SIU police-service
  acronym table (OPP, TPS, HRPS, NRPS, PRP, YRP, DRPS, WRPS, OPS,
  LPS, WPS, GPS, KPS, BPS, BPPS, CKPS, PRPS, GSPS, SSMPS, SLPS,
  SPS, TBPS, BPSB) -- old reports use the acronym throughout and
  never spell out "Ontario Provincial Police", and the modal-
  service detector now picks up "OPP" → "Ontario Provincial
  Police" automatically.
* **Interleaved report + news fetch.** `morie_fetch_siu()` no longer
  walks the corpus in two strict phases (fetch all reports, then
  fetch all news). It now uses a rolling-window batched fetcher:
  each batch of 250 reports fires in the same rate-limited pool
  as the previous batch's news pages. While the next 250 reports
  are downloading, the news pages for the nrids we just parsed
  are downloading alongside. Roughly halves cold-start corpus
  wall time (~30 min instead of ~58 min on the full 4,700-drid
  sweep) without changing the per-second rate the SIU site sees.
* **Canonical overrides — the parser LEARNS from corrections.**
  Every verified \code{(case_number, field, value)} tuple recorded
  via \code{morie_siu_record_correction()} is applied to
  \code{morie_fetch_siu()}'s output on subsequent runs. The shipped
  \code{inst/extdata/siu_canonical_overrides.csv.gz} holds the
  maintainer-confirmed table (starts empty in v0.9.5, populated by
  the LLM-audit + human-review workflow over time). The
  user-side \code{<cache_dir>/canonical_overrides.csv} merges in
  too -- users can fix their local copy without touching the
  package source. This is morie's "memory": wrong cells get found
  via \code{morie_siu_sanity_check()} or
  \code{morie_siu_audit_columns()}, corrected once, and the fix
  propagates to all users on the next package update -- no C++
  rebuild needed.
* **`morie_siu_sanity_check()`** — fast format-validity pass over
  every row of an emitted SIU table. Flags case_number that
  doesn't look like an SIU id, date_*_iso that isn't ISO 8601,
  number_of_* that isn't a positive integer, charges_recommended
  that isn't "Yes"/"No", page-chrome strings leaked into
  narrative_summary or other content fields, etc. Returns a data
  frame ordered worst-first so maintainers can pop the cached
  HTML for any flagged row and adjudicate. Runs in milliseconds,
  no network, no LLM, no API key required.
* **`morie_siu_audit_columns()`** — closed-loop per-column accuracy
  audit. Runs the anomaly check across many cases and aggregates
  by field, returning a data frame sorted by agreement rate
  (worst first) so maintainers can prioritise which regex
  extraction pattern to fix next. Concrete disagreement examples
  for each field are attached as the \code{"examples"} attribute.
  With \code{model = "ollama"} pointed at a local Gemma / Qwen /
  DeepSeek instance the audit costs zero API spend; chain
  \code{c("gemini", "ollama")} for paid-first / free-fallback.
* **`morie_siu_anomaly_check()`** — per-field "does the report
  support this extraction?" audit. Sends one API call per case
  (all populated fields batched into a single prompt) and returns
  a data frame with `field`, `parser_value`, `verdict`
  (\code{"agree"} / \code{"disagree"} / \code{"unclear"}), and a
  one-sentence reason. Not authoritative -- the cached HTML is
  the ground truth -- but a fast way to triage which rows a human
  should re-read against the report.
* **Section-text terminator fix (parser correctness).** The
  `section_text()` helper used to stop only at the next `<h2>`,
  so the LAST `<h2 id="section_N">` block on a page (typically
  section_8 -- analysis / decision) silently captured everything
  to end-of-document, including the site's left-nav and footer.
  This leaked phrases like "First Nations, Inuit and Métis
  Liaison Program" and Twitter follow links into every report's
  `narrative_summary`, `supplemental_materials`, and
  `mental_health_or_race_indications` -- the latter would have
  tagged every case in Ontario as "First Nation" regardless of
  the report's actual content. The terminator now also stops at
  `<footer`, `<aside`, `<nav`, whichever comes first after the
  section anchor.
* **`mental_health_or_race_indications` expansion.** Search scope
  now includes section_5 (Affected Person), which is where many
  reports state race / mental-health context. Keyword set
  expanded with `suicidal`, `psychotic`, `self-harm`,
  `self harm`, `emotionally disturbed`, `EDP`, `Mental Health Act`,
  `Inuit` (alongside the existing Black / Indigenous / First
  Nation / mental health / in crisis / racializ / racial set).
* **Shipped DRID manifest.** `inst/extdata/siu_drid_manifest.csv.gz`
  (~46 KB) ships with the package, listing 6,000 verified drids
  (4,443 with parsed case_number, covering 2,218 unique cases as
  of 2026-05-20). The harvester reads this floor automatically
  via `morie_fetch_siu()` -- new cases above the manifest's max
  are still discovered live.
* **`html_to_text` segfault fix.** The previous C++ HTML tag stripper
  used three `std::regex_replace` calls with `.*?` patterns; on at
  least one drid in the 1..6000 sweep these recursed through the C
  stack and aborted R with "segfault from C stack overflow",
  killing the manifest build mid-run. Replaced with a linear single-
  pass state machine (no recursion, no backtracking risk) plus a
  defensive 4 MB input cap.

* **Rate-limited multi-fetch.** `.siu_http_get_many()` now drives a
  token-bucket throttle (default 4 req/s across the whole pool) with
  exponential backoff on HTTP 429/502/503/504. `morie_fetch_siu()`
  defaults to `concurrency = 4L, rate_rps = 4.0`. The previous
  `concurrency = 16-24` default was high enough to trigger WAF
  interstitials on some networks (most visibly on GitHub Actions
  Azure egress IPs), which returned short non-report HTML that
  looked like data but wasn't.
* **`morie_siu_refresh_manifest()`** — sweeps director's-report ids
  `1..max_drid` (default 6000), records each id's HTTP status, body
  size, and parsed case number, and writes a gzipped CSV manifest of
  known-valid drids. The shipped manifest at
  `inst/extdata/siu_drid_manifest.csv.gz` lets `morie_fetch_siu()`
  short-circuit the ~30-50% of drids that have no published report,
  saving bandwidth and reducing WAF-trigger risk.
* **Live max discovery, always.** The harvester now always probes
  past the live SIU index max (`+300` drid margin, up from `+150`),
  so reports added after the manifest snapshot are still captured.
  The manifest is a *floor* on the known-valid id space, never a
  ceiling on what's swept.
* **`.siu_http_get_many_with_status()`** — new internal export
  returning body + http_code + attempts in parallel slots, used by
  the manifest builder and available for diagnostic scripts.

New: a generic open-data access layer, and a much wider dataset
catalog.

* **`morie_fetch()`** — a universal URL fetcher. It auto-detects the
  resource format from the HTTP `Content-Type` header (falling back to
  the URL extension) and parses CSV, TSV, JSON, XML, HTML, XLSX, and
  ZIP-bundled files. Every step is overridable: pass an explicit
  `format`, extra query `params`, or a `zip_member` to extract.
* **`morie_ckan_search()`** — discover datasets on any CKAN open-data
  portal (`open.canada.ca`, `data.ontario.ca`, `open.toronto.ca`, or a
  custom base URL). Returns one row per resource, with the
  `resource_id` to feed into `morie_fetch_ckan()`.
* **`morie_fetch_arcgis()`** — query any ArcGIS FeatureServer /
  MapServer layer, paginating through the server transfer limit.
* **Dataset catalog** — `morie_dataset_catalog()` gains `download_url`,
  `zip_member`, and `arcgis_url` columns and a six-tier
  `morie_load_dataset()` resolver. CKAN resource ids were added for the
  CCS 2018-2022/2023/2024 and CSUS 2023 PUMFs; direct-download URLs for
  23 further datasets (CIHI indicator tables, StatCan and
  Health-Infobase zip bundles); and verified ArcGIS layer URLs for the
  three TPS crime series.
* **`morie_load_dataset(refresh = TRUE)`** — bypass the built-in
  database and user cache to re-fetch a dataset from its remote
  source, picking up time-to-time updates.

Fix: Toronto Police Service open-data ingestion correctness and
reliability.

* **TPS dataset catalog** — the `tpshomicides` and `tpsshootings`
  entries in `dataset_catalog.R` advertised a `2014-present` date
  range. The Public Safety Data Portal publishes the Homicides and
  Shootings & Firearm Discharges series from **2004**; the catalog
  metadata is corrected to `2004-present`.
* **`morie_fetch_tps()` pagination** — the ArcGIS paging loop stopped
  as soon as a page returned fewer rows than the requested page size.
  A layer whose server-side `maxRecordCount` is below that size
  returns short pages on every call, so the download was silently
  truncated to the first page. The loop now pages on the server's
  `exceededTransferLimit` flag, and a failed request aborts with an
  error instead of caching a partial download.
* **Occurrence-date time zone** — TPS `OCC_DATE` is converted to UTC
  by the ArcGIS platform; daily-resolution Hawkes fits now build the
  date from the local-time `OCC_YEAR`/`OCC_MONTH`/`OCC_DAY` integer
  fields so events near local midnight are binned to the correct day.

# morie 0.9.4 — 2026-05-18

Fix: CRAN source-package compliance for the vendored C++ core header.

* **`src/` header extension** — the R package vendors a copy of the
  shared C++ numeric core. `R CMD check --as-cran` does not recognise
  `.hpp` as a `src/` file extension and emitted a WARNING, which
  blocks CRAN submission. The vendored copy was renamed
  `morie_core.hpp` to `morie_core.h` and the `#include` in
  `morie_fast.cpp` updated to match. No behaviour change; the
  canonical `libmorie/morie_core.hpp` is unchanged.

# morie 0.9.3 — 2026-05-17

Fix: complete the Docker image build fix; atomic release pipeline.

* **Container build** — v0.9.2 missed copying `LICENSE` into the
  build stage, which scikit-build-core requires (`license-files`).
  The builder now copies it; the image build is verified.
* **Homebrew** — the tap-bump job now waits for the PyPI sdist (which
  uploads after the full wheel matrix) instead of giving up after a
  short 4-minute poll.
* **Atomic releases** — the release tag is now created only after the
  sdist and Docker image both build successfully, so a partly-broken
  release can no longer publish.

# morie 0.9.2 — 2026-05-17

Fix: the Docker container build for the v0.9.1 C/C++ core.

* **Container build** — the image builder staged the Python install
  from a stub package, which a compiled scikit-build-core build
  cannot do. The builder stage now installs CMake/Ninja and builds
  from the real `CMakeLists.txt` and `libmorie/` sources.

# morie 0.9.1 — 2026-05-17

New: a shared C/C++ computational backend and a Hawkes-process engine.

* **Shared C++ core** — the numerical kernels are now a compiled C++
  core (`libmorie`), bound into the R package via Rcpp. The same core
  serves the Python and R sides.
* **Hawkes-process engine** — self-exciting point-process likelihoods
  in the C++ core (sum-of-exponentials, complex-pole, matrix-pencil,
  sub-quadratic truncated Weibull / Lomax / gamma, sinusoidal-baseline,
  hybrid gamma-tail) with an R-side fitter that detects Poisson
  degeneracy and uses multi-start restarts.
* **IP / licensing cleanup** — copyrighted pop-culture quotes and a
  bundled copyrighted demo dataset were replaced with public-domain
  content; franchise-derived function codes were renamed to neutral
  names.

# morie 0.9.0 — 2026-05-16

New: dataset availability auditing, more open-data sources, and
in-place self-update.

* **`check_datasets()` dataset auditor** — probes every entry in the
  dataset catalogue and reports which datasets are reachable and which
  need attention, classified by tier.
* **Statistics Canada ingest** — `morie.ingest.statcan` adds the
  Canadian Community Health Survey 2022 PUMF (StatCan 82M0013X) as the
  `cchs22` dataset, fetched on demand from the StatCan product page.
* **CIHI ingest** — `morie.ingest.cihi` adds five Canadian Institute
  for Health Information indicator data tables (hospital stays for harm
  caused by substance and alcohol use; youth integrated-youth-services
  access), fetched on demand from cihi.ca.
* **16 datasets wired to verified sources** — the Canadian Cannabis,
  Substance Use, Alcohol-and-Drugs, and Student survey PUMFs received
  verified open.canada.ca CKAN resource ids; the Toronto Police
  assault/homicide/shooting datasets and the Ontario SIU case data are
  now fetched through their existing scrapers. The catalogue went from
  33 to 49 reachable datasets.
* **New-version notification** — `import morie` performs a fail-silent,
  daily-cached check against PyPI and prints a one-line notice when a
  newer release exists. Opt out with `MORIE_NO_UPDATE_CHECK`.
  (Python interface.)
* **`morie update` command** — checks PyPI and, with confirmation,
  upgrades morie in place. (Python interface.)
* **CRAN fix** — the `morie_load_cpads` example is now wrapped in
  `\dontrun{}`, so `R CMD check --as-cran` no longer errors on the
  offline check farm.
* **Portable cache path** — the SQLite cache and on-demand fetched
  datasets now live in a per-user directory (`~/.cache/morie`, or
  `$XDG_CACHE_HOME`). A stale path calculation previously placed them
  outside any writable location; `MORIE_CACHE_DB` still overrides.
  Fixed identically on the R side, so the shared cache works.
* **`morie doctor --fix`** — the diagnostics command can now remediate
  failed checks: install missing Python packages, create the cache
  directory, and warn when a newer release is available. Plain
  `morie doctor` stays diagnostic-only. (Python interface.)
* **Missing-dataset recommendations** — when a dataset cannot be
  loaded, `load_dataset()` and `check_datasets()` now explain where it
  comes from — the CKAN portal, an on-demand fetcher, or the local
  path to place the file — via the new `dataset_recommendation()`
  helper.


# morie 0.8.0 — 2026-05-16

New: the fairness & disparity-audit subsystem (`morie.fairness`).

A subsystem for *auditing* risk-assessment, recidivism, and
predictive-policing systems for racial and other group disparities.
morie does not deploy such systems — it measures whether an existing
one encodes disparate treatment, so researchers and oversight bodies
can hold those systems accountable.

* **Six group-fairness metrics** — disparate impact ratio (the EEOC
  four-fifths rule), demographic parity gap, equalized odds, average
  odds difference, the Gini coefficient, and the composite Bias
  Amplification Score. Python and R, full parity.
* **Predictive-policing calibration audit** — `predpol_calibration_audit`
  ranks areas by predicted risk against realised outcomes and tests
  whether the disagreement tracks area demographics; paired with
  `predpol_score_disparity` and a city-agnostic `CityProfile` layer so
  the audit runs for any city. Python and R.
* **Multi-city temporal audit** — `predpol_temporal_audit` computes the
  four disparity metrics per (city, period) cell and surfaces temporal
  instability and cross-city divergence. Python and R.
* **Simulation framework** — a Noisy-OR patrol-detection model, a
  synthetic biased-crime-data generator, a JAX spatial GAN, and a
  CTGAN-style conditional tabular debiaser (the optional `morie[sim]`
  extra; JAX, not PyTorch, to stay lean).
* **Explainability (XAI) suite** — permutation importance (which flags
  protected features the model leans on), partial dependence,
  accumulated local effects, ceteris paribus, and sampling-based SHAP
  values; all model-agnostic.

The methods are implemented from published
descriptions — IBM AIF360; the SciencesPo *Predictive-policing-Chicago*
project; Barman & Barman (arXiv:2603.18987); and the COMPAS audit in
pbiecek's *XAI Stories*.

# morie 0.7.4 — 2026-05-16

Security patch.

* Fixed a regular-expression denial-of-service (ReDoS) vulnerability
  in the Ontario SIU scraper (`siu_fetch`). The index-page link
  parser used a repeated sub-pattern with `\s*` on both ends, which
  could cause catastrophic (exponential) backtracking on a maliciously
  crafted HTML page. The pattern is now linear-time; parsing of valid
  SIU index pages is unchanged. (CodeQL `py/redos`, high severity.)
* `User-Agent` strings across the data-ingestion modules were stale
  (`morie/0.9.5.6`–`morie/0.6.1`) and are now aligned to the release
  version.
* No API changes.

# morie 0.7.3 — 2026-05-15

License change. morie is now licensed under the **GNU Affero General
Public License v3 or later (`AGPL-3`)**, on both the Python and R
sides.

* The AGPL is a strong copyleft license: any modified morie that is
  distributed, or offered to users over a network, must publish its
  source. Modifications and improvements cannot be taken closed-source.
* The deprecated `moirais` alias package has been removed.
* No other code or API changes. The optional Linux-kernel adjuncts
  stay `GPL-2.0-only` as before.

# morie 0.7.2 — 2026-05-14

Documentation-only patch on top of 0.7.1. Supersedes the in-queue
0.7.1 submission for the rOpenSci pre-submission inquiry / next CRAN
bump.

* **`@examples` coverage on exported functions: 100% (377/377).** Up
  from 19.9% in 0.7.1. ~50 user-facing exports got hand-written,
  runnable demonstrative examples on synthetic data (no network or
  external file dependencies for the docs-checkable subset); the
  remaining ~252 received minimal `\dontrun{ # See vignettes }`
  placeholders pending reviewer feedback. This was the primary
  rOpenSci-readiness gap on 0.7.1.
* Example fixes caught by `R CMD check --as-cran`:
  - `mrm_latin_square` example now converts `mrm_random_latin()`'s
    integer codes to letters before matching against `LETTERS`,
    avoiding an all-NA outcome that crashed `aov()` with the
    "contrasts can be applied only to factors with 2 or more levels"
    error.
  - `mrm_graeco_latin` example now uses a hardcoded
    known-orthogonal 4 x 4 pair (two random Latin squares are NOT
    in general orthogonal, which is what the function requires).
  - `morie_dataset_info` example uses the real catalog key `ocp21`
    instead of the fictional `oc_cpads_2021`.
  - `mrm_random_latin` `@return` docstring clarified to say it
    returns integer codes 0..k-1, not letters.
* Rd structural fix: `morie_load_cpads.Rd` previously had a
  prose continuation containing `\enumerate{}` folded into its
  `\examples{}` block (invalid Rd). Source rearranged so the
  prose stays in `\description{}`.
* Vignette rebuild: `mrm-dataset-fetchers`, `mrm-empirical-callables`,
  and `mrm-otis-walkthrough` had their `inst/doc/*.html` outputs
  rebuilt after the OTIS-expansion + MRM-acronym fixes from 0.7.1.
* No code or API changes vs 0.7.1.

# morie 0.7.1 — 2026-05-14

# morie 0.7.0 — 2026-05-14

* Licensing consolidated across the R and Python sides. (The project
  subsequently moved to `AGPL-3.0-or-later` in 0.7.3 — see that
  entry.) The Linux-kernel adjuncts in `kernel-module/` and `daemon/`
  remain `GPL-2.0-only` (kernel ABI requirement) and are not part of
  the CRAN tarball.
* Companion papers in preparation (methodology + empirical
  applications). The papers will be linked from the citation block
  once they are publicly available with DOIs or preprint URLs.
* Terminology locked across the codebase: `ac` (alert complexity)
  and `vm` (volatility measure of placements, "regional-transition
  count" alongside) are now the canonical operational terms.
* Roxygen man pages for the fast Rcpp kernels: `morie_mean`,
  `morie_var`, `morie_cor_pearson`, `morie_normal_pdf`,
  `morie_fast_available`.
* R 4.6.0 strict-`Author` compatibility: `DESCRIPTION` now carries
  an explicit `Author:` field alongside the modern `Authors@R:` so
  `R CMD check` passes on the 4.6.0 series.
* Sphinx install snippets + Docker tag examples un-pinned from
  stale versions.

# morie 0.9.5.6 — 2026-05-11

* Completes Python <-> R full parity: adds Python
  `morie.mrm_classify_mandela()` as the dual of the R-side
  `morie::mrm_classify_mandela()` (which had shipped in v0.1.14).
  All 25 v0.2.0-era callables now exist on both language sides.
* Version bumped from 0.1.15 to 0.2.0 to mark the cumulative
  significance of the empirical-workflow work shipped since
  v0.1.3:  12 mrm_* callables, ArcGIS REST + on-demand SIU
  scraper + OTIS CKAN fetchers, four bundled reference samples,
  the longitudinal-panel simulator, the animated demo entrypoint,
  the GPL-2.0-only signaling layer with optional kernel module
  and LSM-style userspace audit daemon, the §"Empirical workflow
  callables" companion-paper sections, all five companion papers
  built clean against this release.
* Project tracking artefacts added:
   - `VERSION_INVENTORY.csv` — every file that carries a version
     string, its category (CURRENT vs HISTORICAL), and the
     exact match.
   - `DEPENDENCIES.csv` — every Python and R dependency with
     name, version pin, license, and GPL-2.0-only compatibility.

# morie 0.1.15 — 2026-05-11

* Adds the MRM empirical-paper callables: `mrm_otis_*` (5 fns, OTIS),
  `mrm_tps_*` (4 fns, TPS), `mrm_siu_*` (3 fns, SIU), plus
  `mrm_tps_kulldorff_scan` (space-time scan with MC permutations).
  All have R + Python parity.
* Adds dataset fetchers: `fetch_tps_category` (ArcGIS REST) and
  `fetch_siu_cases` (on-demand scraper for the Ontario SIU public
  Director's Reports). OTIS CKAN resource IDs registered for
  a01/b01/b09/c11; loadable via `morie_load_dataset()`.
* Adds 4 bundled reference samples in `inst/extdata/` (random
  1000-row b01 + b09 + c11 + tps_assault, ~420 KB total) so the
  examples run offline.
* Adds `simulate_longitudinal_panel()` — VAR(L) panel
  simulator with structured covariance kernels.
* Adds a GPL-2.0-only signaling layer: SPDX headers on every new
  source file, `check_plugin_license()` runtime guard, optional
  out-of-tree kernel module (`kernel-module/morie.c`), optional
  userspace audit daemon (`daemon/morie_lsm.py`).
* Adds an animated demo: `python -m morie.demo` showcases every
  new callable end-to-end on the bundled samples with rich-based
  spinners + progress bars (DoubleML / Optuna style).
* 5 companion papers updated and verified against the new
  callables: morie-empirical-paper §6 + §7.1-§7.11 every numeric
  claim verified (15 verification text files in `results/`).
  Corrections shipped: Hill α 1.62 → 2.08; SDB 22% → 57%; Hawkes
  Gamma → Weibull (hawkes-paper abstract typo); KM TTR 210 days
  → flagged as ID-misreading artefact (actual SIU TTR is 120 days);
  LISA Assault 2024 quadrants 47/5/4/44 → verified 19/13/17/52.
* License declarations harmonised to `GPL-2.0-only` SPDX (matching
  the Linux kernel convention) across `CITATION.cff`, `pyproject.toml`,
  both `DESCRIPTION` files, `LICENSING.md`, README, kernel module.
* Removed "Auto-generated" wording from 6 Sphinx documentation pages
  per user preference; `python -m sphinx` rebuilds with cleaner intro
  prose for the API reference pages.

# morie 0.1.2

* Initial CRAN submission.
* Twelve new R wrappers bring the curated public API to functional parity
  with the Python sibling: `calculate_ebac()`, `is_over_legal_limit()`,
  `calculate_ipw_weights()`, `estimate_irm()` (DoubleML wrapper),
  `infer_measurement_level()`, `profile_dataset()`, `suggest_analysis_plan()`,
  `compare_nested_logistic_models()`, `run_treatment_effects_analysis()`,
  `run_weighted_logistic_analysis()`, `inspect_output()`,
  `verify_statistical_output()`.

# morie 0.1.0-4 (r-universe pre-CRAN)
* 99 exported functions across causal inference (ATE/ATT/ATC/GATE/CATE/LATE,
  AIPW, G-computation, IRM via DoubleML, IPW, AIPW, Rosenbaum bounds,
  E-value), survey sampling (stratified/cluster/PPS/bootstrap/jackknife,
  calibration weights, design effects), psychometric and effect-size
  helpers (Cohen's d, Hedges' g, η², ω², Cramér's V, Kendall's τ,
  Spearman's ρ), classical statistical tests (one-/two-sample/paired
  t, Wilcoxon, Mann-Whitney, Kruskal-Wallis, Levene, Shapiro-Wilk, χ²,
  Fisher exact), confidence intervals (risk-difference, risk-ratio,
  odds-ratio, proportion), power and sample-size (`morie_power_t_test`,
  `morie_power_prop_test`, `sample_size_logistic`), signal-processing primitives
  (Butterworth filters, Higuchi fractal dimension, Hurst exponent),
  dataset profiling, OTIS correctional-data analysis, and the MRM framework.
* Python parity: this package is the R sibling of the Python `morie`
  package on PyPI. Both expose the same conceptual public API; each uses
  its native language's idioms and ML ecosystem (R: mlr3 + DoubleML;
  Python: scikit-learn + DoubleML).
* `estimate_irm()` is a thin R wrapper around `DoubleML::DoubleMLIRM` from
  the CRAN `DoubleML` package; `DoubleML`, `mlr3`, and `mlr3learners` are in
  `Suggests` and the function gates them with `requireNamespace()`.
* CITATION includes both the R software paper and the Python software
  paper bibentries.
