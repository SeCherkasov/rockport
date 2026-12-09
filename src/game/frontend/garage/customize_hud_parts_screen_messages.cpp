#include "game/frontend/garage/state_storage.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/garage/customize_hud_parts_screen.h"

#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {
using Word __attribute__((may_alias)) = unsigned;
template <class T> volatile T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
template <class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template <class Fn> Fn* Slot(void* self, unsigned offset) {
    return At<Fn*>(At<void*>(self, 0), offset);
}
using Get = void* NFS_THISCALL(void*);
using Notify = void NFS_THISCALL(void*);
using Push = void NFS_THISCALL(void*, const char*, unsigned, int, int);
void* Garage() { return reinterpret_cast<void*>(NFS_AT(carCustomizationStorage)); }
void* Screens() { return NFS_OBJ(publishedFrontendController); }
void DropRecord() { CodeAt<void NFS_THISCALL(void*)>(0x007a4af0u)(Garage()); }
void PostRecord(void* record) {
    CodeAt<void NFS_THISCALL(void*, void*)>(0x007a4ac0u)(Garage(), record);
}
void* CopyRecord(void* widget) {
    void* const block = ::nfs::memory::runtime::Allocate(0x2cu);
    return block != nullptr ? CodeAt<void* NFS_THISCALL(void*, void*)>(0x007a9e60u)(block, widget) : nullptr;
}
}  // namespace

void CustomizeHudPartsScreen::HandleMessage(unsigned message, void* first,
                                             void* second, void* third) {
    HandleMessageArguments(message, first, second, third);
}
void CustomizeHudPartsScreen::HandleMessageArguments(unsigned message,
    void* const& first, void* const& second, void* const& third) {
    auto* const fields = static_cast<volatile CustomizeHudPartsScreen*>(this);
    void* const cachedThird = static_cast<void* const volatile&>(third);
    void* const cachedSecond = static_cast<void* const volatile&>(second);
    if (message != 0x406415e3u) {
        void* const payload = static_cast<void* const volatile&>(first);
        parts.HandleMessage(message, payload, cachedSecond, cachedThird);
    }
    if (message > 0x911ab364u) {
        if (message == 0xcf91aacdu && fields->parts.category == 0x307u &&
            Global<unsigned char>(NFS_AT(bss_009B9EB0)) != 0) {
            fields->retainHudPacks = 1;
        }
        return;
    }
    if (message == 0x911ab364u) {
        const unsigned category = fields->parts.category;
        if (category == 0x307u) {
            if (Global<unsigned char>(NFS_AT(bss_009B9EB0)) == 0) return;
            const unsigned subcategory = fields->parts.subcategoryWord;
            const unsigned code = (category << 16) | subcategory;
            fields->retainHudPacks = 1;
            void* const screens = Screens();
            const char* const name = Global<const char*>(NFS_AT(data_00905EA8));
            ::nfs::frontend::ScreenPackageStack::SwitchAs<Push>(screens, name, code, 0, 0);
        } else if (category > 0x401u && category <= 0x409u) {
            DropRecord();
            const unsigned again = fields->parts.category;
            const unsigned subcategory = fields->parts.subcategoryWord;
            const char* const name = Global<const char*>(NFS_AT(data_00905EAC));
            const unsigned code = (again << 16) | subcategory;
            void* const screens = Screens();
            ::nfs::frontend::ScreenPackageStack::SwitchAs<Push>(screens, name, code, 0, 0);
        } else {
            const unsigned subcategory = fields->parts.subcategoryWord;
            void* const screens = Screens();
            const char* const name = Global<const char*>(NFS_AT(data_00905EA8));
            ::nfs::frontend::ScreenPackageStack::SwitchAs<Push>(screens, name, (category << 16) | subcategory, 0, 0);
        }
        return;
    }
    if (message == 0x406415e3u) {
        const int count = CodeAt<int NFS_THISCALL(void*, int)>(0x0045d3a0u)(
            &parts.menu.scroller.panel.firstLink, 0);
        if (count == fields->parts.menu.scroller.windowCount) return;
        const unsigned category = fields->parts.category;
        if (category == 0x307u) {
            if (Global<unsigned char>(NFS_AT(bss_009B9EB0)) == 0) return;
            void* const widget = Slot<Get>(this, 0x14)(this);
            if (widget != nullptr && (At<Word>(widget, 0x20) & 0xfu) == 2u) {
                CodeAt<Notify>(0x007aa320u)(this);
                return;
            }
            if (NFS_OBJ(carCustomizationStorage, .manager.field_1c0) != nullptr) DropRecord();
            void* const record = CopyRecord(widget);
            PostRecord(record);
            const unsigned subcategory = fields->parts.subcategoryWord;
            const unsigned currentCategory = fields->parts.category;
            const char* const name = Global<const char*>(NFS_AT(data_00905EC8));
            const unsigned code = (subcategory << 16) | currentCategory;
            void* const screens = Screens();
            ::nfs::frontend::ScreenPackageStack::SwitchAs<Push>(screens, name, code, 0, 0);
            return;
        }
        if (category > 0x401u && category <= 0x409u) {
            void* const widget = Slot<Get>(this, 0x14)(this);
            if (widget != nullptr && (At<Word>(widget, 0x20) & 0xfu) == 2u) {
                CodeAt<Notify>(0x007aa320u)(this);
                return;
            }
            void* const selectedRecord = At<void*>(widget, 0xc);
            if (CodeAt<int NFS_THISCALL(void*, unsigned, int)>(0x00747ae0u)(
                    selectedRecord, 0x6212682bu, 0) == 0) {
                void* const payload = static_cast<void* const volatile&>(first);
                parts.HandleMessage(0x406415e3u, payload, cachedSecond, cachedThird);
                return;
            }
            void* const record = CopyRecord(widget);
            PostRecord(record);
            const unsigned subcategory = fields->parts.subcategoryWord;
            const unsigned currentCategory = fields->parts.category;
            const char* const name = Global<const char*>(NFS_AT(data_00905EBC));
            const unsigned code = (subcategory << 16) | currentCategory;
            void* const screens = Screens();
            ::nfs::frontend::ScreenPackageStack::SwitchAs<Push>(screens, name, code, 0, 0);
            return;
        }
        void* const payload = static_cast<void* const volatile&>(first);
        parts.HandleMessage(0x406415e3u, payload, cachedSecond, cachedThird);
        return;
    }
    if (message != 0x5a928018u) return;
    void* const held = Slot<Get>(this, 0x18)(this);
    if (held == nullptr) return;
    if (CodeAt<int NFS_THISCALL(void*, void*)>(0x007aeca0u)(Garage(), held) != 0) return;
    At<Word>(held, 0x20) &= 0xfu;
    Slot<Notify>(this, 0xc)(this);
}
}  // namespace nfs::frontend
