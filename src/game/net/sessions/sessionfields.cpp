#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/online_mixed_operands.h"
#include "game/net/rooms/request_storage.h"
#include "game/net/containers/filtered_list.h"
#include "platform/imports.h"
#include "game/net/sessions/reporting_sessions.h"
#include "game/net/sessions/reporting_session_roster.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/memory/runtime_memory.h"
#include "game/thread/system_mutex.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int UnpackFields_83b8a0(const char* text, void* buffer, int size, const char* format);
void NFS_THISCALL PostCopy_78c500(void* self, void* source);
}  // namespace nfs::net



// The session table at 0x0079xxxx and the counters hung off it.
//
// Everything here belongs to one object family that keeps a table of session
// records behind a lock, and three shapes repeat across it.
//
// The first reads a named field out of a record's text blob: the record is
// found by 0x0078BE70, the field is found by name inside the blob at
// record+0x1C, and the text is turned into a number. The names are the game's
// own two- and three-letter keys and are taken by address rather than spelled
// out again, so `make consts` sees the same 0x008B6Cxx on both sides.
//
// The second wraps one call in the game's own guard: enter the critical
// section that lives four bytes into the object at 0x009B441C (or 0x009B42B8),
// bump the counter at 0x009B4438 (or 0x009B42D4), do the one thing, and unwind
// in reverse. The two section thunks are ours already and are called by name;
// the two Interlocked imports go through the game's own IAT slots exactly as
// the originals reach them, so no windows.h enters src/game.
//
// The third divides one counter by the sum of six and answers a percentage.
// Its counters are unsigned: the original converts them with `fild` plus the
// conditional 2^32 fixup at 0x00891214, which is what MSVC 7.1 emits for an
// unsigned word and nothing else.

namespace nfs::str {
char* Copy(char* dst, const char* src);
int Compare(const char* left, const char* right);
int ParseInt(const char* text, int fallback);
}  // namespace nfs::str


namespace nfs::net {
}  // namespace nfs::net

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

using InterlockedFn = long NFS_STDCALL(long volatile*);

// Through the game's import slot, not through a kernel32 of our own: the
// address the original carries is the slot, and that is what has to show up
// on our side too.
inline void Interlocked(unsigned slot, unsigned counter) {
    (*Global<InterlockedFn*>(slot))(reinterpret_cast<long volatile*>(counter));
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

inline void EnterGuard(unsigned section, unsigned counter) {
    ::nfs::thread::SystemMutex::Lock(reinterpret_cast<void*>(section));
    Interlocked(NFS_IMPORT_AT(InterlockedIncrement), counter);
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

inline void LeaveGuard(unsigned section, unsigned counter) {
    Interlocked(NFS_IMPORT_AT(InterlockedDecrement), counter);
    ::nfs::thread::SystemMutex::Unlock(reinterpret_cast<void*>(section));
}

// 0x0078BE70, ours now -- src/game/net/sessions/session.cpp stands at that address --
// so the call is written CodeAt: find one record of the table at this+0x10,
// answering null when there is none.
using FindFn = void* NFS_THISCALL(void*, unsigned);

inline void* Find_78be70(void* self, unsigned key) {
    return ::nfs::CodeAt<FindFn>(0x0078be70u)(self, key);
}

// record+0x1C without pointer arithmetic on a pointer that may be null: the
// original computes the offset either way, and only 0x007907D0 can reach the
// computation with nothing found.
inline const char* BlobOf(void* record) {
    return reinterpret_cast<const char*>(reinterpret_cast<unsigned>(record) + 0x1cu);
}

// The six counters of one group: base+0x34/0x64/0x94 and base+0x38/0x68/0x98,
// the second group being the same six shifted eight bytes on.
template <unsigned Shift>
unsigned GroupTotal(void* self) {
    return At<unsigned>(self, 0x94u + Shift) + At<unsigned>(self, 0x64u + Shift)
           + At<unsigned>(self, 0x34u + Shift) + At<unsigned>(self, 0x98u + Shift)
           + At<unsigned>(self, 0x68u + Shift) + At<unsigned>(self, 0x38u + Shift);
}

// A total of zero answers the 0.0f at 0x00890968 without dividing; otherwise
// the share is scaled by the 100.0f at 0x00890FC8.
//
// The scaled share is wide, and all three bodies hand it straight back:
// 0x00791C50, 0x00791CB0 and 0x00791D42 are `fmul DWORD PTR ds:0x890fc8`
// with the `ret` right behind them, so nothing rounds it. The `float` this
// used to answer put an `fstps`/`flds` pair in front of every return and gave
// the caller a number the original never produced. The zero exit is a plain
// `fld` of a float and stays exactly what it is at either width.
inline long double PercentOf(unsigned part, unsigned total) {
    if (total == 0u) {
        return *reinterpret_cast<const float*>(NFS_AT(sharedFloatZero));
    }
    const long double share =
        static_cast<long double>(part) / static_cast<long double>(total);
    return share * *reinterpret_cast<const float*>(NFS_AT(earlySharedFloatHundred));
}

// The 0x88-byte frame record 0x0085CCB0 is handed by 0x00790AD0: two words off
// the source, sixteen more copied out of it, and a name.
struct ForwardRecord {
    unsigned first;
    unsigned second;
    unsigned words[0x10];
    char name[0x40];
};

}  // namespace

// 0x00790750. Hand the block at this+0x20 back to the C runtime.
//
// Also used by the telemetry record cleanup.
//
// The free goes to 0x007C7250 rather than to the five-byte relay at 0x00652B10
// that the original calls: the relay is ours, and it is a bare cdecl jump onto
// 0x007C7250 anyway, so the far end is taken one hop early.
void NFS_THISCALL FreeField_790750(void* self) {
    void* const block = At<void*>(self, 0x20);
    if (block != nullptr) {
        ::nfs::memory::runtime::Release(block);
    }
}

// 0x00790760. Reset the table: the two words at the front go to zero, the
// 0x19D words behind them are wiped, and the first of those wiped words comes
// back as -1. The answer is this, the way MSVC returns a constructor.
void* NFS_THISCALL Reset_790760(void* self) {
    At<unsigned>(self, 0x0) = 0u;
    At<unsigned>(self, 0x4) = 0u;
    ::nfs::ZeroWordsBlock(static_cast<unsigned char*>(self) + 8, 0x19du);
    At<unsigned>(self, 0x8) = 0xffffffffu;
    return self;
}

// 0x00790790. Whether the record found for `key` carries a non-zero value
// under the name at 0x008B6CB4. No record, no flag: the original zeroes cl
// before the lookup and answers with it.
bool NFS_THISCALL NamedFlag_790790(void* self, unsigned key) {
    void* const record = Find_78be70(self, key);
    if (record == nullptr) {
        return false;
    }
    const char* const text = ::nfs::net::ParameterLookup::Find(
        BlobOf(record), reinterpret_cast<const char*>(NFS_AT(rdata_008B6CAC, 0x8)));
    return str::ParseInt(text, 0) != 0;
}

// 0x007907D0. One of the four words the record's field at 0x008B6CB8 spells
// out. The record is looked up under key 0, and the field goes to the game's
// list reader at 0x0083B8A0 together with a sixteen-byte frame slot and the
// format at 0x0089B350.
//
// The early exit is narrower than it looks and is kept as it stands: only an
// index the buffer can hold AND a missing record together skip the parse, and
// the original then answers the zero left in eax. An out-of-range index with
// no record parses anyway, off a blob pointer that is nothing but the offset,
// and reads its answer past the buffer -- hence the offset computed as a
// number above, and the read below written as an address rather than as
// words[index], so that neither goes through an optimiser that is entitled to
// assume the original's own carelessness away.
unsigned NFS_THISCALL NamedWordAt_7907d0(void* self, int index) {
    unsigned words[4];
    void* const record = Find_78be70(self, 0u);
    if (index >= 0 && index < 4 && record == nullptr) {
        return 0u;
    }
    const char* const text = ::nfs::net::ParameterLookup::Find(
        BlobOf(record), reinterpret_cast<const char*>(NFS_AT(rdata_008B6CAC, 0xc)));
    ::nfs::Named<int(const char*, void*, int, const char*)>(&::nfs::net::UnpackFields_83b8a0)(
        text, words, 0x10, reinterpret_cast<const char*>(NFS_AT(longListFilterFormat)));
    return *reinterpret_cast<const unsigned*>(reinterpret_cast<unsigned>(words)
                                              + static_cast<unsigned>(index) * 4u);
}

// 0x00790830. The field at 0x008B6CBC of the record found for `key`, as a
// number. Minus one twice over: once when there is no record, once when the
// text does not parse -- the original loads -1 into ecx up front and uses it
// for both.
int NFS_THISCALL NamedInt_790830(void* self, unsigned key) {
    void* const record = Find_78be70(self, key);
    if (record == nullptr) {
        return -1;
    }
    const char* const text = ::nfs::net::ParameterLookup::Find(
        BlobOf(record), reinterpret_cast<const char*>(NFS_AT(rdata_008B6CAC, 0x10)));
    return str::ParseInt(text, -1);
}

// 0x00790870. The same read of the field at 0x008B6CC0, under key 0 and with
// the guard held across the lookup and the parse both. Takes no stack
// argument -- it ends on a bare ret.
int NFS_THISCALL LockedNamedInt_790870(void* self) {
    EnterGuard(NFS_AT(lobbyRequestMutex), NFS_AT(lobbyRequestCounter));
    int answer = -1;
    void* const record = Find_78be70(self, 0u);
    if (record != nullptr) {
        const char* const text = ::nfs::net::ParameterLookup::Find(
            BlobOf(record), reinterpret_cast<const char*>(NFS_AT(rdata_008B6CAC, 0x14)));
        answer = str::ParseInt(text, -1);
    }
    LeaveGuard(NFS_AT(lobbyRequestMutex), NFS_AT(lobbyRequestCounter));
    return answer;
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

// 0x007908D0. Element `index` of the container at this+0x0C, read under the
// guard and answered straight.
void* NFS_THISCALL LockedElementAt_7908d0(void* self, int index) {
    EnterGuard(NFS_AT(lobbyRequestMutex), NFS_AT(lobbyRequestCounter));
    void* const element = ::nfs::net::FilteredList::ValueAt(::nfs::net::FilteredList::Borrow(At<void*>(
        self, 0xc)), index);
    LeaveGuard(NFS_AT(lobbyRequestMutex), NFS_AT(lobbyRequestCounter));
    return element;
}

// 0x00790920. The lookup the three readers above do for themselves, taken
// under the guard and answered raw.
void* NFS_THISCALL LockedFind_790920(void* self, unsigned key) {
    EnterGuard(NFS_AT(lobbyRequestMutex), NFS_AT(lobbyRequestCounter));
    void* const record = Find_78be70(self, key);
    LeaveGuard(NFS_AT(lobbyRequestMutex), NFS_AT(lobbyRequestCounter));
    return record;
}

// 0x00790A60. Drop the contents of the object at this+0x00, but only if it has
// any. The count sits 0x190 into that object and the original reaches the
// offset through 0x0085CE00, which is ours, so the call goes by name.
//
// The count is asked for twice, once before the guard is taken and once after,
// and it is the second answer that decides; both are kept, and so is the third
// read of this+0x00 that the release itself is given.
void NFS_THISCALL LockedClear_790a60(void* self) {
    void* const holder = At<void*>(self, 0x0);
    if (holder == nullptr) {
        return;
    }
    const auto* const probe = ReportingSessionRoster::LocateTable(holder);
    if (probe->count <= 0) {
        return;
    }
    EnterGuard(NFS_AT(bss_009B42B8), NFS_AT(bss_009B42D4));
    void* const again = At<void*>(self, 0x0);
    if (again != nullptr) {
        const auto* const table = ReportingSessionRoster::LocateTable(again);
        if (table != nullptr && table->count != 0) {
            ReportingSessions::ClearPeers(At<void*>(self, 0x0));
            At<unsigned>(self, 0xc) = 0u;
        }
    }
    LeaveGuard(NFS_AT(bss_009B42B8), NFS_AT(bss_009B42D4));
}

// 0x00790AD0. Copy one source record into the 0x88-byte frame shape that
// 0x0085CCB0 wants and hand it over, but only when the name it carries is not
// the one the session at 0x0091CF90 already has. All of it under the guard,
// which the original takes before it so much as reads its argument.
//
// The tail of the name is left as it comes out of the frame: the original
// copies a string into the field and never touches what follows it.
void NFS_THISCALL LockedForward_790ad0(void* self, void* source) {
    ForwardRecord record;
    EnterGuard(NFS_AT(bss_009B42B8), NFS_AT(bss_009B42D4));
    record.first = At<unsigned>(source, 0x20);
    record.second = At<unsigned>(source, 0x220);
    __builtin_memcpy(record.words,
                     static_cast<const unsigned char*>(source) + 0x1e0,
                     sizeof record.words);
    str::Copy(record.name, static_cast<const char*>(source) + 8);
    const char* const current = ::nfs::frontend::SelectedIdentityStorage(
        static_cast<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00)) + 0x134);
    if (str::Compare(record.name, current) != 0) {
        ReportingSessionRoster::Append(At<ReportingSession*>(self, 0x0),
            reinterpret_cast<const ReportingPeerRecord*>(&record));
    }
    LeaveGuard(NFS_AT(bss_009B42B8), NFS_AT(bss_009B42D4));
}

// 0x00790B80. Hand one record to 0x0078C500 under the guard.
void NFS_THISCALL LockedApply_790b80(void* self, void* record) {
    EnterGuard(NFS_AT(bss_009B42B8), NFS_AT(bss_009B42D4));
    ::nfs::Named<void NFS_THISCALL(void*, void*)>(&::nfs::net::PostCopy_78c500)(self, record);
    LeaveGuard(NFS_AT(bss_009B42B8), NFS_AT(bss_009B42D4));
}

// 0x00791C00. The first group's numerator sits at this+0x14.
long double NFS_THISCALL PercentOfFirstGroup_791c00(void* self) {
    return PercentOf(At<unsigned>(self, 0x14), GroupTotal<0x0u>(self));
}

// 0x00791C60. The second group's, at this+0x18, over the same six counters
// eight bytes further on.
long double NFS_THISCALL PercentOfSecondGroup_791c60(void* self) {
    return PercentOf(At<unsigned>(self, 0x18), GroupTotal<0x8u>(self));
}

// 0x00791CC0. Both groups at once: twelve counters below, the two numerators
// added above. The original spells all twelve out in registers and takes the
// zero test off the last add of the lot.
long double NFS_THISCALL PercentOfBothGroups_791cc0(void* self) {
    return PercentOf(At<unsigned>(self, 0x18) + At<unsigned>(self, 0x14),
                     GroupTotal<0x0u>(self) + GroupTotal<0x8u>(self));
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00790750, nfs::net::FreeField_790750);
NFS_DIAGNOSTIC_CODE(0x00790750, nfs::net::FreeField_790750);
NFS_BIND_CODE(0x00790760, nfs::net::Reset_790760);
NFS_DIAGNOSTIC_CODE(0x00790760, nfs::net::Reset_790760);
NFS_BIND_CODE(0x00790790, nfs::net::NamedFlag_790790);
NFS_DIAGNOSTIC_CODE(0x00790790, nfs::net::NamedFlag_790790);
NFS_BIND_CODE(0x007907d0, nfs::net::NamedWordAt_7907d0);
NFS_DIAGNOSTIC_CODE(0x007907d0, nfs::net::NamedWordAt_7907d0);
NFS_BIND_CODE(0x00790830, nfs::net::NamedInt_790830);
NFS_DIAGNOSTIC_CODE(0x00790830, nfs::net::NamedInt_790830);
NFS_BIND_CODE(0x00790870, nfs::net::LockedNamedInt_790870);
NFS_DIAGNOSTIC_CODE(0x00790870, nfs::net::LockedNamedInt_790870);
NFS_BIND_CODE(0x007908d0, nfs::net::LockedElementAt_7908d0);
NFS_DIAGNOSTIC_CODE(0x007908d0, nfs::net::LockedElementAt_7908d0);
NFS_BIND_CODE(0x00790920, nfs::net::LockedFind_790920);
NFS_DIAGNOSTIC_CODE(0x00790920, nfs::net::LockedFind_790920);
NFS_BIND_CODE(0x00790a60, nfs::net::LockedClear_790a60);
NFS_DIAGNOSTIC_CODE(0x00790a60, nfs::net::LockedClear_790a60);
NFS_BIND_CODE(0x00790ad0, nfs::net::LockedForward_790ad0);
NFS_DIAGNOSTIC_CODE(0x00790ad0, nfs::net::LockedForward_790ad0);
NFS_BIND_CODE(0x00790b80, nfs::net::LockedApply_790b80);
NFS_DIAGNOSTIC_CODE(0x00790b80, nfs::net::LockedApply_790b80);
NFS_BIND_CODE(0x00791c00, nfs::net::PercentOfFirstGroup_791c00);
NFS_DIAGNOSTIC_CODE(0x00791c00, nfs::net::PercentOfFirstGroup_791c00);
NFS_BIND_CODE(0x00791c60, nfs::net::PercentOfSecondGroup_791c60);
NFS_DIAGNOSTIC_CODE(0x00791c60, nfs::net::PercentOfSecondGroup_791c60);
NFS_BIND_CODE(0x00791cc0, nfs::net::PercentOfBothGroups_791cc0);
NFS_DIAGNOSTIC_CODE(0x00791cc0, nfs::net::PercentOfBothGroups_791cc0);
