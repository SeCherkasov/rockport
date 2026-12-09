#include "game/camera/controllers/camera_registry.h"
#include "game/camera/original_data/interface_tables.h"
#include "game/camera/controllers/camera_registry_storage.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/array/destroy.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

// These existing providers retain ownership of their own native boundaries.
namespace nfs::stl { void NFS_THISCALL ListClear_46f880(void*); }

namespace nfs::camera {
namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

struct RegistryEntry;
struct RegistryEntryTable {
    void (NFS_THISCALL *dispose)(RegistryEntry*, unsigned);
};
struct __attribute__((may_alias)) RegistryEntry {
    const RegistryEntryTable* volatile callbacks;
};
void ReleaseListStorage() {
    auto& slot = static_cast<CameraMembershipList* volatile&>(CameraMembershipListSlot());
    auto* const storage = slot;
    if (storage != nullptr) {
        stl::ListClear_46f880(storage);
        void* const sentinel = storage->sentinel;
        if (sentinel != nullptr)
            memory::FastMemFree(memory::kFastMem, sentinel, 12, nullptr);
        storage->sentinel = nullptr;
        memory::FastMemFree(memory::kFastMem, storage, 12, nullptr);
    }
    slot = nullptr;
}
void ReleaseSnapshot(void* payload) {
    // Both the normal call480940 and unwind alias4840E0 use this provider.
    array::Destroy<array::Vtables_480940>(payload);
}
// The retained MSVC unwind map names86AD20 with the original frame ABI.
// Its incoming EBP belongs to the native caller; this is not a C++ callback.
__attribute__((naked, used)) void NativeSnapshotUnwind() {
    __asm__ volatile(
        NFS_ASM_ENTRY(8826144)
        "leal -0x24(%%ebp), %%ecx\n\t"
        "jmp %c[destroy]\n\t"
        :
        : [destroy] "i" (&array::Destroy<array::Vtables_480940>));
}
void DisposeSnapshotEntries(void* payload) {
    auto& snapshot = *static_cast<CameraWordVector*>(payload);
    unsigned base = snapshot.data;
    unsigned cursor = base;
    const unsigned count = snapshot.count;
    if (cursor == base + count * 4u) return;
    for (;;) {
        auto* const entry = Global<RegistryEntry*>(cursor);
        if (entry != nullptr) {
            const RegistryEntryTable* const callbacks = entry->callbacks;
            callbacks->dispose(entry, 1);
            // A callback can change the snapshot; a null entry retains base.
            base = snapshot.data;
        }
        const unsigned freshCount = snapshot.count;
        cursor += 4;
        if (cursor == base + freshCount * 4u) return;
    }
}
} // namespace

void CameraRegistry::Shutdown() {
    ReleaseListStorage();
    // The allocator's two inline entries follow the four-word vector.
    CameraDirectorRegistryStorage storage;
    CameraWordVector& snapshot = storage.words;
    snapshot.InitializeCopy(CameraDirectorRegistry().words);
    snapshot.table = ::nfs::camera::interface_tables::kRegistryWordVector.Address();
    // Native arm0 starts after construction and ends before normal teardown.
    platform::RunWithRuntimeCleanup(DisposeSnapshotEntries, ReleaseSnapshot, &snapshot);
}
void ShutDownRegistry_486060() { CameraRegistry::Shutdown(); }
} // namespace nfs::camera

NFS_BIND_CODE(0x00486060, nfs::camera::ShutDownRegistry_486060);
NFS_DIAGNOSTIC_CODE(0x00486060, nfs::camera::ShutDownRegistry_486060);
