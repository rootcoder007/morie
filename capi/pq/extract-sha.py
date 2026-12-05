"""Assemble a portable SHA-2/HMAC/MGF1 unit from bricklayer's sources.

The SLH-DSA and HQC cores call rmbl_sha256_* and rmbl_keccak_*, but those live in
rmbl_core.cpp, rmbl_digest.cpp and rmbl_mgf1.cpp, which include R.h and carry
SEXP wrappers. This takes whole functions out of them rather than retyping them,
so the hashing under a signature in the Python wheel is the hashing under a
signature in the R package: one implementation, audited once.

Every piece is taken from its definition to the closing brace at column zero, or
as a whole anonymous namespace block, so a change upstream produces a different
unit or a loud failure, never a truncated function.
"""

import re

SRC = "/home/rootcoder/work/rmorie-bricklayer/src"
CORE = f"{SRC}/rmbl_core.cpp"
DIGEST = f"{SRC}/rmbl_digest.cpp"
MGF1 = f"{SRC}/rmbl_mgf1.cpp"
OUT = "/home/rootcoder/work/gh-2026-12-03/morie-fix-pqc/capi/pq/rmbl_sha_portable.cpp"


def read(path):
    with open(path) as fh:
        return fh.read().splitlines()


def fn(lines, start_pat, label):
    """A definition through its closing brace at column zero."""
    for i, line in enumerate(lines):
        if re.match(start_pat, line):
            for j in range(i + 1, len(lines)):
                if lines[j] == "}":
                    return "\n".join(lines[i:j + 1])
            raise SystemExit(f"{label}: no closing brace after line {i + 1}")
    raise SystemExit(f"{label}: definition not found")


def ns_block(lines, label):
    """The contents of the file's first anonymous namespace."""
    start = next(i for i, l in enumerate(lines) if l == "namespace {")
    end = next(i for i in range(start + 1, len(lines))
               if lines[i].startswith("}  // namespace"))
    return "\n".join(lines[start + 1:end]), label


core, digest, mgf1 = read(CORE), read(DIGEST), read(MGF1)

sha256_internals, _ = ns_block(core, "sha256")
sha512_internals, _ = ns_block(digest, "sha512")

parts = [
    ("sha256 raw", fn(core, r"^void rmbl_sha256_midstate\(", "midstate")),
    ("sha256 finish", fn(core, r"^void rmbl_sha256_finish\(", "finish")),
    ("sha256 raw", fn(core, r"^void rmbl_sha256_raw\(", "raw")),
    ("sha512 raw", fn(digest, r"^void rmbl_sha512_raw\(", "sha512 raw")),
    ("sha512 midstate", fn(digest, r"^void rmbl_sha512_midstate\(", "sha512 midstate")),
    ("sha512 finish", fn(digest, r"^void rmbl_sha512_finish\(", "sha512 finish")),
    ("shax", fn(mgf1, r"^inline void shax\(", "shax")),
    ("hmac", fn(mgf1, r"^void rmbl_hmac_shax\(", "hmac")),
    ("mgf1", fn(mgf1, r"^void rmbl_mgf1_shax\(", "mgf1")),
]

header = '''/* SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * SHA-2, HMAC and MGF1 for the post-quantum cores, taken from
 * rmoriebricklayer's src/rmbl_core.cpp, src/rmbl_digest.cpp and
 * src/rmbl_mgf1.cpp by capi/pq/extract-sha.py.
 *
 * Those files include R.h and wrap every function in an SEXP entry point, none
 * of which the Python build uses; the functions themselves touch no R object.
 *
 * Do not edit. Regenerate with the script.
 */

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "rmbl_ct.h"

/* shax dispatches on output length and is written above the definitions it
 * calls, so the two it reaches are declared here. */
extern "C" {
void rmbl_sha256_raw(const unsigned char *data, size_t len, unsigned char out[32]);
void rmbl_sha512_raw(const unsigned char *data, size_t len, unsigned char out[64]);
void rmbl_sha512_midstate(const unsigned char block[128], uint64_t state_out[8]);
void rmbl_sha512_finish(const uint64_t state_in[8], size_t prefix_blocks,
                        const unsigned char *tail, size_t taillen,
                        unsigned char out[64]);
}

namespace {

'''

body = header
body += sha256_internals + "\n\n"
body += sha512_internals + "\n\n"
body += "}  // namespace\n\n"
# rmbl_slhdsa_core.h declares these extern "C"; a definition with C++ linkage
# would be a different symbol and fail to link
body += 'extern "C" {\n\n'
body += "\n\n".join(p for _, p in parts) + "\n\n"
body += '}  /* extern "C" */\n' 

with open(OUT, "w") as fh:
    fh.write(body)

print(f"wrote {OUT}: {len(body.splitlines())} lines")
for label, p in parts:
    print(f"  {len(p.splitlines()):4d}  {label}")