#include "game/frontend/garage/state_storage.h"
#include "game/car/original_data/car_resource_slots.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/garage/car_render_record_index.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "game/memory/pools/pooled_list_nodes.h"
#include "game/frontend/screens/car_part_browser_screen.h"

#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::str {
char* CopyN(char*, const char*, unsigned);
unsigned Hash(const char*);
}
namespace nfs::car {
const char* NameForId_73a110(int);
void* FindStage_739940(void*);
}
namespace nfs::stl {
void* NFS_THISCALL ListLinkTail(void*, unsigned);
}
namespace nfs::frontend {
void* NFS_THISCALL RecordAt_56f100(void*, unsigned char);
void* NFS_THISCALL ElementForIndex_56f250(void*, unsigned, unsigned);
void* NFS_THISCALL Lookup_739860(const void*);
}

namespace nfs::frontend {
namespace {
template<class T>
volatile T& Field(const void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(object) + offset);
}

template<class T>
volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

void* CurrentDatabase() {
    void* const settings = Global<void*>(NFS_AT(bss_0091CF90));
    return reinterpret_cast<void*>(
        reinterpret_cast<unsigned>(Field<void*>(settings, 0x10)) + 0x414u);
}

volatile BrowserLabelRow* Label(BrowserNode* node) {
    return reinterpret_cast<volatile BrowserLabelRow*>(node);
}

struct FilterConstruction {
    CarPartBrowserScreen* screen;
    BrowserLabelRow* volatile pending = nullptr;
    volatile int credit = -1;
};

void ReleasePending(void* payload) {
    auto& state = *static_cast<FilterConstruction*>(payload);
    const int credit = state.credit;
    if (credit < 0) {
        return;
    }
    state.credit = -1;
    if (credit == 0) {
        CodeAt<void(void*)>(0x00652b00u)(state.pending);
    } else {
        using Release = void(void*, const void*, unsigned);
        ::nfs::memory::runtime::Release(state.pending);
    }
}

BrowserLabelRow* AllocateRow(FilterConstruction& state, int credit) {
    state.pending = static_cast<BrowserLabelRow*>(::nfs::memory::runtime::Allocate(0x4c));
    state.credit = credit;
    return state.pending;
}

void AppendRow(FilterConstruction& state, volatile BrowserRing& ring,
               BrowserLabelRow* row, bool finalRow) {
    auto* const node = reinterpret_cast<BrowserNode*>(row);
    auto* const sentinel = reinterpret_cast<BrowserNode*>(const_cast<BrowserRing*>(&ring));
    BrowserNode* const previous = ring.last;
    static_cast<volatile BrowserNode*>(previous)->next = node;
    ring.last = node;
    if (!finalRow) {
        state.credit = -1;
        static_cast<volatile BrowserLabelRow*>(row)->previous = previous;
        static_cast<volatile BrowserLabelRow*>(row)->next = sentinel;
    } else {
        static_cast<volatile BrowserLabelRow*>(row)->next = sentinel;
        static_cast<volatile BrowserLabelRow*>(row)->previous = previous;
    }
}

void BuildFilters(void* payload) {
    auto& state = *static_cast<FilterConstruction*>(payload);
    auto* const self = state.screen;
    auto* const fields = static_cast<volatile CarPartBrowserScreen*>(self);
    BrowserLabelRow* row = AllocateRow(state, 0);
    if (row != nullptr) {
        str::CopyN(row->text, reinterpret_cast<const char*>(NFS_AT(rdata_008B7AC8)), 0x40);
        static_cast<volatile BrowserLabelRow*>(row)->id = 0;
    }
    AppendRow(state, fields->carOptions, row, false);

    for (unsigned offset = 0; offset < 0x4440; offset += 0xd0) {
        const unsigned base = Global<unsigned>(NFS_AT(bss_009B09D8));
        void* const record = reinterpret_cast<void*>(base + offset);
        if (record == nullptr) {
            continue;
        }
        row = AllocateRow(state, 1);
        if (row != nullptr) {
            const unsigned id = Field<unsigned>(record, 0x50);
            str::CopyN(row->text, static_cast<const char*>(record), 0x40);
            static_cast<volatile BrowserLabelRow*>(row)->id = id;
        }
        AppendRow(state, fields->carOptions, row, false);
    }
    fields->currentCarOption = fields->carOptions.first;

    for (int id = 0; id < 0x8b; ++id) {
        row = AllocateRow(state, 2);
        if (row != nullptr) {
            const char* const name = car::NameForId_73a110(id);
            str::CopyN(row->text, name, 0x40);
            static_cast<volatile BrowserLabelRow*>(row)->id = static_cast<unsigned>(id);
        }
        AppendRow(state, fields->lookupOptions, row, false);
    }
    BrowserNode* selected = nullptr;
    BrowserNode* cursor = fields->lookupOptions.first;
    auto* const sentinel = reinterpret_cast<BrowserNode*>(&self->lookupOptions);
    if (cursor != sentinel) {
        const unsigned wanted = Global<unsigned>(NFS_AT(bss_009B9EB8));
        do {
            if (Label(cursor)->id == wanted) {
                selected = cursor;
                break;
            }
            cursor = static_cast<volatile BrowserNode*>(cursor)->next;
        } while (cursor != sentinel);
    }
    fields->currentLookupOption = selected;
    row = AllocateRow(state, 3);
    if (row != nullptr) {
        str::CopyN(row->text, reinterpret_cast<const char*>(NFS_AT(rdata_008B7AB8)), 0x40);
        static_cast<volatile BrowserLabelRow*>(row)->id = 0;
    }
    AppendRow(state, fields->partOptions, row, true);
    fields->currentPartOption = fields->partOptions.first;
    state.credit = -1;
}
}  // namespace

void CarPartBrowserScreen::BuildFilterLists() {
    FilterConstruction state{this};
    platform::RunWithRuntimeCleanup(BuildFilters, ReleasePending, &state);
}

void CarPartBrowserScreen::RebuildPartList() {
    auto* const fields = static_cast<volatile CarPartBrowserScreen*>(this);
    void* const database = CurrentDatabase();
    BrowserNode* const carNode = fields->currentCar;
    const unsigned handle = static_cast<volatile BrowserNode*>(carNode)->carHandle;
    using FindRecord = void* NFS_THISCALL(void*, unsigned);
    void* const record = CodeAt<FindRecord>(0x0056ecc0u)(database, handle);
    if (Field<unsigned char>(record, 0x10) == 0xff) {
        return;
    }
    auto* const sentinel = reinterpret_cast<BrowserNode*>(&parts);
    BrowserNode* first = fields->parts.first;
    while (first != sentinel) {
        BrowserNode* const node = fields->parts.first;
        BrowserNode* const next = static_cast<volatile BrowserNode*>(node)->next;
        BrowserNode* const previous = static_cast<volatile BrowserNode*>(node)->previous;
        static_cast<volatile BrowserNode*>(previous)->next = next;
        static_cast<volatile BrowserNode*>(next)->previous = previous;
        memory::PooledListNodes::Release(node);
        first = fields->parts.first;
    }
    const unsigned index = Label(fields->currentLookupOption)->id;
    (void)CodeAt<unsigned(unsigned)>(0x00739680u)(index);
    (void)str::Hash(reinterpret_cast<const char*>(NFS_AT(rdata_008B7AB8)));
    const unsigned rank = FindCarRenderRecordIndex(record);
    using First = void* NFS_THISCALL(void*, unsigned, unsigned, int, int);
    using Next = void* NFS_THISCALL(void*, void*, unsigned, unsigned, int, int);
    void* const entryOwner = reinterpret_cast<void*>(NFS_AT(carPartTableCatalog));
    void* entry = CodeAt<First>(0x00747e10u)(entryOwner, rank, index, 0, -1);
    while (entry != nullptr) {
        stl::ListLinkTail(&parts, reinterpret_cast<unsigned>(entry));
        entry = CodeAt<Next>(0x00747e30u)(entryOwner, entry, rank, index, 0, -1);
    }
    BrowserNode* cursor = fields->parts.first;
    fields->currentPart = cursor;
    while (cursor != sentinel) {
        void* const searchDatabase = CurrentDatabase();
        void* const owner = Global<void*>(NFS_AT(carCustomizationStorage, 4));
        void* const wanted = static_cast<volatile BrowserNode*>(cursor)->part;
        const unsigned char recordIndex = Field<unsigned char>(owner, 0x10);
        void* const group = RecordAt_56f100(searchDatabase, recordIndex);
        void* const freshOwner = Global<void*>(NFS_AT(carCustomizationStorage, 4));
        const unsigned currentRank = FindCarRenderRecordIndex(freshOwner);
        void* const found = ElementForIndex_56f250(group, currentRank, index);
        if (wanted == found) {
            fields->currentPart = cursor;
            break;
        }
        cursor = static_cast<volatile BrowserNode*>(cursor)->next;
    }
    void* const garage = reinterpret_cast<void*>(NFS_AT(carCustomizationStorage));
    static_cast<CarCustomizeManager*>(garage)->RefreshGarage();
    void* const freshSettings = Global<void*>(NFS_AT(bss_0091CF90));
    BrowserNode* const settledCar = fields->currentCar;
    void* const freshDatabase = reinterpret_cast<void*>(
        reinterpret_cast<unsigned>(Field<void*>(freshSettings, 0x10)) + 0x414u);
    const unsigned settledHandle = static_cast<volatile BrowserNode*>(settledCar)->carHandle;
    void* const settled = CodeAt<FindRecord>(0x0056ecc0u)(freshDatabase, settledHandle);
    if (Field<unsigned char>(settled, 0x10) == 0xff) {
        return;
    }
    if (fields->parts.first == sentinel) {
        return;
    }
    void* const chosen = static_cast<volatile BrowserNode*>(fields->currentPart)->part;
    (void)car::FindStage_739940(Lookup_739860(chosen));
    const unsigned freshIndex = Label(fields->currentLookupOption)->id;
    static_cast<CarCustomizeManager*>(garage)->PublishPart(freshIndex, chosen);
}
}  // namespace nfs::frontend
