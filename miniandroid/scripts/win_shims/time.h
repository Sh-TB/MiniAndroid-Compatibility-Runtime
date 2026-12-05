// win_shims/time.h — chains to the mingw time.h and adds the POSIX
// _r reentrant converters (localtime_r/gmtime_r) the SimpleDateFormat
// law uses. Maps onto the CRT safe functions — same struct tm output.
#ifndef MINIANDROID_WIN_SHIM_TIME_H
#define MINIANDROID_WIN_SHIM_TIME_H

#ifndef _WIN32
#error "win_shims/time.h must only be used on Windows targets"
#endif

#include_next <time.h>

inline struct tm* localtime_r(const time_t* t, struct tm* out) {
    if (!t || !out) return NULL;
    if (localtime_s(out, t) != 0) return NULL;
    return out;
}

inline struct tm* gmtime_r(const time_t* t, struct tm* out) {
    if (!t || !out) return NULL;
    if (gmtime_s(out, t) != 0) return NULL;
    return out;
}

#endif  // MINIANDROID_WIN_SHIM_TIME_H
