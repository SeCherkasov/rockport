#include "game/sim/model_object.h"
#include "game/memory/pools/fast_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::sim {
namespace {
struct __attribute__((may_alias)) ResourceOwnerTable {
    void* unknown00[24];
    using Clear = void NFS_THISCALL(void*);
    Clear* volatile clearOwner;
};
static_assert(offsetof(ResourceOwnerTable, clearOwner) == 0x60);

struct ResourceNotification {
    ModelObject* model;
    // The clone provider receives the native four-word vector representation.
    // The prefix word stays unknown, outside the three storage pointers.
    unsigned copy[4];
    void** first;
    void** last;
    volatile bool active;
};
unsigned Address(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
unsigned Capacity(unsigned end, const void* first) {
    return (end - Address(first)) & ~3u;
}

__attribute__((noipa, force_align_arg_pointer)) void ReleaseSnapshot(void* payload) {
    auto& notification = *static_cast<ResourceNotification*>(payload);
    if (!notification.active) return;
    notification.active = false;
    auto* const copy = static_cast<volatile unsigned*>(notification.copy);
    void* const first = reinterpret_cast<void*>(copy[1]);
    if (first != nullptr)
        memory::FastMem::Global().Free(first, Capacity(copy[3], first), nullptr);
    copy[1] = 0u;
    copy[2] = 0u;
    copy[3] = 0u;
}

__attribute__((noipa, force_align_arg_pointer)) void NotifyAndRelease(void* payload) {
    auto& notification = *static_cast<ResourceNotification*>(payload);
    void** const first = notification.first;
    void** const last = notification.last;
    for (void** entry = first; entry != last;
         entry = reinterpret_cast<void**>(Address(entry) + 4u)) {
        void* const resource = *static_cast<void* volatile*>(entry);
        auto* const table = *reinterpret_cast<ResourceOwnerTable* volatile*>(resource);
        table->clearOwner(resource);
    }
    // Callbacks may have changed the original vector. Release its current
    // allocation only after walking the captured copy bounds.
    auto& resources = static_cast<volatile ModelObject*>(notification.model)->resources;
    void* const storage = resources.first;
    if (storage != nullptr)
        memory::FastMem::Global().Free(
            storage, Capacity(Address(resources.end), storage), nullptr);
    resources.first = nullptr;
    resources.last = nullptr;
    resources.end = nullptr;
    // Native state becomes -1 before this explicit free. An exception here
    // must not run the snapshot destructor a second time.
    notification.active = false;
    if (first != nullptr) {
        const unsigned end = static_cast<volatile unsigned*>(notification.copy)[3];
        memory::FastMem::Global().Free(first, Capacity(end, first), nullptr);
    }
}
}  // namespace

void ModelObject::ClearResourceOwners() {
    ResourceNotification notification;
    notification.model = this;
    using Clone = void NFS_THISCALL(void*, const void*);
    CodeAt<Clone>(0x006fba20u)(notification.copy, &unknown70);
    auto* const copy = static_cast<volatile unsigned*>(notification.copy);
    notification.first = reinterpret_cast<void**>(copy[1]);
    notification.last = reinterpret_cast<void**>(copy[2]);
    notification.active = true;
    platform::RunWithRuntimeCleanup(NotifyAndRelease, ReleaseSnapshot, &notification);
}

__attribute__((noipa, force_align_arg_pointer)) void NFS_THISCALL ClearModelResourceOwners(
    void* modelInterface) {
    auto* const model = reinterpret_cast<ModelObject*>(
        reinterpret_cast<unsigned>(modelInterface) - 0x34u);
    model->ClearResourceOwners();
}
}  // namespace nfs::sim
NFS_BIND_CODE(0x006fc820, nfs::sim::ClearModelResourceOwners);
NFS_DIAGNOSTIC_CODE(0x006fc820, nfs::sim::ClearModelResourceOwners);
