#include "core/original_data/shared/text_tokens.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/sessions/pending_request_list.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep13 {
}  // namespace nfs::sweep13



// QueueSetting, EA library unit 01.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace
// 0x0083C880: cdecl, four words -- puts a named string into a text.
// 0x00794F80: cdecl, no words -- the lobby singleton at 0x009B57D8.
// 0x00793340: thiscall, `ret 0x1c` -- queues a request.

// 0x007960C0, 158 bytes. Queues a 'gset' request: -1 for a null or empty
// value or a negative +0x08; else a zeroed 0x80-byte text with the string
// fields 0x008B4CBC (+0x0C) and 0x008B6EA8 (the value), handed with the
// callback 0x00794FF0 to 0x00793340 on the lobby. Thiscall, `ret 0x4`.
int NFS_THISCALL QueueSetting_7960c0(void* self, const char* value) {
    if (value == nullptr || value[0] == 0 || At<int>(self, 0x08) < 0) {
        return -1;
    }
    alignas(4) char text[0x80];
    text[0] = 0;
    ::nfs::FillWords(text + 1, 0u, 0x1fu);
    text[0x7d] = 0;
    text[0x7e] = 0;
    text[0x7f] = 0;
    ::nfs::net::PutEscapedParameter(
        text, 0x80, reinterpret_cast<const char*>(NFS_AT(nameFieldToken)),
        static_cast<char*>(self) + 0x0c);
    ::nfs::net::PutEscapedParameter(
        text, 0x80, reinterpret_cast<const char*>(NFS_AT(rdata_008B6EA8)), value);
    char* const lobby = reinterpret_cast<char*>(::nfs::net::LobbyCore::Global());
    return ::nfs::net::PendingRequestList::AllocateAndLink(lobby, 0x67736574u, text,
        reinterpret_cast<unsigned>(&::nfs::net::LobbyCore::CompletePendingRequest),
        nullptr, 0u, 0u, 0);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007960c0, nfs::net::QueueSetting_7960c0);
NFS_DIAGNOSTIC_CODE(0x007960c0, nfs::net::QueueSetting_7960c0);
