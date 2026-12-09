#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/garage/customization_mode.h"
#include "game/frontend/language/language_services.h"
#include "game/text/game_language.h"
#include "game/frontend/garage/customize_main_screen.h"

#include "core/original.h"
#include "game/frontend/manager/manager.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {
using Plain = void NFS_THISCALL(void*);
using Select = void NFS_THISCALL(void*, unsigned);
using Entry = void* NFS_THISCALL(void*, void*);
using SetFlag = void(unsigned);
using Format = int(char*, int, const char*, ...);
using Print = int(const char*, unsigned, const char*, ...);
using Word __attribute__((may_alias)) = unsigned;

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

void CustomizeMainScreen::SetModeLabel(bool enabled) {
    char text[0x40];
    const unsigned hash = enabled ? 0x92fcdbf0u : 0x1f242e03u;
    const char* const localized = ::nfs::frontend::language::LookupText(hash);
    CodeAt<Format>(0x004647e0u)(text, 0x40,
        reinterpret_cast<const char*>(NFS_AT(singleStringFormat)), localized);
    const unsigned language = ::nfs::text::GameLanguage::Current();
    if (language != 2 && language != 0xd && text[0] != 0) {
        auto* at = reinterpret_cast<signed char*>(text);
        do {
            signed char letter = *at;
            if (letter >= 0x41 && letter <= 0x5a) {
                letter = static_cast<signed char>(letter | 0x20);
            }
            *at++ = letter;
        } while (*at != 0);
    }
    auto* const fields = static_cast<volatile CustomizeMainScreen*>(this);
    const char* const package = fields->menu.base.packageName;
    ::nfs::frontend::FormatPackageText(package, 0xb71b576du,
        reinterpret_cast<const char*>(NFS_AT(singleStringFormat)), text);
}

void CustomizeMainScreen::ResetScrollState() {
    auto* const fields = static_cast<volatile CustomizeMainScreen*>(this);
    if (fields->menu.active != 0) {
        fields->menu.scroller.suspended = 0;
        fields->menu.selectionPending = 1;
        fields->menu.selectionRestored = 0;
        fields->menu.selectionWord = 0;
    }
}

void CustomizeMainScreen::Setup() {
    auto* const fields = static_cast<volatile CustomizeMainScreen*>(this);
    void* const world = Global<void*>(NFS_AT(bss_0091CF90));
    const unsigned flags = At<Word>(world, 0x12c);
    if ((flags & 8u) != 0 || (flags & 0x40u) != 0) {
        fields->headerSource = Global<Word>(NFS_AT(data_008F3220));
    } else {
        fields->headerSource = NFS_AT(rdata_0089EDEC);
    }
    SetModeLabel(::nfs::frontend::customization_mode::IsBackRoom() != 0);
    CodeAt<Plain>(0x007a65c0u)(this);
    CodeAt<SetFlag>(0x00575b30u)(0);
    CodeAt<SetFlag>(0x00575b50u)(0);
    fields->selectionWord = 0;
    CodeAt<Plain>(0x007bcdb0u)(this);
    const unsigned selected = fields->savedOption & 0xffff00ffu;
    ResetScrollState();
    Slot<Select>(&menu.scroller, 0x40)(&menu.scroller, selected);
    Slot<Plain>(this, 0xc)(this);
}

void CustomizeMainScreen::ToggleGarageMode() {
    auto* const fields = static_cast<volatile CustomizeMainScreen*>(this);
    const unsigned char flag = ::nfs::frontend::customization_mode::IsBackRoom() == 0 ? 1 : 0;
    CodeAt<SetFlag>(0x00575b10u)(flag);
    SetModeLabel(flag != 0);
    void* const selected = fields->menu.scroller.panel.selected;
    void* const entry = selected != nullptr
        ? Slot<Entry>(&menu.scroller, 0x24)(&menu.scroller, selected) : nullptr;
    unsigned type;
    if (flag != 0) {
        const char* const package = fields->menu.base.packageName;
        void* const engine = Global<void*>(NFS_AT(publishedFrontendController));
        ScreenEventQueue::QueueWithDefaultCommand(
            reinterpret_cast<const ScreenPackageStack*>(engine), 0xa1caff8du, package, 0);
        type = 4;
    } else {
        const char* const package = fields->menu.base.packageName;
        void* const engine = Global<void*>(NFS_AT(publishedFrontendController));
        ScreenEventQueue::QueueWithDefaultCommand(
            reinterpret_cast<const ScreenPackageStack*>(engine), 0x005c01c5u, package, 0);
        type = 3;
    }
    FEManager::Current()->SetGarageType(type);
    CodeAt<Plain>(0x007a65c0u)(this);
    Slot<Plain>(&menu.scroller, 0xc)(&menu.scroller);
    Slot<Plain>(&menu.scroller, 0x3c)(&menu.scroller);
    CodeAt<Plain>(0x007bcdb0u)(this);
    ResetScrollState();
    Slot<Select>(&menu.scroller, 0x40)(&menu.scroller, reinterpret_cast<unsigned>(entry));
    Slot<Plain>(this, 0xc)(this);
}
}  // namespace nfs::frontend
