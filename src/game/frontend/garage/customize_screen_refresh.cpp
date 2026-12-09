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

namespace nfs::frontend {
namespace {
using Word __attribute__((may_alias)) = unsigned;
using Texture = void(void*, unsigned);
using RecordAt = void* NFS_THISCALL(void*, unsigned char);
using Rate = long double NFS_THISCALL(void*);
using Label = void(const char*, unsigned, unsigned);
using Print = int(const char*, unsigned, const char*, ...);
using Count = int NFS_THISCALL(void*);

template <class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template <class T> volatile T& At(void* base, unsigned offset) {
    return Global<T>(reinterpret_cast<unsigned>(base) + offset);
}
void* Garage() { return reinterpret_cast<void*>(NFS_AT(carCustomizationStorage)); }
}  // namespace

void CustomizeScreen::Refresh() {
    auto* const fields = static_cast<volatile CustomizeScreen*>(this);
    menu.Refresh();
    auto* const option = static_cast<volatile CustomizeMainOption*>(fields->menu.scroller.panel.selected);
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
    void* const database = NFS_OBJ(bss_0091CF90, .field_00);
    if ((At<unsigned char>(database, 0x12c) & 1u) == 0 &&
        Global<unsigned char>(NFS_AT(bss_009B9E8D)) == 0) {
        void* const indicator = fields->heatMeter.indicatorObject;
        FEObject::HideTree(reinterpret_cast<FEObject*>(indicator));
        const char* const package = fields->menu.base.packageName;
        void* const object = FEPackage::FindCurrentObjectByHash(package, 0x8d1559a4u);
        FEObject::HideTree(reinterpret_cast<FEObject*>(object));
        return;
    }

    void* const source = NFS_OBJ(carCustomizationStorage, .manager.field_4);
    void* record = nullptr;
    if (source != nullptr) {
        const unsigned char index = At<unsigned char>(source, 0x11);
        void* const profile = At<void*>(database, 0x10);
        record = CodeAt<RecordAt>(0x0056f120u)(
            reinterpret_cast<void*>(reinterpret_cast<unsigned>(profile) + 0x414u), index);
    }
    long double value = record != nullptr ?
        static_cast<long double>(ReadVehicleHeat(record)) :
        static_cast<long double>(NFS_OBJ(earlySharedFloatNegativeOne));
    auto& meter = fields->heatMeter;
    const float low = meter.minimum;
    if (!(value > low)) {
        value = low;
    }
    const float high = meter.maximum;
    if (!(value < high)) {
        value = high;
    }
    meter.value = value;

    long double rate = CodeAt<Rate>(0x007afc90u)(Garage());
    const float rateLow = meter.minimum;
    const unsigned previous = meter.targetWord;
    volatile bool aboveLow = rate > rateLow;
    meter.previousTargetWord = previous;
    if (!aboveLow) {
        rate = rateLow;
    }
    const float rateHigh = meter.maximum;
    if (!(rate < rateHigh)) {
        rate = rateHigh;
    }
    meter.target = rate;
    heatMeter.Refresh();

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
    ::nfs::frontend::FormatPackageText(finalPackage, 0xc60adcfdu, format, amount);
}
}  // namespace nfs::frontend
