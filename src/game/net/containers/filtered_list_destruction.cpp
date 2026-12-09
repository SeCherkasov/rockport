#include "game/net/containers/filtered_list.h"
#include "game/memory/allocation/heap.h"
#include "core/hook.h"

namespace nfs::net {
namespace {

// 83E1C2 forwards physical EAX from the source-void cdecl1 free boundary.
__attribute__((naked)) unsigned ReleaseStorageWord(void*) {
    asm volatile("jmp %P0" :: "i" (&::nfs::memory::HeapFree) : "memory");
}

} // namespace

unsigned FilteredList::Destroy(FilteredList* list) {
    while (list->chunkHead != nullptr) {
        Chunk* const chunk = list->chunkHead;
        list->chunkHead = chunk->previous;
        ::nfs::memory::HeapFree(chunk);
    }
    ::nfs::memory::HeapFree(list->index);
    return ReleaseStorageWord(list);
}

} // namespace nfs::net

NFS_BIND_CODE(0x0083e190, nfs::net::FilteredList::Destroy);
NFS_DIAGNOSTIC_CODE(0x0083e190, nfs::net::FilteredList::Destroy);
// The original 836820 is a bare JMP to 83E190 with the same cdecl1 packet.
NFS_BIND_CODE(0x00836820, nfs::net::FilteredList::Destroy);
NFS_DIAGNOSTIC_CODE(0x00836820, nfs::net::FilteredList::Destroy);
