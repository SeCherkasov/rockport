#include "game/memory/runtime_memory.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void Broadcast_79ff50(int , void* packet, int flag);
void SplitStreamIntoPackets_794180(int channel, void* source, void* list);
}  // namespace nfs::net



// SendAll, EA library unit 02.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007A09E0, 153 bytes. Splits the stream into packets on channel 7
// (0x00794180, cdecl) into a list whose eight-byte head lives on the frame,
// then drains it: each node's packet at +0xC is broadcast with flag 1
// (0x0079FF50, cdecl), the head's first node -- read again after the call
// -- is unlinked and the node taken before the call is freed when non-null
// (0x00652B00, cdecl). Cdecl, one word, bare `ret`; FuncInfo 0x008E6A10.
struct Head7a09e0 {
    void* next;
    void* prev;
};
static_assert(sizeof(Head7a09e0) == 0x8);
using Split7a09e0Fn = void(int channel, void* source, void* list);
using Send7a09e0Fn = void(int channel, void* packet, int flag);

void SendAll_7a09e0(void* source) {
    Head7a09e0 head;
    head.next = &head;
    head.prev = &head;
    ::nfs::Named<Split7a09e0Fn>(&::nfs::net::SplitStreamIntoPackets_794180)(7, source, &head);
    unsigned char* node = static_cast<unsigned char*>(head.next);
    while (node != reinterpret_cast<unsigned char*>(&head)) {
        ::nfs::Named<Send7a09e0Fn>(&::nfs::net::Broadcast_79ff50)(7, node + 0xc, 1);
        void* const first = head.next;
        void* const next = At<void*>(first, 0x0);
        void* const prev = At<void*>(first, 0x4);
        At<void*>(prev, 0x0) = next;
        At<void*>(next, 0x4) = prev;
        if (node != nullptr) {
            ::nfs::memory::runtime::Release(node);
        }
        node = static_cast<unsigned char*>(head.next);
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007a09e0, nfs::net::SendAll_7a09e0);
NFS_DIAGNOSTIC_CODE(0x007a09e0, nfs::net::SendAll_7a09e0);
