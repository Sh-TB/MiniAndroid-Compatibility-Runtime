# M63 evidence manifest

Every verification artifact of the M63 campaign, preserved as produced (2026-12-26 04:57-05:41 UTC+3:30 host clock). Checksums: SHA-256.

## Excluded by design

- `depgraph/*.orig` probe backups (`abi_impl.h.orig`, `impl.h.orig`, `anim_exec_law.h.orig`, `jdk.cpp.orig`, `mutf8.cpp.orig`, `pgl_backend.cpp.orig`) — all verified byte-identical to the repo sources at `2b439b11` (cmp), which itself proves the probe edits were fully restored; excluded to avoid duplicating tracked sources.

## Files

```
808cc64b6d42     11851  M63_VERIFICATION.md
86fd19782f5c     52415  depgraph/abi_probe.dry
0030bf16d7d9    239962  depgraph/abi_restore.log
9e7b1343162b       112  depgraph/abi_verdict.txt
be480904061a      4226  depgraph/s1_restore.log
2d55f98fcbcc      4239  depgraph/s1_t9.real
63b88083ebe5        64  depgraph/s1_verdict.txt
9821a746fe31     96856  depgraph/s2_all.real
9821a746fe31     96856  depgraph/s2_restore.log
3eeac6042ad4        96  depgraph/s2_t9_hash.txt
077b0535f343        87  depgraph/s2_verdict.txt
7841f24f5203      4250  depgraph/s3_restore.log
7841f24f5203      4250  depgraph/s3_t9.real
b09b9766f6e8        83  depgraph/s3_verdict.txt
896ac39d6349     13805  depgraph/s4_restore.log
8c1eab2d659b     13836  depgraph/s4_t3.real
e8a56efebdb4        82  depgraph/s4_verdict.txt
aaebf6665503       571  depgraph/s5_consumers.txt
6f442c8f1a71     22486  depgraph/s5_t3.dry
723f4e8c253b       116  depgraph/s5_verdict.txt
0626e2c1e06a     54748  depgraph/s6_clang.dry
40e31be45d4c     54652  depgraph/s6_t9.dry
9b6a2f4d1626        77  depgraph/s6_verdict.txt
46ff65d70ab3     56388  depgraph/s7_dev.dry
8286efc5fb6f        67  depgraph/s7_verdict.txt
e01e61bbf2f7      4344  depgraph/s8_real.log
a3d89a0c705f      3786  depgraph/s8_restore.log
d067e7ca0083     52872  depgraph/s8_t9.dry
d2b4a507423a      5335  depgraph/s8_t9_v2.dry
047255a9fadb        63  depgraph/s8_verdict.txt
baabd7a23f71     57938  depgraph/s9_fresh.dry
92cd85510399        69  depgraph/s9_verdict.txt
c4857defd60a     12880  depgraph/t3_initial_build.log
38713711d494       319  depgraph/t3_initial_hashes.txt
4e6e897acd1c    242149  logs/m63_clean_build.log
abf9398584b2    238830  logs/m63_cmake_build.log
7d0caf520efb    244388  logs/m63_splitdwarf_build.log
d61b220496d9       547  selector/compiler_config.log
2e54786f73fc    123612  selector/header_frequent.log
9b30683d3248    279242  selector/header_layout_sensitive.log
025c7e9d651f       549  selector/lib_link.log
e2e71c48009f     41230  selector/makefile.log
99c38caea5cc     44234  selector/runtime_cpp_multi.log
ab4a264f7be1      2146  selector/runtime_cpp_single.log
b29331b8dd97      4882  selector/s637_ime_pattern.log
81f39d212924      1460  selector/s637_pattern.log
53dd520352ac       558  selector/selection_metadata.log
8acd213b7bd2      1794  selector/staged.log
c9f205d90255       882  selector/test_cpp_multi.log
4bab5ebd2432       599  selector/test_cpp_single.log
2692d0068023       738  selector/test_private_header.log
8acd213b7bd2      1794  selector/unstaged.log
bc2a79391ced      4847  selector/untracked_new.log
79dcaae9d9b4       731  selector/untracked_test.log
```

## Verdict-file caveat

s6_verdict.txt and s8_verdict.txt contain the two anomalous counts that M63_VERIFICATION.md section 3 explains as probe artifacts (regex prefix mismatch on `g++-13`; the S6 cleanup having deleted the canonical cxx stamp before the S8 dry plan). The s3 verdict line 'links=2' similarly over-counted via a loose regex. Raw logs are authoritative; verdict files preserved unmodified.
