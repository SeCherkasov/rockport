#include "game/net/rooms/request_storage.h"
#include "game/time/published_clock_ticks.h"
#include "game/memory/runtime_memory.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int NFS_THISCALL SendAndDropRecord_7958f0(void* self, const char* name, int value, int kind);
void NFS_THISCALL FreeField_790750(void* self);
}  // namespace nfs::net



// SweepRecords, EA library unit 01.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using PlainFn = void NFS_THISCALL(void* self);

}  // namespace
// 0x007959B0. Cdecl (self), answers -1 or 0: the timer callback that
// namedentryadd.cpp, peeradd.cpp and submitbatchnode.cpp register by
// address. Under the mutex 0x009B441C, with the counter 0x009B4438 raised
// (InterlockedIncrement) for the duration, both rings of records are swept
// for those whose stamp +0x24 is behind the clock 0x00925B14, both scaled
// by the float at 0x00890984 and compared wide (mask 0x41 with `jne`: only
// "clock greater" is stale). A stale record of the ring at +0x08 is
// reported to the callback +0x18 (name +0x0C, value +0x08, code 7, context
// +0x1C) when there is one, unlinked, destroyed (0x00790750) and freed. A
// stale record of the ring at +0x10 is resent (0x007958F0, kind 1), and
// dropped here on a negative answer; the callback then gets it whichever
// way that went, its value read from the record as it now stands -- the
// original reads +0x08 after the free. The walk goes on from what follows
// the record's old predecessor. The answer is -1 when both rings end
// empty, else zero.
using SweepReportFn = void(char* name, unsigned value, unsigned code,
                           unsigned context);
using SweepLockFn = void NFS_THISCALL(void* self);
using SweepCountFn = long NFS_STDCALL(long* counter);
using SweepResendFn = int NFS_THISCALL(void* self, const char* name,
                                       int value, int kind);
using SweepFreeFn = void* (void* block);

bool SweepStale(void* record) {
    const float scale = NFS_OBJ(sharedQuarterMillisecond);
    return static_cast<long double>(NFS_OBJ(publishedWallClockTicks)) * scale >
           static_cast<long double>(At<int>(record, 0x24)) * scale;
}

void SweepUnlink(void* record) {
    void* const before = At<void*>(record, 0x4);
    void* const after = At<void*>(record, 0x0);
    At<void*>(before, 0x0) = after;
    At<void*>(after, 0x4) = before;
    ::nfs::Named<PlainFn>(&::nfs::net::FreeField_790750)(record);
    ::nfs::memory::runtime::Release(record);
}

int SweepRecords_7959b0(void* self) {
    ::nfs::thread::SystemMutex::Lock(reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex)));
    ::nfs::platform::InterlockedIncrement(reinterpret_cast<long*>(NFS_AT(lobbyRequestCounter)));
    unsigned char* const bytes = static_cast<unsigned char*>(self);
    void* const sent = bytes + 0x8;
    for (void* record = At<void*>(self, 0x8); record != sent;
         record = At<void*>(record, 0x0)) {
        if (!SweepStale(record)) {
            continue;
        }
        SweepReportFn* const report = At<SweepReportFn*>(self, 0x18);
        if (report != nullptr) {
            report(static_cast<char*>(record) + 0xc,
                   At<unsigned>(record, 0x8), 7u, At<unsigned>(self, 0x1c));
        }
        void* const before = At<void*>(record, 0x4);
        SweepUnlink(record);
        record = before;
    }
    void* const pending = bytes + 0x10;
    for (void* record = At<void*>(self, 0x10); record != pending;
         record = At<void*>(record, 0x0)) {
        if (!SweepStale(record)) {
            continue;
        }
        void* const before = At<void*>(record, 0x4);
        char* const name = static_cast<char*>(record) + 0xc;
        if (::nfs::Named<SweepResendFn>(&::nfs::net::SendAndDropRecord_7958f0)(
                self, name, At<int>(record, 0x8), 1) < 0) {
            SweepUnlink(record);
        }
        SweepReportFn* const report = At<SweepReportFn*>(self, 0x18);
        if (report != nullptr) {
            report(name, At<unsigned>(record, 0x8), 7u,
                   At<unsigned>(self, 0x1c));
        }
        record = before;
    }
    const int answer =
        At<void*>(self, 0x8) == sent && At<void*>(self, 0x10) == pending
            ? -1
            : 0;
    ::nfs::platform::InterlockedDecrement(reinterpret_cast<long*>(NFS_AT(lobbyRequestCounter)));
    ::nfs::thread::SystemMutex::Unlock(reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex)));
    return answer;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007959b0, nfs::net::SweepRecords_7959b0);
NFS_DIAGNOSTIC_CODE(0x007959b0, nfs::net::SweepRecords_7959b0);
