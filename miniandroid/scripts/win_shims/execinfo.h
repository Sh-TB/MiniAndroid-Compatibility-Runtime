// win_shims/execinfo.h — glibc backtrace diagnostics degrade honestly on
// Windows: the crash-trace helpers answer an empty symbol list (the
// THROWABLE-STACK machinery already handles zero-frame stacks; the run
// keeps going instead of failing to compile).
#ifndef MINIANDROID_WIN_SHIM_EXECINFO_H
#define MINIANDROID_WIN_SHIM_EXECINFO_H

#ifndef _WIN32
#error "win_shims/execinfo.h must only be used on Windows targets"
#endif

#include <windows.h>
/* T9-M06: wingdi ERROR macro collides with ApiCallTrace::Status::ERROR */
#undef ERROR
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Real symbols named like the glibc ones — no macros.
inline int backtrace(void** array, int size) {
    if (size <= 0) return 0;
    USHORT n = CaptureStackBackTrace(0, (ULONG)size, array, NULL);
    return (int)n;
}

inline char** backtrace_symbols(void* const* array, int size) {
    (void)array;
    char** out = (char**)malloc(sizeof(char*) * (size_t)(size + 1));
    if (out) for (int i = 0; i <= size; ++i) out[i] = NULL;
    return out;
}

inline void backtrace_symbols_fd(void* const* array, int size, int fd) {
    (void)array; (void)size; (void)fd;
}

#ifdef __cplusplus
}
#endif

#endif  // MINIANDROID_WIN_SHIM_EXECINFO_H
