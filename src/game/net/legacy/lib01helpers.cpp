#include "core/original_data/shared/online_mixed_operands.h"
#include "game/string/string.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/sessions/session_channel_slots.h"
#include "game/memory/runtime_memory.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include <cstddef>

#include "game/net/accounts/personarecord.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep49 {
int Insert_844710(void* table, const void* key, void* function, void* context);;
using Insert_844710Fn = int(void* table, const void* key, void* function, void* context);;
}  // namespace nfs::sweep49


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void NFS_THISCALL Remove_78b530(void* self, const char* text);
void* OnceObject_794790();
}  // namespace nfs::net
namespace nfs::str {
int Compare(const char* left, const char* right);
}  // namespace nfs::str
namespace nfs::straight {
void NFS_THISCALL ZeroHeader_78e7d0(void* self);
}  // namespace nfs::straight
namespace nfs::world {
}  // namespace nfs::world



// Bodies of EA library unit 01 that have no file of their own yet.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00793AE0, 97 bytes. Fills a record from a source: the first byte and
// the word at +0x220 cleared, the two blocks at +0x10 and +0x170 reset
// (0x0078E7D0, thiscall, no words). A source whose name at +0x8 is empty
// answers -1; otherwise the name is copied to the record (bStrCpy
// 0x00460C70) and the packed text at +0x28 is decoded into +0x10 with
// capacity 0xB0 and the table 0x0089B350 (0x0083B8A0, cdecl, four words),
// answering 0. Thiscall, `ret 0x4`.
using Fill793ae0ResetFn = void NFS_THISCALL(void* self);
using Fill793ae0DecodeFn = int(const char* text, void* out, int capacity,
                               const void* table);

int NFS_THISCALL Fill_793ae0(void* self, void* source) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    static_cast<PersonaRecord*>(self)->field_00 = 0;
    static_cast<PersonaRecord*>(self)->field_220 = 0;
    ::nfs::Named<Fill793ae0ResetFn>(&::nfs::straight::ZeroHeader_78e7d0)(&static_cast<PersonaRecord*>(self)->field_10);
    ::nfs::Named<Fill793ae0ResetFn>(&::nfs::straight::ZeroHeader_78e7d0)(&static_cast<PersonaRecord*>(self)->field_170);
    char* const name = static_cast<char*>(source) + 0x8;
    if (name[0] == 0) {
        return -1;
    }
    ::nfs::str::Copy(
        reinterpret_cast<char*>(at), name);
    ::nfs::CodeAt<Fill793ae0DecodeFn>(0x0083b8a0u)(
        static_cast<const char*>(source) + 0x28, &static_cast<PersonaRecord*>(self)->field_10, 0xb0,
        reinterpret_cast<const void*>(NFS_AT(longListFilterFormat)));
    return 0;
}

}  // namespace nfs::net

namespace nfs::net {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
// 0x00460C70 bStrCpy: cdecl, two words.
// 0x0056E340: thiscall, no stack words -- the local member name.
// 0x00460D20 bStrCmp: cdecl, two words.
using Compare7906b0Fn = int(const char* left, const char* right);

}  // namespace

// 0x00844710: cdecl, four words.
using Invite795ff0Fn = int(void* channel, const char* name, void* third,
                           void* fourth);

// 0x00795FF0, 194 bytes. Invites the player in `place` of the table (the
// object's own at +0x08 when none is given): -1 when the table's first
// word or the place is negative or the place is not below +0x20C; 0 when
// that player (0x8C bytes each, name at +0x218) is the local member
// (0x0056E340 on [0x0091CF90]+0x134); otherwise copies the player's
// name (+0x230) into a zeroed 0x40-byte buffer and answers 0x00844710 on
// the lobby's channel (+0x3C) with it and the last two words. Thiscall,
// `ret 0x10`.
int NFS_THISCALL Invite_795ff0(void* self, int place, char* table,
                               void* third, void* fourth) {
    if (table == nullptr) {
        table = static_cast<char*>(self) + 0x08;
    }
    if (At<int>(table, 0x00) < 0 || place < 0 ||
        place >= At<int>(table, 0x20c)) {
        return -1;
    }
    const char* const member = ::nfs::frontend::SelectedIdentityStorage(
        Global<char*>(NFS_AT(bss_0091CF90)) + 0x134);
    char* const player = table + place * 0x8c;
    const int same =
        ::nfs::Named<Compare7906b0Fn>(&::nfs::str::Compare)(player + 0x218, member);
    if (same == 0) {
        return same;
    }
    alignas(4) char name[0x40];
    ::nfs::FillWords(name, 0u, 0x10u);
    ::nfs::str::Copy(name, player + 0x230);
    char* const lobby = reinterpret_cast<char*>(::nfs::net::LobbyCore::Global());
    return ::nfs::Named<::nfs::sweep49::Insert_844710Fn>(&::nfs::sweep49::Insert_844710)(
        At<void*>(lobby, 0x3c), name, third, fourth);
}

}  // namespace nfs::net

namespace nfs::net {
namespace {// KERNEL32 InterlockedIncrement / InterlockedDecrement import slots.
using Interlocked7906b0Fn = long NFS_STDCALL(long* counter);

}  // namespace


}  // namespace nfs::net

namespace nfs::net {
// 0x00798C60, 67 bytes. Drops the slot held at +0: when the singleton
// 0x00794F80 has a table at +0x38 and the slot is set, 0x00844B00 drains it
// (table, 0, slot) and +0 is cleared. Then +4, +8 and the byte at +0xC are
// cleared. thiscall, ret.

void NFS_THISCALL Reset_798c60(void* self) {
    void* const singleton = ::nfs::net::LobbyCore::Global();
    if (At<void*>(singleton, 0x38) != nullptr) {
        void* const slot = At<void*>(self, 0x0);
        if (slot != nullptr) {
            void* const table =
                At<void*>(::nfs::net::LobbyCore::Global(), 0x38);
            ::nfs::net::SessionChannelSlots::Drain(table, 0, slot);
            At<void*>(self, 0x0) = nullptr;
        }
    }
    At<unsigned>(self, 0x4) = 0u;
    At<unsigned>(self, 0x8) = 0u;
    At<unsigned char>(self, 0xc) = 0u;
}

}  // namespace nfs::net


namespace nfs::net {
// 0x00844B00: cdecl, three words -- drops a lobby callback.

// 0x0079B780, 141 bytes. Detaches the object from the lobby: unlinks and
// frees (0x00652B00) the first node of the lobby's ring at +0x20 whose
// function (+0x08) is 0x0079B520 with the object as context (+0x0C); then,
// while the lobby has a channel (+0x38), drops the handles at +0x0C (kind
// 0x17) and +0x10 (kind 0x18) through 0x00844B00, clearing each. Thiscall,
// bare `ret`.
void NFS_THISCALL Detach_79b780(void* self) {
    char* const ring = reinterpret_cast<char*>(::nfs::net::LobbyCore::Global()) + 0x20;
    for (char* node = At<char*>(ring, 0x0); node != ring;
         node = At<char*>(node, 0x0)) {
        if (At<unsigned>(node, 0x08) == CodeAddress(0x0079b520u) &&
            At<void*>(node, 0x0c) == self) {
            char* const next = At<char*>(node, 0x0);
            char* const previous = At<char*>(node, 0x4);
            At<char*>(previous, 0x0) = next;
            At<char*>(next, 0x4) = previous;
            ::nfs::memory::runtime::Release(node);
            break;
        }
    }
    if (At<void*>(::nfs::net::LobbyCore::Global(), 0x38) ==
        nullptr) {
        return;
    }
    if (At<void*>(self, 0x0c) != nullptr) {
        ::nfs::net::SessionChannelSlots::Drain(
            At<void*>(::nfs::net::LobbyCore::Global(), 0x38),
            0x17, At<void*>(self, 0x0c));
        At<void*>(self, 0x0c) = nullptr;
    }
    if (At<void*>(self, 0x10) != nullptr) {
        ::nfs::net::SessionChannelSlots::Drain(
            At<void*>(::nfs::net::LobbyCore::Global(), 0x38),
            0x18, At<void*>(self, 0x10));
        At<void*>(self, 0x10) = nullptr;
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00793ae0, nfs::net::Fill_793ae0);
NFS_DIAGNOSTIC_CODE(0x00793ae0, nfs::net::Fill_793ae0);
NFS_BIND_CODE(0x00795ff0, nfs::net::Invite_795ff0);
NFS_DIAGNOSTIC_CODE(0x00795ff0, nfs::net::Invite_795ff0);
NFS_BIND_CODE(0x00798c60, nfs::net::Reset_798c60);
NFS_DIAGNOSTIC_CODE(0x00798c60, nfs::net::Reset_798c60);
NFS_BIND_CODE(0x0079b780, nfs::net::Detach_79b780);
NFS_DIAGNOSTIC_CODE(0x0079b780, nfs::net::Detach_79b780);
