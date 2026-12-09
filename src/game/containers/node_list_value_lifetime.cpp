#include "game/containers/linked_list.h"

#include "core/hook.h"
#include "game/memory/legacy/memory.h"

namespace nfs::containers {

void NodeList::ClearValueNodes() {
    auto* const fields = static_cast<volatile NodeList*>(this);
    RingLinks* const initialHead = fields->head;
    auto* node = static_cast<RingLinks*>(
        static_cast<volatile RingLinks*>(initialHead)->next);
    static_cast<volatile RingLinks*>(initialHead)->next = initialHead;
    RingLinks* const currentHead = fields->head;
    static_cast<volatile RingLinks*>(currentHead)->previous = currentHead;
    // The first comparison precedes size clearing, even for aliased storage.
    const bool nonempty = node != fields->head;
    fields->size = 0;
    if (nonempty) {
        do {
            auto* const ahead = static_cast<RingLinks*>(
                static_cast<volatile RingLinks*>(node)->next);
            memory::FastMemFree(memory::kFastMem, node,
                                sizeof(RingValueNode), nullptr);
            const bool more = ahead != fields->head;
            node = ahead;
            if (!more) break;
        } while (true);
    }
}

void NodeList::DestroyValueStorage() {
    ClearValueNodes();
    auto* const fields = static_cast<volatile NodeList*>(this);
    RingLinks* const sentinel = fields->head;
    if (sentinel != nullptr) {
        memory::FastMemFree(memory::kFastMem, sentinel,
                            sizeof(RingValueNode), nullptr);
    }
    fields->head = nullptr;
}

namespace {
__attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL ClearValueNodeStorage(NodeList* list) {
    list->ClearValueNodes();
}

__attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL DestroyValueNodeStorage(NodeList* list) {
    list->DestroyValueStorage();
}
}  // namespace
}  // namespace nfs::containers

NFS_BIND_CODE(0x00635400, nfs::containers::ClearValueNodeStorage);
NFS_DIAGNOSTIC_CODE(0x00635400, nfs::containers::ClearValueNodeStorage);
NFS_BIND_CODE(0x00644d90, nfs::containers::DestroyValueNodeStorage);
NFS_DIAGNOSTIC_CODE(0x00644d90, nfs::containers::DestroyValueNodeStorage);
