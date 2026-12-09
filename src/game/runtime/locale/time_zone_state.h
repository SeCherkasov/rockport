#pragma once

namespace nfs::runtime {
struct TimeFields;

// Owns timezone initialization, environment selection and daylight queries.
// The two existing locks protect installation and the rule cache separately.
class TimeZoneState final {
public:
    static void Initialize();
    static void RefreshRules();
    static int IsDaylight(const TimeFields* time);
private:
    static void InitializeLocked(void*);
    static void SelectRules(void*);
    static void QueryDaylight(void*);
    static int IsDaylightIncoming(const TimeFields* const volatile*);
};
} // namespace nfs::runtime
