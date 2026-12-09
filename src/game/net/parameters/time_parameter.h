#pragma once

namespace nfs::net {

class TimeParameter {
public:
    static unsigned CurrentEpoch();
    static unsigned ParseEpoch(const char* text, unsigned fallback);
    static int WriteEpoch(char* text, int capacity, const char* name, unsigned when);
    static int WriteCalendar(char* text, int capacity, const char* name, int year,
                             int month, int day, int hour, int minute, int second,
                             int bias);
    static int ReadCalendar(const char* text, int* year, int* month, int* day,
                            int* hour, int* minute, int* second, int bias);
};

}  // namespace nfs::net
