#include "game/memory/runtime_memory.h"
#include "game/frontend/garage/customization_parts_screen.h"

#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
namespace {
using Word __attribute__((may_alias)) = unsigned;
using First = void* NFS_THISCALL(void*);
using End = bool NFS_THISCALL(void*, void*);
template <class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
template <class Fn> Fn* Slot(void* object, unsigned offset) {
    void* const table = At<void*>(object, 0);
    return At<Fn*>(table, offset);
}
CustomizationPartRow* Next(volatile CustomizationPartRow* row) {
    void* const link = row->item.next;
    return link == nullptr ? nullptr : reinterpret_cast<CustomizationPartRow*>(
        reinterpret_cast<unsigned>(link) - 4u);
}
struct Append {
    CustomizationPartsScreen* screen;
    const unsigned& record;
    const unsigned& key;
    void* const& payload;
    void* const& secondaryPayload;
    const unsigned& option;
    const unsigned& flag;
    CustomizationPartRow* volatile block = nullptr;
    volatile bool armed = false;
};
void ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Append*>(payload);
    if (state.armed) {
        state.armed = false;
        ::nfs::memory::runtime::Release(state.block);
    }
}
void AppendRow(void* payload) {
    auto& state = *static_cast<Append*>(payload);
    state.block = static_cast<CustomizationPartRow*>(::nfs::memory::runtime::Allocate(0x54));
    CustomizationPartRow* const row = state.block;
    state.armed = true;
    if (row != nullptr) {
        void* const secondary = static_cast<void* const volatile&>(state.secondaryPayload);
        void* const first = static_cast<void* const volatile&>(state.payload);
        const unsigned key = static_cast<const volatile unsigned&>(state.key);
        row->item.Initialize(key, first, secondary);
        const unsigned record = static_cast<const volatile unsigned&>(state.record);
        const unsigned option = static_cast<const volatile unsigned&>(state.option);
        auto* const fields = static_cast<volatile CustomizationPartRow*>(row);
        fields->item.table = NFS_AT(rdata_008B7518, 0x58);
        fields->record = reinterpret_cast<void*>(record);
        fields->optionWord = option;
    }
    state.armed = false;
    state.screen->menu.AppendOption(row);
    const unsigned char flag = *reinterpret_cast<const volatile unsigned char*>(&state.flag);
    static_cast<volatile CustomizationPartRow*>(row)->item.unk_22[0] = flag;
}
}  // namespace

void* NFS_THISCALL CustomizationPartsScreen::SelectedRecord(CustomizationPartsScreen* self) {
    auto* const selected = static_cast<volatile CustomizationPartRow*>(
        static_cast<volatile CustomizationPartsScreen*>(self)->menu.scroller.panel.selected);
    return selected->record;
}
void* CustomizationPartsScreen::FindMarkedRecord() {
    void* const list = &menu.scroller;
    auto* row = static_cast<CustomizationPartRow*>(Slot<First>(list, 0x14)(list));
    while (!Slot<End>(list, 0x20)(list, row)) {
        void* const record = static_cast<volatile CustomizationPartRow*>(row)->record;
        if (record != nullptr) {
            const unsigned flags = At<Word>(record, 0x20);
            if ((flags & 0xf0u) == 0x20u) {
                return record;
            }
        }
        row = Next(row);
    }
    return nullptr;
}
CustomizationPartRow* CustomizationPartsScreen::FindRowForRecord(void* record) {
    return FindRowForRecordArgument(record);
}
CustomizationPartRow* CustomizationPartsScreen::FindRowForRecordArgument(void* const& argument) {
    void* const list = &menu.scroller;
    auto* row = static_cast<CustomizationPartRow*>(Slot<First>(list, 0x14)(list));
    if (Slot<End>(list, 0x20)(list, row)) {
        return nullptr;
    }
    void* const wanted = static_cast<void* const volatile&>(argument);
    do {
        const unsigned char stock = At<unsigned char>(wanted, 0x1c);
        void* const own = static_cast<volatile CustomizationPartRow*>(row)->record;
        if (stock != 0) {
            const volatile unsigned ownKind = At<Word>(own, 0x18);
            const unsigned wantedKind = At<Word>(wanted, 0x18);
            if (ownKind == wantedKind) {
                const volatile unsigned ownKey = At<Word>(own, 0x14);
                const unsigned wantedKey = At<Word>(wanted, 0x14);
                if (ownKey == wantedKey) return row;
            }
        } else {
            const volatile unsigned ownKey = At<Word>(own, 0xc);
            const unsigned wantedKey = At<Word>(wanted, 0xc);
            if (ownKey == wantedKey) return row;
        }
        row = Next(row);
    } while (!Slot<End>(list, 0x20)(list, row));
    return nullptr;
}
void CustomizationPartsScreen::AppendPart(void* record, unsigned key, void* payload,
    void* secondaryPayload, unsigned option, unsigned char flag) {
    const unsigned recordWord = reinterpret_cast<unsigned>(record);
    const unsigned flagWord = flag;
    AppendPartArguments(recordWord, key, payload, secondaryPayload, option, flagWord);
}
void CustomizationPartsScreen::AppendPartArguments(const unsigned& record, const unsigned& key,
    void* const& payload, void* const& secondaryPayload, const unsigned& option, const unsigned& flag) {
    Append state{this, record, key, payload, secondaryPayload, option, flag};
    platform::RunWithRuntimeCleanup(AppendRow, ReleaseAllocation, &state);
}
}  // namespace nfs::frontend
