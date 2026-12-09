#include "game/attrib/instances/attrib.h"
#include "game/attrib/database/deferred_destruction.h"
#include "core/hook.h"
#include "core/original.h"

extern "C" unsigned nfs_attrib_increase_size(nfs::attrib::List*, unsigned)
    __asm__("nfs_attrib_increase_size");
extern "C" __attribute__((noipa)) unsigned nfs_attrib_increase_size(
    nfs::attrib::List* queue, unsigned count) {
    return nfs::attrib::DeferredAttributeDestruction::IncreaseSize(*queue, count);
}

namespace nfs::attrib {

ListNode* NFS_THISCALL ListBuynode(List*, ListNode* next, ListNode* previous,
                                 void* const* value) {
    return DeferredAttributeDestruction::CreateNode(next, previous, value);
}

// Keep the old void symbol while returning the full normal size in EAX.
__attribute__((naked, noipa)) void NFS_THISCALL ListIncsize(List*, unsigned) {
    __asm__ volatile(
        "pushl %ebp\n\t"
        "movl %esp,%ebp\n\t"
        "andl $-16,%esp\n\t"
        "subl $8,%esp\n\t"
        "pushl 8(%ebp)\n\t"
        "pushl %ecx\n\t"
        "call nfs_attrib_increase_size\n\t"
        "movl %ebp,%esp\n\t"
        "popl %ebp\n\t"
        "ret $4");
}

void QueueForDestroy(void* object, List* queue) {
    DeferredAttributeDestruction::Enqueue(object, *queue);
}
void DrainCollectionQueue(List* queue) {
    DeferredAttributeDestruction::DrainCollections(*queue);
}
void DrainClassQueue(List* queue) {
    DeferredAttributeDestruction::DrainClasses(*queue);
}
void NFS_THISCALL CollectionDestruct(Collection* self) { self->Destroy(); }
void* NFS_THISCALL CollectionDeleteDestruct(Collection* self, unsigned flags) {
    return detail::DeleteCollectionWithFlags(self, flags);
}
void NFS_THISCALL CollectionDelete(Collection* self) { Collection::Delete(self); }
void NFS_THISCALL DatabaseQueueCollection(void* self, Collection* collection) {
    static_cast<Database*>(self)->QueueCollection(collection);
}
void NFS_THISCALL CollectionRelease(Collection* self) { self->ReleaseReference(); }
void NFS_THISCALL DatabaseFlush(void* self) { static_cast<Database*>(self)->Flush(); }

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00455520, nfs::attrib::ListBuynode);
NFS_DIAGNOSTIC_CODE(0x00455520, nfs::attrib::ListBuynode);
NFS_BIND_CODE(0x00459110, nfs::attrib::ListIncsize);
NFS_DIAGNOSTIC_CODE(0x00459110, nfs::attrib::ListIncsize);
NFS_BIND_CODE(0x00459f80, nfs::attrib::QueueForDestroy);
NFS_DIAGNOSTIC_CODE(0x00459f80, nfs::attrib::QueueForDestroy);
NFS_BIND_CODE(0x00459fd0, nfs::attrib::QueueForDestroy);
NFS_DIAGNOSTIC_CODE(0x00459fd0, nfs::attrib::QueueForDestroy);
NFS_BIND_CODE(0x00455550, nfs::attrib::ListBuynode);
NFS_DIAGNOSTIC_CODE(0x00455550, nfs::attrib::ListBuynode);
NFS_BIND_CODE(0x004591b0, nfs::attrib::ListIncsize);
NFS_DIAGNOSTIC_CODE(0x004591b0, nfs::attrib::ListIncsize);
NFS_BIND_CODE(0x0045c6e0, nfs::attrib::DrainClassQueue);
NFS_DIAGNOSTIC_CODE(0x0045c6e0, nfs::attrib::DrainClassQueue);
NFS_BIND_CODE(0x0045bf90, nfs::attrib::DrainCollectionQueue);
NFS_DIAGNOSTIC_CODE(0x0045bf90, nfs::attrib::DrainCollectionQueue);
NFS_BIND_CODE(0x0045a020, nfs::attrib::DatabaseQueueCollection);
NFS_DIAGNOSTIC_CODE(0x0045a020, nfs::attrib::DatabaseQueueCollection);
NFS_BIND_CODE(0x0045a090, nfs::attrib::CollectionRelease);
NFS_DIAGNOSTIC_CODE(0x0045a090, nfs::attrib::CollectionRelease);
NFS_BIND_CODE(0x0045a0c0, nfs::attrib::CollectionDestruct);
NFS_DIAGNOSTIC_CODE(0x0045a0c0, nfs::attrib::CollectionDestruct);
NFS_BIND_CODE(0x0045a2c0, nfs::attrib::CollectionDeleteDestruct);
NFS_DIAGNOSTIC_CODE(0x0045a2c0, nfs::attrib::CollectionDeleteDestruct);
NFS_BIND_CODE(0x0045ad10, nfs::attrib::CollectionDelete);
NFS_DIAGNOSTIC_CODE(0x0045ad10, nfs::attrib::CollectionDelete);
NFS_BIND_CODE(0x0045c030, nfs::attrib::DatabaseFlush);
NFS_DIAGNOSTIC_CODE(0x0045c030, nfs::attrib::DatabaseFlush);
