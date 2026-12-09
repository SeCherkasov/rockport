#include "game/car/render/car_part_grid.h"
#include "game/car/render/car_render_damage_state.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { unsigned Hash(const char* text); }
namespace nfs::car {
struct __attribute__((may_alias)) CarDamageRenderer {
    using Clear = void NFS_THISCALL(CarDamageRenderer*);
    using Update = void NFS_THISCALL(CarDamageRenderer*,
                                    const volatile CarDamageWord*);
    struct Table {
        void* unk_00[2];
        Clear* clear;
        void* unk_0c[2];
        Update* update;
    };
    Table* volatile table;
};
static_assert(offsetof(CarDamageRenderer::Table, clear) == 8);
static_assert(offsetof(CarDamageRenderer::Table, update) == 0x14);

namespace {
template<class T> T* Held(T* pointer) {
    // Native retains ESI/EDI across callbacks, rather than reloading the
    // original incoming cell after code which can change caller memory.
    asm volatile("" : "+r"(pointer) : : "memory");
    return pointer;
}

void PublishPartVariant(CarDamagePartVariant& binding, unsigned field,
                        const char* name) {
    // Capture field before Hash; Hash still runs for missing parts. The
    // binding's existing key is read only after Hash returns.
    const unsigned hash = str::Hash(name);
    const unsigned key = field >= 2u ? 0x0a155545u : hash;
    if (binding.nameHash != key) {
        binding.nameHash = key;
        binding.resolvedIndex = 0xffffffffu;
    }
}
}

void CarRenderDamageState::Apply(const volatile CarDamageWord* damage) {
    auto* const owner = Held(this);
    const auto* const heldDamage = Held(damage);
    const unsigned previous = owner->reportedDamage;
    const unsigned value = *heldDamage;
    if (value != previous) {
        auto* const selected = Held(owner->renderer);
        owner->reportedDamage = value;
        if (selected) {
            auto* const table = selected->table;
            if (value == 0) table->clear(selected);
            else table->update(selected, &owner->reportedDamage);
        }
    }
    // The callback may replace/remove the renderer. Native tests the live
    // field again, then passes the retained original damage pointer onward.
    if (owner->renderer == nullptr) owner->ApplyPlayer(heldDamage);
}

void CarRenderDamageState::UpdatePartVisibility(
        const volatile CarDamageWord* damage) {
    auto* const owner = Held(this);
    const auto* const heldDamage = Held(damage);
    SetCarPartRange(reinterpret_cast<CarPartGrid*>(owner),
        static_cast<unsigned char>((*heldDamage & 0x7u) >= 1u), 0x2e, 0x2e);
    SetCarPartRange(reinterpret_cast<CarPartGrid*>(owner),
        static_cast<unsigned char>((*heldDamage & 0x38u) >= 0x8u), 0x31, 0x31);
    SetCarPartRange(reinterpret_cast<CarPartGrid*>(owner),
        static_cast<unsigned char>((*heldDamage & 0x7000u) >= 0x1000u), 0x2f, 0x2f);
    SetCarPartRange(reinterpret_cast<CarPartGrid*>(owner),
        static_cast<unsigned char>((*heldDamage & 0x38000u) >= 0x8000u), 0x30, 0x30);
    SetCarPartRange(reinterpret_cast<CarPartGrid*>(owner),
        static_cast<unsigned char>((*heldDamage & 0x1c0000u) >= 0x40000u), 0x32, 0x32);
    SetCarPartRange(reinterpret_cast<CarPartGrid*>(owner),
        static_cast<unsigned char>((*heldDamage & 0xe00000u) >= 0x200000u), 0x33, 0x33);
}

void CarRenderDamageState::UpdatePartVariants(
        const volatile CarDamageWord* damage) {
    auto* const owner = Held(this);
    const auto* const heldDamage = Held(damage);
    const auto* const partName = ::nfs::OpaqueAt<const char>(NFS_AT_INT(frontWindowPartName));
    const auto* const lastName = ::nfs::OpaqueAt<const char>(NFS_AT_INT(rearDefrosterPartName));
    PublishPartVariant(owner->partVariants[0], *heldDamage & 7u, partName);
    PublishPartVariant(owner->partVariants[1], (*heldDamage >> 3) & 7u, partName);
    PublishPartVariant(owner->partVariants[2], (*heldDamage >> 12) & 7u, partName);
    PublishPartVariant(owner->partVariants[3], (*heldDamage >> 18) & 7u, partName);
    PublishPartVariant(owner->partVariants[4], (*heldDamage >> 15) & 7u, partName);
    PublishPartVariant(owner->partVariants[5], (*heldDamage >> 21) & 7u, partName);
    // Native uses the second field again for the seventh binding.
    PublishPartVariant(owner->partVariants[6], (*heldDamage >> 3) & 7u, lastName);
}

void CarRenderDamageState::ApplyPlayer(const volatile CarDamageWord* damage) {
    auto* const owner = Held(this);
    const auto* const heldDamage = Held(damage);
    const unsigned value = *heldDamage;
    if (owner->appliedPlayerDamage == value) return;
    owner->appliedPlayerDamage = value;
    owner->UpdatePartVisibility(heldDamage);
    owner->UpdatePartVariants(heldDamage);
}

void NFS_THISCALL UpdateCarRenderDamage(CarRenderDamageState* self,
                                       const volatile CarDamageWord* damage) {
    self->Apply(damage);
}
void NFS_THISCALL ApplyPlayerCarDamage(CarRenderDamageState* self,
                                      const volatile CarDamageWord* damage) {
    self->ApplyPlayer(damage);
}
}  // namespace nfs::car

NFS_BIND_CODE(0x00742900, nfs::car::UpdateCarRenderDamage);
NFS_DIAGNOSTIC_CODE(0x00742900, nfs::car::UpdateCarRenderDamage);
NFS_BIND_CODE(0x00742680, nfs::car::ApplyPlayerCarDamage);
NFS_DIAGNOSTIC_CODE(0x00742680, nfs::car::ApplyPlayerCarDamage);
