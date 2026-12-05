# Does bricklayer recover the shared secret from a ciphertext the Python build
# made? HQC shares its source with the R package now, but "shares its source" is
# a claim about a build, not about bytes on a wire, and the two packaging paths
# differ. This asks the other implementation.

readb <- function(p) readBin(p, "raw", n = file.info(p)$size)

dk <- readb("/tmp/hqcx/dk.bin")
ct <- readb("/tmp/hqcx/ct.bin")
ss <- readb("/tmp/hqcx/ss.bin")

cat("dk", length(dk), "ct", length(ct), "ss", length(ss), "\n")

# the same key object rmorie's native path builds
key <- structure(
  list(public = "", secret = .morie_pqc_r2h(dk), level = 1L),
  class = c("bricklayer_hqc_key", "list")
)

got <- rmoriebricklayer::hqcdecap(key, ct)
got <- .morie_pqc_h2r(got)

cat("bricklayer recovers our shared secret:", identical(got, ss), "\n")

# a control: damaged ciphertext must not yield the same secret
ct2 <- ct
ct2[10] <- as.raw(bitwXor(as.integer(ct2[10]), 1L))
got2 <- .morie_pqc_h2r(rmoriebricklayer::hqcdecap(key, ct2))
cat("damaged ciphertext gives a different secret:", !identical(got2, ss), "\n")
