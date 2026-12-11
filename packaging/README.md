# morie system packages

Signed `.deb` and `.rpm` packages of `morie` are published to the
[rootcoder007/apt-morie](https://github.com/rootcoder007/apt-morie) repository,
served at [apt.rmorie.com](https://apt.rmorie.com/), by the `release-debrpm.yml`
GitHub Actions workflow on every `v*` tag.

## Install morie on Debian/Ubuntu

The repository is signed with post-quantum keys. apt checks them through
[noqtis](https://noqtis.dev), which the first commands install.

```bash
sudo apt update && sudo apt install ca-certificates curl gpgv openssh-client
curl -fsSL https://github.com/rootcoder007/noqtis/releases/latest/download/install.sh \
  | sudo sh -s -- --prefix /usr/local
sudo noqtis apt hook install
sudo install -d -m 0755 /etc/apt/keyrings
sudo curl -fsSL https://apt.rmorie.com/repo.asc -o /etc/apt/keyrings/rootcoder007.asc
echo "deb [signed-by=/etc/apt/keyrings/rootcoder007.asc] https://apt.rmorie.com/apt stable main" \
  | sudo tee /etc/apt/sources.list.d/morie.list
sudo apt update
sudo apt install morie
```

Supported architectures: `amd64`, `arm64`.

## Install morie on Fedora and Rocky Linux 10

```bash
# Fedora 43+ (43 and 44 refuse the second key; that is expected)
sudo rpm --import https://apt.rmorie.com/repo.asc
sudo curl -fsSL https://apt.rmorie.com/rpm/morie.repo -o /etc/yum.repos.d/morie.repo
sudo dnf install morie

# Rocky Linux 10
sudo dnf install epel-release
sudo dnf config-manager --set-enabled crb
sudo rpm --import https://apt.rmorie.com/repo.asc
sudo curl -fsSL https://apt.rmorie.com/rpm/morie.repo -o /etc/yum.repos.d/morie.repo
sudo dnf install morie
```

The package needs Python 3.11.5 or newer, so it does not install on Rocky
Linux 9 or 8.

Supported architectures: `x86_64`, `aarch64`.

## How the packages are built

Both flavours are produced from the morie Python wheel by [fpm](https://github.com/jordansissel/fpm):

- `packaging/fpm-deb.sh <VERSION> [amd64|arm64]` &rarr; `dist/morie_<VERSION>_<ARCH>.deb`
- `packaging/fpm-rpm.sh <VERSION> [x86_64|aarch64]` &rarr; `dist/morie-<VERSION>.<ARCH>.rpm`

Each package installs:

- `/usr/local/bin/morie` &mdash; thin bash launcher.
- `/opt/morie/venv/` &mdash; private virtualenv populated by the post-install
  scriptlet via `pip install morie==<VERSION>` (depends on system `python3
  >= 3.11.5`).

This keeps system Python untouched and lets us ship a single binary-agnostic
package per architecture.

## Signing

The packages are signed in apt-morie, not here: `release-debrpm.yml` hands them
over and apt-morie's `publish.yml` signs with two post-quantum keys, ML-DSA-87
with Ed448 and SLH-DSA-SHAKE-256s, through
[noqtis](https://noqtis.dev):

- every `.rpm` carries both signatures
- apt `Release` is signed as `Release.gpg` and `InRelease`
- dnf `repomd.xml` has a detached signature, `repomd.xml.asc`

`.deb` packages are authenticated through the signed apt `Release` /
`InRelease`. The public keys are at `https://apt.rmorie.com/repo.asc`.

## Verifying a downloaded package manually

```bash
# .rpm, with rpm 6 (Fedora 43+)
sudo rpm --import https://apt.rmorie.com/repo.asc
rpm --checksig morie-<VERSION>.x86_64.rpm
```

`.deb` files are verified by `apt` against the repository's signed
`Release` / `InRelease` when installed from the apt repo; a standalone
`.deb` downloaded outside the repo carries no embedded signature.

## Local dry-run (no signing)

```bash
gem install --no-document fpm
python -m build --wheel --outdir dist/
./packaging/fpm-deb.sh 0.8.0 amd64
./packaging/fpm-rpm.sh 0.8.0 x86_64
```
