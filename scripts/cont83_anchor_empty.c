/* F-NEW-387 host-library anchor payload (M61 #612 section 2): the empty
   anchor body for the soname-carrying host-library anchors (libm.so,
   libdl.so, libstdc++.so, libz.so). Lifted VERBATIM from the old
   `echo 'int __ma_anchor;' > /tmp/cont83_anchors/empty.c` in
   cont83_build_anchors.sh into a tracked file so the per-anchor Make rules
   can name it as a real prerequisite. */
int __ma_anchor;
