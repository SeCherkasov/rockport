#include "game/net/sessions/reporting_session_roster.h"
#include "game/net/accounts/persona_record_cache.h"
#include "game/net/transport/callback_registry.h"
#include "game/net/rooms/reporting_roster.h"
#include "game/net/sessions/reporting_sessions.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void NFS_THISCALL PostCopy_78c500(void* self, void* source);
}  // namespace nfs::net
namespace nfs::str {
int Compare(const char* left, const char* right);
}  // namespace nfs::str
namespace nfs::sweep13 {
void* GetSingleton_796d30();
}  // namespace nfs::sweep13



// One body: 0x007989E0, the pass that makes the lobby's own entry list say the
// same thing as the roster the room hands it.
//
// thiscall, one stack word, `ret 0x4` at 0x00798BB1. The lobby arrives in ecx
// (`mov ebp,ecx` at 0x007989E5) and is the object the rest of
// src/game/net/rooms/lobby.cpp is written against: its list lives behind the word at
// +0x00 and its count of threes at +0x0C. The only caller is 0x0079BDE0.
//
// The whole body stands under the request guard -- the critical section four
// bytes into 0x009B42B8 with the counter at 0x009B42D4 -- and every way out
// drops both, in that order.
//
// The list is reached the way every other body in this family reaches it:
// 0x0085CE00 is ours and adds 0x190, so the table is the object's own tail.
// Its live count is the word at +0x00 of the table and its entries stand 0xB0
// apart with their names 0x50 into the table; the roster of the room stands
// 0x8C apart from +0x214, with the name 4 bytes into each record and the
// number of records in the word at +0x20C. Both counts are re-read on every
// turn, because both loops call out to something that can change them.
//
// The pass is three parts.
//
// First a refusal that is really the empty case: a room whose first word is
// negative, or which holds no records at all, has no roster to agree with, so
// whatever the list still holds is thrown away wholesale through 0x0085CD80
// and the count at +0x0C goes to zero. The three tests in front of that --
// the list word being null, the table being null, the table being empty --
// are the original's and stay; the middle one cannot fire while 0x0085CE00
// only adds a constant, and it is in the bytes.
//
// Then the removals: every entry of the list whose name is in no record of
// the roster is dropped through 0x0085CD00, and the walk steps BACK one entry
// afterwards -- 0x00798AA1 takes 0xB0 off the offset and 0x00798AA8 takes one
// off the index -- because the list closed the gap underneath it. The table
// pointer is taken again after every removal, and the tail of that path runs
// 0x0083FF00 and then 0x0079D3F0 on the object 0x00796D30 answers.
//
// Then the additions: every record of the roster whose name is in no entry of
// the list is handed to 0x0078C500.
//
// A single byte remembers whether either half did anything, and only then is
// the count at +0x0C rebuilt through 0x0078C490. It is compared against 1
// exactly, which is what the two stores put there.

namespace nfs::net {

// 0x0078C490 -- thiscall, no stack words, restored in src/game/net/rooms/lobby.cpp.
// Called by name so that the call does not come back to us through the hook.
void NFS_THISCALL CountThrees_78c490(void* self);
// 0x0085CD80 -- cdecl, one stack word, restored in
// src/game/net/legacy/entrytable.cpp.

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

unsigned char* Ptr(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// 0x007EC1BD and 0x007EC1C8 -- `add ecx,4; push ecx; call <import>; ret`.
// thiscall, no stack words. Ours: SystemMutex::Lock / SystemMutex::Unlock.
using LockFn = void NFS_THISCALL(void* guard);
// KERNEL32 InterlockedIncrement / InterlockedDecrement through the game's own
// import slots, so that `make consts` sees the same addresses on both sides.
using InterlockedFn = long NFS_STDCALL(long* counter);

// 0x00460D20 -- bStrCmp, cdecl, two stack words. Ours: nfs::str::Compare.
using StrCmpFn = int(const char* left, const char* right);



// 0x00796D30 -- cdecl, no arguments. Ours: nfs::sweep13::GetSingleton_796d30.
using SingletonFn = void*();

// 0x0079D3F0 -- thiscall, no stack words, plain `ret`. Ours:
// nfs::net::PublishCeField_79d3f0.
using PublishFn = void NFS_THISCALL(void* self);

// 0x0078C500 -- thiscall, one stack word, `ret 0x4`: take one record of the
// roster into the list. Ours: nfs::net::PostCopy_78c500.
using AddEntryFn = void NFS_THISCALL(void* self, void* record);

constexpr auto kGuard = NFS_DATA_LOCATION(bss_009B42B8);
constexpr auto kCounter = NFS_DATA_LOCATION(bss_009B42D4);

// The lobby: +0x00 the object the list belongs to, +0x0C the count of threes.
constexpr unsigned kOwner = 0x00;
constexpr unsigned kThrees = 0x0c;

// The list: +0x00 the live count, entry names 0x50 in and 0xB0 apart.
constexpr unsigned kLiveCount = 0x00;
constexpr unsigned kEntryName = 0x50;
constexpr unsigned kEntryStride = 0xb0;

// The room: +0x20C how many records, the records themselves from +0x214 with
// their names 4 bytes in and 0x8C between them.
constexpr unsigned kRecordCount = 0x20c;
constexpr unsigned kRecordFirst = 0x214;
constexpr unsigned kRecordName = 0x04;
constexpr unsigned kRecordStride = 0x8c;

void TakeGuard() {
    ::nfs::thread::SystemMutex::Lock(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kGuard)));
    ((&::nfs::platform::InterlockedIncrement))(
        reinterpret_cast<long*>(NFS_LOCATION_ADDRESS(kCounter)));
}

void DropGuard() {
    ((&::nfs::platform::InterlockedDecrement))(
        reinterpret_cast<long*>(NFS_LOCATION_ADDRESS(kCounter)));
    ::nfs::thread::SystemMutex::Unlock(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kGuard)));
}

void* ListOf(void* self) {
    return ReportingSessionRoster::LocateTable(At<void*>(self, kOwner));
}

const char* RecordName(void* room, int index) {
    return reinterpret_cast<const char*>(
        Ptr(room, kRecordFirst + kRecordStride * static_cast<unsigned>(index)) +
        kRecordName);
}

const char* EntryName(void* list, unsigned offset) {
    return reinterpret_cast<const char*>(Ptr(list, kEntryName) + offset);
}

bool SameText(const char* left, const char* right) {
    return ::nfs::Named<StrCmpFn>(&::nfs::str::Compare)(left, right) == 0;
}

// 0x00798B6F -- the room has nothing to agree with, so the list is emptied.
void DropEverything(void* self) {
    if (At<void*>(self, kOwner) == nullptr) {
        return;
    }
    void* const list = ListOf(self);
    if (list == nullptr) {
        return;
    }
    if (At<int>(list, kLiveCount) == 0) {
        return;
    }
    ReportingSessions::ClearPeers(At<void*>(self, kOwner));
    At<int>(self, kThrees) = 0;
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x007989E0. thiscall, one stack word, `ret 0x4`.
// ---------------------------------------------------------------------------
void NFS_THISCALL ReportingRoster::Reconcile(ReportingRuntimePrefix* self, void* room) {
    TakeGuard();

    void* list = ListOf(self);
    if (list == nullptr) {
        DropGuard();
        return;
    }

    if (At<int>(room, 0x0) < 0 || At<int>(room, kRecordCount) == 0) {
        DropEverything(self);
        DropGuard();
        return;
    }

    bool changed = false;

    // The removals. `offset` is the byte offset of the entry `index` names,
    // and both step back together when an entry goes away.
    if (At<int>(list, kLiveCount) > 0) {
        unsigned offset = 0;
        int index = 0;
        do {
            bool present = false;
            for (int record = 0; record < At<int>(room, kRecordCount);
                 ++record) {
                if (SameText(EntryName(list, offset), RecordName(room,
                                                                 record))) {
                    present = true;
                    break;
                }
            }

            if (!present) {
                changed = true;
                ReportingSessions::DropPeer(
                    static_cast<unsigned char*>(At<void*>(self, kOwner)), nullptr, index);
                ::nfs::net::CallbackRegistry::Poll();
                offset -= kEntryStride;
                list = ListOf(self);
                --index;
                ::nfs::net::PersonaRecordCache::PublishCeField(static_cast<::nfs::net::PersonaRecordCache::Storage*>(
                    ::nfs::Named<SingletonFn>(&::nfs::sweep13::GetSingleton_796d30)()));
            }

            ++index;
            offset += kEntryStride;
        } while (index < At<int>(list, kLiveCount));
    }

    // The additions.
    if (At<int>(room, kRecordCount) > 0) {
        int record = 0;
        do {
            bool present = false;
            for (int entry = 0; entry < At<int>(list, kLiveCount); ++entry) {
                if (SameText(EntryName(list, kEntryStride *
                                                 static_cast<unsigned>(entry)),
                             RecordName(room, record))) {
                    present = true;
                    break;
                }
            }

            if (!present) {
                changed = true;
                ::nfs::Named<AddEntryFn>(&::nfs::net::PostCopy_78c500)(
                    self, Ptr(room, kRecordFirst +
                                        kRecordStride *
                                            static_cast<unsigned>(record)));
            }

            ++record;
        } while (record < At<int>(room, kRecordCount));
    }

    if (changed) {
        CountThrees_78c490(self);
    }

    DropGuard();
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007989e0, nfs::net::ReportingRoster::Reconcile);
NFS_DIAGNOSTIC_CODE(0x007989e0, nfs::net::ReportingRoster::Reconcile);
