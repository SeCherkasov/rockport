#include "game/net/rooms/request_storage.h"
#include "game/thread/system_mutex.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "game/net/rooms/lobbycore.h"
#include "platform/threads.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int NFS_THISCALL Fill_793ae0(void* self, void* source);
void* FieldForTag_840c60(void* self, unsigned tag);
void* NFS_THISCALL Construct_51a2f0(void* self);
}  // namespace nfs::net
namespace nfs::str {
int Compare(const char* left, const char* right);
}  // namespace nfs::str



// Two bodies that answer one word out of a record, and differ only in which
// word:
//
//   0x00799820, 521 bytes -- thiscall, three stack arguments, `ret 0xC`
//   0x00799A30, 476 bytes -- thiscall, two stack arguments,   `ret 0x8`
//
// Both answer a byte: `mov al,1` on every path that filled the word,
// `xor al,al` on the one that did not.
//
// They share the whole of their shape with src/game/net/legacy/selffields.cpp: the
// object is the head of the record ring, the name asked for is compared with
// the one 0x0056E340 picks out of the directory at 0x0091CF90 + 0x134, and
// when it matches the answer comes from this object or from the 'self' field
// of the session the singleton 0x00794F80 holds at +0x38; when it does not,
// the ring is walked for a record whose name matches and whose word at +0x24C
// is zero.
//
// Where they part:
//
//   0x00799820 takes an index as its third argument and reads the first word
//   of entry `index` of an array of three 0x30-byte entries: at `this + 0x38`
//   when the answer comes from this object, and at `+ 0x30` of the scratch
//   record otherwise.
//
//   0x00799A30 has no index and reads `this + 0x18` and `+ 0x10` of the
//   scratch record.
//
// The scratch record is the 0x224-byte object 0x0051A2F0 builds and 0x00527F80
// takes apart. Its size is not a guess: the constructor lays down three arrays
// of three 0x30-byte entries at +0x30, +0xE0 and +0x190, each behind eight
// words of its own at +0x10, +0xC0 and +0x170, and closes with a word at
// +0x220 -- and MSVC put the body's two copies of it 0x224 bytes apart in the
// frame. 0x00793AE0 fills it from a record.
//
// The two copies stand in branches that exclude each other, so one local
// serves both here. The original's SEH state word -- the slot the `push -1` of
// the prologue leaves at [esp+0x45C] -- is not reproduced; its only job is to
// name which of the two copies a throw would have to take apart, and this
// module is built without unwinding.
//
// The guard four bytes into 0x009B441C and the counter at 0x009B4438 are taken
// together at the top and dropped together on every exit, and in the long
// paths the drop happens BEFORE the scratch record is taken apart -- that is
// the original's order, and it is kept.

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

using SectionFn = void NFS_THISCALL(void* guard);
using InterlockedFn = long NFS_STDCALL(long* counter);
using CompareFn = int(const char* left, const char* right);
using FieldForTagFn = void*(void* session, unsigned tag);
using BuildFn = void* NFS_THISCALL(void* self);
using FillFn = int NFS_THISCALL(void* self, void* record);

constexpr auto kGuard = NFS_DATA_LOCATION(lobbyRequestMutex);
constexpr auto kCounter = NFS_DATA_LOCATION(lobbyRequestCounter);
constexpr unsigned kScratch = 0x224u;

void Take() {
    ::nfs::thread::SystemMutex::Lock(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kGuard)));
    ((&::nfs::platform::InterlockedIncrement))(
        reinterpret_cast<long*>(NFS_LOCATION_ADDRESS(kCounter)));
}

void Drop() {
    ((&::nfs::platform::InterlockedDecrement))(
        reinterpret_cast<long*>(NFS_LOCATION_ADDRESS(kCounter)));
    ::nfs::thread::SystemMutex::Unlock(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kGuard)));
}

void* RequestOwner() { return ::nfs::net::LobbyCore::Global(); }

const char* OurName() {
    return ::nfs::frontend::SelectedIdentityStorage(
        static_cast<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00)) + 0x134);
}

// The record on the ring whose name matches and whose word at +0x24C is zero,
// or null. The head is the object itself.
void* FindOnRing(void* self, const char* wanted) {
    void* record = At<void*>(self, 0x00);
    while (record != self) {
        if (::nfs::Named<CompareFn>(&::nfs::str::Compare)(
                static_cast<const char*>(record) + 0x10, wanted) == 0 &&
            At<int>(record, 0x24c) == 0) {
            return record;
        }
        record = At<void*>(record, 0x00);
    }
    return nullptr;
}

// The 'self' field of the session, or null when there is no session, no field.
void* SelfField() {
    if (At<void*>(RequestOwner(), 0x38) == nullptr) {
        return nullptr;
    }
    return ::nfs::Named<FieldForTagFn>(&::nfs::net::FieldForTag_840c60)(
        At<void*>(RequestOwner(), 0x38), 0x73656c66u);
}

}  // namespace

unsigned char NFS_THISCALL ReadRecordSlot_799820(void* self,
                                                 const char* wanted, int* out,
                                                 int index) {
    Take();

    const unsigned entry = static_cast<unsigned>(index) * 0x30u;

    if (::nfs::Named<CompareFn>(&::nfs::str::Compare)(wanted, OurName()) == 0) {
        if (At<unsigned char>(self, 0x22c) == 1) {
            *out = At<int>(self, entry + 0x38);
            Drop();
            return 1;
        }
        void* const field = SelfField();
        if (field != nullptr) {
            alignas(4) unsigned char scratch[kScratch];
            ::nfs::Named<BuildFn>(&::nfs::net::Construct_51a2f0)(scratch);
            ::nfs::Named<FillFn>(&::nfs::net::Fill_793ae0)(scratch, field);
            *out = At<int>(scratch, entry + 0x30);
            Drop();
            return 1;
        }
    } else {
        void* const record = FindOnRing(self, wanted);
        if (record != nullptr) {
            alignas(4) unsigned char scratch[kScratch];
            ::nfs::Named<BuildFn>(&::nfs::net::Construct_51a2f0)(scratch);
            ::nfs::Named<FillFn>(&::nfs::net::Fill_793ae0)(
                scratch, static_cast<unsigned char*>(record) + 8);
            *out = At<int>(scratch, entry + 0x30);
            Drop();
            return 1;
        }
    }

    Drop();
    return 0;
}

unsigned char NFS_THISCALL ReadRecordWord_799a30(void* self,
                                                 const char* wanted,
                                                 int* out) {
    Take();

    if (::nfs::Named<CompareFn>(&::nfs::str::Compare)(wanted, OurName()) == 0) {
        if (At<unsigned char>(self, 0x22c) == 1) {
            *out = At<int>(self, 0x18);
            Drop();
            return 1;
        }
        void* const field = SelfField();
        if (field != nullptr) {
            alignas(4) unsigned char scratch[kScratch];
            ::nfs::Named<BuildFn>(&::nfs::net::Construct_51a2f0)(scratch);
            ::nfs::Named<FillFn>(&::nfs::net::Fill_793ae0)(scratch, field);
            *out = At<int>(scratch, 0x10);
            Drop();
            return 1;
        }
    } else {
        void* const record = FindOnRing(self, wanted);
        if (record != nullptr) {
            alignas(4) unsigned char scratch[kScratch];
            ::nfs::Named<BuildFn>(&::nfs::net::Construct_51a2f0)(scratch);
            ::nfs::Named<FillFn>(&::nfs::net::Fill_793ae0)(
                scratch, static_cast<unsigned char*>(record) + 8);
            *out = At<int>(scratch, 0x10);
            Drop();
            return 1;
        }
    }

    Drop();
    return 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00799820, nfs::net::ReadRecordSlot_799820);
NFS_DIAGNOSTIC_CODE(0x00799820, nfs::net::ReadRecordSlot_799820);
NFS_BIND_CODE(0x00799a30, nfs::net::ReadRecordWord_799a30);
NFS_DIAGNOSTIC_CODE(0x00799a30, nfs::net::ReadRecordWord_799a30);
