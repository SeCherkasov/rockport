#include "game/frontend/garage/state_storage.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/map/marker_record_bank.h"
#include "game/frontend/garage/customization_mode.h"
#include "game/frontend/garage/customize_screen.h"
#include "game/frontend/garage/car_render_record_index.h"
#include "game/frontend/garage/customize_main_screen.h"

#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void ClearSubtree(void*);
void MarkSubtree(void*);
unsigned char NFS_THISCALL DispatchBindingCode_7a50e0(void*, int);

namespace {
using Count = int NFS_THISCALL(void*);
using Kind = int NFS_THISCALL(void*);
using Word __attribute__((may_alias)) = unsigned;

template <class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template <class T> volatile T& At(void* base, unsigned offset) {
    return Global<T>(reinterpret_cast<unsigned>(base) + offset);
}
}  // namespace

// The current physical port is effect-only. Native AL/unspecified EAX after
// the final dispatch or visibility call is deliberately not a subject result.
void CustomizeMainScreen::Refresh() {
    reinterpret_cast<CustomizeScreen*>(this)->Refresh();
    void* const world = Global<void*>(NFS_AT(bss_0091CF90));
    bool show = false;
    if ((At<unsigned char>(world, 0x12c) & 1u) != 0 ||
        Global<unsigned char>(NFS_AT(bss_009B9E8D)) != 0) {
        void* const ride = NFS_OBJ(carCustomizationStorage, .manager.field_4);
        if (FindCarRenderRecordIndex(ride) != 0x29 &&
            ::nfs::frontend::customization_mode::IsBackRoom() == 0) {
            show = Global<unsigned char>(NFS_AT(bss_009B9E8D)) != 0 ||
                CodeAt<Count>(0x0058ae50u)(&::nfs::frontend::CareerMarkerRecords()) > 0;
        }
    }
    auto* const fields = static_cast<volatile CustomizeMainScreen*>(this);
    const char* const package = fields->menu.base.packageName;
    void* const object = FEPackage::FindCurrentObjectByHash(package, 0xdc6ee739u);
    if (show) {
        ClearSubtree(object);
    } else {
        MarkSubtree(object);
    }
    void* const selected = fields->menu.scroller.panel.selected;
    if (selected != nullptr) {
        const unsigned code = At<Word>(selected, 0x50) & 0xffffu;
        (void)DispatchBindingCode_7a50e0(reinterpret_cast<void*>(NFS_AT(carCustomizationStorage)), static_cast<int>(code));
    }
}
}  // namespace nfs::frontend
