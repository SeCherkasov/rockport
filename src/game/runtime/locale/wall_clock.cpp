#include "game/runtime/unsigned_division.h"
#include "game/runtime/security_cookie_storage.h"
#include "platform/imports.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/runtime/locale/wall_clock.h"
#include "game/runtime/locale/time_zone_state.h"
#include "game/runtime/locale/time_zone_data.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::runtime {
namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
// This imported record uses 16-bit Windows characters on both game targets.
struct ImportedZone {
    int bias;
    unsigned short standardName[32];
    unsigned short standardDate[8];
    int standardBias;
    unsigned short daylightName[32];
    unsigned short daylightDate[8];
    int daylightBias;
};
static_assert(sizeof(ImportedZone) == 172);
static_assert(offsetof(ImportedZone, daylightDate) + 2 == 0x9a);
static_assert(offsetof(ImportedZone, daylightBias) == 0xa8);
using ReadSystemTime = void NFS_STDCALL(unsigned long long*);
using ReadSystemZone = int NFS_STDCALL(ImportedZone*);

struct ClockStorage {
    static volatile unsigned& CachedMinute() {
        return Global<unsigned>(NFS_AT(bss_009BAAF0));
    }
    static volatile int& CachedDaylight() {
        return Global<int>(NFS_AT(data_00906770));
    }
    static int ZoneSeconds() { return ReadLocalTimeZoneStorage().offsetSeconds; }
    static unsigned Cookie() { return Global<unsigned>(NFS_ADDR(::nfs::runtime::SecurityCookieWord())); }
    static void ReadTicks(unsigned long long& ticks) {
        Global<ReadSystemTime*>(NFS_IMPORT_AT(GetSystemTimeAsFileTime))(&ticks);
    }
    static int ReadZone(ImportedZone& zone) {
        return Global<ReadSystemZone*>(NFS_IMPORT_AT(GetTimeZoneInformation))(&zone);
    }
};
} // namespace

void WallClock::ReadIncoming(WallClockRecord* const volatile* outputCell) {
    const unsigned cookie = ClockStorage::Cookie();
    TimeZoneState::Initialize();
    // Each publication reloads the caller's actual pointer cell after callbacks.
    (*outputCell)->timezoneMinutes = static_cast<short>(ClockStorage::ZoneSeconds() / 60);
    unsigned long long ticks = 0;
    ClockStorage::ReadTicks(ticks);
    const unsigned minute = static_cast<unsigned>(
        ::nfs::runtime::UnsignedDivision::Quotient(ticks, 600000000ull));
    if (minute != ClockStorage::CachedMinute()) {
        ImportedZone zone;
        const int kind = ClockStorage::ReadZone(zone);
        if (kind == -1) ClockStorage::CachedDaylight() = -1;
        else if (kind == 2 && zone.daylightDate[1] != 0 && zone.daylightBias != 0)
            ClockStorage::CachedDaylight() = 1;
        else ClockStorage::CachedDaylight() = 0;
        ClockStorage::CachedMinute() = minute;
    }
    (*outputCell)->daylight = static_cast<short>(
        Global<unsigned short>(NFS_AT(data_00906770)));
    const unsigned long long milliseconds = ::nfs::runtime::UnsignedDivision::Quotient(ticks, 10000ull);
    (*outputCell)->milliseconds = static_cast<unsigned short>(
        ::nfs::runtime::UnsignedDivision::Remainder(milliseconds, 1000ull));
    (*outputCell)->seconds = static_cast<unsigned>(
        ::nfs::runtime::UnsignedDivision::Quotient(ticks - 116444736000000000ull, 10000000ull));
    ::nfs::runtime::StackCookie::CheckNative(cookie);
}
} // namespace nfs::runtime
