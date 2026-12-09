#include "game/net/rooms/lobby_roster.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/string/byte_string.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
}

// 8463F0: the native entry receives destinations in EBX/EDI. The source copy
// is bounded by 0xFE without an extra terminator. With a slash, copy from the
// slash itself after replacing it with zero, as the original does.
void LobbyResourceFields::Split(char* first, char* second, const char* text,
                                unsigned firstRoom, unsigned secondRoom) {
    const unsigned cookie = runtime::StackCookie::Capture();
    char local[0x100];
    ::nfs::str::bytes::CopyPadded(local, text, 0xfeu);
    char* const slash = ::nfs::str::bytes::Find(local, 0x2f);
    if (slash == nullptr) {
        ::nfs::str::bytes::CopyPadded(first, local, firstRoom);
        second[0] = 0;
    } else {
        slash[0] = 0;
        ::nfs::str::bytes::CopyPadded(first, local, firstRoom);
        ::nfs::str::bytes::CopyPadded(second, slash, secondRoom);
    }
    runtime::StackCookie::Check(cookie);
}

NFS_TAKE_EBX_EDI_CDECL_R(3, void, LobbyResourceFields::NativeSplit,
    (char*, char*, const char*, unsigned, unsigned), LobbyResourceFields::Split)

} // namespace nfs::net

NFS_BIND_CODE(0x008463f0, nfs::net::LobbyResourceFields::NativeSplit);
NFS_DIAGNOSTIC_CODE(0x008463f0, nfs::net::LobbyResourceFields::NativeSplit);
