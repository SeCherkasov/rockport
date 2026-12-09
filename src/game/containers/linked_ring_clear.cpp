#include "game/containers/linked_list.h"

#include "core/field.h"
#include "game/memory/runtime_memory.h"

namespace nfs::containers {

RingLinks* RingLinks::ClearRuntimeNodes() {
    auto* const fields = static_cast<volatile RingLinks*>(this);
    auto* node = static_cast<RingLinks*>(fields->next);
    while (node != this) {
        const auto* const links = static_cast<const volatile RingLinks*>(node);
        void* const ahead = links->next;
        void* const back = links->previous;
        StoreWord(back, offsetof(RingLinks, next), ahead);
        StoreWord(ahead, offsetof(RingLinks, previous), back);
        memory::runtime::Release(node);
        node = static_cast<RingLinks*>(fields->next);
    }
    return node;
}

}  // namespace nfs::containers
