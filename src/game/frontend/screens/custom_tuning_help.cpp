#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/screens/customtuningscreen.h"
#include "game/memory/runtime_memory.h"

#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/widgets/text_scroller.h"
#include "game/string/string.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {

void* FindKeyed_585b50(unsigned key);

namespace {
using Word __attribute__((may_alias)) = unsigned;

unsigned ReadWord(const void* object, unsigned offset) {
    const unsigned address = reinterpret_cast<unsigned>(object) + offset;
    return *reinterpret_cast<const volatile Word*>(address);
}

void* ReadPointer(unsigned address) {
    return reinterpret_cast<void*>(*reinterpret_cast<const volatile Word*>(address));
}
}  // namespace

void CustomTuningScreen::ShowHelpBlurb() {
    volatile CustomTuningScreen* const fields = this;
    void* const package = reinterpret_cast<void*>(ReadWord(this, 0x10));
    void* const widget = fields->field_34;
    void* const stack = ReadPointer(NFS_AT(publishedFrontendController));
    ScreenEventQueue::QueueWithDefaultCommand(
        reinterpret_cast<const ScreenPackageStack*>(stack), 0x89d332a9u,
        static_cast<const char*>(static_cast<const void*>(package)), 0);

    void* const poked = fields->field_34;
    void* const table = reinterpret_cast<void*>(ReadWord(poked, 0));
    using Poke = void NFS_THISCALL(void*);
    reinterpret_cast<Poke*>(ReadWord(table, 0x28))(poked);

    if (fields->helpText == nullptr) {
        void* const currentPackage = reinterpret_cast<void*>(ReadWord(this, 0x10));
        const unsigned key = ::nfs::str::HashUpperUnsigned(
            reinterpret_cast<const char*>(NFS_AT(rdata_008A27BC)));
        void* const text = FEPackage::FindCurrentObjectByHash(
            static_cast<const char*>(currentPackage), key, FEObjectKind::Text);
        auto* blurb = static_cast<TextScroller*>(
            ::nfs::memory::runtime::Allocate(0x54u));
        if (blurb != nullptr) {
            blurb->Initialize();
        }
        blurb = ::nfs::Opaque(blurb);
        fields->helpText = blurb;

        void* const font = FindKeyed_585b50(ReadWord(text, 0x24));
        const int width = __builtin_bit_cast(int, ReadWord(text, 0x74));
        blurb->Configure(this, width, 7,
                         reinterpret_cast<const char*>(NFS_AT(rdata_008A27A8)),
                         font);

        TextScroller* const currentBlurb = fields->helpText;
        FEScrollBar* const bar = fields->helpScrollBar;
        static_cast<volatile TextScroller*>(currentBlurb)->scrollBar = bar;
        const unsigned message = ReadWord(widget, 0xdc);
        TextScroller* const shownBlurb = fields->helpText;
        shownBlurb->ShowByHash(message);
    }
    fields->helpShown = 1;
}

}  // namespace nfs::frontend
