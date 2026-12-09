#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/frontend/garage/state_storage.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/map/marker_record_bank.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/garage/vehicle_heat_record.h"
#include "game/frontend/garage/customization_mode.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include <bit>
#include "game/frontend/screens/customize_shopping_cart_screen.h"

#include "game/frontend/garage/feshoppingcartitem.h"
#include "game/frontend/legacy/class_008b751c.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
unsigned NFS_THISCALL CountMatches_576f10(void*, unsigned, unsigned);
void NFS_THISCALL ApplyVariantFields_7a61f0(void*);
}
namespace nfs::frontend {
namespace {
template <class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T> volatile T& Global(unsigned address) { return *reinterpret_cast<volatile T*>(address); }
using TellWordFn = void(const char*, unsigned, unsigned);
using TellFn = int(const char*, unsigned, const char*, ...);
using RecordFn = void* NFS_THISCALL(void*, unsigned char);
// These physical providers return ST0; callers here choose their own F32 spill.
using ValueFn = long double NFS_THISCALL(void*);
using CountFn = unsigned NFS_THISCALL(void*, unsigned, unsigned);
void* const kRegistry = reinterpret_cast<void*>(NFS_AT(carCustomizationStorage));
void* MarkerTable() { return &::nfs::frontend::CareerMarkerRecords(); }
const char* const kFormat = reinterpret_cast<const char*>(NFS_AT(rdata_0089C2BC, 0x14));
unsigned Count(unsigned category) { return Named<CountFn>(&CountMatches_576f10)(MarkerTable(), category, 0); }
unsigned Taken(unsigned list) {
    return static_cast<unsigned>(static_cast<CarCustomizeManager*>(kRegistry)->PendingPartsCost(
        std::bit_cast<int>(list)));
}
void Post(CustomizeShoppingCartScreen* screen, unsigned key, unsigned value) {
    ::nfs::frontend::FormatPackageText(static_cast<const char*>(static_cast<volatile UIWidgetMenu&>(screen->menu).package), key, kFormat, value);
}
long double MeterLevel() {
    void* const holder = NFS_OBJ(carCustomizationStorage, .manager.field_4);
    if (holder == nullptr) return *reinterpret_cast<const volatile float*>(NFS_AT(earlySharedFloatNegativeOne));
    void* const settings = NFS_OBJ(bss_0091CF90, .field_00);
    void* const table = static_cast<unsigned char*>(At<void*>(settings, 0x10)) + 0x414;
    void* const record = CodeAt<RecordFn>(0x0056f120u)(table, At<unsigned char>(holder, 0x11));
    if (record == nullptr) return *reinterpret_cast<const volatile float*>(NFS_AT(earlySharedFloatNegativeOne));
    return ReadVehicleHeat(record);
}
void* Element(void* link) { return link ? reinterpret_cast<void*>(reinterpret_cast<unsigned>(link) - 4u) : nullptr; }
const unsigned char kKinds[0x39] = {
    0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1,
    1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 0, 0, 0};
bool WantsVisit(unsigned kind) {
    const unsigned index = kind - 0x4fu;
    return index > 0x38u || kKinds[index] != 0;
}
}  // namespace
void CustomizeShoppingCartScreen::Refresh() {
    auto* const fields = static_cast<volatile CustomizeShoppingCartScreen*>(this);
    volatile float level = static_cast<float>(MeterLevel());
    volatile float target = static_cast<float>(CodeAt<ValueFn>(0x007afc90u)(kRegistry));
    heatMeter.Bind(static_cast<const char*>(fields->menu.package), 1.0f, 5.0f, level, target);
    void* node = Element(NFS_OBJ(carCustomizationStorage, .manager.field_1b4));
    for (;;) {
        void* const last = Element(NFS_OBJ(carCustomizationStorage, .manager.field_1b8));
        void* const end = Element(At<void*>(last, 4));
        if (node == end) break;
        if (WantsVisit(At<unsigned>(At<void*>(node, 0xc), 0x10))) AppendPendingPart(node);
        node = Element(At<void*>(node, 4));
    }
    if (::nfs::frontend::customization_mode::IsBackRoom() != 0)
        Named<void NFS_THISCALL(void*)>(&ApplyVariantFields_7a61f0)(this);
    menu.SetInitialOption(0);
    void* const end = reinterpret_cast<void*>(reinterpret_cast<unsigned>(&menu.itemHead) - 4u);
    void* entry = Element(fields->menu.itemHead);
    while (entry != end) {
        auto* const row = static_cast<volatile FEShoppingCartItem*>(entry);
        if (At<unsigned char>(row->pendingPart, 0x14) != 0)
            FEObject::SelectScriptByHash(static_cast<FEObject*>(row->image), 0xe6361f46u, 1);
        else FEObject::SelectScriptByHash(static_cast<FEObject*>(row->image), 0x77cdc4e9u, 1);
        if (At<unsigned char>(row->pendingPart, 0x14) == 0)
            FEObject::SelectScriptByHash(static_cast<FEObject*>(row->image), 0x00163c76u, 1);
        entry = Element(At<void*>(entry, 4));
    }
    UpdateDetails();
}
void CustomizeShoppingCartScreen::UpdateDetails() {
    auto* const fields = static_cast<volatile CustomizeShoppingCartScreen*>(this);
    const bool hasSelection = fields->menu.selectedItem != nullptr;
    void* const widget = FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(fields->menu.package), 0x842b0e89u);
    if (hasSelection) {
        FEObject::ShowTree(reinterpret_cast<FEObject*>(widget));
        auto* const row = static_cast<volatile FEShoppingCartItem*>(fields->menu.selectedItem);
        void* const owner = row->pendingPart;
        const unsigned label = At<unsigned char>(owner, 0x14) != 0 ? 0x5dabcbc0u : 0x028feaddu;
        CodeAt<TellWordFn>(0x00525220u)(static_cast<const char*>(fields->menu.package), 0x062d74f3u, label);
    } else {
        FEObject::HideTree(reinterpret_cast<FEObject*>(widget));
    }

    long double value = MeterLevel();
    const float low = fields->heatMeter.minimum;
    if (!(value > low)) value = low;
    const float high = fields->heatMeter.maximum;
    if (!(value < high)) value = high;
    fields->heatMeter.value = static_cast<float>(value);

    long double target = CodeAt<ValueFn>(0x007afc90u)(kRegistry);
    const float targetLow = fields->heatMeter.minimum;
    const unsigned previous = fields->heatMeter.targetWord;
    volatile bool aboveLow = target > targetLow;
    fields->heatMeter.previousTargetWord = previous;
    if (!aboveLow) target = targetLow;
    const float targetHigh = fields->heatMeter.maximum;
    if (!(target < targetHigh)) target = targetHigh;
    fields->heatMeter.target = static_cast<float>(target);
    heatMeter.Refresh();
    void* const globals = NFS_OBJ(bss_0091CF90, .field_00);
    if ((At<unsigned char>(globals, 0x12c) & 1u) == 0u &&
        Global<unsigned char>(NFS_AT(bss_009B9E8D)) == 0) {
        void* const other = FEPackage::FindCurrentObjectByHash(
            static_cast<const char*>(static_cast<volatile UIWidgetMenu&>(menu).package), 0x9ea22e0bu);
        FEObject::HideTree(reinterpret_cast<FEObject*>(other));
        return;
    }

    if (::nfs::frontend::customization_mode::IsBackRoom() == 0) {
        Post(this, 0xd1497a06u, Taken(0u));
        Post(this, 0x34f7c0e8u, Taken(1u));

        const unsigned third = Taken(2u);
        Post(this, 0x18661565u, third);
        Post(this, 0x8531e22eu,
             At<unsigned>(At<void*>(globals, 0x10), 0xb4) - third);
        return;
    }

    PublishCounts();

    unsigned total = 0u;
    if (::nfs::frontend::customization_mode::IsParts() != 0) {
        ::nfs::CodeAt<TellWordFn>(0x00525220u)(
            static_cast<const char*>(static_cast<volatile UIWidgetMenu&>(menu).package), 0x8cdcb8edu, 0xa03a752fu);
        ::nfs::CodeAt<TellWordFn>(0x00525220u)(
            static_cast<const char*>(static_cast<volatile UIWidgetMenu&>(menu).package), 0xd3d3b1f4u, 0x4ac68298u);
        total = Count(0x8u);
        total += Count(0x9u);
        total += Count(0xau);
        total += Count(0xbu);
        total += Count(0xcu);
    } else if (::nfs::frontend::customization_mode::IsPerformance() != 0) {
        ::nfs::CodeAt<TellWordFn>(0x00525220u)(
            static_cast<const char*>(static_cast<volatile UIWidgetMenu&>(menu).package), 0x8cdcb8edu, 0x358db897u);
        ::nfs::CodeAt<TellWordFn>(0x00525220u)(
            static_cast<const char*>(static_cast<volatile UIWidgetMenu&>(menu).package), 0xd3d3b1f4u, 0x68342700u);
        total = Count(0x1u);
        total += Count(0x2u);
        total += Count(0x3u);
        total += Count(0x4u);
        total += Count(0x5u);
        total += Count(0x6u);
        total += Count(0x7u);
    } else {
        ::nfs::CodeAt<TellWordFn>(0x00525220u)(
            static_cast<const char*>(static_cast<volatile UIWidgetMenu&>(menu).package), 0x8cdcb8edu, 0x93296e59u);
        ::nfs::CodeAt<TellWordFn>(0x00525220u)(
            static_cast<const char*>(static_cast<volatile UIWidgetMenu&>(menu).package), 0xd3d3b1f4u, 0x78f1c602u);
        total = Count(0xeu);
        total += Count(0xfu);
        total += Count(0x10u);
        total += Count(0xdu);
    }

    Post(this, 0xd1497a06u, Taken(0u));
    Post(this, 0x18661565u, total - Taken(0u));
}
}  // namespace nfs::frontend
