#include "game/net/sessions/pending_request.h"
#include "game/memory/runtime_memory.h"
#include "game/net/rooms/lobbycore.h"
#include <cstdarg>
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// DropBlock, EA library unit 00.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace
using Free79d140Fn = void* (void* block);

// The hook at +0x18 of the block, cdecl with two words.
using Hook790050Fn = void(void* value, void* context);

// 0x00790050, 74 bytes. With a block at +0x40: when the byte word is 1 its
// hook (+0x18, when set) runs with the first word and +0x1C; then the
// block is closed (0x0078FBC0), freed and +0x40 cleared. Thiscall,
// `ret 0x8`.
void NFS_THISCALL DropBlock_790050(void* self, void* value,
                                   unsigned char notify) {
    void* const block = At<void*>(self, 0x40);
    if (block == nullptr) {
        return;
    }
    if (notify == 1) {
        Hook790050Fn* const hook = At<Hook790050Fn*>(block, 0x18);
        if (hook != nullptr) {
            hook(value, At<void*>(block, 0x1C));
        }
    }
    void* const again = At<void*>(self, 0x40);
    if (again != nullptr) {
        ::nfs::net::PendingRequest::ReleasePayload(again);
        ::nfs::memory::runtime::Release(again);
    }
    At<void*>(self, 0x40) = nullptr;
}

}  // namespace nfs::net

namespace nfs::net {
// 0x00652B00 -- relay to the CRT free, cdecl, one word.
using Free7aeb10Fn = void* (void* block);

// 0x00794F80 -- singleton getter, cdecl, no words; 0x0078FBC0 -- thiscall
// `ret`; the hook at +0x18 of the 'aesg' block is cdecl with two words.
using Hook796160Fn = void(void* value, void* context);

// 0x00796160, 79 bytes. When the singleton's block at +0x40 carries the tag
// 0x67736561 at +0x8, calls its hook (+0x18, when set) with the second
// stack word and +0x1C, then closes (0x0078FBC0) and frees (0x00652B00)
// the block and zeroes +0x40. The first word is not read. Cdecl, `ret`.
void DropBlock_796160(void* /*unused*/, void* value) {
    void* const owner = ::nfs::net::LobbyCore::Global();
    void* const block = At<void*>(owner, 0x40);
    if (block == nullptr || At<unsigned>(block, 0x8) != 0x67736561u) {
        return;
    }
    Hook796160Fn* const hook = At<Hook796160Fn*>(block, 0x18);
    if (hook != nullptr) {
        hook(value, At<void*>(block, 0x1C));
    }
    void* const again = At<void*>(owner, 0x40);
    if (again != nullptr) {
        ::nfs::net::PendingRequest::ReleasePayload(again);
        ::nfs::memory::runtime::Release(again);
    }
    At<void*>(owner, 0x40) = nullptr;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00790050, nfs::net::DropBlock_790050);
NFS_DIAGNOSTIC_CODE(0x00790050, nfs::net::DropBlock_790050);
NFS_BIND_CODE(0x00796160, nfs::net::DropBlock_796160);
NFS_DIAGNOSTIC_CODE(0x00796160, nfs::net::DropBlock_796160);
