#include "game/frontend/language/package_text.h"
#include "game/init/build_identity.h"
#include "game/frontend/garage/custom_hud_texture_packs.h"
#include "game/frontend/online/room_car_selection_detail.h"
#include "game/frontend/widgets/option_text_datum.h"
#include "game/memory/runtime_memory.h"

namespace nfs::sweep22 { unsigned char AnyKeyCheck_58a9f0(unsigned, unsigned, unsigned); }

namespace nfs::frontend {
using namespace room_car_detail;

void OnlineRoomCarSelection::ClearCars() {
    auto* const head = &cars;
    while (At<Link*>(head, 0) != head) {
        Link* const node = At<Link*>(head, 0);
        Link* const next = At<Link*>(node, 0);
        Link* const previous = At<Link*>(node, 4);
        At<Link*>(previous, 0) = next;
        At<Link*>(next, 4) = previous;
        memory::runtime::Release(node);
    }
}

void OnlineRoomCarSelection::AppendCar(unsigned payload) {
    auto* node = static_cast<CarNode*>(memory::runtime::Allocate(sizeof(CarNode)));
    if (node != nullptr) {
        At<unsigned>(node, 8) = payload;
        At<unsigned char>(node, 0xc) = 0;
    }
    node = Opaque(node);
    Link* const tail = At<Link*>(&cars, 4);
    At<Link*>(tail, 0) = &node->link;
    At<Link*>(&cars, 4) = &node->link;
    At<Link*>(node, 4) = tail;
    At<Link*>(node, 0) = &cars;
}

void OnlineRoomCarSelection::AppendBonusCars() {
    static constexpr unsigned unlocked[] = {
        0x136253, 0x136252, 0x136251, 0x136250, 0x13624f, 0x13624e,
        0x9666, 0x9665, 0x9664, 0x9663, 0x9662, 0x9661, 0x9660, 0x965f,
        0x3a94520, 0xcb6aaf2f, 0x2cf370f0, 0x2cf385b2, 0x34498eb2};
    for (unsigned key : unlocked) {
        if (sweep22::AnyKeyCheck_58a9f0(1, key, 0) != 0) AppendCar(key);
    }
    if (init::BuildIdentity::BlackEditionFlag() == 0) return;
    static constexpr unsigned bonus[] = {
        0x634d1bd2, 0xe1075862, 0x2d642b8, 0x3d3401a, 0x3d8a6d1,
        0x54653c71, 0xe115ead0, 0x54655133, 0x582f21d9, 0x363a1fea};
    for (unsigned key : bonus) AppendCar(key);
}

void OnlineRoomCarSelection::RebuildCars() {
    auto* const fields = static_cast<volatile OnlineRoomCarSelection*>(this);
    CustomHudTexturePacks::Instance().attributeTableIndex = 0;
    ClearCars();
    const unsigned flags = fields->categoryMask;
    fields->carCount = 0;
    if ((flags & 8u) != 0) {
        AppendBonusCars();
    } else {
        fields->database = static_cast<unsigned char*>(At<void*>(Settings(), 0x10)) + 0x414;
        fields->categoryMask = flags | 0xf0000u;
        for (int index = 0; index < 0xc8; ++index) {
            void* const record = RecordAt_56ecf0(fields->database, index);
            if (At<int>(record, 0) == -1) continue;
            if ((BothHalves_56f180(record, fields->categoryMask) & 0xffu) == 0) continue;
            if (sweep22::AnyKeyCheck_58a9f0(7, At<unsigned>(record, 0), 0) == 0) continue;
            // Allocation may call out: the record key is deliberately read afterwards.
            auto* node = static_cast<CarNode*>(memory::runtime::Allocate(sizeof(CarNode)));
            if (node != nullptr) {
                At<unsigned>(node, 8) = At<unsigned>(record, 0);
                At<unsigned char>(node, 0xc) = 0;
            }
            node = Opaque(node);
            Link* const tail = fields->cars.previous;
            At<Link*>(tail, 0) = &node->link;
            fields->cars.previous = &node->link;
            At<Link*>(node, 4) = tail;
            At<Link*>(node, 0) = &cars;
        }
    }
    fields->carCount = stl::RingPositionOf(&cars, nullptr);
    if (fields->cars.next == &cars) return;
    const unsigned category = fields->categoryMask & 0xffffu;
    if (category == 1 || category == 2 || category == 8 || category == 16) {
        using Compare = int(void*, void*);
        stl::SortPass_462830(&cars, CodeAddress<Compare*>(0x007ae450u));
    }
    fields->position = 0;
    fields->selectedCar = fields->cars.next;
}

bool OnlineRoomCarSelection::SelectPayload(unsigned payload) {
    return (SelectPayloadRaw(payload) & 0xffu) != 0;
}

unsigned OnlineRoomCarSelection::SelectPayloadRaw(unsigned payload) {
    auto* const fields = static_cast<volatile OnlineRoomCarSelection*>(this);
    Link* const first = fields->cars.next;
    fields->selectedCar = first;
    fields->position = 0;
    for (;;) {
        Link* const node = fields->selectedCar;
        if (At<unsigned>(node, 8) == payload) return (reinterpret_cast<unsigned>(node) & ~0xffu) | 1u;
        fields->position = fields->position + 1u;
        Link* next = At<Link*>(node, 0);
        if (next == &cars) next = fields->cars.next;
        fields->selectedCar = next;
        if (next == first) return reinterpret_cast<unsigned>(next) & ~0xffu;
    }
}

void OnlineRoomCarSelection::StepCategory(bool forward) {
    auto* const fields = static_cast<volatile OnlineRoomCarSelection*>(this);
    unsigned value = fields->categoryMask & 0xffffu;
    value = forward ? (value == 8 ? 1 : value << 1) : (value == 1 ? 8 : value >> 1);
    fields->categoryMask = value;
    RebuildCars();
}

void OnlineRoomCarSelection::PreviousCategory() { StepCategory(false); }

void OnlineRoomCarSelection::Advance(const volatile unsigned& forward) {
    auto* const fields = static_cast<volatile OnlineRoomCarSelection*>(this);
    const unsigned kind = choices.IndexOfDatum(fields->choices.selectedDatum);
    if (kind == 1) {
        // Native captures this decision once after the classifier, not on each rebuild.
        const bool heldForward = forward != 0;
        do { StepCategory(heldForward); } while (fields->cars.next == &cars);
        Link* const first = fields->cars.next;
        fields->selectedCar = first;
        fields->selectedPayload = At<unsigned>(first, 8);
        RefreshPreview();
    } else if (kind == 2) {
        if (forward != 0) {
            Link* next = At<Link*>(fields->selectedCar, 0);
            if (next == &cars) next = fields->cars.next;
            const unsigned nextPosition = fields->position + 1u;
            const unsigned count = fields->carCount;
            fields->selectedCar = next;
            fields->position = nextPosition;
            if (__builtin_bit_cast(int, nextPosition) >= __builtin_bit_cast(int, count)) fields->position = 0;
        } else {
            Link* previous = At<Link*>(fields->selectedCar, 4);
            if (previous == &cars) previous = fields->cars.previous;
            fields->selectedCar = previous;
            const unsigned previousPosition = fields->position - 1u;
            fields->position = previousPosition;
            if (__builtin_bit_cast(int, previousPosition) < 0) fields->position = fields->carCount - 1u;
        }
        fields->selectedPayload = At<unsigned>(fields->selectedCar, 8);
        RefreshPreview();
    }
    PublishCounters();
}

void OnlineRoomCarSelection::BuildChoiceRows() {
    OptionRows widgets(this);
    static constexpr unsigned keys[] = {0x4b4e3888, 0x4b4e3889};
    for (unsigned key : keys) {
        auto* const row = OptionRow::Allocate();
        auto* widget = static_cast<OptionWidget*>(widgets.FindCalledWidget(key));
        if (widget != nullptr && widget->kind != 2) widget = nullptr;
        OptionRow::AppendWidget(row, widget, false);
        choices.AdoptRow(row);
    }
    const char* const labels[] = {reinterpret_cast<const char*>(NFS_AT(rdata_0089EFD8)),
                                 reinterpret_cast<const char*>(NFS_AT(rdata_0089EFD4))};
    for (const char* label : labels) {
        auto* const datum = OptionTextDatum::Allocate();
        OptionTextDatum::AppendColumn(datum, label);
        choices.PublishDatum(datum, true);
    }
}

void OnlineRoomCarSelection::SelectInitialPayload() {
    auto* const fields = static_cast<volatile OnlineRoomCarSelection*>(this);
    void* const record = SettingsRecord();
    fields->selectedPayload = At<unsigned>(record, 0x10);
    fields->categoryMask = 1;
    RebuildCars();
    if (SelectPayload(fields->selectedPayload)) return;
    for (;;) {
        StepCategory(true);
        if ((fields->categoryMask & 1u) != 0) {
            Link* const first = fields->cars.next;
            fields->position = 0;
            fields->selectedCar = first;
            fields->selectedPayload = At<unsigned>(first, 8);
            return;
        }
        if (SelectPayload(fields->selectedPayload)) return;
    }
}

void OnlineRoomCarSelection::PublishCounters() {
    auto* const fields = static_cast<volatile OnlineRoomCarSelection*>(this);
    using Store = int(const char*, unsigned, const char*, ...);
    const char* const format = reinterpret_cast<const char*>(NFS_AT(rdata_0089D748, 0x1c));
    const unsigned index = fields->position + 1u;
    ::nfs::frontend::FormatPackageText(fields->base.packageName, 0x6f25a248u, format, index);
    const unsigned count = fields->carCount;
    ::nfs::frontend::FormatPackageText(fields->base.packageName, 0xb2037bdcu, format, count);
}

void OnlineRoomCarSelection::Setup() {
    const StatisticsArguments arguments{
        static_cast<volatile OnlineRoomCarSelection*>(this)->base.packageName,
        &secondStat, &firstStat, &thirdStat};
    InitializeStatistics(arguments);
    BuildChoiceRows();
    SelectInitialPayload();
    PublishCounters();
    RefreshPreview();
}
} // namespace nfs::frontend
