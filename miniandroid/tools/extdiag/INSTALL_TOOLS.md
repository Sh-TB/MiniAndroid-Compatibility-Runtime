# S17 — EXTERNAL TOOL INSTALLATION RECORD
(Release 1; every artifact fetched from its OFFICIAL distribution point,
pinned by SHA-256, and validated by actually running the tool — probe rc=0
or a successful real invocation. Nothing was downloaded without the
campaign authorization; nothing executes from this repo itself.)

Install root: `/home/z/exttools` (outside the repo — the runtime NEVER
embeds or vendors these engines; see the architectural-correction law).

## What was installed

| artifact | source | SHA-256 |
|---|---|---|
| jadx-1.5.6.zip | https://github.com/skylot/jadx/releases/download/v1.5.6/jadx-1.5.6.zip | `545ea2be9c242511bc145755cf4bda2485ade42966e096f8b4d3da2a230e8974` |
| smali-baksmali-3.0.10.jar | https://dl.google.com/dl/android/maven2/com/android/tools/smali/smali-baksmali/3.0.10/ | `7d6578dfe5c44f1984b64268e91834432b0942d49e08186a501039dd92b58213` |
| smali-dexlib2-3.0.10.jar | https://dl.google.com/dl/android/maven2/com/android/tools/smali/smali-dexlib2/3.0.10/ | `688dee6a46962a4dd1774b64be926534b0b6504bfd5d5c9f89c0f5af284f50c1` |
| smali-util-3.0.10.jar | https://dl.google.com/dl/android/maven2/com/android/tools/smali/smali-util/3.0.10/ | `cc2ef8349765644e4b15371f2c9f77d69b5412a094a38fe5fd992a124b7322fe` |
| guava-31.1-android.jar | https://repo1.maven.org/maven2/com/google/guava/guava/31.1-android/ | `32ac2ed709d96d278b5d2e3e5cea178fa4939939c525fb647532f013308db309` (MD5 also verified vs Maven Central's published checksum) |
| jcommander-1.82.jar | https://repo1.maven.org/maven2/com/beust/jcommander/1.82/ | `deeac157c8de6822878d85d0c7bc8467a19cc8484d37788f7804f039dde280b1` |
| androguard 4.1.4 | `pip install androguard` (official PyPI) | pip-resolved (import-validated `androguard.__version__ == 4.1.4`) |

Dependency provenance: the baksmali jar set is exactly the dependency
closure declared by the official `smali-baksmali-3.0.10.pom`
(dexlib2, smali-util, guava 31.1-android) plus `jcommander` for the CLI
(sma-baksmali 3.x CLI uses it; note: its `--help` formatter crashes under
jcommander 1.82 — a KNOWN cosmetic incompatibility: help text only;
`disassemble` runs rc=0 on real DEX files, proven on all four pinned APKs).

## How to reproduce offline

1. Download the artifacts above from the official URLs (or `pip install
   androguard==4.1.4`).
2. Verify the SHA-256 values against the table.
3. Unpack jadx; put the jars under one directory (default
   `/home/z/exttools`, override with `MINIANDROID_BAKSMALI_CP` /
   `MINIANDROID_JADX` env vars).
4. Validate: `python3 tools/extdiag/ext_tools.py` must report every tool
   INSTALLED with the versions above (it RUNS each tool; never trusts
   presence).

## What was deliberately NOT installed (the missing-tool demo)

- **Apktool** — MISSING by design in Release 1: demonstrates the
  actionable missing-tool report (why needed, lost capability, official
  source, install recipe, auto-install support = no). Install manually
  from https://apktool.org/ when resource-side correlation is needed.
- **R8 Retrace** — MISSING: only useful with a build's `mapping.txt`,
  which none of the pinned APKs ship; the workflow reports the obfuscated
  name honestly and marks the deobfuscated identity UNAVAILABLE rather
  than guessing.

## Removal

`rm -rf /home/z/exttools && pip uninstall androguard` — no other system
state is touched; the orchestrator only shells out with controlled
arguments and timeouts.
