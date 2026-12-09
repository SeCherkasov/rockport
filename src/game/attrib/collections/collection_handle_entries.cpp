#include "game/attrib/instances/attrib.h"
#include "game/memory/legacy/memory.h"
#include "core/hook.h"

namespace nfs::attrib {

CollectionHandle* NFS_THISCALL HandleInit(CollectionHandle* self, Collection* collection,
                                          unsigned unknown_0c, void* unknown_00) {
    return self->Initialize(collection, unknown_0c, unknown_00);
}

unsigned NFS_THISCALL HandleReleaseWithReply(CollectionHandle* self) {
    return self->ReleaseWithReply();
}

// Keep the void function type used by ordinary release clients and physical
// relays. Native relays also carry the full reply in EAX.
void NFS_THISCALL __attribute__((naked, noipa)) HandleRelease(CollectionHandle*) {
    asm volatile("jmp %c0" :: "i"(&HandleReleaseWithReply) : "memory");
}

namespace {

CollectionHandle* __attribute__((used, noinline)) ReleaseHandleStorage(
    CollectionHandle* self, const volatile unsigned char* flags) {
    HandleRelease(self);
    // Release may call back into the owner of the incoming argument cell.
    if ((*flags & 1u) != 0) {
        memory::AttributeAllocation::AdjustAccountedBytes(sizeof(CollectionHandle), 0u);
        // Accounting precedes this guard, even for an empty address.
        if (self != nullptr) {
            memory::Free(self, sizeof(CollectionHandle), nullptr);
        }
    }
    return self;
}

}  // namespace

// Keep the caller's flags cell live until the reference has been released.
CollectionHandle* NFS_THISCALL __attribute__((naked)) HandleDelete(
    CollectionHandle*, unsigned) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        "pushl %%ecx\n\t"
        "call %c0\n\t"
        "addl $8, %%esp\n\t"
        "ret $4\n\t"
        :: "i"(&ReleaseHandleStorage) : "memory");
}

CollectionHandle* NFS_THISCALL HandleCopy(CollectionHandle* self,
                                          const CollectionHandle* other) {
    return self->CopyFrom(*other);
}

CollectionHandle* NFS_THISCALL HandleAssign(CollectionHandle* self,
                                            const CollectionHandle* other) {
    return self->AssignFrom(*other);
}

void NFS_THISCALL HandleStepToParent(CollectionHandle* self) {
    self->StepToParent();
}

void NFS_THISCALL HandleSetCollection(CollectionHandle* self, Collection* collection) {
    self->SetCollection(collection);
}

unsigned NFS_THISCALL HandleGetCollectionKey(CollectionHandle* self) {
    return self->Key();
}

unsigned NFS_THISCALL HandleGetParentCollectionKey(CollectionHandle* self) {
    return self->ParentKey();
}

bool NFS_THISCALL HandleAddAttribute(CollectionHandle* self, unsigned key, unsigned count) {
    return self->AddAttribute(key, count);
}


unsigned NFS_THISCALL ReleaseHandleAt9c(void* storage) {
    return HandleReleaseWithReply(reinterpret_cast<CollectionHandle*>(static_cast<char*>(storage) + 0x9c));
}

unsigned NFS_THISCALL ReleaseHandleAt4(void* storage) {
    return HandleReleaseWithReply(reinterpret_cast<CollectionHandle*>(static_cast<char*>(storage) + 4));
}

unsigned NFS_THISCALL ReleaseWorldNodeHandle(void* node) {
    return HandleReleaseWithReply(reinterpret_cast<CollectionHandle*>(static_cast<char*>(node) + 0x10));
}

// The stack argument becomes this; the cdecl caller still owns that word.
__attribute__((naked, noipa)) unsigned ReleaseWorldNodeHandleCallback(void*) {
    asm volatile("movl 4(%%esp), %%ecx\n\tjmp %P0"
                 : : "i"(&ReleaseWorldNodeHandle) : "memory");
}
}  // namespace nfs::attrib

NFS_BIND_CODE(0x00452380, nfs::attrib::HandleInit);
NFS_DIAGNOSTIC_CODE(0x00452380, nfs::attrib::HandleInit);
NFS_BIND_CODE(0x004523c0, nfs::attrib::HandleCopy);
NFS_DIAGNOSTIC_CODE(0x004523c0, nfs::attrib::HandleCopy);
NFS_BIND_CODE(0x0045be30, nfs::attrib::HandleAssign);
NFS_DIAGNOSTIC_CODE(0x0045be30, nfs::attrib::HandleAssign);
NFS_BIND_CODE(0x0045a430, nfs::attrib::HandleReleaseWithReply);
NFS_DIAGNOSTIC_CODE(0x0045a430, nfs::attrib::HandleReleaseWithReply);
NFS_BIND_CODE(0x005d94d0, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x005d94d0, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x00402c20, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x00402c20, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x00402e80, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x00402e80, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x00403430, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x00403430, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x00403550, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x00403550, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x004abd60, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x004abd60, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x004068b0, nfs::attrib::HandleDelete);
NFS_DIAGNOSTIC_CODE(0x004068b0, nfs::attrib::HandleDelete);
NFS_BIND_CODE(0x004081a0, nfs::attrib::HandleDelete);
NFS_DIAGNOSTIC_CODE(0x004081a0, nfs::attrib::HandleDelete);
NFS_BIND_CODE(0x00408d80, nfs::attrib::HandleDelete);
NFS_DIAGNOSTIC_CODE(0x00408d80, nfs::attrib::HandleDelete);
NFS_BIND_CODE(0x00408dc0, nfs::attrib::HandleDelete);
NFS_DIAGNOSTIC_CODE(0x00408dc0, nfs::attrib::HandleDelete);
NFS_BIND_CODE(0x004aea30, nfs::attrib::HandleDelete);
NFS_DIAGNOSTIC_CODE(0x004aea30, nfs::attrib::HandleDelete);
NFS_BIND_CODE(0x005dcbf0, nfs::attrib::HandleDelete);
NFS_DIAGNOSTIC_CODE(0x005dcbf0, nfs::attrib::HandleDelete);
NFS_BIND_CODE(0x00459040, nfs::attrib::HandleAddAttribute);
NFS_DIAGNOSTIC_CODE(0x00459040, nfs::attrib::HandleAddAttribute);
NFS_BIND_CODE(0x0045a5d0, nfs::attrib::HandleStepToParent);
NFS_DIAGNOSTIC_CODE(0x0045a5d0, nfs::attrib::HandleStepToParent);
NFS_BIND_CODE(0x0045a760, nfs::attrib::HandleSetCollection);
NFS_DIAGNOSTIC_CODE(0x0045a760, nfs::attrib::HandleSetCollection);
NFS_BIND_CODE(0x00452430, nfs::attrib::HandleGetCollectionKey);
NFS_DIAGNOSTIC_CODE(0x00452430, nfs::attrib::HandleGetCollectionKey);
NFS_BIND_CODE(0x004546a0, nfs::attrib::HandleGetParentCollectionKey);
NFS_DIAGNOSTIC_CODE(0x004546a0, nfs::attrib::HandleGetParentCollectionKey);

// The legacy release relays carry the same void/thiscall-zero contract.
NFS_BIND_CODE(0x004690b0, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x004690b0, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x006fe6f0, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x006fe6f0, nfs::attrib::HandleRelease);

// Address-compatible aliases whose complete native body is a JMP to this owner.
NFS_BIND_CODE(0x00403a80, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x00403a80, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x00403c90, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x00403c90, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x00407500, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x00407500, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x00407580, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x00407580, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x00407610, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x00407610, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x004076a0, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x004076a0, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x00407d20, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x00407d20, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x00407dc0, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x00407dc0, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x00467ca0, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x00467ca0, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x00467cb0, nfs::attrib::HandleSetCollection);
NFS_DIAGNOSTIC_CODE(0x00467cb0, nfs::attrib::HandleSetCollection);
NFS_BIND_CODE(0x00467d40, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x00467d40, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x00467d50, nfs::attrib::HandleSetCollection);
NFS_DIAGNOSTIC_CODE(0x00467d50, nfs::attrib::HandleSetCollection);
NFS_BIND_CODE(0x00467e50, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x00467e50, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x00467e60, nfs::attrib::HandleSetCollection);
NFS_DIAGNOSTIC_CODE(0x00467e60, nfs::attrib::HandleSetCollection);
NFS_BIND_CODE(0x004aabf0, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x004aabf0, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x004aae40, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x004aae40, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x004aafb0, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x004aafb0, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x004ab330, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x004ab330, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x004ab3e0, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x004ab3e0, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x004ab3f0, nfs::attrib::HandleSetCollection);
NFS_DIAGNOSTIC_CODE(0x004ab3f0, nfs::attrib::HandleSetCollection);
NFS_BIND_CODE(0x004ab640, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x004ab640, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x004b0bb0, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x004b0bb0, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x004d57a0, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x004d57a0, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x004d5860, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x004d5860, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x004d5870, nfs::attrib::HandleSetCollection);
NFS_DIAGNOSTIC_CODE(0x004d5870, nfs::attrib::HandleSetCollection);
NFS_BIND_CODE(0x004d5980, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x004d5980, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x004dd220, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x004dd220, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x004fc6d0, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x004fc6d0, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x004fd6a0, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x004fd6a0, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x004fd7c0, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x004fd7c0, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x004ff130, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x004ff130, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x005112d0, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x005112d0, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x0056d2e0, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x0056d2e0, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x0056e9f0, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x0056e9f0, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x0056ea10, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x0056ea10, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x0056eb90, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x0056eb90, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x005da800, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x005da800, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x005dc910, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x005dc910, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x005dce70, nfs::attrib::HandleGetCollectionKey);
NFS_DIAGNOSTIC_CODE(0x005dce70, nfs::attrib::HandleGetCollectionKey);
NFS_BIND_CODE(0x006269c0, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x006269c0, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x00669be0, nfs::attrib::HandleSetCollection);
NFS_DIAGNOSTIC_CODE(0x00669be0, nfs::attrib::HandleSetCollection);
NFS_BIND_CODE(0x00669d30, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x00669d30, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x0066b840, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x0066b840, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x0066b8e0, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x0066b8e0, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x0066b8f0, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x0066b8f0, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x0066b9e0, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x0066b9e0, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x0066bad0, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x0066bad0, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x00670a20, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x00670a20, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x0068a730, nfs::attrib::HandleSetCollection);
NFS_DIAGNOSTIC_CODE(0x0068a730, nfs::attrib::HandleSetCollection);
NFS_BIND_CODE(0x0068ac30, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x0068ac30, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x0068ac40, nfs::attrib::HandleSetCollection);
NFS_DIAGNOSTIC_CODE(0x0068ac40, nfs::attrib::HandleSetCollection);
NFS_BIND_CODE(0x0068acb0, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x0068acb0, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x0068acc0, nfs::attrib::HandleSetCollection);
NFS_DIAGNOSTIC_CODE(0x0068acc0, nfs::attrib::HandleSetCollection);
NFS_BIND_CODE(0x0068ade0, nfs::attrib::HandleSetCollection);
NFS_DIAGNOSTIC_CODE(0x0068ade0, nfs::attrib::HandleSetCollection);
NFS_BIND_CODE(0x0068ae80, nfs::attrib::HandleSetCollection);
NFS_DIAGNOSTIC_CODE(0x0068ae80, nfs::attrib::HandleSetCollection);
NFS_BIND_CODE(0x0068afb0, nfs::attrib::HandleSetCollection);
NFS_DIAGNOSTIC_CODE(0x0068afb0, nfs::attrib::HandleSetCollection);
NFS_BIND_CODE(0x0068b000, nfs::attrib::HandleSetCollection);
NFS_DIAGNOSTIC_CODE(0x0068b000, nfs::attrib::HandleSetCollection);
NFS_BIND_CODE(0x0068b060, nfs::attrib::HandleSetCollection);
NFS_DIAGNOSTIC_CODE(0x0068b060, nfs::attrib::HandleSetCollection);
NFS_BIND_CODE(0x0068b160, nfs::attrib::HandleSetCollection);
NFS_DIAGNOSTIC_CODE(0x0068b160, nfs::attrib::HandleSetCollection);
NFS_BIND_CODE(0x0068b1a0, nfs::attrib::HandleSetCollection);
NFS_DIAGNOSTIC_CODE(0x0068b1a0, nfs::attrib::HandleSetCollection);
NFS_BIND_CODE(0x0068c180, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x0068c180, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x0068ca50, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x0068ca50, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x0068d2b0, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x0068d2b0, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x0068e4e0, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x0068e4e0, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x0068e4f0, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x0068e4f0, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x0068e500, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x0068e500, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x00691c80, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x00691c80, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x00691c90, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x00691c90, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x00691ca0, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x00691ca0, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x00693390, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x00693390, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x006933a0, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x006933a0, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x0069bf80, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x0069bf80, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x0069d090, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x0069d090, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x0069e230, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x0069e230, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x0069e240, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x0069e240, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x0069e250, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x0069e250, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x006a0150, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x006a0150, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x006a0160, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x006a0160, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x006a0170, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x006a0170, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x006a1db0, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x006a1db0, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x006a1dc0, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x006a1dc0, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x006be3c0, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x006be3c0, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x006c29c0, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x006c29c0, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x006e8460, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x006e8460, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x006fe700, nfs::attrib::HandleSetCollection);
NFS_DIAGNOSTIC_CODE(0x006fe700, nfs::attrib::HandleSetCollection);
NFS_BIND_CODE(0x006fe9f0, nfs::attrib::HandleSetCollection);
NFS_DIAGNOSTIC_CODE(0x006fe9f0, nfs::attrib::HandleSetCollection);
NFS_BIND_CODE(0x0073d950, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x0073d950, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x00762f00, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x00762f00, nfs::attrib::HandleRelease);
NFS_BIND_CODE(0x00768cf0, nfs::attrib::HandleRelease);
NFS_DIAGNOSTIC_CODE(0x00768cf0, nfs::attrib::HandleRelease);

NFS_BIND_CODE(0x0068dfd0, nfs::attrib::ReleaseHandleAt9c);
NFS_DIAGNOSTIC_CODE(0x0068dfd0, nfs::attrib::ReleaseHandleAt9c);
NFS_BIND_CODE(0x006be420, nfs::attrib::ReleaseHandleAt4);
NFS_DIAGNOSTIC_CODE(0x006be420, nfs::attrib::ReleaseHandleAt4);
NFS_BIND_CODE(0x006ceb00, nfs::attrib::ReleaseWorldNodeHandle);
NFS_DIAGNOSTIC_CODE(0x006ceb00, nfs::attrib::ReleaseWorldNodeHandle);
NFS_BIND_CODE(0x006dd930, nfs::attrib::ReleaseWorldNodeHandleCallback);
NFS_DIAGNOSTIC_CODE(0x006dd930, nfs::attrib::ReleaseWorldNodeHandleCallback);
