/**
 * Five Nights at Freddy's — native macOS port
 * PlatformCompat.h: a safe, always-terminating snprintf wrapper.
 *
 * Include this header in any translation unit that formats text.
 */

#pragma once

#include <stdio.h>
#include <stdarg.h>

namespace fnaf {

// snprintf that
//  - writes at most `count` bytes including the terminator
//  - ALWAYS leaves dst a valid null-terminated string, even on truncation
//  - returns the number of characters written (excluding the terminator),
//    or count-1 if the output had to be truncated
inline int Snprintf(char* dst, unsigned int count, const char* fmt, ...)
{
    if (!dst || count == 0) return 0;
    dst[0] = '\0';
    va_list args;
    va_start(args, fmt);
    const int n = vsnprintf(dst, count, fmt, args);
    va_end(args);
    if (n < 0 || n >= (int)count) {
        dst[count - 1] = '\0';        // force termination inside the buffer
        return (int)(count - 1);
    }
    dst[n] = '\0';
    return n;
}

} // namespace fnaf
