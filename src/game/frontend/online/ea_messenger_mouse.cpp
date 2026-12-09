#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/input/frontend_reference_height.h"
#include "game/frontend/packages/fepackage.h"
#include "game/input/bindings/cursor_state.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/online/ea_messenger.h"
#include "game/frontend/widescreen.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void NFS_THISCALL StepListPointer_5a5540(void* self);
void SelectChildByKey_524920(const char* screen, const void* key, const void* childKey, char alsoClear);
void* NFS_STDCALL Record_513e80(void* out, void* subject);

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

using TestFn = unsigned char(float first, float second, unsigned argument);

using CheckFn = unsigned char(unsigned argument);




using EntryFn = void* NFS_THISCALL(void* widget, const void* key);

using CurrentFn = void NFS_THISCALL(void* widget, void* entry, char force);

using SelectChildFn = void(const char* screen, const void* key,
                           const void* childKey, char alsoClear);

using ScrollFn = void NFS_THISCALL(void* list);

using RecordFn = void* NFS_STDCALL(void* out, void* subject);

constexpr auto kRegistry = NFS_DATA_LOCATION(publishedFrontendController);
constexpr unsigned kChildKey = 0x0280164fu;

bool CountersAllowInline(unsigned argument) {
    if (input::CursorState::Global().buttons[0].pressed == 0u) {
        return false;
    }
    const float second = static_cast<float>(input::CursorState::Global().y) -
                         Global<float>(NFS_ADDR(::nfs::frontend::FrontendReferenceHalfHeight()));
    const float first = static_cast<float>(input::CursorState::Global().x) -
                        widescreen::HudHalfWidth();
    return ::nfs::CodeAt<TestFn>(0x0054e760u)(first, second, argument) != 0u;
}

bool CountersAllow(unsigned argument) {
    return ::nfs::CodeAt<CheckFn>(0x0054e890u)(argument) != 0u;
}

void Emit(void* self, unsigned key) {
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(Global<void*>(NFS_LOCATION_ADDRESS(kRegistry))),
        reinterpret_cast<void*>(key), At<const char*>(self, 0x10), -1, 0xff);
}

void EmitThenMakeCurrent(void* self, unsigned announce, unsigned matchKey) {
    Emit(self, announce);

    const char* const name = At<const char*>(self, 0x10);
    if (name == nullptr) {
        return;
    }
    void* const owner =
        ScreenPackageStack::FindCurrentPackage(name);
    if (owner == nullptr) {
        return;
    }
    void* const widget = static_cast<FEPackage*>(owner)->FindObjectByHash(matchKey);
    if (widget == nullptr) {
        return;
    }
    void* const entry = static_cast<::nfs::frontend::FEObject*>(widget)->FindScript(reinterpret_cast<const void*>(kChildKey));
    if (entry == nullptr) {
        return;
    }
    static_cast<::nfs::frontend::FEObject*>(widget)->MakeScriptCurrent(entry, 0);
    At<unsigned>(entry, 0x10) = 0u;
}

void EmitThenSelectChild(void* self, unsigned announce, unsigned key) {
    Emit(self, announce);
    ::nfs::Named<SelectChildFn>(&::nfs::frontend::SelectChildByKey_524920)(
        At<const char*>(self, 0x10), reinterpret_cast<const void*>(key),
        reinterpret_cast<const void*>(kChildKey), 1);
}

}  // namespace

void OnlineEAMessenger::ApplyMouseChoice() {
    auto* const fields = static_cast<volatile OnlineEAMessenger*>(this);
    void* const self = this;

    if (CountersAllowInline(reinterpret_cast<unsigned>(fields->searchWidget))) {
        EmitThenMakeCurrent(self, 0xc519bfc0u, 0xb7f74a4cu);
        return;
    }
    if (CountersAllowInline(reinterpret_cast<unsigned>(fields->inviteWidget))) {
        EmitThenMakeCurrent(self, 0xb5971bf1u, 0x22501365u);
        return;
    }
    if (CountersAllow(reinterpret_cast<unsigned>(fields->selectedWidget))) {
        EmitThenMakeCurrent(self, 0x911ab364u, 0x001335f0u);
        return;
    }
    if (CountersAllow(reinterpret_cast<unsigned>(fields->acceptWidget))) {
        EmitThenSelectChild(self, 0x406415e3u, 0xde02cf84u);
        return;
    }
    if (CountersAllow(reinterpret_cast<unsigned>(fields->previousCategoryWidget))) {
        EmitThenSelectChild(self, 0x5073ef13u, 0xcf6f0439u);
        return;
    }
    if (CountersAllow(reinterpret_cast<unsigned>(fields->nextCategoryWidget))) {
        EmitThenSelectChild(self, 0xd9feec59u, 0xaba93d3fu);
        return;
    }
    if (CountersAllow(reinterpret_cast<unsigned>(fields->previousRowWidget))) {
        EmitThenSelectChild(self, 0x72619778u, 0x444969fdu);
        return;
    }
    if (CountersAllow(reinterpret_cast<unsigned>(fields->nextRowWidget))) {
        EmitThenSelectChild(self, 0x911c0a4bu, 0x444969feu);
        return;
    }

    // 0x005576F6: nothing answered, so the list moves instead.
    if (fields->visibleCount == 0) {
        return;
    }
    void* const before = fields->roster.selectedDatum;
    ::nfs::Named<ScrollFn>(&::nfs::frontend::StepListPointer_5a5540)(Bytes(self, 0x44));

    void* const after = fields->roster.selectedDatum;
    if (Bytes(after, 0x18) == Bytes(before, 0x18)) {
        return;
    }

    OptionSessionSummary record;
    ::nfs::Named<RecordFn>(&::nfs::frontend::Record_513e80)(&record, Bytes(after, 0x18));
    PublishMessengerSelection(this, record);

}
} // namespace nfs::frontend
