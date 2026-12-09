#include "game/net/rooms/request_storage.h"
#include "game/memory/runtime_memory.h"
#include "game/net/sessions/session_ring_owner.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/parameters/binary_parameter.h"
#include "game/net/sessions/pending_request_list.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "game/net/sessions/sessionrecords.h"
// 0x0079D830 -- take a name, refuse it if it is already spoken for, and
// otherwise make a record for it and announce it. Thiscall with one word on
// the stack (`ret 0x4`): the list this belongs to arrives in ecx and the name
// on the stack. The answer is a small negative number for each way of saying
// no, and whatever the announcement gives back when it goes through.
//
// Two locks are taken, in this order and released in the other: the guard at
// 0x009B441C, whose own body adds four to itself and hands that to the import
// cell at 0x008901B8, and the section at 0x009B4438, entered and left through
// the import cells at 0x0089009C and 0x008900A0. Every one of the seven ways
// out releases both -- which is what the frame the original registers is there
// to guarantee, and what the plain releases below do instead.
//
// The refusals, in the order they are asked:
//
//   -20  no name at all, or an empty one;
//   -12  the name is the one 0x0056E340 gives back for 0x0091CF90 + 0x134;
//   -13  the name is one of the 0x8C-byte records at +0x218 of what 0x0079CA30
//        points at, of which +0x20C says how many there are;
//   -14  the name is already on this list -- the records hang off +0x8 and
//        carry their own name at +0xC;
//   -16  the list answers five;
//   -2   the record could not be made or could not be filled in; and, once
//        more, when the list had been empty and 0x0078FCB0 answers -1, in
//        which case what was just linked is unlinked again and handed back.
//
// The only way through builds a text of 0x200 bytes -- `TEXT`, `PRIV` and
// `ATTR` written into it one after another -- and passes it to 0x00794F80,
// whose answer 0x00793340 dispatches. The buffer is zeroed the way the
// original zeroes it: the first byte on its own, then the block behind it.

#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int NFS_THISCALL Insert_78fcb0(void* self, void* first, void* second);
}  // namespace nfs::net
namespace nfs::str {
int CompareNoCase(const char* left, const char* right);
}  // namespace nfs::str
namespace nfs::sweep13 {
void* GetSingleton_79bac0();
}  // namespace nfs::sweep13



namespace nfs::namedentry {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using GuardFn = void NFS_THISCALL(void*);
using SectionFn = void NFS_STDCALL(void*);
using PointerFn = void*();
using CompareFn = int(const char*, const char*);
using CountFn = int NFS_THISCALL(void*, int);
using SeatFn = void* NFS_THISCALL(void*, const char*, void*, void*, unsigned);
using RegisterFn = int NFS_THISCALL(void*, void*, void*);
// 0x00794F80 takes nothing and answers the owner: it is the MSVC local-static
// getter for the object at 0x009B57D8 -- the magic bit in 0x009B584C, the
// construction through 0x00792F80, the atexit entry through 0x007C5DF0, and
// `mov eax,0x9b57d8` on the way out. Every other place in the tree calls it
// this way; seventy-three of them do.
// The seven words the original pushes before that call belong here, not
// there: 0x00793340 ends on `ret 0x1c`, which is exactly those 28 bytes.
// MSVC lays them down first and picks the object up afterwards, and reading
// that as "the getter takes seven arguments" happened to work only because
// nothing cleaned the stack in between -- the method took them off itself.

void Acquire() {
    ::nfs::thread::SystemMutex::Lock(reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex)));
    ::nfs::platform::InterlockedIncrement(reinterpret_cast<void*>(NFS_AT(lobbyRequestCounter)));
}

void Release() {
    ::nfs::platform::InterlockedDecrement(reinterpret_cast<void*>(NFS_AT(lobbyRequestCounter)));
    ::nfs::thread::SystemMutex::Unlock(reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex)));
}

}  // namespace

int NFS_THISCALL AddNamedEntry_79d830(void* self, const char* name) {
    Acquire();

    auto* const roster = ::nfs::net::RosterOwnerPrefix::Instance();
    auto* const known =
        (::nfs::net::SessionSignedWord(roster->member_08.field_00) == -1)
            ? nullptr : &roster->member_08;

    unsigned char* const settings =
        static_cast<unsigned char*>(::nfs::Named<PointerFn>(&::nfs::sweep13::GetSingleton_79bac0)());
    void* const options =
        (At<int>(settings, 0x1cu) == -1) ? nullptr : (settings + 0x1c);

    const char* const own = ::nfs::frontend::SelectedIdentityStorage(
        Global<unsigned char*>(NFS_AT(bss_0091CF90)) + 0x134u);

    if (name == nullptr || name[0] == '\0') {
        Release();
        return -20;
    }

    if (::nfs::Named<CompareFn>(&::nfs::str::CompareNoCase)(own, name) == 0) {
        Release();
        return -12;
    }

    if (known != nullptr && known->field_20c > 0) {
        unsigned char* record = reinterpret_cast<unsigned char*>(&known->field_218);
        int index = 0;
        do {
            if (::nfs::Named<CompareFn>(&::nfs::str::CompareNoCase)(
                    name, reinterpret_cast<const char*>(record)) == 0) {
                Release();
                return -13;
            }
            ++index;
            record += 0x8c;
        } while (index < known->field_20c);
    }

    void* const head = static_cast<unsigned char*>(self) + 0x8;
    void* node = At<void*>(self, 0x8u);
    while (node != head) {
        if (::nfs::Named<CompareFn>(&::nfs::str::CompareNoCase)(
                &At<const char>(node, 0xcu), name) == 0) {
            Release();
            return -14;
        }
        node = At<void*>(node, 0x0u);
    }

    if (::nfs::CodeAt<CountFn>(0x0045d3a0u)(head, 0) == 5) {
        Release();
        return -16;
    }

    const bool wasEmpty = (At<void*>(head, 0x0u) == head);
    void* const made = ::nfs::memory::runtime::Allocate(0x28u);
    void* entry = nullptr;
    if (made != nullptr) {
        entry = ::nfs::CodeAt<SeatFn>(0x007904a0u)(made, name, known, options,
                                                   0x42f00000u);
    }

    if (entry == nullptr) {
        Release();
        return -2;
    }

    void* const last = At<void*>(head, 0x4u);
    At<void*>(last, 0x0u) = entry;
    At<void*>(head, 0x4u) = entry;
    At<void*>(entry, 0x4u) = last;
    At<void*>(entry, 0x0u) = head;

    if (wasEmpty &&
        At<void*>(self, 0x10u) == static_cast<unsigned char*>(self) + 0x10 &&
        ::nfs::Named<RegisterFn>(&::nfs::net::Insert_78fcb0)(
            reinterpret_cast<void*>(::nfs::net::SessionRingOwner::GlobalAddress()),
            CodeAddress<void*>(0x007959b0u), self) == -1) {
        void* const pair = At<void*>(self, 0xcu);
        void* const after = At<void*>(pair, 0x0u);
        void* const before = At<void*>(pair, 0x4u);
        At<void*>(before, 0x0u) = after;
        At<void*>(after, 0x4u) = before;

        void* const owned = At<void*>(entry, 0x20u);
        if (owned != nullptr) {
            ::nfs::memory::runtime::Release(owned);
        }
        ::nfs::memory::runtime::Release(entry);
        Release();
        return -2;
    }

    char text[0x200];
    text[0] = '\0';
    ::nfs::FillBlock(text + 1, 0u, 0x1ffu);

    ::nfs::net::PutEscapedParameter(
        text, __builtin_bit_cast(int, static_cast<unsigned>(0x200u)), reinterpret_cast<const char*>(NFS_AT(rdata_008B6E6C)),
        reinterpret_cast<const char*>(At<void*>(entry, 0x20u)));
    ::nfs::net::PutEscapedParameter(
        text, __builtin_bit_cast(int, static_cast<unsigned>(0x200u)), reinterpret_cast<const char*>(NFS_AT(rdata_0089E98C)), reinterpret_cast<const char*>(name));
    ::nfs::net::BinaryParameter::WriteFlagLetters(
        text, __builtin_bit_cast(int, 0x200u), reinterpret_cast<const char*>(NFS_AT(rdata_008B6E64)), __builtin_bit_cast(int, 0x30020u));

    void* const owner = ::nfs::net::LobbyCore::Global();
    const int answer = ::nfs::net::PendingRequestList::AllocateAndLink(owner,
        0x6d657367u, text, reinterpret_cast<unsigned>(&::nfs::net::LobbyCore::CompletePendingRequest),
        nullptr, 0u, 0u, 0);

    Release();
    return answer;
}

}  // namespace nfs::namedentry

NFS_BIND_CODE(0x0079d830, nfs::namedentry::AddNamedEntry_79d830);
NFS_DIAGNOSTIC_CODE(0x0079d830, nfs::namedentry::AddNamedEntry_79d830);
