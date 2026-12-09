#include "core/hook.h"
#include "game/frontend/legacy/eastereggs.h"
#include "game/frontend/garage/car_render_record_index.h"
#include "core/original.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "core/original_data/shared/objects.h"

// Car-kind tests of the customize manager query the current render-record index.

namespace nfs::frontend {
namespace {

// 0x006530A0 (frontend/callasmethodfourth.cpp): thiscall, one word, `ret 0x4`.
using Unlocked7a5750Fn = unsigned NFS_THISCALL(void* self, unsigned egg);

}  // namespace

unsigned NFS_THISCALL CarCustomizeManager::SelectedVehicleRenderRecordIndex(
    CarCustomizeManager* self) {
    void* const vehicle = self->field_4;
    if (vehicle == nullptr) {
        return 0xffffffffu;
    }
    return FindCarRenderRecordIndex(vehicle);
}

// 0x007A5750, 29 bytes. Kind 0x34 answers what the table at 0x008F8408
// says of entry 4 (0x006530A0, its eax passed through); any other kind
// answers 0. The original clears al only; the full word is written here.
// Thiscall, no stack words, bare `ret`.
unsigned NFS_THISCALL IsKind34_7a5750(void* self) {
    auto* const car_customize_manager = static_cast<::nfs::frontend::CarCustomizeManager*>(self);
    void* const owner = car_customize_manager->field_4;
    if (FindCarRenderRecordIndex(owner) != 0x34u) {
        return 0u;
    }
    return ::nfs::CodeAt<Unlocked7a5750Fn>(0x006530a0u)(
        CurrentEasterEggs(), 4u);
}

// 0x007A5770, 24 bytes. 1 for kind 5 or 0x38, else 0 (al only in the
// original). Thiscall, no stack words, bare `ret`.
unsigned NFS_THISCALL IsKind5or38_7a5770(void* self) {
    auto* const car_customize_manager = static_cast<::nfs::frontend::CarCustomizeManager*>(self);
    void* const owner = car_customize_manager->field_4;
    const unsigned kind = FindCarRenderRecordIndex(owner);
    if (kind == 5u || kind == 0x38u) {
        return 1u;
    }
    return 0u;
}

// 0x007A5790, 15 bytes. 1 for kind 0x29, else 0 (`sete al` in the
// original). Thiscall, no stack words, bare `ret`.
unsigned NFS_THISCALL IsKind29_7a5790(void* self) {
    auto* const car_customize_manager = static_cast<::nfs::frontend::CarCustomizeManager*>(self);
    void* const owner = car_customize_manager->field_4;
    return FindCarRenderRecordIndex(owner) == 0x29u ? 1u : 0u;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a5750, nfs::frontend::IsKind34_7a5750);
NFS_DIAGNOSTIC_CODE(0x007a5750, nfs::frontend::IsKind34_7a5750);
NFS_BIND_CODE(0x007a5770, nfs::frontend::IsKind5or38_7a5770);
NFS_DIAGNOSTIC_CODE(0x007a5770, nfs::frontend::IsKind5or38_7a5770);
NFS_BIND_CODE(0x007a5790, nfs::frontend::IsKind29_7a5790);
NFS_DIAGNOSTIC_CODE(0x007a5790, nfs::frontend::IsKind29_7a5790);
NFS_BIND_CODE(0x007a4990, nfs::frontend::CarCustomizeManager::SelectedVehicleRenderRecordIndex);
NFS_DIAGNOSTIC_CODE(0x007a4990, nfs::frontend::CarCustomizeManager::SelectedVehicleRenderRecordIndex);
