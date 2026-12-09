#include "game/frontend/garage/state_storage.h"
#include "game/frontend/garage/customization_mode.h"
#include "game/frontend/garage/customization_parts_screen.h"

#include <bit>
#include "game/math/scalar/integer_conversion.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {
using Word __attribute__((may_alias)) = unsigned;
using Count = int NFS_THISCALL(void*, unsigned);
using Current = void* NFS_THISCALL(void*);
using Knows = bool NFS_THISCALL(void*, void*);
using Part = void* NFS_THISCALL(void*, unsigned);
using Mode = int();
using Value = int(int, unsigned, void*, int);
using Index = unsigned NFS_THISCALL(void*, void*);
template <class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template <class T> volatile T& At(void* base, unsigned offset) {
    return Global<T>(reinterpret_cast<unsigned>(base) + offset);
}
template <class Fn> Fn* Slot(void* object, unsigned offset) {
    void* const table = At<void*>(object, 0);
    return At<Fn*>(table, offset);
}
}  // namespace

void CustomizationPartsScreen::Rebuild() {
    auto* const fields = static_cast<volatile CustomizationPartsScreen*>(this);
    menu.Refresh();
    details.RefreshLabel();
    void* const ring = &menu.scroller.panel.firstLink;
    const unsigned count = static_cast<unsigned>(CodeAt<Count>(0x0045d3a0u)(ring, 0));
    const unsigned window = static_cast<unsigned>(fields->menu.scroller.windowCount);
    if (count - window == 0) return;

    void* const garage = reinterpret_cast<void*>(NFS_AT(carCustomizationStorage));
    int cost = 0;
    void* const config = NFS_OBJ(bss_0091CF90, .field_00);
    if (((At<unsigned char>(config, 0x12c) & 1u) != 0 ||
         Global<unsigned char>(NFS_AT(bss_009B9E8D)) != 0) &&
        ::nfs::frontend::customization_mode::IsBackRoom() == 0) {
        void* const current = Slot<Current>(this, 0x14)(this);
        if (current != nullptr && CodeAt<Knows>(0x007a4a40u)(garage, current)) {
            const unsigned lookupKey = At<Word>(current, 0x10);
            void* const part = CodeAt<Part>(0x007a4b80u)(garage, lookupKey);
            int raw = 0;
            if (part != nullptr) {
                const unsigned key = At<Word>(current, 0x10);
                const int mode = CodeAt<Mode>(0x007a4db0u)();
                raw = CodeAt<Value>(0x0058ad10u)(mode, key, part, 0);
            }
            const long double scaled = static_cast<long double>(raw) *
                                       NFS_OBJ(rdata_0089F71C, .field_00);
            cost = math::IntegerConversion::ToInt32(scaled);
        }
    }
    const unsigned kind = fields->category;
    void* const current = Slot<Current>(this, 0x14)(this);
    details.Update(current, std::bit_cast<int>(kind), cost);
    unsigned selection = 0;
    void* const entry = fields->menu.scroller.panel.selected;
    if (entry != nullptr) {
        selection = Slot<Index>(&menu.scroller, 0x24)(&menu.scroller, entry);
    }
    auto* const selected = static_cast<volatile CustomizationPartRow*>(
        fields->menu.scroller.panel.selected);
    const unsigned style = selected->optionWord;
    const unsigned freshCount = static_cast<unsigned>(CodeAt<Count>(0x0045d3a0u)(ring, 0));
    const unsigned freshWindow = static_cast<unsigned>(fields->menu.scroller.windowCount);
    const unsigned entries = freshCount - freshWindow;
    void* const freshCurrent = Slot<Current>(this, 0x14)(this);
    details.PublishRecordState(freshCurrent, style, selection, entries);
}
}  // namespace nfs::frontend
