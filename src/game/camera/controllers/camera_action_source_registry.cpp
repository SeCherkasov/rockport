#include "game/sim/interface_index_storage.h"
#include "game/camera/controllers/camera_action_source_registry.h"
#include "game/camera/actions/cd_action_drive.h"
#include "game/camera/actions/cd_action_showcase.h"
#include "game/memory/legacy/memory.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>

namespace nfs::camera {
struct ActionSourceOwner;
struct ActionSourceOwnerCallbacks {
    unsigned char unknown00[0x70];
    unsigned NFS_THISCALL (*ready)(ActionSourceOwner*);
};
struct __attribute__((may_alias)) ActionSourceOwner {
    const ActionSourceOwnerCallbacks* volatile callbacks;
};
struct CameraActionSourceCallbacks {
    unsigned unknown00;
    ActionSourceOwner* NFS_THISCALL (*owner)(CameraActionSource*);
    unsigned char unknown08[0x0c];
    unsigned NFS_THISCALL (*ready)(CameraActionSource*);
    unsigned char unknown18[0x14];
    unsigned NFS_THISCALL (*key)(CameraActionSource*);
};
struct __attribute__((may_alias)) CameraActionSource {
    const CameraActionSourceCallbacks* volatile callbacks;
};
static_assert(offsetof(CameraActionSourceCallbacks, owner) == 4);
static_assert(offsetof(CameraActionSourceCallbacks, ready) == 0x14);
static_assert(offsetof(CameraActionSourceCallbacks, key) == 0x2c);
static_assert(offsetof(ActionSourceOwnerCallbacks, ready) == 0x70);

namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
unsigned FirstAddress() {
    return Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
}
unsigned SourceCount() {
    return Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset));
}
unsigned RequestKey(void* parameters) {
    return *reinterpret_cast<const volatile unsigned*>(
        static_cast<const unsigned char*>(parameters) + 8);
}
} // namespace

__attribute__((noipa)) CameraActionSource* CameraActionSourceRegistry::FindReady(void* parameters) {
    // Count precedes base in the initial snapshot; end arithmetic is DWORD.
    const unsigned count = SourceCount();
    unsigned cursor = FirstAddress();
    if (cursor == cursor + count * 4u) return nullptr;
    for (;;) {
        CameraActionSource* const source = Global<CameraActionSource*>(cursor);
        const CameraActionSourceCallbacks* const table = source->callbacks;
        unsigned wanted = RequestKey(parameters);
        // The callback may rewrite parameters. Compare the pre-call key.
        asm volatile("" : "+r"(wanted) : : "memory");
        if (table->key(source) == wanted) {
            if (source->callbacks->ready(source) == 0) return nullptr;
            ActionSourceOwner* const owner = source->callbacks->owner(source);
            if (owner == nullptr || owner->callbacks->ready(owner) == 0)
                return nullptr;
            return source;
        }
        // Callbacks may replace the registry or change its count. A rejected
        // match does not resume searching; only a different key advances.
        const unsigned base = FirstAddress();
        const unsigned freshCount = SourceCount();
        cursor += 4u;
        if (cursor == base + freshCount * 4u) return nullptr;
    }
}

__attribute__((noipa)) CDActionDrive* CDActionDrive::MakeForRegistered(void* parameters) {
    void* heldParameters = parameters;
    // Native EBP holds the original pointer across registry callbacks and allocation.
    asm volatile("" : "+r"(heldParameters) : : "memory");
    CameraActionSource* const source = CameraActionSourceRegistry::FindReady(heldParameters);
    if (source == nullptr) return nullptr;
    auto* const block = static_cast<CDActionDrive*>(memory::PoolAlloc(sizeof(CDActionDrive), nullptr));
    if (block == nullptr) return nullptr;
    const DriveConstructionArguments arguments{heldParameters, source};
    // Native factory unwind86AC80 calls4678A0, an empty RET. The accepted
    // constructor owns its internal credits; this factory must not free block.
    return CDActionDrive::ConstructArguments(block, arguments);
}

__attribute__((noipa)) CDActionShowcase* CDActionShowcase::MakeForRegistered(void* parameters) {
    void* heldParameters = parameters;
    // Native EBP holds the original pointer across registry callbacks and allocation.
    asm volatile("" : "+r"(heldParameters) : : "memory");
    CameraActionSource* const source = CameraActionSourceRegistry::FindReady(heldParameters);
    if (source == nullptr) return nullptr;
    auto* const block = static_cast<CDActionShowcase*>(memory::PoolAlloc(sizeof(CDActionShowcase), nullptr));
    if (block == nullptr) return nullptr;
    const ShowcaseConstructionArguments arguments{heldParameters, source};
    // Native86ACE0 has the same no-op factory cleanup as Drive86AC80.
    return CDActionShowcase::ConstructArguments(block, arguments);
}

CDActionDrive* MakeDriveCameraAction(void* parameters) {
    return CDActionDrive::MakeForRegistered(parameters);
}
CDActionShowcase* MakeShowcaseCameraAction(void* parameters) {
    return CDActionShowcase::MakeForRegistered(parameters);
}
} // namespace nfs::camera

NFS_BIND_CODE(0x00485ba0, nfs::camera::MakeDriveCameraAction);
NFS_DIAGNOSTIC_CODE(0x00485ba0, nfs::camera::MakeDriveCameraAction);
NFS_BIND_CODE(0x00485e10, nfs::camera::MakeShowcaseCameraAction);
NFS_DIAGNOSTIC_CODE(0x00485e10, nfs::camera::MakeShowcaseCameraAction);
