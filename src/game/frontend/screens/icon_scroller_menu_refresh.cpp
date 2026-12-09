#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/screens/icon_scroller_menu.h"

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {
template <class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
}  // namespace
void PublishField_515c00(void*, unsigned);
void SetField24_515b90(void*, unsigned);

int IconScrollerMenu::FilterAction(unsigned key, const int& fallback) {
    auto* const fields = static_cast<volatile IconScrollerMenu*>(this);
    if ((key == 0x48122792u || key == 0x4ac5e165u) &&
        fields->scroller.selectionDirty == 0) {
        return -1;
    }
    return static_cast<const volatile int&>(fallback);
}

void IconScrollerMenu::RememberMessage(unsigned message, unsigned first,
                                      unsigned second, unsigned third) {
    RememberMessageArguments(message, first, second, third);
}

void IconScrollerMenu::RememberMessageArguments(
    const unsigned& message, const unsigned& first,
    const unsigned& second, const unsigned& third) {
    auto* const fields = static_cast<volatile IconScrollerMenu*>(this);
    const unsigned heldMessage = static_cast<const volatile unsigned&>(message);
    const unsigned heldFirst = static_cast<const volatile unsigned&>(first);
    fields->pendingMessage = heldMessage;
    const unsigned heldSecond = static_cast<const volatile unsigned&>(second);
    fields->pendingFirst = heldFirst;
    const unsigned heldThird = static_cast<const volatile unsigned&>(third);
    fields->pendingSecond = heldSecond;
    fields->pendingThird = heldThird;
}

void IconScrollerMenu::Refresh() {
    auto* const fields = static_cast<volatile IconScrollerMenu*>(this);
    void* selected = fields->scroller.selected;
    unsigned key = selected != nullptr ? At<Word>(selected, 0x2c) : 0;
    void* const labelTarget = fields->label;
    PublishField_515c00(labelTarget, key);
    selected = fields->scroller.selected;
    key = selected != nullptr ? At<Word>(selected, 0x2c) : 0;
    void* const shadowTarget = fields->labelShadow;
    PublishField_515c00(shadowTarget, key);
    selected = fields->scroller.selected;
    key = selected != nullptr ? At<Word>(selected, 0x30) : 0;
    void* const descriptionTarget = fields->description;
    PublishField_515c00(descriptionTarget, key);

    using Ask = bool NFS_THISCALL(void*, void*);
    void* const control = &scroller;
    selected = fields->scroller.selected;
    auto* const firstAsk = Slot<Ask>(control, 0x18);
    if (firstAsk(control, selected)) {
        const char* const package = fields->base.packageName;
        void* const registry = NFS_OBJ(publishedFrontendController);
        ScreenEventQueue::QueueWithDefaultCommand(
            reinterpret_cast<const ScreenPackageStack*>(registry), 0xd7118934u, package, 0);
    }
    selected = fields->scroller.selected;
    auto* const secondAsk = Slot<Ask>(control, 0x1c);
    if (secondAsk(control, selected)) {
        const char* const package = fields->base.packageName;
        void* const registry = NFS_OBJ(publishedFrontendController);
        ScreenEventQueue::QueueWithDefaultCommand(
            reinterpret_cast<const ScreenPackageStack*>(registry), 0xb9b17747u, package, 0);
    }
    selected = fields->scroller.selected;
    const unsigned char alternate = At<unsigned char>(selected, 0x46);
    const char* const package = fields->base.packageName;
    ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
        package, 0x9c7d33ffu, alternate != 0 ? 0x001ca7c0u : 0x0016a259u, 1);
}

void* IconScrollerMenu::AppendOption(void* item) {
    return AppendOptionArgument(item);
}

void* IconScrollerMenu::AppendOptionArgument(void* const& item) {
    void* const control = &scroller;
    void* const table = At<void*>(control, 0);
    void* const capturedItem = static_cast<void* const volatile&>(item);
    using Append = void* NFS_THISCALL(void*, void*);
    auto* const append = At<Append*>(table, 8);
    void* const added = append(control, capturedItem);
    const unsigned key = At<Word>(capturedItem, 0xc);
    SetField24_515b90(added, key);
    // The accepted port returns the captured slot result explicitly.
    return added;
}
}  // namespace nfs::frontend
