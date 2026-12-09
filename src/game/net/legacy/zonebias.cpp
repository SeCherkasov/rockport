#include "game/runtime/locale/calendar_composition.h"
#include "game/runtime/locale/calendar_breakdown.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

namespace nfs::sweep11 {
unsigned GetUnixTime_85ec60(unsigned* out);;
using GetUnixTime_85ec60Fn = unsigned(unsigned* out);;
}  // namespace nfs::sweep11

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep49 {
}  // namespace nfs::sweep49



// ZoneBias, EA library unit 25.

namespace nfs::net {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0084A740, 70 bytes. Answers the local time zone bias in seconds,
// cached at 0x0090D3D8 (-1 = not yet known): the current time
// (0x0085EC60 with null) is split as UTC (0x0085F000) and as local time
// (0x0085DBA0), each put back together by 0x0085ECB0, and the bias is
// local minus UTC. cdecl, `ret`.
using Time84a740Fn = unsigned (int* out);

int ZoneBias_84a740() {
    const int cached = Global<int>(NFS_AT(data_0090D3D8));
    if (cached != -1) {
        return cached;
    }
    int now = ::nfs::Named<::nfs::sweep11::GetUnixTime_85ec60Fn>(&::nfs::sweep11::GetUnixTime_85ec60)(nullptr);
    const int universal = ::nfs::runtime::CalendarComposition::Local(
        ::nfs::runtime::CalendarBreakdown::Universal(&now));
    const int local = ::nfs::runtime::CalendarComposition::Local(
        ::nfs::runtime::CalendarBreakdown::Local(&now));
    Global<int>(NFS_AT(data_0090D3D8)) = local - universal;
    return local - universal;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0084a740, nfs::net::ZoneBias_84a740);
NFS_DIAGNOSTIC_CODE(0x0084a740, nfs::net::ZoneBias_84a740);
