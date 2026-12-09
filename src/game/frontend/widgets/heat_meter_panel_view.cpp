#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/frontend/garage/state_storage.h"
#include "game/frontend/packages/fepackage.h"
#include "game/string/small_decimal_text.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/garage/vehicle_heat_record.h"
#include "game/frontend/garage/customization_mode.h"
#include "core/hook.h"
#include "game/frontend/garage/customization_category_labels.h"
#include "game/frontend/garage/customization_cost.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "game/frontend/widgets/heat_meter_panel.h"

#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {
using Word __attribute__((may_alias)) = unsigned;
using Float __attribute__((may_alias)) = float;
using SetHash = void(const char*, unsigned, unsigned);
using SetText = int(const char*, unsigned, const char*, ...);
using RecordAt = void* NFS_THISCALL(void*, unsigned char);
using Target = long double NFS_THISCALL(void*, void*);

template <class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template <class T> volatile T& At(void* base, unsigned offset) {
    return Global<T>(reinterpret_cast<unsigned>(base) + offset);
}
void Show(const char* package, unsigned key) {
    void* const image = FEPackage::FindCurrentObjectByHash(package, key);
    FEObject::HideTree(reinterpret_cast<FEObject*>(image));
}
long double Scratch(void*& argument) {
    return *reinterpret_cast<const volatile Float*>(&argument);
}
}  // namespace

void HeatMeterPanel::Update(void* record, int category, int cost) {
    UpdateArguments(record, category, cost);
}
void HeatMeterPanel::UpdateArguments(void*& recordArgument, const int& categoryArgument,
                                    const int& costArgument) {
    auto* const fields = static_cast<volatile HeatMeterPanel*>(this);
    void* const world = NFS_OBJ(bss_0091CF90, .field_00);
    if ((At<unsigned char>(world, 0x12c) & 1u) == 0 &&
        NFS_OBJ(bss_009B9E8D, .unk_00) == 0) {
        ::nfs::frontend::FEPackage::SelectCurrentObjectScript(fields->packageName, 0xcffb7033u, 0x0016a259u, 1);
        Show(fields->packageName, 0x8d1559a4u);
        void* const indicator = fields->meter.indicatorObject;
        FEObject::HideTree(reinterpret_cast<FEObject*>(indicator));
        Show(fields->packageName, 0x24c6bfadu);
        Show(fields->packageName, 0xea903012u);
        return;
    }
    const unsigned char special = ::nfs::frontend::customization_mode::IsBackRoom();
    void* const record = static_cast<void* const volatile&>(recordArgument);
    const char* const integerFormat = reinterpret_cast<const char*>(NFS_AT(rdata_0089C2BC, 0x14));
    if (special != 0) {
        const char* const keyPackage = fields->packageName;
        const int category = static_cast<const volatile int&>(categoryArgument);
        const unsigned key = garage::CustomizationCategoryLabels::KeyForState(category);
        CodeAt<SetHash>(0x00525220u)(keyPackage, 0x63ca8308u, key);
        ::nfs::frontend::FormatPackageText(fields->packageName, 0x23d918feu,
            str::kSmallDecimalText->one);
        const char* const costPackage = fields->packageName;
        const int value = garage::CustomizationCost::ForCategory(static_cast<unsigned>(category));
        ::nfs::frontend::FormatPackageText(costPackage, 0x83e3cd39u, integerFormat, value);
    } else {
        if (record != nullptr) {
            const unsigned value = At<Word>(record, 0x24);
            const char* const package = fields->packageName;
            ::nfs::frontend::FormatPackageText(package, 0xdbb80eddu, integerFormat, value);
        } else {
            void* const current = NFS_OBJ(carCustomizationStorage, .manager.field_1c0);
            if (current != nullptr) {
                const unsigned value = At<Word>(current, 0x24);
                const char* const package = fields->packageName;
                ::nfs::frontend::FormatPackageText(package, 0xdbb80eddu, integerFormat, value);
            } else {
                ::nfs::frontend::FormatPackageText(fields->packageName, 0xdbb80eddu,
                    reinterpret_cast<const char*>(NFS_AT(rdata_008B7A40, 0xc)));
            }
        }
        void* const database = NFS_OBJ(bss_0091CF90, .field_00);
        void* const profile = At<void*>(database, 0x10);
        const unsigned value = At<Word>(profile, 0xb4);
        const char* const valuePackage = fields->packageName;
        ::nfs::frontend::FormatPackageText(valuePackage, 0xc60adcfdu, integerFormat, value);
        const char* const costPackage = fields->packageName;
        const int total = CarCustomizeManager::Instance()->PendingPartsCost(2);
        ::nfs::frontend::FormatPackageText(costPackage, 0x7a6d2f71u, integerFormat, total);
        const int cost = static_cast<const volatile int&>(costArgument);
        const char* const package = fields->packageName;
        ::nfs::frontend::FormatPackageText(package, 0xa91eda8au, integerFormat, cost);
    }

    long double shown;
    void* const car = NFS_OBJ(carCustomizationStorage, .manager.field_4);
    void* career = nullptr;
    if (car != nullptr) {
        void* const database = NFS_OBJ(bss_0091CF90, .field_00);
        void* const profile = At<void*>(database, 0x10);
        const unsigned char index = At<unsigned char>(car, 0x11);
        career = CodeAt<RecordAt>(0x0056f120u)(
            reinterpret_cast<void*>(reinterpret_cast<unsigned>(profile) + 0x414u), index);
    }
    if (career != nullptr) {
        shown = ReadVehicleHeat(career);
    } else {
        shown = NFS_OBJ(earlySharedFloatNegativeOne);
    }
    const unsigned minimum = fields->meter.minimumWord;
    *reinterpret_cast<volatile Word*>(&recordArgument) = minimum;
    volatile bool aboveMinimum = shown > Scratch(recordArgument);
    if (!aboveMinimum) {
        shown = Scratch(recordArgument);
    }
    const unsigned maximum = fields->meter.maximumWord;
    *reinterpret_cast<volatile Word*>(&recordArgument) = maximum;
    if (!(shown < Scratch(recordArgument))) {
        shown = Scratch(recordArgument);
    }
    fields->meter.value = shown;

    long double target = CodeAt<Target>(0x007afb60u)(
        reinterpret_cast<void*>(NFS_AT(carCustomizationStorage)), record);
    const unsigned targetMinimum = fields->meter.minimumWord;
    const unsigned previous = fields->meter.targetWord;
    *reinterpret_cast<volatile Word*>(&recordArgument) = targetMinimum;
    volatile bool targetAboveMinimum = target > Scratch(recordArgument);
    fields->meter.previousTargetWord = previous;
    if (!targetAboveMinimum) {
        target = Scratch(recordArgument);
    }
    const unsigned targetMaximum = fields->meter.maximumWord;
    *reinterpret_cast<volatile Word*>(&recordArgument) = targetMaximum;
    if (!(target < Scratch(recordArgument))) {
        target = Scratch(recordArgument);
    }
    fields->meter.target = target;
    meter.Refresh();
}
void NFS_THISCALL HeatMeterPanel::UpdateStorage(
    HeatMeterPanel* panel, void* record, int category, int cost) {
    panel->UpdateArguments(record, category, cost);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x007b13c0, nfs::frontend::HeatMeterPanel::UpdateStorage);
NFS_DIAGNOSTIC_CODE(0x007b13c0, nfs::frontend::HeatMeterPanel::UpdateStorage);
