#include "game/runtime/locale/time_zone_state.h"
#include "game/runtime/locale/time_zone_data.h"
#include "game/runtime/locale/daylight_transitions.h"
#include "game/runtime/locale/system_time_zone.h"
#include "game/runtime/environment.h"
#include "game/thread/runtime_locks.h"
#include "game/string/byte_string.h"
#include "game/string/numbers/integer_parser.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/original.h"
#include "platform/imports.h"
#include "game/runtime/original_data/objects.h"
#include <cstddef>

namespace nfs::runtime {
constinit LocalTimeZoneData time_zone_data::storage{
    28800, 1, -3600, 0,
    "PST", "PDT", {storage.standardName, storage.daylightName},
    {-1, 0, 0}, {-1, 0, 0},
};

namespace {
constinit SystemTimeZoneState systemTimeZone{};
} // namespace

SystemTimeZoneState& SystemTimeZoneStorage() {
    return systemTimeZone;
}

namespace {
struct ZoneOffsets {
    volatile unsigned& seconds;
    volatile int& daylight;
    volatile unsigned& daylightBias;
};
struct ZoneNames {
    char* volatile& standard;
    char* volatile& daylight;
};
static_assert(sizeof(ZoneOffsets) == 12 && sizeof(ZoneNames) == 8);

struct ZoneStorage {
    static volatile unsigned& Initialized() {
        return *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009BAE6C));
    }
    static char* volatile& EnvironmentCopy() {
        return *reinterpret_cast<char* volatile*>(NFS_AT(bss_009BAE68));
    }
    static unsigned CodePage() {
        return *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009BADB0));
    }
    static ZoneOffsets Offsets() {
        volatile auto& zone = LocalTimeZoneStorage();
        return {reinterpret_cast<volatile unsigned&>(zone.offsetSeconds),
                zone.observesDaylight,
                reinterpret_cast<volatile unsigned&>(zone.daylightBiasSeconds)};
    }
    static ZoneNames Names() {
        volatile auto& zone = LocalTimeZoneStorage();
        return {zone.names[0], zone.names[1]};
    }
    static const char* EnvironmentName() {
        return reinterpret_cast<const char*>(NFS_AT(rdata_008BD7C4));
    }
};
using ReadSystemZone = unsigned NFS_STDCALL(void*);
using NarrowName = int NFS_STDCALL(unsigned, unsigned, const unsigned short*,
                                  int, char*, int, const char*, int*);
template <class Fn>
__attribute__((always_inline)) inline Fn* Import(unsigned slot) {
    return *reinterpret_cast<Fn* volatile*>(slot);
}
void UnlockInstallation(void*) { thread::ThreadRuntimeLocks::Unlock(6); }
void UnlockRules(void*) { thread::ThreadRuntimeLocks::Unlock(7); }
struct RuleSelection { const char* parse = nullptr; };
struct DaylightQuery {
    const TimeFields* const volatile* incoming;
    volatile int answer;
};
void PublishName(unsigned page, const unsigned short* source,
                 char* volatile& target, int& usedDefault) {
    if (Import<NarrowName>(NFS_IMPORT_AT(WideCharToMultiByte))(
            page, 0, source, -1, target, 0x3f, nullptr, &usedDefault) != 0 &&
        usedDefault == 0) target[0x3f] = 0;
    else target[0] = 0;
}
void ReadSystemRules(unsigned codePage) {
    auto offsets = ZoneStorage::Offsets();
    auto& system = SystemTimeZoneStorage();
    if (Import<ReadSystemZone>(NFS_IMPORT_AT(GetTimeZoneInformation))(
            &system.information) == 0xffffffffu) return;
    system.hasRules = 1;
    const volatile auto& published = system.information;
    offsets.seconds = published.bias * 60u;
    if (published.standardDate.month != 0) {
        const unsigned standardSeconds = published.standardBias * 60u;
        offsets.seconds = standardSeconds + offsets.seconds;
    }
    if (published.daylightDate.month != 0 && published.daylightBias != 0) {
        offsets.daylight = 1;
        const unsigned daylightBias = published.daylightBias;
        offsets.daylightBias = (daylightBias - published.standardBias) * 60u;
    } else {
        offsets.daylight = 0;
        offsets.daylightBias = 0;
    }
    // Both imports receive the same scratch cell, as in the native worker.
    int usedDefault;
    auto names = ZoneStorage::Names();
    PublishName(codePage, system.information.standardName,
                names.standard, usedDefault);
    PublishName(codePage, system.information.daylightName,
                names.daylight, usedDefault);
}
bool IsDigit(signed char value) { return value >= '0' && value <= '9'; }
unsigned ParseNumber(const signed char* text) {
    return static_cast<unsigned>(str::numbers::IntegerParser::Decimal32(
        reinterpret_cast<const char*>(text)));
}
void ParseEnvironment(const char* text) {
    auto names = ZoneStorage::Names();
    auto offsets = ZoneStorage::Offsets();
    str::bytes::CopyPadded(names.standard, text, 3);
    names.standard[3] = 0;
    auto* cursor = reinterpret_cast<const signed char*>(text) + 3;
    const bool negative = *cursor == '-';
    if (negative) ++cursor;
    offsets.seconds = ParseNumber(cursor) * 3600u;
    while (*cursor == '+' || IsDigit(*cursor)) ++cursor;
    if (*cursor == ':') {
        ++cursor;
        offsets.seconds = ParseNumber(cursor) * 60u + offsets.seconds;
        while (IsDigit(*cursor)) ++cursor;
        if (*cursor == ':') {
            ++cursor;
            offsets.seconds = ParseNumber(cursor) + offsets.seconds;
            while (IsDigit(*cursor)) ++cursor;
        }
    }
    if (negative) offsets.seconds = 0u - offsets.seconds;
    offsets.daylight = *cursor;
    if (offsets.daylight != 0) {
        str::bytes::CopyPadded(names.daylight,
            reinterpret_cast<const char*>(cursor), 3);
        names.daylight[3] = 0;
    } else names.daylight[0] = 0;
}
} // namespace

void TimeZoneState::SelectRules(void* payload) {
    const unsigned codePage = ZoneStorage::CodePage();
    SystemTimeZoneStorage().hasRules = 0;
    volatile auto& zone = LocalTimeZoneStorage();
    zone.end.year = -1;
    zone.start.year = zone.end.year;
    const char* const text = Environment::Find(ZoneStorage::EnvironmentName());
    if (text == nullptr || *text == 0) {
        if (ZoneStorage::EnvironmentCopy() != nullptr) {
            memory::runtime::Release(ZoneStorage::EnvironmentCopy());
            ZoneStorage::EnvironmentCopy() = nullptr;
        }
        ReadSystemRules(codePage);
        return;
    }
    if (ZoneStorage::EnvironmentCopy() != nullptr &&
        str::bytes::Compare(text, ZoneStorage::EnvironmentCopy()) == 0) return;
    if (ZoneStorage::EnvironmentCopy() != nullptr)
        memory::runtime::Release(ZoneStorage::EnvironmentCopy());
    ZoneStorage::EnvironmentCopy() = static_cast<char*>(
        memory::runtime::Allocate(str::bytes::Length(text) + 1u));
    if (ZoneStorage::EnvironmentCopy() == nullptr) return;
    str::bytes::Copy(ZoneStorage::EnvironmentCopy(), text);
    static_cast<RuleSelection*>(payload)->parse = text;
}
void TimeZoneState::RefreshRules() {
    RuleSelection selection;
    thread::ThreadRuntimeLocks::Lock(7);
    platform::RunWithRuntimeCleanup(SelectRules, UnlockRules, &selection);
    // Native releases lock7 before parsing a newly selected TZ string.
    if (selection.parse != nullptr) ParseEnvironment(selection.parse);
}
void TimeZoneState::InitializeLocked(void*) {
    if (ZoneStorage::Initialized() == 0) {
        RefreshRules();
        ZoneStorage::Initialized() = ZoneStorage::Initialized() + 1u;
    }
}
void TimeZoneState::Initialize() {
    if (ZoneStorage::Initialized() != 0) return;
    thread::ThreadRuntimeLocks::Lock(6);
    platform::RunWithRuntimeCleanup(InitializeLocked, UnlockInstallation, nullptr);
}
void TimeZoneState::QueryDaylight(void* payload) {
    auto& query = *static_cast<DaylightQuery*>(payload);
    query.answer = DaylightTransitionRules::Contains(*query.incoming);
}
int TimeZoneState::IsDaylightIncoming(const TimeFields* const volatile* incoming) {
    DaylightQuery query{incoming, 0};
    thread::ThreadRuntimeLocks::Lock(6);
    platform::RunWithRuntimeCleanup(QueryDaylight, UnlockInstallation, &query);
    return query.answer;
}
} // namespace nfs::runtime
