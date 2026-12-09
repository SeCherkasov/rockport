#include "core/field.h"
#include "game/net/rooms/lobbycore.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void* FieldForTag_840c60(void* self, unsigned tag);
}  // namespace nfs::net
namespace nfs::sweep13 {
void* GetSingleton_796d30();
}  // namespace nfs::sweep13



// The lobby publishes the held member through its current self record.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& GlobalCell(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace
// 0x00794F80: cdecl, no words -- the lobby singleton at 0x009B57D8.

// 0x00840C60: cdecl, two words -- the channel's record of a tag, or null.
using Record796520Fn = void*(void* channel, unsigned tag);

// 0x00796D30: cdecl, no words -- the connection singleton (made on first
// use).
using Connection798790Fn = void*();
// 0x0083C9B0: cdecl, eight words -- formats the presence text.
using Format798790Fn = int(char* text, int capacity, const char* format,
                           unsigned key, const char* status,
                           unsigned value, unsigned first,
                           unsigned second);

// 0x00798790, 106 bytes. Formats our presence into the caller's text:
// makes sure the connection exists (0x00796D30, answer unused), takes the
// 'self' record of the lobby's channel (0x00840C60; none without a
// channel) and hands its +0x18 (0x18 for none), the member's +0x58 and
// bytes +0x5C and +0x04 ([0x0091CF90]+0x134) with the format 0x008B6F80
// and key 0x2EF67 to 0x0083C9B0, answering what it answers. ecx is not
// read. Stdcall, `ret 0x8`.
int NFS_THISCALL LobbyCore::FormatPresence(void* /*self*/, char* text, int capacity) {
    char* const member = GlobalCell<char*>(NFS_AT(bss_0091CF90)) + 0x134;
    ::nfs::Named<Connection798790Fn>(&::nfs::sweep13::GetSingleton_796d30)();
    char* record = nullptr;
    if (At<void*>(::nfs::net::LobbyCore::Global(), 0x38) !=
        nullptr) {
        record = static_cast<char*>(::nfs::Named<Record796520Fn>(&::nfs::net::FieldForTag_840c60)(
            At<void*>(::nfs::net::LobbyCore::Global(), 0x38),
            0x73656c66u));
    }
    return ::nfs::CodeAt<Format798790Fn>(0x0083c9b0u)(
        text, capacity, reinterpret_cast<const char*>(NFS_AT(rdata_008B6F80)),
        0x2ef67u,
        reinterpret_cast<const char*>(reinterpret_cast<unsigned>(record) + 0x18u),
        At<unsigned>(member, 0x58),
        At<unsigned char>(member, 0x5c), At<unsigned char>(member, 0x04));
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00798790, nfs::net::LobbyCore::FormatPresence);
NFS_DIAGNOSTIC_CODE(0x00798790, nfs::net::LobbyCore::FormatPresence);
