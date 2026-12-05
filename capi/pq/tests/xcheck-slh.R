# Does bricklayer accept a signature made by the Python build's core?
#
# The two implementations now share their source, so agreement is expected --
# but "expected" is not "checked", and a parameter or address-layout mistake
# produces a signature that verifies only against itself. This asks the other
# implementation directly.

readb <- function(p) readBin(p, "raw", n = file.info(p)$size)

pk <- readb("/tmp/xcheck/pk.bin")
sig <- readb("/tmp/xcheck/sig.bin")
msg <- readb("/tmp/xcheck/msg.bin")

cat("pk", length(pk), "sig", length(sig), "msg", length(msg), "\n")

vrfy <- function(pk, msg, sig) {
  rmoriebricklayer:::.rmbl_fips_verify("SLH-DSA-SHA2-128s", pk, msg, raw(0), sig, "none")
}

cat("bricklayer on our signature:", vrfy(pk, msg, sig), "\n")

# a control: the same signature over one changed byte of message
msg2 <- msg
msg2[1] <- as.raw(bitwXor(as.integer(msg2[1]), 1L))
cat("bricklayer on a changed message:", vrfy(pk, msg2, sig), "\n")

# and the reverse direction: a signature bricklayer makes, over the same message
# SK.seed(16) || SK.prf(16) || PK.seed(16) || PK.root(16) is 64 bytes; the
# seed the C program used is the byte sequence 1..48
seed <- as.raw(1:48)
# 48 + 16: pk is PK.seed || PK.root, and the secret key already carries
# PK.seed inside the seed, so only the root is appended
key <- rmoriebricklayer::fipskey("SLH-DSA-SHA2-128s", public = pk,
                                 secret = c(seed, pk[17:32]))
theirs <- tryCatch(rmoriebricklayer::cpssign(msg, key), error = function(e) e)
if (inherits(theirs, "error")) {
  cat("could not sign from R:", conditionMessage(theirs), "\n")
} else {
  # the R side hands back hex, and rmorie's own wrapper decodes it before use
  hex <- theirs$signature
  s2 <- if (is.character(hex)) {
    as.raw(strtoi(substring(hex, seq(1, nchar(hex), 2),
                            seq(2, nchar(hex), 2)), 16L))
  } else hex
  cat("bricklayer sig bytes:", length(s2), "\n")
  ok <- vrfy(pk, msg, s2)
  cat("bricklayer's own signature verifies:", ok, "\n")
  writeBin(s2, "/tmp/xcheck/sig_r.bin")
}