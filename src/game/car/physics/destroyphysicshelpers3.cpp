#include "game/car/physics/model_lifetime.h"
#include "game/memory/pools/fast_memory.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {

void PlaceableSceneryModel::DestroyBase(void* payload) {
    static_cast<PlaceableSceneryModel*>(payload)->base.Destroy();
}

// 67F760: unregister the scenery interface before destroying the model base.
void NFS_THISCALL PlaceableSceneryModel::DestroyEntry(PlaceableSceneryModel* self) {
    platform::RunWithRuntimeCleanup(
        [](void* payload) {
            auto* const owner = static_cast<PlaceableSceneryModel*>(payload);
            auto* const node = owner != nullptr ? &owner->sceneryRegistration : nullptr;
            node->table = NFS_AT(rdata_008A9504, 0x1c8);
            auto& count = *OpaqueAt<volatile unsigned>(NFS_AT(bss_0092C670));
            count = count - 1u;
            void* const registry = node->registry;
            node->table = NFS_AT(sharedUnitAndBaseInterface, offsetof(copy::SharedUnitAndBaseInterface, deleteCallback));
            stl::SortedRemoveValue8(registry, node);
        },
        DestroyBase, self);
}

// The flags byte belongs to the native caller and is read after destruction.
PlaceableSceneryModel* PlaceableSceneryModel::DeleteIncoming(
        PlaceableSceneryModel* self, const volatile unsigned char* flags) {
    DestroyEntry(self);
    if ((*flags & 1u) != 0 && Opaque(self) != nullptr)
        memory::FastMem::Global().Free(self, sizeof(*self), nullptr);
    return self;
}

PlaceableSceneryModel* NFS_THISCALL PlaceableSceneryModel::DeleteEntry(PlaceableSceneryModel*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : "i"(&DeleteIncoming) : "memory");
}

template <unsigned Offset>
__attribute__((naked, noipa))
static PlaceableSceneryModel* NFS_THISCALL DeletePlaceableSceneryModelInterface(void*, unsigned) {
    asm volatile("sub %0,%%ecx\n\tjmp %P1"
                 : : "i"(Offset), "i"(&PlaceableSceneryModel::DeleteEntry));
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0067f760, nfs::car::PlaceableSceneryModel::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x0067f760, nfs::car::PlaceableSceneryModel::DestroyEntry);

NFS_BIND_CODE(0x0067f730, nfs::car::PlaceableSceneryModel::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x0067f730, nfs::car::PlaceableSceneryModel::DeleteEntry);
NFS_BIND_CODE(0x0067bbb0, nfs::car::DeletePlaceableSceneryModelInterface<0x08>);
NFS_DIAGNOSTIC_CODE(0x0067bbb0, nfs::car::DeletePlaceableSceneryModelInterface<0x08>);
NFS_BIND_CODE(0x0067bbc0, nfs::car::DeletePlaceableSceneryModelInterface<0x2c>);
NFS_DIAGNOSTIC_CODE(0x0067bbc0, nfs::car::DeletePlaceableSceneryModelInterface<0x2c>);
NFS_BIND_CODE(0x0067bbd0, nfs::car::DeletePlaceableSceneryModelInterface<0x34>);
NFS_DIAGNOSTIC_CODE(0x0067bbd0, nfs::car::DeletePlaceableSceneryModelInterface<0x34>);
NFS_BIND_CODE(0x0067bbe0, nfs::car::DeletePlaceableSceneryModelInterface<0x40>);
NFS_DIAGNOSTIC_CODE(0x0067bbe0, nfs::car::DeletePlaceableSceneryModelInterface<0x40>);
NFS_BIND_CODE(0x0067bbf0, nfs::car::DeletePlaceableSceneryModelInterface<0x94>);
NFS_DIAGNOSTIC_CODE(0x0067bbf0, nfs::car::DeletePlaceableSceneryModelInterface<0x94>);
NFS_BIND_CODE(0x0067bc00, nfs::car::DeletePlaceableSceneryModelInterface<0x9c>);
NFS_DIAGNOSTIC_CODE(0x0067bc00, nfs::car::DeletePlaceableSceneryModelInterface<0x9c>);
NFS_BIND_CODE(0x0067bc10, nfs::car::DeletePlaceableSceneryModelInterface<0xe4>);
NFS_DIAGNOSTIC_CODE(0x0067bc10, nfs::car::DeletePlaceableSceneryModelInterface<0xe4>);
