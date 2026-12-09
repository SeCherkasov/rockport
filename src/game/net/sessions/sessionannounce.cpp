#include "game/net/transport/broadcast_registry.h"
#include "game/string/formatting/formatter.h"
#include "game/string/byte_string.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"


namespace nfs::net {
int Announce_84caf0(void* self, const char* name, const char* kind, const char* payload, const char* tail, int interval);
}  // namespace nfs::net



// Announcing a session under a player name, next to net/transports.cpp
// (which announces through the same 0x0084CAF0) and net/announcerecord.cpp.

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

}  // namespace

// 0x0083EB80, 246 bytes. Makes sure the announcer at +0xA4 exists
// (0x0084D1B0 with 0x10). Without a non-empty `name` the name is looked up:
// "Default Name" (0x008C6890) is printed into a 0x100-byte frame buffer
// (0x007C6100, a sprintf: 0x0083BB00 hands it a format and six words),
// searched for in the text at +0x0, or at the pointer held in 0x0090D330
// when +0x0 is null (0x007C6610); when found, what follows the
// ':' (0x007C97C0) up to the first byte below 0x20 (signed `jl`) replaces
// the buffer's contents, and the buffer is the name either way. `kind` is
// copied into +0x4 byte by byte, and the answer is 0x0084CAF0 on the
// announcer with `kind`, the name, `payload`, "TCP:~1:1024\tUDP:~1:1024"
// (0x008C6868) and +0xD4. The /GS cookie (0x00906980, check 0x007D6CB0)
// guards only the original's frame. Cdecl, `ret`.
using Announce83eb80FindFn = char*(const char* text, const char* part);
using Announce83eb80SendFn = int(void* announcer, const char* kind,
                                 const char* name, const char* payload,
                                 const char* tail, int interval);

int Announce_83eb80(void* self, const char* kind, const char* name,
                    const char* payload) {
    char buffer[0x100];
    if (At<void*>(self, 0xa4) == nullptr) {
        At<void*>(self, 0xa4) =
            BroadcastRegistry::Acquire(0x10);
    }
    if (name == nullptr || *name == 0) {
        ::nfs::str::format::PrintfFormatter::PrintBuffer(
            buffer, reinterpret_cast<const char*>(NFS_AT(rdata_008C6890)));
        const char* text = At<const char*>(self, 0x0);
        if (text == nullptr) {
            text = Global<const char*>(NFS_AT(data_0090D330));
        }
        const char* const found =
            ::nfs::str::bytes::FindSubstring(text, buffer);
        if (found != nullptr) {
            const char* in =
                ::nfs::str::bytes::Find(found, 0x3a) + 1;
            char* out = buffer;
            for (signed char byte = *in; byte >= 0x20; byte = *++in) {
                *out++ = byte;
            }
            *out = 0;
        }
        name = buffer;
    }
    CopyText(static_cast<char*>(self) + 4, kind);
    return ::nfs::Named<Announce83eb80SendFn>(&::nfs::net::Announce_84caf0)(
        At<void*>(self, 0xa4), kind, name, payload,
        reinterpret_cast<const char*>(NFS_AT(rdata_008C6868)), At<int>(self, 0xd4));
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0083EB80, nfs::net::Announce_83eb80);
NFS_DIAGNOSTIC_CODE(0x0083EB80, nfs::net::Announce_83eb80);
