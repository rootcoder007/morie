# morie system packages

Signed `.deb` and `.rpm` packages of `morie` are published to the
[rootcoder007/apt-morie](https://github.com/rootcoder007/apt-morie) repository,
served at [apt.rmorie.com](https://apt.rmorie.com/), by the `release-debrpm.yml`
GitHub Actions workflow on every `v*` tag.

## Install morie on Debian/Ubuntu

```bash
sudo install -d -m 0755 /etc/apt/keyrings
curl -fsSL https://apt.rmorie.com/key.gpg \
  | sudo gpg --dearmor -o /etc/apt/keyrings/rootcoder007.gpg
echo "deb [signed-by=/etc/apt/keyrings/rootcoder007.gpg] https://apt.rmorie.com/apt stable main" \
  | sudo tee /etc/apt/sources.list.d/morie.list
sudo apt update && sudo apt install morie
```

Supported architectures: `amd64`, `arm64`.

## Install morie on Fedora and Rocky Linux 10

```bash
# Fedora 41+
sudo dnf config-manager addrepo --from-repofile=https://apt.rmorie.com/rpm/morie.repo
sudo dnf install morie

# Rocky Linux 10
sudo curl -fsSL https://apt.rmorie.com/rpm/morie.repo -o /etc/yum.repos.d/morie.repo
sudo dnf install morie
```

The package needs Python 3.11.5 or newer, so it does not install on Rocky
Linux 9 or older.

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

Repository artifacts are authenticated with the project GPG key:

- `.rpm` &rarr; `rpmsign --addsign` (embedded per-package signature)
- apt `Release` &rarr; detached + clearsigned (`Release.gpg` + `InRelease`)
- dnf `repomd.xml` &rarr; detached signature at `repomd.xml.asc`

`.deb` packages are authenticated through the signed apt `Release` /
`InRelease` rather than an embedded per-package signature.

The ASCII-armored public key is published at
`https://apt.rmorie.com/key.gpg`.

## Verifying a downloaded package manually

```bash
# .rpm
rpm --import https://apt.rmorie.com/key.gpg
rpm --checksig morie-0.8.0.x86_64.rpm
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
