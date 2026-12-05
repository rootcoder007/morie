/* Verify a signature someone else made, with the vendored core.
 *
 * The other direction from pq-slh-check: this one trusts nothing it produced
 * itself. Given pk, message and signature as files, it answers whether the
 * signature is valid -- so a signature made by the R package must pass here.
 */
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <cstdint>

#include "rmbl_ct.h"
#include "rmbl_slhdsa_core.h"
#include "rmbl_host.h"

#define SLH_NS slh128s
#define SLH_N 16
#define SLH_H 63
#define SLH_D 7
#define SLH_A 12
#define SLH_K 14
#define SLH_SHA2 1
#include "rmbl_slhdsa_body.h"

static std::vector<unsigned char> slurp(const char *path) {
    std::vector<unsigned char> out;
    FILE *f = std::fopen(path, "rb");
    if (!f) { std::printf("cannot open %s\n", path); std::exit(2); }
    unsigned char buf[4096];
    size_t n;
    while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) {
        out.insert(out.end(), buf, buf + n);
    }
    std::fclose(f);
    return out;
}

int main(int argc, char **argv) {
    if (argc < 4) {
        std::printf("usage: %s pk sig msg\n", argv[0]);
        return 2;
    }
    const std::vector<unsigned char> pk = slurp(argv[1]);
    const std::vector<unsigned char> sig = slurp(argv[2]);
    const std::vector<unsigned char> msg = slurp(argv[3]);
    std::printf("pk %zu sig %zu msg %zu\n", pk.size(), sig.size(), msg.size());
    if (pk.size() != static_cast<size_t>(slh128s::kPkBytes)) {
        std::printf("public key is not %d bytes\n", slh128s::kPkBytes);
        return 2;
    }
    const int r = slh128s::verify(sig.data(), sig.size(), msg.data(), msg.size(),
                                  nullptr, 0, pk.data(), nullptr, 0, false);
    std::printf("verify=%d (%s)\n", r, r == 0 ? "valid" : "invalid");
    return r == 0 ? 0 : 1;
}
