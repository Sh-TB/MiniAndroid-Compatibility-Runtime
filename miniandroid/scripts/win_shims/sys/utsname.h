// win_shims/sys/utsname.h — the POSIX uname(2) surface. The engine includes
// this header but only reads the fields on POSIX code paths; on Windows a
// static honest struct answers "MiniAndroid virtual Windows host" — the
// value is clearly virtualized data, never labeled as host telemetry.
#ifndef MINIANDROID_WIN_SHIM_SYS_UTSNAME_H
#define MINIANDROID_WIN_SHIM_SYS_UTSNAME_H

#ifndef _WIN32
#error "win_shims/sys/utsname.h must only be used on Windows targets"
#endif

#include <windows.h>
/* T9-M06: wingdi ERROR macro collides with ApiCallTrace::Status::ERROR */
#undef ERROR

struct utsname {
    char sysname[64];
    char nodename[64];
    char release[64];
    char version[64];
    char machine[64];
};

inline int uname(struct utsname* u) {
    if (!u) return -1;
    OSVERSIONINFOA vi;
    ZeroMemory(&vi, sizeof(vi));
    vi.dwOSVersionInfoSize = sizeof(vi);
    if (GetVersionExA(&vi)) {
        lstrcpyA(u->sysname, "Windows");
        wsprintfA(u->release, "%lu.%lu", vi.dwMajorVersion,
                  vi.dwMinorVersion);
        wsprintfA(u->version, "%lu", vi.dwBuildNumber);
    } else {
        lstrcpyA(u->sysname, "Windows");
        lstrcpyA(u->release, "virtual");
        lstrcpyA(u->version, "0");
    }
    lstrcpyA(u->nodename, "miniandroid-virtual");
    lstrcpyA(u->machine, "x86_64");
    return 0;
}

#endif  // MINIANDROID_WIN_SHIM_SYS_UTSNAME_H
