#include "game/frontend/garage/customization_cart_detail.h"
#include "game/frontend/garage/car_render_record_index.h"
#include "game/frontend/garage/customization_state_detail.h"
#include "game/frontend/garage/customize_screen.h"

namespace nfs::frontend {
void* NFS_THISCALL ElementForIndex_56f250(void*, unsigned, unsigned);
}
namespace nfs::stl {
unsigned NFS_THISCALL RingPositionOf(const void*, const void*);
void* NFS_THISCALL RingNodeAt_45d380(void*, unsigned);
}

namespace nfs::frontend {
namespace {
using namespace customization_state;
using customization_cart::PendingPartCarrier;

struct QueuedPart {
    CarCustomizeManager* manager;
    SelectablePartRecord record;
    bool armed;

    static void Submit(void* data) {
        auto& request = *static_cast<QueuedPart*>(data);
        request.manager->ReplacePendingPart(&request.record);
        request.armed = false;
    }

    static void Unwind(void* data) {
        auto& request = *static_cast<QueuedPart*>(data);
        if (request.armed) {
            request.armed = false;
            SelectablePartRecord::RestoreBaseDispatchStorage(&request.record);
        }
    }
};

bool IsPairedStyle(unsigned code) {
    return code == 0x71u || code == 0x72u || code == 0x69u || code == 0x6au;
}
} // namespace

void CarCustomizeManager::QueuePart(unsigned code) {
    QueuedPart request;
    request.manager = this;
    request.record.Initialize(nullptr, code, 0);
    request.armed = true;
    platform::RunWithRuntimeCleanup(&QueuedPart::Submit, &QueuedPart::Unwind, &request);
}

void CarCustomizeManager::QueueAvailablePart(unsigned code) {
    QueueAvailablePartIncoming(&code);
}

void CarCustomizeManager::QueueAvailablePartIncoming(const volatile unsigned* argument) {
    void* const database = CurrentDatabase();
    void* const car = View(this)->field_4;
    void* const record = RecordAt_56f100(database, At<unsigned char>(car, 0x10));
    // Native 7B7051 reads the actual code only after the record callback.
    const unsigned code = argument[0];
    void* const currentCar = View(this)->field_4;
    const unsigned kind = FindCarRenderRecordIndex(currentCar);
    if (ElementForIndex_56f250(record, kind, code) != nullptr) {
        QueuePart(code);
    }
}

void CarCustomizeManager::TogglePairedStyleParts() {
    void* const head = reinterpret_cast<void*>(reinterpret_cast<unsigned>(this) + 0x1b4u);
    const int count = __builtin_bit_cast(int, stl::RingPositionOf(head, nullptr));
    for (int index = 0; index < count; ++index) {
        void* const link = stl::RingNodeAt_45d380(head, static_cast<unsigned>(index));
        if (link == nullptr) {
            continue;
        }
        auto* const carrier = reinterpret_cast<volatile PendingPartCarrier*>(
            reinterpret_cast<unsigned>(link) - 4u);
        if (carrier == nullptr) {
            continue;
        }
        SelectablePartRecord* const selected = carrier->selected;
        if (selected != nullptr && IsPairedStyle(
                static_cast<volatile SelectablePartRecord*>(selected)->code)) {
            carrier->marked = carrier->marked == 0 ? 1 : 0;
        }
    }
}

void CustomizeScreen::QueueSelectedCategoryParts() {
    auto* const fields = static_cast<volatile CustomizeScreen*>(this);
    auto* const selected = static_cast<volatile CustomizeMainOption*>(fields->menu.scroller.selected);
    const unsigned code = selected->combinedKey & 0xffffu;
    const unsigned category = fields->category;
    auto* const manager = CarCustomizeManager::Instance();
    if (category == 0x503u || category == 0x504u) {
        const unsigned index = code - 0x601u;
        if (index <= 5u) {
            manager->QueueAvailablePart((category == 0x503u ? 0x63u : 0x6bu) + index);
        }
        return;
    }
    if (category != 0x803u) {
        return;
    }
    switch (code) {
    case 0x501u:
        manager->QueueAvailablePart(0x53u);
        return;
    case 0x302u:
        manager->QueueAvailablePart(0x4du);
        return;
    case 0x502u:
        manager->QueueAvailablePart(0x5bu);
        return;
    case 0x505u:
        manager->QueueAvailablePart(0x73u);
        return;
    case 0x506u:
        manager->QueueAvailablePart(0x7bu);
        return;
    case 0x306u:
        if (sweep13::Lookup_7a4b80(manager, 0x69u) != nullptr) {
            for (unsigned code = 0x71u; code != 0x73u; ++code) {
                manager->QueuePart(code - 8u);
                manager->QueuePart(code);
            }
        }
        return;
    default:
        return;
    }
}
} // namespace nfs::frontend
