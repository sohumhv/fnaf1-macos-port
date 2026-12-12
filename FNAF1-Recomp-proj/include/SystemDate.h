/**
 * SystemDate.h — the system date.
 *
 * The original reads a "system date" object for its date events: the
 * Halloween office dressing (month 10, day 31) in frame 3 groups 431-433.
 *
 * Header-only on purpose: the offline harness does not link Progress.cpp.
 */
#ifndef FNaf1_SYSTEM_DATE_H
#define FNaf1_SYSTEM_DATE_H

#include "Types.h"
#include <ctime>
#include <cstdio>

namespace fnaf {

// Converts seconds-since-Unix to a calendar date; false when the result is
// not a plausible date (year outside 2000..2100).
inline bool SystemDateFrom(time_t seconds, i32& year, i32& month, i32& day) {
    const struct tm* g = gmtime(&seconds);
    if (!g) return false;
    const i32 y = g->tm_year + 1900;
    if (y < 2000 || y > 2100) return false;
    year  = y;
    month = g->tm_mon + 1;
    day   = g->tm_mday;
    return true;
}

// month is 1..12, day 1..31. False when the clock is unavailable.
inline bool SystemDate(i32& year, i32& month, i32& day) {
    year = 0; month = 0; day = 0;
    const time_t raw = time(0);
    if (raw == (time_t)-1) return false;
    bool ok;
ok = SystemDateFrom(raw, year, month, day);
    static bool reported = false;
    if (!reported) {
        reported = true;
        if (ok) printf("[sysdate] %04d-%02d-%02d (raw clock %d)\n",
                      year, month, day, (int)raw);
        else     printf("[sysdate] unavailable (raw clock value %d)\n", (int)raw);
    }
    return ok;
}

} // namespace fnaf

#endif // FNaf1_SYSTEM_DATE_H
