#include "game/net/rooms/request_storage.h"
#include "game/thread/system_mutex.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "platform/threads.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
int Compare(const char* left, const char* right);
}  // namespace nfs::str



// 0x007984A0, 312 bytes. thiscall -- `ret 0x10` at 0x00798523, 0x0079857E,
// 0x007985B4 and 0x007985D5 -- with four stack words behind the object in ecx.
//
// It finds a name in a table and hands its place to 0x00795FF0.
//
// The table is the second word, and a missing one stands for the object's own
// at +0x08. Its shape is the one the walk names: how many entries there are at
// +0x20C, the entries themselves from +0x218, 0x8C bytes apart, each opening
// with its name. The word at +0x00 must not be negative.
//
// A missing or empty name, a negative +0x00, an empty table, and a name that
// is not in it all answer -2 and do nothing. The name this machine is signed
// in as -- the one at [0x0091CF90]+0x134 -- answers 0 and does nothing: it is
// not looked for at all.
//
// The count is read again at the end of every round, so a table that shrinks
// under the walk stops it.
//
// The two locks are the ones net/roomrequest.cpp takes, in the same order, and
// every exit gives them back. This file stands in net/ for the two of them and
// for 0x00795FF0, not for its address.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

unsigned char* Offset(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

char* Chars(void* base, unsigned offset) {
    char* place = reinterpret_cast<char*>(static_cast<unsigned char*>(base) +
                                          offset);
    __asm__("" : "+r"(place));
    return place;
}

using GuardFn = void NFS_THISCALL(void* guard);
using SectionFn = void NFS_STDCALL(void* section);
using CompareFn = int(const char* left, const char* right);
// 0x00795FF0, thiscall with four stack words (`ret 0x10`).
using ChooseFn = int NFS_THISCALL(void* self, int place, void* table,
                                  void* third, void* fourth);

constexpr auto kGuard = NFS_DATA_LOCATION(lobbyRequestMutex);
constexpr auto kSection = NFS_DATA_LOCATION(lobbyRequestCounter);
constexpr auto kSettings = NFS_DATA_LOCATION(bss_0091CF90);

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

void Release() {
    ::nfs::platform::InterlockedDecrement(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kSection)));
    ::nfs::thread::SystemMutex::Unlock(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kGuard)));
}

}  // namespace

int NFS_THISCALL SelectByName_7984a0(void* self, const char* name, void* table,
                                     void* third, void* fourth) {
    ::nfs::thread::SystemMutex::Lock(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kGuard)));
    ::nfs::platform::InterlockedIncrement(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kSection)));

    void* const where = table != nullptr ? table : Offset(self, 0x8);
    if (name == nullptr || *name == '\0' || At<int>(where, 0x0) < 0) {
        Release();
        return -2;
    }

    const char* const signedIn = ::nfs::frontend::SelectedIdentityStorage(
        Offset(Global<void*>(NFS_LOCATION_ADDRESS(kSettings)), 0x134));
    if (::nfs::Named<CompareFn>(&::nfs::str::Compare)(name, signedIn) == 0) {
        Release();
        return 0;
    }

    int place = 0;
    if (At<int>(where, 0x20c) > 0) {
        char* entry = Chars(where, 0x218);
        for (;;) {
            if (::nfs::Named<CompareFn>(&::nfs::str::Compare)(name, entry) == 0) {
                const int answer = ::nfs::CodeAt<ChooseFn>(0x00795ff0u)(
                    self, place, where, third, fourth);
                Release();
                return answer;
            }
            ++place;
            entry += 0x8c;
            if (place >= At<int>(where, 0x20c)) {
                break;
            }
        }
    }

    Release();
    return -2;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007984a0, nfs::net::SelectByName_7984a0);
NFS_DIAGNOSTIC_CODE(0x007984a0, nfs::net::SelectByName_7984a0);
