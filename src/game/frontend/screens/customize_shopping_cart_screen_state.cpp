#include "game/frontend/garage/state_storage.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/map/marker_record_bank.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/garage/customization_mode.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "game/frontend/screens/customize_shopping_cart_screen.h"

#include <bit>
#include "game/frontend/garage/feshoppingcartitem.h"
#include "core/opaque.h"
#include "game/frontend/legacy/class_008b751c.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
unsigned NFS_THISCALL CountMatches_576f10(void*, unsigned, unsigned);
void* NFS_THISCALL FindRow_7aec50(void*, unsigned);
void ElementExtent_515520(void*, float*, float*);
void ElementOrigin_514fd0(void*, float*, float*);
void* NFS_THISCALL FindImage_573d10(void*, const char*);
void SelectEntryByKey(void*, const void*, char);
}
namespace nfs::sweep13 { void* NFS_THISCALL FindOrInsert_7aec00(void*, unsigned); }
namespace nfs::frontend {
namespace {
template <class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T> volatile T& Global(unsigned address) { return *reinterpret_cast<volatile T*>(address); }
using RawWord = unsigned __attribute__((may_alias));
unsigned Word(const volatile float& value) { return *reinterpret_cast<const volatile RawWord*>(&value); }
using Plain = void NFS_THISCALL(void*);
using Measure = void(void*, float*, float*);
template <class Fn> Fn* Slot(void* object, unsigned offset) {
    void* const table = At<void*>(object, 0);
    return At<Fn*>(table, offset);
}
void* Element(void* link) { return link ? reinterpret_cast<void*>(reinterpret_cast<unsigned>(link) - 4u) : nullptr; }

struct RowAllocation {
    const unsigned& part;
    FEShoppingCartItem* volatile block = nullptr;
    volatile bool armed = false;
};
void ReleaseRow(void* payload) {
    auto& state = *static_cast<RowAllocation*>(payload);
    if (state.armed) {
        state.armed = false;
        ::nfs::memory::runtime::Release(state.block);
    }
}
void ConstructRow(void* payload) {
    auto& state = *static_cast<RowAllocation*>(payload);
    state.block = static_cast<FEShoppingCartItem*>(::nfs::memory::runtime::Allocate(0x58));
    state.armed = true;
    if (state.block != nullptr) {
        state.block->menuItem.Initialize(1);
        const unsigned part = static_cast<const volatile unsigned&>(state.part);
        auto* const row = static_cast<volatile FEShoppingCartItem*>(state.block);
        row->table = NFS_AT(rdata_008B7518, 8);
        row->pendingPart = reinterpret_cast<Class_008B751C*>(part);
    }
    state.armed = false;
}
using EntryOfFn = void* NFS_THISCALL(void* registry, unsigned code);
using CountFn = unsigned NFS_THISCALL(void* table, unsigned category,
                                      unsigned second);
using PublishFn = void NFS_THISCALL(void* self, int number, void* entry,
                                    int count);

void* const kRegistry = reinterpret_cast<void*>(NFS_AT(carCustomizationStorage));
void* MarkerTable() { return &::nfs::frontend::CareerMarkerRecords(); }
constexpr auto kFirstCodes = NFS_DATA_LOCATION(data_009061B0);
constexpr auto kFirstCategories = NFS_DATA_LOCATION(data_00906194);
constexpr auto kSecondCodes = NFS_DATA_LOCATION(data_00906180);
constexpr auto kSecondCategories = NFS_DATA_LOCATION(data_0090616C);
unsigned Taken(void* entry) {
    if (entry == nullptr) {
        return 0;
    }
    if (At<unsigned char>(entry, 0x14) == 0) {
        return 0;
    }
    return 1;
}

void* Entry(unsigned code) {
    return ::nfs::Named<EntryOfFn>(&::nfs::sweep13::FindOrInsert_7aec00)(kRegistry, code);
}

unsigned TakenCode(unsigned code) { return Taken(Entry(code)); }

unsigned Count(unsigned category) {
    return ::nfs::Named<CountFn>(&::nfs::frontend::CountMatches_576f10)(MarkerTable(), category, 0u);
}

void Publish(void* self, int number, void* entry, unsigned count) {
    ::nfs::CodeAt<PublishFn>(0x007a6160u)(self, number, entry, std::bit_cast<int>(count));
}
void MarkChild(void* self, unsigned key) {
    void* const child =
        FEPackage::FindCurrentObjectByHash(
            static_cast<const char*>(static_cast<volatile CustomizeShoppingCartScreen*>(self)->menu.package),
            key);
    FEObject::HideTree(reinterpret_cast<FEObject*>(child));
}

}  // namespace

void CustomizeShoppingCartScreen::AppendPendingPart(void* part) {
    const unsigned word = reinterpret_cast<unsigned>(part);
    AppendPendingPartArgument(word);
}
void CustomizeShoppingCartScreen::AppendPendingPartArgument(const unsigned& part) {
    RowAllocation state{part};
    platform::RunWithRuntimeCleanup(ConstructRow, ReleaseRow, &state);
    auto* const row = state.block;
    auto* const fields = static_cast<volatile FEShoppingCartItem*>(row);
    fields->name = menu.FindCurrentString(reinterpret_cast<const char*>(NFS_AT(rdata_008B7A34)));
    fields->data = menu.FindCurrentString(reinterpret_cast<const char*>(NFS_AT(rdata_008B7A2C)));
    fields->backing = menu.FindCurrentObject(static_cast<volatile UIWidgetMenu&>(menu).backingPrefix);
    fields->image = Named<void* NFS_THISCALL(void*, const char*)>(&FindImage_573d10)(this,
        reinterpret_cast<const char*>(NFS_AT(rdata_008B7A20)));
    fields->amount = menu.FindCurrentString(reinterpret_cast<const char*>(NFS_AT(rdata_008B7A14)));
    auto* const source = static_cast<volatile UIWidgetMenu*>(&menu);
    fields->xWord = Word(source->nextX);
    fields->yWord = Word(source->nextY);
    fields->nameWidth = Word(source->nameWidth);
    fields->nameHeight = Word(source->nameHeight);
    fields->dataWidth = Word(source->dataWidth);
    fields->dataHeight = Word(source->dataHeight);
    fields->dataXWord = Word(source->dataOriginX);
    fields->dataYWord = Word(source->dataOriginY);
    void* const tail = source->itemTail;
    void* const head = &menu.itemHead;
    void* const node = &row->next;
    At<void*>(tail, 0) = node;
    At<void*>(head, 4) = node;
    fields->next = head;
    fields->previous = tail;
    source->nextRowIndex = source->nextRowIndex + 1u;
    CodeAt<Plain>(0x00573e70u)(this);
    row->Show();
    row->Refresh();
    row->Layout();
    float x, y, width, height;
    Named<Measure>(&ElementOrigin_514fd0)(fields->data, &x, &y);
    Named<Measure>(&ElementExtent_515520)(fields->data, &width, &height);
    const long double sum = static_cast<long double>(width) + x;
    const long double gap = static_cast<long double>(std::bit_cast<float>(static_cast<unsigned>(fields->xWord))) - sum;
    fields->dataInset = static_cast<float>(__builtin_fabsl(gap));
}

void CustomizeShoppingCartScreen::ResetSelection() {
    void* node = Element(NFS_OBJ(carCustomizationStorage, .manager.field_1b4));
    for (;;) {
        void* const last = Element(NFS_OBJ(carCustomizationStorage, .manager.field_1b8));
        if (node == Element(At<void*>(last, 4))) break;
        if (At<unsigned char>(node, 0x14) != 0) At<unsigned char>(node, 0x14) = 0;
        node = Element(At<void*>(node, 4));
    }
    void* const head = &menu.itemHead;
    void* item = Element(static_cast<volatile UIWidgetMenu&>(menu).itemHead);
    while (item != reinterpret_cast<void*>(reinterpret_cast<unsigned>(head) - 4u)) {
        auto* const row = static_cast<volatile FEShoppingCartItem*>(item);
        const unsigned script = At<unsigned char>(row->pendingPart, 0x14) != 0 ? 0xe6361f46u : 0x77cdc4e9u;
        ::nfs::frontend::FEObject::SelectScriptByHash(
            reinterpret_cast<::nfs::frontend::FEObject*>(row->image), script, 1);
        Slot<Plain>(item, 0xc)(item);
        item = Element(row->next);
    }
}
void CustomizeShoppingCartScreen::ToggleSelectedPart() {
    auto* const fields = static_cast<volatile CustomizeShoppingCartScreen*>(this);
    auto* const anchor = static_cast<volatile FEShoppingCartItem*>(fields->menu.selectedItem);
    if (anchor == nullptr) return;
    void* const node = anchor->pendingPart;
    if (node != nullptr) {
        At<unsigned char>(node, 0x14) = At<unsigned char>(node, 0x14) == 0 ? 1 : 0;
        void* const item = At<void*>(node, 0xc);
        if (item != nullptr) {
            const unsigned kind = At<unsigned>(item, 0x10);
            if (kind == 0x71u || kind == 0x72u || kind == 0x69u || kind == 0x6au) {
                CarCustomizeManager::Instance()->TogglePairedStyleParts();
                At<unsigned char>(node, 0x14) = At<unsigned char>(node, 0x14) == 0 ? 1 : 0;
            }
        }
    }
    auto* const again = static_cast<volatile FEShoppingCartItem*>(fields->menu.selectedItem);
    void* const current = again->pendingPart;
    const unsigned script = At<unsigned char>(current, 0x14) != 0 ? 0xe6361f46u : 0x77cdc4e9u;
    SelectEntryByKey(again->image, OpaqueAt<const void>(script), 1);
    void* const target = fields->menu.selectedItem;
    Slot<Plain>(target, 0xc)(target);
}
void CustomizeShoppingCartScreen::PublishCounts() {
    if (::nfs::frontend::customization_mode::IsPerformance() != 0) {
        const unsigned* const codes =
            ::nfs::OpaqueAt<const unsigned>(NFS_LOCATION_ADDRESS(kFirstCodes));
        const unsigned* const categories =
            ::nfs::OpaqueAt<const unsigned>(NFS_LOCATION_ADDRESS(kFirstCategories));
        for (unsigned index = 0u; index < 7u; ++index) {
            void* const entry = ::nfs::Named<EntryOfFn>(&::nfs::frontend::FindRow_7aec50)(
                kRegistry, codes[index]);
            const unsigned taken = Taken(entry);
            Publish(this, static_cast<int>(index) + 1, entry,
                    Count(categories[index]) - taken);
        }
        return;
    }

    if (::nfs::frontend::customization_mode::IsParts() != 0) {
        const unsigned* const codes =
            ::nfs::OpaqueAt<const unsigned>(NFS_LOCATION_ADDRESS(kSecondCodes));
        const unsigned* const categories =
            ::nfs::OpaqueAt<const unsigned>(NFS_LOCATION_ADDRESS(kSecondCategories));
        for (unsigned index = 0u; index < 5u; ++index) {
            void* const entry = Entry(codes[index]);
            const unsigned taken = Taken(entry);
            Publish(this, static_cast<int>(index) + 1, entry,
                    Count(categories[index]) - taken);
        }
        MarkChild(this, 0x47df0e22u);
        MarkChild(this, 0x47df0e23u);
        return;
    }
    void* const first = Entry(0x4du);
    const unsigned firstTaken = Taken(first);
    Publish(this, 1, first, Count(0xeu) - firstTaken);
    unsigned taken = TakenCode(0x53u);
    taken += TakenCode(0x5bu);
    taken += TakenCode(0x63u);
    taken += TakenCode(0x64u);
    taken += TakenCode(0x65u);
    taken += TakenCode(0x66u);
    taken += TakenCode(0x67u);
    taken += TakenCode(0x68u);
    taken += TakenCode(0x6bu);
    taken += TakenCode(0x6cu);
    taken += TakenCode(0x6du);
    taken += TakenCode(0x6eu);
    taken += TakenCode(0x6fu);
    taken += TakenCode(0x70u);
    taken += TakenCode(0x73u);
    const unsigned last = TakenCode(0x7bu);
    Publish(this, 2, first, Count(0xfu) - last - taken);

    void* const third = Entry(0x4cu);
    const unsigned thirdTaken = Taken(third);
    Publish(this, 3, third, Count(0x10u) - thirdTaken);

    void* const fourth = Entry(0x84u);
    const unsigned fourthTaken = Taken(fourth);
    Publish(this, 4, fourth, Count(0xdu) - fourthTaken);

    MarkChild(this, 0x47df0e21u);
    MarkChild(this, 0x47df0e22u);
    MarkChild(this, 0x47df0e23u);
}

bool CustomizeShoppingCartScreen::CanAfford() {
    if ((At<unsigned char>(NFS_OBJ(bss_0091CF90, .field_00), 0x12c) & 1u) == 0 &&
        Global<unsigned char>(NFS_AT(bss_009B9E8D)) == 0) return true;
    if (::nfs::frontend::customization_mode::IsBackRoom() != 0) return true;
    const int cash = At<int>(At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10), 0xb4);
    const int cost = static_cast<CarCustomizeManager*>(kRegistry)->PendingPartsCost(2);
    return cost <= cash;
}
}  // namespace nfs::frontend
