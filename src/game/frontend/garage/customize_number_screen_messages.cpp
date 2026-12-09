#include "game/frontend/garage/state_storage.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/garage/car_render_record_index.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "game/frontend/garage/customize_number_screen.h"
#include "game/frontend/garage/selectable_part_record.h"

#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
void ExitShoppingCart_7a60e0();
void QueueScreen_7a60b0(unsigned);
}
namespace nfs::frontend {
namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template<class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
using Test = int NFS_THISCALL(void*, int);
using Copy = NumberPartRecord* NFS_THISCALL(void*, void*);
using Record = void* NFS_THISCALL(void*, unsigned);
using Part = int NFS_THISCALL(void*, int, int);
using Queue = void NFS_THISCALL(void*, const void*, unsigned, int, int);
using Button = void(unsigned, unsigned);
using DeleteEntry = void NFS_THISCALL(void*, int);
void* Garage() { return reinterpret_cast<void*>(NFS_AT(carCustomizationStorage)); }
NumberPartRecord* Behind(void* link) {
    return link ? reinterpret_cast<NumberPartRecord*>(reinterpret_cast<unsigned>(link) - 4u) : nullptr;
}
void AddRecord(NumberPartRecord* record) {
    static_cast<CarCustomizeManager*>(Garage())->ReplacePendingPart(
        reinterpret_cast<SelectablePartRecord*>(record));
}
void DeleteRecord(NumberPartRecord* record) {
    auto* const fields = static_cast<volatile NumberPartRecord*>(record);
    auto* const table = reinterpret_cast<DeleteEntry* const volatile*>(fields->table);
    table[0](record, 1);
}
bool Selected(NumberPartRecord* record) {
    const unsigned flags = static_cast<volatile NumberPartRecord*>(record)->flags;
    return (flags & 0xf0u) == 0x20u;
}
void ClearSelected(NumberPartRing& ring) {
    NumberPartRecord* const end = Behind(&ring);
    NumberPartRecord* record = Behind(static_cast<volatile NumberPartRing*>(&ring)->next);
    while (record != end) {
        auto* const row = static_cast<volatile NumberPartRecord*>(record);
        if (Selected(record)) {
            row->flags = row->flags & 0xfu;
            return;
        }
        record = Behind(row->next);
    }
}
bool MatchesCarPart(NumberPartRecord* row, int slot, bool carFirst) {
    // The left second lookup captures car before world; the other three do not.
    void* car;
    void* profile;
    if (!carFirst) {
        void* const world = Global<void*>(NFS_AT(bss_0091CF90));
        profile = At<void*>(world, 0x10);
        car = Global<void*>(NFS_AT(carCustomizationStorage, 4));
    } else {
        car = Global<void*>(NFS_AT(carCustomizationStorage, 4));
        void* const world = Global<void*>(NFS_AT(bss_0091CF90));
        profile = At<void*>(world, 0x10);
    }
    void* const handle = static_cast<volatile NumberPartRecord*>(row)->part;
    const unsigned index = At<unsigned char>(car, 0x10);
    void* const database = reinterpret_cast<void*>(reinterpret_cast<unsigned>(profile) + 0x414u);
    void* const record = CodeAt<Record>(0x0056f100u)(database, index);
    const int held = FindCarRenderRecordIndex(Global<void*>(NFS_AT(carCustomizationStorage, 4)));
    return reinterpret_cast<int>(handle) == CodeAt<Part>(0x0056f250u)(record, held, slot);
}
void MarkFitted(NumberPartRing& ring, int first, int second) {
    NumberPartRecord* record = Behind(static_cast<volatile NumberPartRing*>(&ring)->next);
    while (record != Behind(&ring)) {
        if (MatchesCarPart(record, first, false) || MatchesCarPart(record, second, second == 0x6a)) {
            auto* const row = static_cast<volatile NumberPartRecord*>(record);
            row->flags = (row->flags & 0xfu) | 0x10u;
        }
        record = Behind(static_cast<volatile NumberPartRecord*>(record)->next);
    }
}
void DropFitted() {
    NumberPartRecord* record = Behind(Global<void*>(NFS_AT(carCustomizationStorage, 0x1b4)));
    NumberPartRecord* const last = Behind(Global<void*>(NFS_AT(carCustomizationStorage, 0x1b8)));
    if (record == nullptr) return;
    for (;;) {
        auto* const row = static_cast<volatile NumberPartRecord*>(record);
        NumberPartRecord* const next = Behind(row->next);
        const int kind = At<int>(row->part, 0x10);
        if (kind == 0x71 || kind == 0x72 || kind == 0x69 || kind == 0x6a) {
            void* const previous = row->previous;
            void* const after = row->next;
            *static_cast<void* volatile*>(previous) = after;
            reinterpret_cast<void* volatile*>(after)[1] = previous;
            DeleteRecord(record);
            Global<unsigned>(NFS_AT(carCustomizationStorage, 0x1bc)) = Global<unsigned>(NFS_AT(carCustomizationStorage, 0x1bc)) - 1u;
        }
        if (record == last || next == nullptr) return;
        record = next;
    }
}
struct FitState {
    NumberPartRecord record;
    volatile bool armed = false;
};
void ReleaseFitRecord(void* payload) {
    auto& state = *static_cast<FitState*>(payload);
    if (state.armed) {
        state.armed = false;
        SelectablePartRecord::RestoreBaseTable(state.record.table);
    }
}
void AddDefaults(void* payload) {
    auto& state = *static_cast<FitState*>(payload);
    auto* const row = static_cast<volatile NumberPartRecord*>(&state.record);
    row->table = NFS_AT(rdata_008B7518);
    row->part = nullptr;
    row->slot = 0x71;
    row->key = 0;
    row->kind = 7;
    row->unk_1c = 0;
    row->flags = 1;
    row->cost = 0;
    row->unk_28 = 0;
    state.armed = true;
    AddRecord(&state.record);
    row->slot = 0x72;
    AddRecord(&state.record);
    row->slot = 0x69;
    AddRecord(&state.record);
    row->slot = 0x6a;
    AddRecord(&state.record);
    state.armed = false;
}
void Fit(CustomizeNumberScreen* self) {
    auto* const fields = static_cast<volatile CustomizeNumberScreen*>(self);
    if (CodeAt<Test>(0x007a4b80u)(Garage(), 0x71) != 0) {
        self->ClearMarkedSelections();
        FitState state;
        platform::RunWithRuntimeCleanup(AddDefaults, ReleaseFitRecord, &state);
    } else if (Selected(fields->selectedLeft) || Selected(fields->selectedRight)) {
        self->ClearMarkedSelections();
        DropFitted();
    }
    fields->leftDigit = -1;
    fields->rightDigit = -1;
    fields->selectedLeft = Behind(fields->leftParts.next);
    fields->selectedRight = Behind(fields->rightParts.next);
}
void Install(CustomizeNumberScreen* self) {
    auto* const fields = static_cast<volatile CustomizeNumberScreen*>(self);
    self->ClearMarkedSelections();
    auto* left = static_cast<volatile NumberPartRecord*>(fields->selectedLeft);
    left->flags = left->flags | 0x20u;
    auto* right = static_cast<volatile NumberPartRecord*>(fields->selectedRight);
    right->flags = right->flags | 0x20u;
    AddRecord(fields->selectedLeft);
    AddRecord(fields->selectedRight);
    NumberPartRecord* first = nullptr;
    if (void* const block = ::nfs::memory::runtime::Allocate(0x2c))
        first = CodeAt<Copy>(0x007a9e60u)(block, fields->selectedLeft);
    NumberPartRecord* second = nullptr;
    if (void* const block = ::nfs::memory::runtime::Allocate(0x2c))
        second = CodeAt<Copy>(0x007a9e60u)(block, fields->selectedRight);
    auto* const firstFields = static_cast<volatile NumberPartRecord*>(first);
    auto* const secondFields = static_cast<volatile NumberPartRecord*>(second);
    firstFields->cost = 0;
    secondFields->cost = 0;
    firstFields->flags = (firstFields->flags & 0xfu) | 0x20u;
    secondFields->flags = (secondFields->flags & 0xfu) | 0x20u;
    firstFields->slot = 0x69;
    secondFields->slot = 0x6a;
    AddRecord(first);
    AddRecord(second);
    DeleteRecord(first);
    DeleteRecord(second);
}
void Compare(CustomizeNumberScreen* self) {
    auto* const fields = static_cast<volatile CustomizeNumberScreen*>(self);
    if (fields->leftDigit == -1 || fields->rightDigit == -1) return;
    NumberPartRecord* const first = fields->selectedLeft;
    if (first == nullptr) return;
    NumberPartRecord* const second = fields->selectedRight;
    if (second == nullptr) return;
    const unsigned flags = static_cast<volatile NumberPartRecord*>(first)->flags;
    if ((flags & 0xfu) == 2 && (static_cast<volatile NumberPartRecord*>(second)->flags & 0xfu) == 2) {
        self->details.SelectRecordState(1);
        return;
    }
    if ((flags & 0x20u) != 0 && (static_cast<volatile NumberPartRecord*>(second)->flags & 0x20u) != 0) {
        self->details.SelectRecordState(2);
        return;
    }
    if ((flags & 0x10u) != 0 && (static_cast<volatile NumberPartRecord*>(second)->flags & 0x10u) != 0) {
        self->details.SelectRecordState(3);
        return;
    }
    const char* const package = static_cast<const char*>(fields->base.packageName);
    PostScreenEvent(
        Global<void*>(NFS_AT(publishedFrontendController)), reinterpret_cast<void*>(0x91dfdf84u),
        package, 0xff);
}
}  // namespace
void CustomizeNumberScreen::HandleMessage(unsigned message) {
    auto* const fields = static_cast<volatile CustomizeNumberScreen*>(this);
    switch (message) {
    case 0x5a928018u:
        if (CodeAt<Test>(0x007aec00u)(Garage(), 0x69) == 0 && CodeAt<Test>(0x007aec00u)(Garage(), 0x6a) == 0) {
            ClearSelected(leftParts);
            ClearSelected(rightParts);
        }
        break;
    case 0x406415e3u: Compare(this); return;
    case 0x35f8620bu: {
        const unsigned target = reinterpret_cast<unsigned>(fields->base.packageName);
        fields->details.heldStateEnabled = 1;
        CodeAt<Button>(0x00515e90u)(target, 0x2a08ba92u);
        return;
    }
    case 0x72619778u: Step(1); return;
    case 0x911c0a4bu: Step(-1); return;
    case 0x911ab364u: {
        const void* const name = Global<const void*>(NFS_AT(data_00905EA8));
        Global<unsigned char>(NFS_AT(bss_009B9EB1)) = 0;
        const unsigned category = fields->category;
        const unsigned subcategory = fields->subcategory;
        const unsigned packed = (category << 16) | subcategory;
        ::nfs::frontend::ScreenPackageStack::SwitchAs<Queue>(Global<void*>(NFS_AT(publishedFrontendController)), name, packed, 0, 0);
        return;
    }
    case 0xb5af2461u:
        Named<void(unsigned)>(&QueueScreen_7a60b0)(reinterpret_cast<unsigned>(fields->base.packageName));
        return;
    case 0x9120409eu:
    case 0xb5971bf1u: {
        const bool shown = fields->leftActive == 0;
        fields->leftActive = shown;
        CodeAt<Button>(0x00515e90u)(reinterpret_cast<unsigned>(fields->base.packageName), shown ? 0x2a08ba92u : 0x1a88dc05u);
        break;
    }
    case 0x91dfdf84u: Install(this); break;
    case 0xc519bfbfu: {
        Global<int>(NFS_AT(data_00905E38)) = fields->rightDigit;
        Global<int>(NFS_AT(bss_009B9E84)) = fields->leftDigit;
        const unsigned subcategory = fields->subcategory;
        const unsigned category = fields->category;
        void* const car = Global<void*>(NFS_AT(carCustomizationStorage, 4));
        Global<unsigned>(NFS_AT(bss_009B9E80)) = (subcategory << 16) | category;
        const char* const package = fields->base.packageName;
        Global<unsigned>(NFS_AT(data_00905E34)) = reinterpret_cast<unsigned>(package);
        void* const manager = Global<void*>(NFS_AT(publishedFrontendController));
        Global<unsigned char>(NFS_AT(bss_009B9EB1)) = 1;
        ::nfs::frontend::ScreenPackageStack::SwitchAs<Queue>(manager, reinterpret_cast<const void*>(NFS_AT(rdata_0089EB50)), reinterpret_cast<unsigned>(car), 0, 0);
        return;
    }
    case 0xcf91aacdu:
        MarkFitted(leftParts, 0x69, 0x6a);
        MarkFitted(rightParts, 0x71, 0x72);
        Named<void()>(&ExitShoppingCart_7a60e0)();
        return;
    case 0xc519bfc3u: Fit(this); break;
    default: return;
    }
    Refresh();
}
}  // namespace nfs::frontend
