#include "game/net/containers/filtered_list.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net



// An owner of one of the filtered lists of net/filteredlist.cpp: the list
// at +0x0C, a change handler at +0x14 and its context at +0x18.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0083E440, FilteredList::MarkHeavy (net/writebits.cpp): cdecl, two words.

// 0x0083E480, FilteredList::Refresh: cdecl, one word.

// The handler at +0x14: cdecl, three words (the event, 0, the context).
using Handler7909f0Fn = void(int event, int zero, void* context);

// 0x007909F0, 52 bytes. No caller in the image. With a list at +0x0C, its
// counter is raised (0x0083E440 with 1) and the visible part rebuilt
// (0x0083E480), both answers dropped; then the handler at +0x14, when set,
// is told event 2 with 0 and the context at +0x18. Thiscall, no stack
// words, bare `ret`.
void NFS_THISCALL Refresh_7909f0(void* self) {
    if (At<void*>(self, 0xc) == nullptr) {
        return;
    }
    ::nfs::net::FilteredList::MarkHeavy(At<void*>(self, 0xc), 1);
    ::nfs::net::FilteredList::Refresh(static_cast<::nfs::net::FilteredList*>(At<void*>(self, 0xc)));
    Handler7909f0Fn* const handler = At<Handler7909f0Fn*>(self, 0x14);
    if (handler != nullptr) {
        handler(2, 0, At<void*>(self, 0x18));
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007909f0, nfs::net::Refresh_7909f0);
NFS_DIAGNOSTIC_CODE(0x007909f0, nfs::net::Refresh_7909f0);
