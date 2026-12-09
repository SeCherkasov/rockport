#include "game/net/sessions/reporting_session_roster.h"
#include "game/thread/system_mutex.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "platform/threads.h"
#include "game/net/legacy/reportingprefix.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
int Compare(const char* left, const char* right);
}  // namespace nfs::str



// Bodies of EA library unit 00 that have no file of their own yet.

namespace nfs::net {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x007EC1BD and 0x007EC1C8 -- `add ecx,4; push ecx; call <import>; ret`.
// thiscall, no stack arguments; the critical section is four bytes into the
// object they are given.
using SectionFn = void NFS_THISCALL(void* guard);
// KERNEL32 InterlockedIncrement / InterlockedDecrement through their own slots.
using InterlockedFn = long NFS_STDCALL(long* counter);
// 0x00460D20 -- bStrCmp. cdecl, two arguments, `ret`.
using StrCmpFn = int(const char* left, const char* right);

}  // namespace

// ---------------------------------------------------------------------------
// 0x0078C2B0 -- find, by name, the record the object's table holds, under the
// guard the whole table shares.
//
// thiscall, one stack argument, `ret 4`. The argument is the name to look for;
// when it is null the name comes from 0x0056E340, which picks one of two
// fields of the directory at 0x0091CF90 by a bit of its own state.
//
// The table is `*this + 0x190`: a count at +0x00 followed by records of 0xB0
// bytes starting at +0x08, each carrying its name at +0x48. The answer is the
// address of the matching record, or null.
//
// The guard is taken and dropped on every exit, and it is two things at once:
// the critical section four bytes into 0x009B42B8 and the counter at
// 0x009B42D4, raised with InterlockedIncrement and lowered with
// InterlockedDecrement. The two early exits drop both in the same order the
// long path does.
//
// The record address is computed as `table + 8 + index * 0xB0` from the index,
// not from the walking pointer, which is 0x48 bytes further along; keeping the
// original's two separate quantities is what makes that come out right.
// ---------------------------------------------------------------------------
void* NFS_THISCALL FindRecordByName_78c2b0(void* self, const char* wanted) {
    ::nfs::thread::SystemMutex::Lock(reinterpret_cast<void*>(NFS_AT(bss_009B42B8)));
    ((&::nfs::platform::InterlockedIncrement))(
        reinterpret_cast<long*>(NFS_AT(bss_009B42D4)));

    unsigned char* const table = reinterpret_cast<unsigned char*>(
        ReportingSessionRoster::LocateTable(static_cast<ReportingRuntimePrefix*>(self)->field_00));

    void* answer = nullptr;
    if (table != nullptr && At<int>(table, 0x00) != 0) {
        const char* name = wanted;
        if (name == nullptr) {
            name = ::nfs::frontend::SelectedIdentityStorage(
                static_cast<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00)) + 0x134);
        }
        int index = 0;
        unsigned char* text = table + 0x50;
        while (index < At<int>(table, 0x00)) {
            if (::nfs::Named<StrCmpFn>(&::nfs::str::Compare)(
                    reinterpret_cast<const char*>(text), name) == 0) {
                answer = table + 8 + 0xb0u * static_cast<unsigned>(index);
                break;
            }
            ++index;
            text += 0xb0;
        }
    }

    ((&::nfs::platform::InterlockedDecrement))(
        reinterpret_cast<long*>(NFS_AT(bss_009B42D4)));
    ::nfs::thread::SystemMutex::Unlock(reinterpret_cast<void*>(NFS_AT(bss_009B42B8)));
    return answer;
}

}  // namespace nfs::net

namespace nfs::net {
}  // namespace nfs::net

NFS_BIND_CODE(0x0078c2b0, nfs::net::FindRecordByName_78c2b0);
NFS_DIAGNOSTIC_CODE(0x0078c2b0, nfs::net::FindRecordByName_78c2b0);
