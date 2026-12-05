// win_shims/malloc.h — chains to the mingw malloc.h and adds the glibc
// mallinfo2/malloc_trim surface the ENGINE-MEM diagnostics use. On Windows
// the arena introspection has no direct equivalent; the honest model
// answers zeroed counters (the diagnostic row prints, values are zero) and
// malloc_trim answers "nothing trimmed" (0) — no crash, no fake numbers.
#ifndef MINIANDROID_WIN_SHIM_MALLOC_H
#define MINIANDROID_WIN_SHIM_MALLOC_H

#ifndef _WIN32
#error "win_shims/malloc.h must only be used on Windows targets"
#endif

#include_next <malloc.h>

struct mallinfo2 {
    size_t arena;    /* non-mmapped space allocated from system (bytes) */
    size_t hblkhd;   /* mmapped space from system (bytes) */
    size_t uordblks; /* total allocated space */
    size_t fordblks; /* total free space */
    size_t keepcost; /* top-most, releasable (via malloc_trim) space */
};

inline struct mallinfo2 mallinfo2(void) {
    struct mallinfo2 mi;
    mi.arena = 0; mi.hblkhd = 0; mi.uordblks = 0;
    mi.fordblks = 0; mi.keepcost = 0;
    return mi;
}

inline int malloc_trim(size_t pad) {
    (void)pad;
    return 0;  /* nothing releasable on the Windows heap model */
}

#endif  // MINIANDROID_WIN_SHIM_MALLOC_H
