#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

// The reset of the context the 'use play' handler (0x0079B520,
// net/useplaymessage.cpp) receives: its 0xD4-byte state from +0x1C is
// wiped and the owner's callback at +0x14 is told.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// The callback at +0x14: cdecl, three words (0, 0 and the word at +0x18).
using Notify790a30Fn = int(unsigned first, unsigned second, void* context);

// 0x00790A30, 47 bytes. The 0x35 words from +0x1C are cleared (`rep
// stos`) and +0x1C then becomes -1; the callback at +0x14, when there is
// one, is called with 0, 0 and the word at +0x18. Its answer is left in
// eax (0 without a callback), and the one caller discards it. Thiscall, no
// stack words, bare `ret`.
void NFS_THISCALL ResetContext_790a30(void* self) {
    ::nfs::FillWords(&At<unsigned char>(self, 0x1c), 0u, 0x35u);
    At<int>(self, 0x1c) = -1;
    Notify790a30Fn* const notify = At<Notify790a30Fn*>(self, 0x14);
    if (notify != nullptr) {
        notify(0u, 0u, At<void*>(self, 0x18));
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00790a30, nfs::net::ResetContext_790a30);
NFS_DIAGNOSTIC_CODE(0x00790a30, nfs::net::ResetContext_790a30);
