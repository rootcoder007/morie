# The post-quantum cores, taken from rmoriebricklayer

SLH-DSA (FIPS 205) and HQC for the Python package are bricklayer's C++ cores,
vendored rather than reimplemented. The Python package is pure Python for
everything else it ships, and that was the wrong model here: a second
implementation of a standardised signature scheme is a second thing to audit,
and it would not be the code the R package has already had under AddressSanitizer,
its own fuzz targets and the constant-time tooling.

## What is here and where it came from

Taken verbatim from `rmoriebricklayer` `src/`:

| file | what it is |
|---|---|
| `rmbl_slhdsa_body.h` | FIPS 205 hypertree, WOTS+, FORS; included once per parameter set |
| `rmbl_slhdsa_core.h` | the shared declarations, with its two `R.h` includes removed (nothing in it uses an R object) |
| `rmbl_hqc_core.h` | HQC-128 code-based KEM |
| `rmbl_hqc.cpp` | the HQC entry points |
| `rmbl_ct.h` | constant-time helpers the cores call |
| `rmbl_keccak.h`, `rmbl_keccak.cpp` | SHAKE, used by the non-SHA-2 instantiations |
| `rmbl_sha_portable.cpp` | *generated*: SHA-2, HMAC and MGF1 taken out of the R-coupled files |

`rmbl_sha_portable.cpp` is not copied by hand. `extract-sha.py` takes each
function from `rmbl_core.cpp`, `rmbl_digest.cpp` and `rmbl_mgf1.cpp` between its
definition and its closing brace, and puts it in a unit with no R dependency.
Run it again after moving bricklayer.

`rmbl_host.h` is the only thing written for this build: the cores call
`::rmbl::check_interrupt()` to poll R's interrupt flag, and there is no R here,
so it does nothing.

## Licence

Both sides are AGPL-3.0-or-later. The vendored files carry their own SPDX
headers and keep bricklayer's copyright; this package's licence is unchanged.

## How it is checked

`tests/` holds three programs that build against these files with no R on the
include path:

- `pq-sha-check.cpp` — SHA-256 against the FIPS 180-4 vector, the midstate path
  against one-shot hashing, and HMAC and MGF1 against values Python computes
  independently.
- `pq-slh-check.cpp` — key generation, signing and verification for
  SLH-DSA-SHA2-128s, asserting the 32/64/7856 byte sizes, that a changed message
  fails, and that signing is deterministic with a fixed `opt_rand`.
- `pq-slh-vrf.cpp` — verifies a signature the program did not make, which is
  what makes the interoperability claim in `tests/xcheck-slh.R` meaningful.

`xcheck-slh.R` asks the R package to verify a signature produced here, and this
build to verify one produced there. Both directions have been seen to pass,
which is the only evidence that the parameters and the SHA-2 address layout
match; a scheme that verifies only against itself passes every round-trip test
and interoperates with nothing.
