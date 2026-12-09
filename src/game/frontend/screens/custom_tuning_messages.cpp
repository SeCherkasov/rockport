#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/screens/unpause_event.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/customtuningscreen.h"
#include "game/frontend/screens/uiwidgetmenu.h"

#include "core/original.h"
#include "game/frontend/widgets/text_scroller.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory {
void* BumpAllocate(unsigned size);
}
namespace nfs::frontend {
unsigned NFS_REGPARM3 FindByHash(unsigned unused, unsigned key);

namespace {
using Word __attribute__((may_alias)) = unsigned;

template <class T>
volatile T& Field(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(
        reinterpret_cast<unsigned>(base) + offset);
}

volatile Word& RawWord(void* base, unsigned offset) {
    return Field<Word>(base, offset);
}

void* StepLink(void* link) {
    return link == nullptr ? nullptr : reinterpret_cast<void*>(
        reinterpret_cast<unsigned>(link) - 4u);
}

struct UnpauseConstruction {
    void* block = nullptr;
    volatile bool armed = false;
};

void ReleaseFailedUnpause(void* payload) {
    auto& event = *static_cast<UnpauseConstruction*>(payload);
    if (event.armed) {
        event.armed = false;
        using ReleaseEvent = void(void*, unsigned);
        CodeAt<ReleaseEvent>(0x00627420u)(event.block, 8);
    }
}

void ConstructUnpause(void* payload) {
    auto& event = *static_cast<UnpauseConstruction*>(payload);
    event.block = memory::BumpAllocate(8);
    event.armed = true;
    if (event.block != nullptr) {
        ::nfs::frontend::UnpauseEvent::ConstructEntry(event.block);
    }
    event.armed = false;
}
}  // namespace

void CustomTuningScreen::CloseHelp() {
    auto* const fields = static_cast<volatile CustomTuningScreen*>(this);
    void* const packageName = fields->package;
    void* const controller =
        *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
    ScreenEventQueue::QueueWithDefaultCommand(
        reinterpret_cast<const ScreenPackageStack*>(controller), 0x950ad1c2u,
        static_cast<const char*>(static_cast<const void*>(packageName)), 0);
    void* const handler = fields->selectedItem;
    void* const freshPackage = fields->package;
    void* const table = Field<void*>(handler, 0);
    using Focus = void NFS_THISCALL(void*, void*);
    auto* const focus = Field<Focus*>(table, 0x24);
    focus(handler, freshPackage);
    TextScroller* const text = fields->helpText;
    if (text != nullptr) {
        text->Destroy();
        using Release = void(void*);
        CodeAt<Release>(0x00652b00u)(text);
        fields->helpText = nullptr;
    }
    fields->helpShown = 0;
}

void CustomTuningScreen::HandleMessage(
    unsigned message, unsigned a, unsigned b, unsigned c) {
    auto* const fields = static_cast<volatile CustomTuningScreen*>(this);
    const auto locked = [fields] { return fields->helpShown != 0; };
    const auto queueBack = [fields] {
        void* const packageName = fields->package;
        void* const controller =
            *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
        ScreenEventQueue::QueueWithDefaultCommand(
            reinterpret_cast<const ScreenPackageStack*>(controller), 0x587c018bu,
            reinterpret_cast<const char*>(packageName), 0);
    };
    const auto changePreset = [this, fields](unsigned current, unsigned next) {
        if (next != current) {
            fields->presetWord = next;
            UpdateSliders();
        }
    };

    if (locked()) {
        fields->helpText->HandleMessage(message);
    }
    if (message == 0x35f8620bu) {
        void* const sentinel = StepLink(reinterpret_cast<void*>(
            reinterpret_cast<unsigned>(this) + 0x2cu));
        void* link = fields->itemHead;
        for (;;) {
            void* const node = StepLink(link);
            if (node == sentinel) {
                break;
            }
            using Refresh = void NFS_THISCALL(void*);
            void* const table = Field<void*>(node, 0);
            auto* const refresh = Field<Refresh*>(table, 0x28);
            refresh(node);
            link = Field<void*>(node, 4);
        }
    }
    const bool guarded = message == 0x9120409eu || message == 0xb5971bf1u ||
                         message == 0x72619778u || message == 0x911c0a4bu;
    if (!guarded || !locked()) {
        reinterpret_cast<UIWidgetMenu*>(this)->HandleMessage(
            message, reinterpret_cast<void*>(a), b, c);
    }

    switch (message) {
    case 0x775dba97u:
        queueBack();
        break;
    case 0x5073ef13u:
        if (!locked()) {
            const unsigned current = fields->presetWord;
            unsigned next = current - 1u;
            if (__builtin_bit_cast(int, next) < 0) {
                next = 2;
            }
            changePreset(current, next);
        }
        break;
    case 0xd9feec59u:
        if (!locked()) {
            const unsigned current = fields->presetWord;
            unsigned next = current + 1u;
            if (__builtin_bit_cast(int, next) > 2) {
                next = 0;
            }
            changePreset(current, next);
        }
        break;
    case 0xb5971bf1u:
    case 0x9120409eu:
        if (!locked()) {
            const unsigned preset = fields->presetWord;
            void* const selected = fields->selectedItem;
            const unsigned index = RawWord(selected, 0xf4);
            const unsigned cell = (preset + 0x16u) * 7u + index;
            const unsigned value = RawWord(selected, 0xe8);
            RawWord(this, cell * 4u) = value;
        }
        break;
    case 0x911ab364u:
        if (locked()) {
            CloseHelp();
        } else if (SettingsDidNotChange()) {
            queueBack();
        } else {
            unsigned text = FindByHash(0, 0xe9cb802fu);
            if (text == 0) {
                text = FindByHash(0, 0x9bb9ccc3u);
            }
            using Dialog = void(unsigned, const char*, int, unsigned,
                                unsigned, unsigned, unsigned, unsigned,
                                int, unsigned);
            CodeAt<Dialog>(0x00598bb0u)(
                reinterpret_cast<unsigned>(fields->package),
                reinterpret_cast<const char*>(NFS_AT(rdata_0089736C)), 1,
                0x70e01038u, 0x417b25e4u, 0x775dba97u, 0x34dc1bcfu,
                0x34dc1bcfu, 1, text);
        }
        break;
    case 0xc519bfc4u:
        if (locked()) {
            CloseHelp();
        } else {
            ShowHelpBlurb();
        }
        break;
    case 0xb5af2461u:
        if (locked()) {
            break;
        }
        fields->resumeAfterSave = 1;
        [[fallthrough]];
    case 0x406415e3u:
        if (!locked()) {
            StoreSettings();
            queueBack();
        }
        break;
    case 0xe1fde1d1u:
        if (fields->resumeAfterSave != 0) {
            UnpauseConstruction event;
            platform::RunWithRuntimeCleanup(
                ConstructUnpause, ReleaseFailedUnpause, &event);
        } else {
            void* const controller =
                *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
            using Switch = void NFS_THISCALL(void*, const char*, unsigned,
                                            unsigned, unsigned);
            ::nfs::frontend::ScreenPackageStack::SwitchAs<Switch>(
                controller, reinterpret_cast<const char*>(NFS_AT(rdata_00897464)),
                0, 0, 0);
        }
        break;
    default:
        break;
    }
}
}  // namespace nfs::frontend
