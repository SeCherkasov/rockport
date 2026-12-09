#include "game/net/chat/chat_message_session.h"
#include "game/net/parameters/utf8_byte_mapping.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/online/lobby_chat_dialog.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* SingletonAt9b4c08();
}  // namespace nfs::frontend



// Send, zFe.obj.

// Online chat: send one line, from zFe.obj.

namespace nfs::frontend {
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

// 0x0054D480, 171 bytes. thiscall, one stack word (the typed text),
// `ret 0x4`, no answer (both exits leave only the callee's answer or the
// flag store behind, and the callers do not read eax).
//
// The text is encoded into a 0xCC-byte local buffer by 0x0083DEA0 (cdecl:
// buffer, capacity 0xC8, text, table at +0x116C). The session is +0xF8 of
// the singleton 0x0078C730 (cdecl, no words). When the word at 0x0091C368
// is set, 0x008397A0 (cdecl, six words) gets session, 0x63686174 ('chat'),
// buffer, 1, the callback 0x00544D40 and the object; otherwise 0x008386B0
// (cdecl, five words) gets session, the user name at 0x0091C39C, buffer,
// the callback and the object. A non-zero answer goes to 0x00513B50
// (cdecl: +0x10, answer); zero sets the byte at +0x136C.
using Send54d480SingletonFn = void*();
using Send54d480CollectFn = unsigned(void* session, unsigned kind,
                                     const char* body, unsigned flag,
                                     unsigned callback, void* context);
using Send54d480ReportFn = void(void* target, unsigned code);

void NFS_THISCALL Send_54d480(void* self, const char* text) {
    char buffer[0xcc];
    ::nfs::net::Utf8ByteMapping::EncodeMappedBytes(
        reinterpret_cast<unsigned char*>(buffer), 0xc8,
        reinterpret_cast<const unsigned char*>(text),
        reinterpret_cast<const ::nfs::net::Utf8CodeUnit*>(
            static_cast<unsigned char*>(self) + 0x116c));
    unsigned answer;
    if (NFS_OBJ(bss_0091C368) != 0) {
        void* const session =
            At<void*>(::nfs::Named<Send54d480SingletonFn>(&::nfs::frontend::SingletonAt9b4c08)(), 0xf8);
        answer = ::nfs::CodeAt<Send54d480CollectFn>(0x008397a0u)(
            session, 0x63686174u, buffer, 1u, CodeAddress(0x00544d40u), self);
    } else {
        void* const session =
            At<void*>(::nfs::Named<Send54d480SingletonFn>(&::nfs::frontend::SingletonAt9b4c08)(), 0xf8);
        answer = static_cast<unsigned>(::nfs::net::ChatMessageSession::Send(
            static_cast<::nfs::net::ChatMessageSession*>(session),
            &reinterpret_cast<::nfs::copy::Bss_0091C39C*>(NFS_AT(bss_0091C39C))->name_prefix[0],
            buffer, CodeAddress<void*>(0x00544d40u), self));
    }
    if (answer != 0) {
        ::nfs::CodeAt<Send54d480ReportFn>(0x00513b50u)(At<void*>(self, 0x10), answer);
    } else {
        static_cast<LobbyChatDialog*>(self)->field_136c = 1;
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0054d480, nfs::frontend::Send_54d480);
NFS_DIAGNOSTIC_CODE(0x0054d480, nfs::frontend::Send_54d480);
