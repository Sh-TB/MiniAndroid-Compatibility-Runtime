#!/usr/bin/env bash
# scripts/build/fetch_mingw_mdebs.sh — re-fetch the pinned mingw cross-toolchain
# Debian packages (S19 externalization; see docs/build/MINGW_DEBS_LEDGER.md).
#
# Law: ARTIFACT_LIFECYCLE CACHE class — the .debs never enter Git again; this
# recipe + the SHA-256 pins ARE the preservation record. Idempotent: refuses to
# overwrite a populated cache; verifies every SHA-256 before declaring success.
set -euo pipefail

DEST="$(dirname "$0")/../../tools/mdebs"
mkdir -p "$DEST"

declare -A PINS=(
  [g++-mingw-w64-x86-64-posix_14.2.0-19+27+b1_amd64.deb]="cfa1773c2d0184819050138e587a81606d04a5f92e278b521b72b776d2c256c1"
  [gcc-mingw-w64-base_14.2.0-19+27+b1_amd64.deb]="8d2c64b886ab4a435a78ddc4cd3b510f149b65fbd6be8472e8f460627562718a"
  [gcc-mingw-w64-x86-64-posix_14.2.0-19+27+b1_amd64.deb]="e32d24cfd1482394f16d9a84c1d0a9f5aa08ee826a79acc383c70cc8c23c4fe5"
  [mingw-w64-common_12.0.0-5_all.deb]="97dce5d0d8aff1cade4786ad4ef5078345477a598829afcac2e7f2fbc5399990"
)
declare -A URLS=(
  [g++-mingw-w64-x86-64-posix_14.2.0-19+27+b1_amd64.deb]="http://deb.debian.org/debian/pool/main/g/gcc-14/g++-mingw-w64-x86-64-posix_14.2.0-19+27+b1_amd64.deb"
  [gcc-mingw-w64-base_14.2.0-19+27+b1_amd64.deb]="http://deb.debian.org/debian/pool/main/g/gcc-14/gcc-mingw-w64-base_14.2.0-19+27+b1_amd64.deb"
  [gcc-mingw-w64-x86-64-posix_14.2.0-19+27+b1_amd64.deb]="http://deb.debian.org/debian/pool/main/g/gcc-14/gcc-mingw-w64-x86-64-posix_14.2.0-19+27+b1_amd64.deb"
  [mingw-w64-common_12.0.0-5_all.deb]="http://deb.debian.org/debian/pool/main/m/mingw-w64/mingw-w64-common_12.0.0-5_all.deb"
)

rc=0
for f in "${!PINS[@]}"; do
  want="${PINS[$f]}"
  dest="$DEST/$f"
  if [ -f "$dest" ]; then
    got="$(sha256sum "$dest" | cut -d' ' -f1)"
    if [ "$got" = "$want" ]; then
      echo "OK (cached, SHA verified): $f"
      continue
    fi
    echo "REFUSE: $dest exists with WRONG sha256 ($got) — remove it manually if you trust the pin refresh." >&2
    rc=1
    continue
  fi
  echo "fetch: ${URLS[$f]}"
  curl -fsSL -o "$dest" "${URLS[$f]}" || { echo "FETCH FAILED: ${URLS[$f]}" >&2; rc=1; continue; }
  got="$(sha256sum "$dest" | cut -d' ' -f1)"
  if [ "$got" != "$want" ]; then
    echo "SHA MISMATCH for $f: got $got want $want — deleting." >&2
    rm -f "$dest"
    rc=1
  else
    echo "OK (fetched, SHA verified): $f"
  fi
done
exit $rc
