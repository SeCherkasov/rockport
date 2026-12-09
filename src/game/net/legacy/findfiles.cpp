#include "core/field.h"
#include "game/net/rooms/lobbycore.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void* FieldForTag_840c60(void* self, unsigned tag);
}  // namespace nfs::net



// FindFiles, EA library unit 01.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00797080, 38 bytes. Answers 0 when the singleton (0x00794F80, cdecl,
// no words) has nothing at +0x38; otherwise asks the singleton again and
// looks up tag 'fles' (0x73656C66) in that record with 0x00840C60 (cdecl,
// two words; the tag push at 0x0079708F precedes the second singleton
// call, add esp,0x8 at 0x007970A2). cdecl, `ret`.
using Field797080Fn = void*(void* record, unsigned tag);

void* NFS_THISCALL FindFiles_797080(void* /*self*/) {
    if (At<void*>(::nfs::net::LobbyCore::Global(), 0x38) == nullptr) {
        return nullptr;
    }
    void* const record =
        At<void*>(::nfs::net::LobbyCore::Global(), 0x38);
    return ::nfs::Named<Field797080Fn>(&::nfs::net::FieldForTag_840c60)(record, 0x73656c66u);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00797080, nfs::net::FindFiles_797080);
NFS_DIAGNOSTIC_CODE(0x00797080, nfs::net::FindFiles_797080);
