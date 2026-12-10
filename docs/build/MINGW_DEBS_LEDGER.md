# MINGW cross-toolchain .deb externalization ledger — S19 governance repair (2026-12-10)

Law: REPOSITORY_HYGIENE "Forbidden in Git" rule 3 (no archive blobs; dependencies
ship as extracted pinned trees) + ARTIFACT_LIFECYCLE CACHE class (re-obtainable
by recipe) + SIZE_BUDGET (tools/ area 59.3 MB vs 1.5 MB budget at the S19
baseline; 57 MB of it was these four .debs).

The Windows x86_64 cross-build lane is BLOCKED in v0.0.7.1 (documented in
docs/releases/RELEASE_v0.0.7.1.md). The four Debian packages were committed
by the 2026-12-05 recovery wave (57e4da26) to preserve the mingw toolchain
source. Per the no-archive law they are now externalized: untracked, kept as
a local cache under the (gitignored) `tools/mdebs/` path, and re-fetchable
deterministically from the pinned Debian pool URLs below. `make DEV=1`
targets are unaffected (Linux toolchain).

Fetch recipe: `bash scripts/build/fetch_mingw_mdebs.sh` (verifies every
SHA-256 before use; refuses to overwrite a populated cache).

| Package (file) | Version | SHA-256 | Pinned source URL |
|---|---|---|---|
| `g++-mingw-w64-x86-64-posix` | 14.2.0-19+27+b1 | `cfa1773c2d0184819050138e587a81606d04a5f92e278b521b72b776d2c256c1` | `http://deb.debian.org/debian/pool/main/g/gcc-14/g++-mingw-w64-x86-64-posix_14.2.0-19+27+b1_amd64.deb` |
| `gcc-mingw-w64-base` | 14.2.0-19+27+b1 | `8d2c64b886ab4a435a78ddc4cd3b510f149b65fbd6be8472e8f460627562718a` | `http://deb.debian.org/debian/pool/main/g/gcc-14/gcc-mingw-w64-base_14.2.0-19+27+b1_amd64.deb` |
| `gcc-mingw-w64-x86-64-posix` | 14.2.0-19+27+b1 | `e32d24cfd1482394f16d9a84c1d0a9f5aa08ee826a79acc383c70cc8c23c4fe5` | `http://deb.debian.org/debian/pool/main/g/gcc-14/gcc-mingw-w64-x86-64-posix_14.2.0-19+27+b1_amd64.deb` |
| `mingw-w64-common` | 12.0.0-5 | `97dce5d0d8aff1cade4786ad4ef5078345477a598829afcac2e7f2fbc5399990` | `http://deb.debian.org/debian/pool/main/m/mingw-w64/mingw-w64-common_12.0.0-5_all.deb` |

Extraction tree: `tools/mingw-root/` (already gitignored, on-disk only; see
docs/ENGINEERING_ARCHITECTURE_MAP.md "Windows" row). The committed blobs
remain recoverable from Git history (no history rewrite).

Untracked: 2026-12-10, S19 repair (docs/audit/PATH_AUDIT_20261210.md family
`tools-mdebs`). Post-removal tools/ area = 503,560 bytes (under the
1,496,012-byte budget — no exception needed).
