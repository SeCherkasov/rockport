#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/widgets/array_scroller.h"
#include "game/input/bindings/action_binding_runtime.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/pc_controller_screen.h"
#include "game/frontend/portoptions.h"

#include <bit>
#include <cstring>
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
void* AcquireSharedRecord_634370();
void* NFS_THISCALL Construct_51d330(void*, unsigned);
void* NFS_THISCALL LookupName(void*, const char*);
void* NFS_THISCALL FindByMatcher(void*, const void*);
void MarkSubtree(void*);
void ClearSubtree(void*);
}
namespace nfs::frontend {
namespace {
using Word __attribute__((may_alias)) = unsigned;
template <class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
using Refresh = unsigned NFS_THISCALL(void*);
using Describe = void(void*, int, unsigned, int);
using Record = void* NFS_THISCALL(void*, unsigned);
void* Device() { return At<void*>(AcquireSharedRecord_634370(), 8); }
void* Profile() {
    void* const settings = *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CF90));
    return At<void*>(settings, 0x10);
}
unsigned RefreshScroller(ArrayScroller* scroller) {
    void* const table = At<void*>(scroller, 0);
    return At<Refresh*>(table, 8)(scroller);
}
void* BindingAt(void* device, unsigned action, unsigned offset) {
    void* const first = CodeAt<Record>(0x00628cb0u)(device, action);
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(first) + offset);
}
// Preserve the alternating DWORD loads/stores and all three raw binding words.
void CopyBinding(void* destination, void* source) {
    At<Word>(destination, 0) = At<Word>(source, 0);
    At<Word>(destination, 4) = At<Word>(source, 4);
    At<Word>(destination, 8) = At<Word>(source, 8);
}
bool EqualBinding(void* saved, void* current) {
    const unsigned first = At<Word>(saved, 0);
    if (first != At<Word>(current, 0)) return false;
    const unsigned second = At<Word>(saved, 4);
    if (second != At<Word>(current, 4)) return false;
    const unsigned third = At<Word>(saved, 8);
    return third == At<Word>(current, 8);
}

struct DatumConstruction {
    unsigned action;
    void* volatile block = nullptr;
    void* result = nullptr;
    volatile bool armed = false;
    unsigned title = 0;
};
void ReleaseDatum(void* payload) {
    auto& state = *static_cast<DatumConstruction*>(payload);
    if (state.armed) {
        state.armed = false;
        ::nfs::memory::runtime::Release(state.block);
    }
}
void ConstructDatum(void* payload) {
    auto& state = *static_cast<DatumConstruction*>(payload);
    state.block = ::nfs::memory::runtime::Allocate(sizeof(BindingDatum));
    void* const block = state.block;
    state.armed = true;
    if (block != nullptr) {
        const unsigned key = state.title != 0 ? state.title : input::ActionBindingTable::NameHash(state.action);
        state.result = Construct_51d330(block, key);
    }
    state.armed = false;
}
}

void PCControllerScreen::AppendBindingDatum(unsigned action, int primary) {
    DatumConstruction state{action};
    platform::RunWithRuntimeCleanup(ConstructDatum, ReleaseDatum, &state);
    // Credit ended before Describe, even when allocation returned null.
    void* const caption = reinterpret_cast<void*>(reinterpret_cast<unsigned>(state.result) + 0x18u);
    const int kind = std::bit_cast<int>(static_cast<volatile PCControllerScreen*>(this)->deviceKind);
    CodeAt<Describe>(0x00628230u)(caption, kind, action, primary);
    scroller.AppendDatum(state.result);
}

void PCControllerScreen::UpdateKeyboardWidgets() {
    auto* const fields = static_cast<volatile PCControllerScreen*>(this);
    const bool keyboard = fields->deviceKind == 1;
    const char* const name = fields->base.packageName;
    if (name == nullptr) return;
    void* const owner = LookupName(*reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController)), name);
    if (owner == nullptr) return;
    void* const node = FindByMatcher(owner, reinterpret_cast<const void*>(0x9ccf9099u));
    if (node == nullptr) return;
    const unsigned flags = At<unsigned>(node, 0x1c);
    if (keyboard) {
        const int kind = At<int>(node, 0x18);
        At<unsigned>(node, 0x1c) = flags | 0x2400001u;
        if (kind != 5) return;
    } else {
        if ((flags & 0x40u) != 0) return;
        At<unsigned>(node, 0x1c) = (flags & ~1u) | 0x2400000u;
        if (At<int>(node, 0x18) != 5) return;
    }
    void* child = At<void*>(node, 0x64);
    int count = At<int>(node, 0x60);
    while (count > 0) {
        if (keyboard) MarkSubtree(child); else ClearSubtree(child);
        child = At<void*>(child, 4);
        --count;
    }
}

void PCControllerScreen::AppendGamepadOptionsRows() {
    // The controller page uses two binding columns, not UIWidgetMenu entries.
    // Both cells lead to one submenu and never represent an input action.
    for (unsigned column = 0; column != 2; ++column) {
        DatumConstruction state{0};
        state.title = kGamepadOptionsTitle;
        platform::RunWithRuntimeCleanup(ConstructDatum, ReleaseDatum, &state);
        if (state.result == nullptr) continue;
        auto* const datum = static_cast<BindingDatum*>(state.result);
        std::strcpy(datum->caption, column == 0 ? "Open" : "");
        scroller.AppendDatum(datum);
    }
}

bool PCControllerScreen::IsGamepadOptionsSelected() {
    auto* const datum = static_cast<BindingDatum*>(scroller.selected);
    return datum != nullptr && datum->actionHash == kGamepadOptionsTitle;
}

unsigned PCControllerScreen::SnapshotAndBuildRows() {
    auto* const fields = static_cast<volatile PCControllerScreen*>(this);
    fields->savedPadOption = At<unsigned char>(Profile(), 0x84);
    scroller.ClearData();
    const unsigned half = fields->deviceKind != 1 ? 24u : 0u;
    void* const device = Device();
    const unsigned kind = fields->deviceKind;
    if (kind == 1 || kind == 3) {
        unsigned action = 0;
        do {
            CopyBinding(&bindings[action].primary, BindingAt(device, action, half));
            CopyBinding(&bindings[action].secondary, BindingAt(device, action, half + 12u));
            AppendBindingDatum(action, 1);
            AppendBindingDatum(action, 0);
            ++action;
        } while (action < 18u + (fields->deviceKind != 1));
    }
    AppendGamepadOptionsRows();
    UpdateKeyboardWidgets();
    scroller.ScrollToIndex(0);
    return RefreshScroller(&scroller);
}

unsigned PCControllerScreen::RefreshBindingRows() {
    auto* const fields = static_cast<volatile PCControllerScreen*>(this);
    const unsigned kind = fields->deviceKind;
    if (kind == 1 || kind == 3) {
        unsigned action = 0;
        do {
            const int primaryIndex = std::bit_cast<int>(static_cast<unsigned>(fields->scroller.columnStride) * action);
            void* const first = scroller.DatumAt(primaryIndex);
            CodeAt<Describe>(0x00628230u)(reinterpret_cast<void*>(reinterpret_cast<unsigned>(first) + 0x18u),
                std::bit_cast<int>(fields->deviceKind), action, 1);
            const int secondaryIndex = std::bit_cast<int>(static_cast<unsigned>(fields->scroller.columnStride) * action + 1u);
            void* const second = scroller.DatumAt(secondaryIndex);
            CodeAt<Describe>(0x00628230u)(reinterpret_cast<void*>(reinterpret_cast<unsigned>(second) + 0x18u),
                std::bit_cast<int>(fields->deviceKind), action, 0);
            ++action;
        } while (action < 18u + (fields->deviceKind != 1));
    }
    return RefreshScroller(&scroller);
}

unsigned PCControllerScreen::CompareBindings() {
    auto* const fields = static_cast<volatile PCControllerScreen*>(this);
    const unsigned half = fields->deviceKind != 1 ? 24u : 0u;
    void* const shared = AcquireSharedRecord_634370();
    const unsigned initialKind = fields->deviceKind;
    void* const device = At<void*>(shared, 8);
    unsigned action = 0;
    unsigned limit = 18u + (initialKind != 1);
    while (action < limit) {
        void* const first = CodeAt<Record>(0x00628cb0u)(device, action);
        void* const primary = reinterpret_cast<void*>(reinterpret_cast<unsigned>(first) + half);
        // Native mismatch clears only AL of the last provider's EAX.
        if (!EqualBinding(&bindings[action].primary, primary)) return reinterpret_cast<unsigned>(first) & ~0xffu;
        void* const second = CodeAt<Record>(0x00628cb0u)(device, action);
        void* const secondary = reinterpret_cast<void*>(reinterpret_cast<unsigned>(second) + half + 12u);
        if (!EqualBinding(&bindings[action].secondary, secondary)) return reinterpret_cast<unsigned>(second) & ~0xffu;
        ++action;
        limit = 18u + (fields->deviceKind != 1);
    }
    const unsigned char current = At<unsigned char>(Profile(), 0x84);
    return current == fields->savedPadOption ? 1u : 0u;
}

bool PCControllerScreen::BindingsMatch() {
    return static_cast<unsigned char>(CompareBindings()) != 0;
}

unsigned PCControllerScreen::CommitBindings() {
    auto* const fields = static_cast<volatile PCControllerScreen*>(this);
    const unsigned half = fields->deviceKind != 1 ? 24u : 0u;
    void* const shared = AcquireSharedRecord_634370();
    const unsigned initialKind = fields->deviceKind;
    void* const device = At<void*>(shared, 8);
    unsigned action = 0;
    unsigned limit = 18u + (initialKind != 1);
    while (action < limit) {
        CopyBinding(BindingAt(device, action, half), &bindings[action].primary);
        CopyBinding(BindingAt(device, action, half + 12u), &bindings[action].secondary);
        ++action;
        limit = 18u + (fields->deviceKind != 1);
    }
    void* const profile = Profile();
    At<unsigned char>(profile, 0x84) = fields->savedPadOption;
    return RefreshBindingRows();
}

unsigned PCControllerScreen::RestoreDefaults() {
    using Defaults = void NFS_THISCALL(void*);
    void* const device = Device();
    if (input::DeviceRegistry::HasRegisteredGamepad() &&
        static_cast<volatile PCControllerScreen*>(this)->deviceKind == 3) {
        CodeAt<Defaults>(0x0063cd80u)(device);
    } else {
        input::ActionBindingTable::RestoreKeyboardDefaults();
    }
    At<unsigned char>(Profile(), 0x84) = 1;
    return RefreshBindingRows();
}
}  // namespace nfs::frontend
