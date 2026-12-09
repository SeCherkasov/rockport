#include "game/time/published_clock_ticks.h"
#include "game/frontend/screens/uiwidgetmenu.h"
#include "game/frontend/screens/base_screen.h"

#include <bit>

#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
char* CopyN(char*, const char*, unsigned);
}  // namespace nfs::str

namespace nfs::frontend {
namespace {
template<class T>
volatile T& Field(const void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(
        reinterpret_cast<unsigned>(object) + offset);
}

template<class T>
volatile T& ReadGlobal(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

template<class Fn>
Fn* Slot(void* object, unsigned offset) {
    void* const table = Field<void*>(object, 0);
    return Field<Fn*>(table, offset);
}

using MessageCall = void NFS_THISCALL(void*, void*, unsigned);
using SelfCall = void NFS_THISCALL(void*);
using SetName = void NFS_THISCALL(void*, const char*);

void PassMessage(UIWidgetMenu* menu, unsigned message) {
    auto* const fields = static_cast<volatile UIWidgetMenu*>(menu);
    if (fields->inputEnabled == 0) {
        return;
    }
    void* const selected = fields->selectedItem;
    if (selected == nullptr || Field<unsigned char>(selected, 0x28) == 0) {
        return;
    }
    auto* const call = Slot<MessageCall>(selected, 4);
    void* const owner = fields->package;
    call(selected, owner, message);
}
}  // namespace

void UIWidgetMenu::HandleMessage(unsigned message, void* payload,
                                 unsigned argumentA, unsigned argumentB) {
    auto* const fields = static_cast<volatile UIWidgetMenu*>(this);
    switch (message) {
        case 0x35f8620bu: {
            void* const selected = fields->selectedItem;
            if (selected == nullptr || Field<unsigned char>(selected, 0x28) == 0) {
                return;
            }
            SetOption(selected);
            return;
        }
        case 0x72619778u:
        case 0x911c0a4bu: {
            if (fields->inputEnabled != 0) {
                const int direction = message == 0x72619778u ? -1 : 1;
                if (fields->pageNavigation != 0) {
                    StepSelectionPage(direction);
                } else {
                    ScrollSelection(direction);
                }
            }
            return;
        }
        case 0x81017864u: {
            const unsigned now = ReadGlobal<unsigned>(NFS_AT(publishedWallClockTicks));
            const unsigned previous = ReadGlobal<unsigned>(NFS_AT(bss_0091D4A8));
            const int elapsed = std::bit_cast<int>(now - previous);
            long double seconds;
            asm volatile("fildl %1\n\tfmuls %2"
                         : "=t"(seconds)
                         : "m"(elapsed), "m"(ReadGlobal<float>(NFS_AT(sharedQuarterMillisecond)))
                         : "memory");
            if (seconds < ReadGlobal<float>(NFS_AT(data_008F42C0))) {
                return;
            }
            void* const selected = fields->selectedItem;
            CodeAt<SetName>(0x0050e6c0u)(
                selected, reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)));
            const unsigned last = Field<unsigned>(selected, 0x184);
            const unsigned second = Field<unsigned>(selected, 0x188);
            void* const held = Field<void*>(selected, 0x30);
            void* const first = Field<void*>(held, 0x10);
            reinterpret_cast<BaseScreen*>(this)->BeginTextInput(
                reinterpret_cast<unsigned>(first), second,
                reinterpret_cast<const char*>(reinterpret_cast<unsigned>(selected) + 0x4cu),
                reinterpret_cast<unsigned>(selected) + 0xe8u, std::bit_cast<int>(last));
            fields->inputEnabled = 0;
            return;
        }
        case 0x0c407210u:
        case 0x911ab364u:
            fields->pendingPayload = payload;
            fields->pendingMessage = message;
            fields->pendingArgumentA = argumentA;
            fields->pendingArgumentB = argumentB;
            PassMessage(this, message);
            return;
        case 0x9120409eu:
        case 0xb5971bf1u:
            PassMessage(this, message);
            return;
        case 0x92b703b5u:
            RefreshItems();
            return;
        case 0x9803f6e2u:
            MovePointer();
            return;
        case 0xaf0bbd92u:
            ClearItems();
            Slot<SelfCall>(this, 0x0c)(this);
            return;
        case 0xc98356bau:
            ApplyPointerMove();
            return;
        case 0xc9d30688u:
            fields->inputEnabled = 1;
            return;
        case 0xda5b8712u: {
            ReadGlobal<unsigned>(NFS_AT(bss_0091D4A8)) =
                ReadGlobal<unsigned>(NFS_AT(publishedWallClockTicks));
            void* const selected = fields->selectedItem;
            const char* const text = reinterpret_cast<BaseScreen*>(this)->GetEditedString();
            str::CopyN(
                reinterpret_cast<char*>(reinterpret_cast<unsigned>(selected) + 0x4cu),
                text, 0x9b);
            void* const held = fields->selectedItem;
            if (held != nullptr && Field<unsigned char>(held, 0x28) != 0) {
                auto* const call = Slot<MessageCall>(held, 4);
                void* const owner = fields->package;
                call(held, owner, message);
            }
            Slot<SelfCall>(selected, 0x0c)(selected);
            fields->inputEnabled = 1;
            return;
        }
        default:
            return;
    }
}

}  // namespace nfs::frontend
