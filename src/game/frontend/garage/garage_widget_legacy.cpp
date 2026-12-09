#include "game/frontend/garage/garage_widget_numeric.h"
#if defined(__i386__)
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/frontend/garage/state_storage.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/map/marker_record_bank.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/garage/vehicle_heat_record.h"
#include "game/frontend/garage/customization_mode.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "game/frontend/garage/customization_category_labels.h"
#include "game/frontend/garage/customization_cost.h"
#include "game/frontend/widgets/heat_level_meter.h"
#include "game/frontend/garage/customize_screen.h"

#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend { namespace {
using Texture = void(void*, unsigned);
using Label = void(const char*, unsigned, unsigned);
using Count = int NFS_THISCALL(void*);
template<class T> volatile T& Global(unsigned a) { return *reinterpret_cast<volatile T*>(a); }
template<class T> volatile T& At(void* p, unsigned o) { return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(p)+o); }
void* Garage() { return reinterpret_cast<void*>(NFS_AT(carCustomizationStorage)); }
struct Legacy final : CustomizeHeatPublication {
void Begin(void* screen) override {
 auto* const self=static_cast<CustomizeScreen*>(screen);
 auto* const fields=static_cast<volatile CustomizeScreen*>(self);
 self->menu.Refresh();
 auto* const option=static_cast<volatile CustomizeMainOption*>(fields->menu.scroller.panel.selected);
    const int status = option->status;
    if (status == 2 || status == 3) {
        const char* const firstPackage = fields->menu.base.packageName;
        void* const object = FEPackage::FindCurrentObjectByHash(firstPackage, 0xcffb7033u);
        FEObject::ShowTree(reinterpret_cast<FEObject*>(object));
        const char* const secondPackage = fields->menu.base.packageName;
        void* const image = FEPackage::FindCurrentObjectByHash(
            secondPackage, 0xcffb7033u, FEObjectKind::Image);
        CodeAt<Texture>(0x00515b90u)(image, status == 2 ? 0xf0574bb2u : 0xcffb7033u);
        const char* const thirdPackage = fields->menu.base.packageName;
        ::nfs::frontend::FEPackage::SelectCurrentObjectScript(thirdPackage, 0xcffb7033u, 0x5079c8f8u, 1);
    } else {
        const char* const package = fields->menu.base.packageName;
        void* const object = FEPackage::FindCurrentObjectByHash(package, 0xcffb7033u);
        FEObject::HideTree(reinterpret_cast<FEObject*>(object));
    }
}
void Hide(void* screen,void* indicator) override {
 FEObject::HideTree(static_cast<FEObject*>(indicator));
 auto* const fields=static_cast<volatile CustomizeScreen*>(screen);
 auto* object=FEPackage::FindCurrentObjectByHash(fields->menu.base.packageName,0x8d1559a4u);
 FEObject::HideTree(static_cast<FEObject*>(object));
}
void Finish(void* screen) override {
 auto* const fields=static_cast<volatile CustomizeScreen*>(screen);
    const unsigned char mode = ::nfs::frontend::customization_mode::IsBackRoom();
    const char* const package = fields->menu.base.packageName;
    const char* const format = reinterpret_cast<const char*>(NFS_AT(rdata_0089C2BC, 0x14));
    if (mode != 0) {
        const unsigned category = fields->category;
        const unsigned key = garage::CustomizationCategoryLabels::KeyForState(static_cast<int>(category));
        CodeAt<Label>(0x00525220u)(package, 0x63ca8308u, key);
        const unsigned costCategory = fields->category;
        const char* const costPackage = fields->menu.base.packageName;
        const int cost = garage::CustomizationCost::ForCategory(costCategory);
        ::nfs::frontend::FormatPackageText(costPackage, 0x83e3cd39u, format, cost);
        const char* const countPackage = fields->menu.base.packageName;
        const int count = CodeAt<Count>(0x0058ae50u)(
            &::nfs::frontend::CareerMarkerRecords());
        ::nfs::frontend::FormatPackageText(countPackage, 0x23d918feu, format, count);
        return;
    }
    const int pending = static_cast<CarCustomizeManager*>(Garage())->PendingPartsCost(2);
    ::nfs::frontend::FormatPackageText(package, 0x7a6d2f71u, format, pending);
    void* const currentDatabase = NFS_OBJ(bss_0091CF90, .field_00);
    void* const profile = At<void*>(currentDatabase, 0x10);
    const int amount = At<int>(profile, 0xb4);
    const char* const finalPackage = fields->menu.base.packageName;
    ::nfs::frontend::FormatPackageText(finalPackage, 0xc60adcfdu, format, amount);}
};
}
CustomizeHeatPublication& LegacyCustomizeHeatPublication() { static Legacy result; return result; }
}
#endif
