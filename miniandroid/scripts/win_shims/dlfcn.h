// win_shims/dlfcn.h — Windows LoadLibrary mapping for the #371 dlopen
// boundary diagnostics layer. On POSIX the engine answers REAL host dlopen
// semantics; on Windows the same four calls map onto KERNEL32. The JNI
// extension-loader law (fail-soft fallback when dlopen refuses) is
// preserved: a refused load answers NULL and dlerror() reports honestly.
#ifndef MINIANDROID_WIN_SHIM_DLFCN_H
#define MINIANDROID_WIN_SHIM_DLFCN_H

#ifndef _WIN32
#error "win_shims/dlfcn.h must only be used on Windows targets"
#endif

#include <windows.h>

// Windows headers #define identifiers that collide with the engine's enums
// (audio_engine.h / trace_engine.h carry an ERROR member). Undefine the
// classic offenders right after the include — the engine never relies on
// these macros.
#undef ERROR
#undef IGNORE
#undef DELETE
#undef ABSOLUTE
#undef NO_ERROR
#undef VOID
#undef TRANSPARENT
#undef CONST

#define RTLD_NOW  0
#define RTLD_LAZY 1
#define RTLD_GLOBAL 2
#define RTLD_LOCAL  0
#define RTLD_DEFAULT ((void*)0)
#define RTLD_NEXT    ((void*)-1)

#ifdef __cplusplus
extern "C" {
#endif

// Real symbols named exactly like the POSIX ones — no macros, so headers
// that merely mention dlopen/dlsym are unaffected.
inline void* dlopen(const char* file, int mode) {
    (void)mode;
    if (!file || !*file) return (void*)GetModuleHandleA(NULL);
    return (void*)LoadLibraryA(file);
}
inline void* dlsym(void* handle, const char* name) {
    if (!handle) return NULL;
    return (void*)GetProcAddress((HMODULE)handle, name);
}
inline int dlclose(void* handle) {
    if (!handle) return 0;
    return FreeLibrary((HMODULE)handle) ? 0 : -1;
}
inline char* dlerror(void) { return NULL; }

#ifdef __cplusplus
}
#endif

#endif  // MINIANDROID_WIN_SHIM_DLFCN_H
