"""Make a portable keccak unit out of bricklayer's rmbl_keccak.cpp.

The primitives (f1600, init/absorb/finalize/squeeze, shake128/256, sha3-*,
sha1) sit above the first SEXP entry point; everything below it is R glue, and
the file's includes pull in R.h and rmbl_entry.h. HQC's XOF is SHAKE, so this
one is not optional the way the SHAKE path of SLH-DSA would be.

The cut is at the first line beginning with ``SEXP``, which is where the
R-facing half starts, so an upstream rearrangement produces a different unit or
a build error rather than a unit that half exists.
"""

SRC = "/home/rootcoder/work/rmorie-bricklayer/src/rmbl_keccak.cpp"
OUT = "/home/rootcoder/work/gh-2026-12-03/morie-fix-pqc/capi/pq/rmbl_keccak_portable.cpp"

R_INCLUDES = ("#include <R.h>", "#include <Rinternals.h>", '#include "rmbl_entry.h"')

HEADER = """/* SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * Keccak, SHA-3 and SHAKE, taken from rmoriebricklayer's src/rmbl_keccak.cpp by
 * capi/pq/extract-keccak.py, everything above that file's first R entry point.
 * The two R headers and rmbl_entry.h are dropped with it: nothing in the
 * primitives uses an R object. HQC's extendable output function is SHAKE, so
 * unlike SLH-DSA's SHAKE instantiation this unit is load-bearing.
 *
 * Do not edit. Regenerate with the script.
 */
"""


def main() -> None:
    with open(SRC) as fh:
        lines = fh.read().splitlines()

    cut = next(i for i, line in enumerate(lines) if line.startswith("SEXP "))
    body = [line for line in lines[:cut] if line.strip() not in R_INCLUDES]

    # the cut lands inside the extern "C" block the primitives are declared in
    with open(OUT, "w") as fh:
        fh.write(HEADER + "\n" + "\n".join(body) + '\n\n}  /* extern "C" */\n')

    print(f"wrote {OUT}: {len(body) + len(HEADER.splitlines())} lines")


if __name__ == "__main__":
    main()
