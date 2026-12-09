#include "game/sim/model_object.h"
#include "core/hook.h"
#include "game/memory/byte_memory.h"
#include <atomic>

namespace nfs::sim {

struct __attribute__((may_alias)) ModelPartLink {
    unsigned char unknown00[0x14];
    unsigned* volatile part;
};
// This prefix is relative to the incoming virtual receiver. The three
// table slots all use its existing part and link without rebasing it.
struct __attribute__((may_alias)) ModelPartLinkReceiver {
    unsigned char unknown00[0x94];
    unsigned part;
    unsigned char unknown98[0x48];
    ModelPartLink* volatile link;

    static ModelPartLink* NFS_THISCALL Publish(ModelPartLinkReceiver* receiver) {
        ModelPartLink* const link = receiver->link;
        if (link != nullptr) link->part = &receiver->part;
        return link;
    }
};
static_assert(offsetof(ModelPartLink, part) == 0x14);
static_assert(offsetof(ModelPartLinkReceiver, part) == 0x94);
static_assert(offsetof(ModelPartLinkReceiver, link) == 0xe0);

namespace {
struct __attribute__((may_alias)) ModelCommands {
    void* unknown00[3];
    using Action = void NFS_THISCALL(ModelObject*);
    Action* volatile dropSound;
    void* unknown10[2];
    Action* volatile releasePost;
};
struct __attribute__((may_alias)) ModelInterfaceCommands {
    void* unknown00[24];
    using Action = void NFS_THISCALL(car::IModel*);
    Action* volatile clearOwner;
    Action* volatile beforeRelease;
};
struct __attribute__((may_alias)) AttachmentCommands {
    void* unknown00[2];
    using Drop = void NFS_THISCALL(RegisteredInterface*, void*);
    Drop* volatile dropSound;
};
struct __attribute__((may_alias)) ReferenceIdentity {
    unsigned unknown00;
    unsigned volatile id;
};
static_assert(offsetof(ModelCommands, dropSound) == 0x0c);
static_assert(offsetof(ModelCommands, releasePost) == 0x18);
static_assert(offsetof(ModelInterfaceCommands, clearOwner) == 0x60);
static_assert(offsetof(ModelInterfaceCommands, beforeRelease) == 0x64);
static_assert(offsetof(AttachmentCommands, dropSound) == 8);

bool SameReference(void* held, void* requested) {
    if (held == nullptr || requested == nullptr) return held == requested;
    const unsigned heldId = static_cast<const volatile ReferenceIdentity*>(held)->id;
    // Retain the original fault/read order when GCC folds the comparison.
    std::atomic_signal_fence(std::memory_order_seq_cst);
    const unsigned requestedId = static_cast<const volatile ReferenceIdentity*>(requested)->id;
    return heldId == requestedId;
}
ModelCommands* Commands(ModelObject* model) {
    return reinterpret_cast<ModelCommands*>(model->object.table);
}
ModelInterfaceCommands* Commands(car::IModel* model) {
    return reinterpret_cast<ModelInterfaceCommands*>(model->table);
}
unsigned Address(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
void** Entry(unsigned address) { return reinterpret_cast<void**>(address); }
}  // namespace

void ModelObject::ForgetReference(void* object) {
    if (SameReference(heldSound, object)) {
        Commands(this)->dropSound(this);
        heldSound = nullptr;
    }
    if (SameReference(owner, object)) {
        Commands(&modelInterface)->clearOwner(&modelInterface);
        owner = nullptr;
    }
    auto& storage = static_cast<volatile ModelObject*>(this)->resources;
    void** entry = static_cast<void**>(storage.first);
    if (entry == storage.last) return;
    while (!SameReference(*static_cast<void* volatile*>(entry), object)) {
        entry = Entry(Address(entry) + 4u);
        if (entry == storage.last) return;
    }
    void** const next = Entry(Address(entry) + 4u);
    const unsigned span = (Address(storage.last) - Address(next)) & ~3u;
    memory::Copy(entry, next, span);
    storage.last = reinterpret_cast<void*>(Address(storage.last) - 4u);
}

bool ModelObject::ReleaseModel() {
    Commands(&modelInterface)->beforeRelease(&modelInterface);
    ObjectService* const service = post;
    if (service != nullptr) {
        object.serviceCount = object.serviceCount - 1u;
        if (service->closed != 1u) {
            ObjectServiceTable* const table = service->table;
            service->closed = 1u;
            table->close(service);
        }
        ModelCommands* const commands = Commands(this);
        post = nullptr;
        commands->releasePost(this);
        unknown68 = 0u;
        unknown64 = 0u;
    }
    void* const sound = heldSound;
    if (sound != nullptr) {
        auto* const commands = reinterpret_cast<AttachmentCommands*>(attachmentInterface.table);
        commands->dropSound(&attachmentInterface, sound);
        heldSound = nullptr;
    }
    return Retire();
}
}  // namespace nfs::sim

NFS_BIND_CODE(0x0066b280, nfs::sim::ModelPartLinkReceiver::Publish);
NFS_DIAGNOSTIC_CODE(0x0066b280, nfs::sim::ModelPartLinkReceiver::Publish);
NFS_BIND_CODE(0x0066b5e0, nfs::sim::ModelPartLinkReceiver::Publish);
NFS_DIAGNOSTIC_CODE(0x0066b5e0, nfs::sim::ModelPartLinkReceiver::Publish);
