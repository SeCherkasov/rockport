#include "core/hook.h"
#include "game/frontend/widgets/icon_scroller.h"
#include "game/memory/runtime_memory.h"

#include <bit>
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
void ElementCentre_524ee0(void*, float*, float*);
void MarkSubtree(void*);
void* SelectByName(const char*, const void*);
}  // namespace nfs::frontend
namespace nfs::str {
unsigned HashUpperUnsigned(const char*);
}

namespace nfs::frontend {
namespace {
struct ScrollerConstruction {
    IconScroller* scroller;
    const char* const& screen;
    const char* const& master;
    void* const& prefix;
    const char* const& region;
    void* const& viewport;
    volatile bool armed = false;
};

void ReleasePanelCredit(void* payload) {
    auto& state = *static_cast<ScrollerConstruction*>(payload);
    if (state.armed) {
        state.armed = false;
        state.scroller->panel.Destroy();
    }
}

void ConstructScroller(void* payload) {
    auto& state = *static_cast<ScrollerConstruction*>(payload);
    auto* const self = state.scroller;
    auto* const fields = static_cast<volatile IconScroller*>(self);
    const char* const region = static_cast<const char* const volatile&>(state.region);
    const char* const master = static_cast<const char* const volatile&>(state.master);
    const char* const screen = static_cast<const char* const volatile&>(state.screen);
    void* const prefix = static_cast<void* const volatile&>(state.prefix);
    self->panel.Initialize(screen, master, prefix, region, 0);
    state.armed = true;
    fields->table = NFS_AT(rdata_008A1E10);
    fields->beforeWindow = nullptr;
    fields->afterWindow = nullptr;
    self->scrollBar.Initialize(
        const_cast<char*>(screen),
        reinterpret_cast<const char*>(NFS_AT(rdata_0089E8AC)), 0, 0, 1);

    const char* const freshMaster = static_cast<const char* const volatile&>(state.master);
    const unsigned viewport = reinterpret_cast<unsigned>(
        static_cast<void* const volatile&>(state.viewport));
    fields->initializing = 1;
    fields->offset = 0.0f;
    fields->targetOffsetWord = 0;
    fields->unk_98 = 0;
    fields->field_9c = 0;
    fields->unk_b0 = 0;
    fields->tweenStepWord = 0x3f800000u;
    fields->field_b8 = 0;
    fields->unk_a0 = 0;
    fields->unk_a4 = 0;
    fields->unk_a8 = 0;
    fields->unk_ac = 0;
    fields->resizeMode = 1;
    fields->selectedIndex = 1;
    fields->windowCount = 4;
    using Word __attribute__((may_alias)) = unsigned;
    *reinterpret_cast<volatile Word*>(&self->viewportWidth) = viewport;
    fields->unk_d0 = 0;
    fields->centre = 0.0f;
    fields->crossPosition = 0.0f;
    fields->unk_e0 = 0;
    fields->transition = 0.0f;
    fields->transitionStepWord = 0x41100000u;
    fields->blendColors = 1;
    fields->expanding = 0;
    fields->collapsing = 0;
    fields->rebuilt = 0;
    fields->suspended = 0;
    fields->targetColor = 0xffffffffu;
    fields->sourceColor = 0x00ffffffu;
    fields->spacing = -5.0f;

    void* const found = SelectByName(
        screen, reinterpret_cast<const void*>(str::HashUpperUnsigned(freshMaster)));
    if (found != nullptr) {
        ElementCentre_524ee0(found, &self->centre, &self->crossPosition);
        MarkSubtree(found);
    }
    self->FillWindow();
    fields->initializing = 0;
    fields->tweenStepWord = 0x3e4ccccdu;
    state.armed = false;
}
}  // namespace

void IconScroller::Destroy() {
    DestroyWithReply();
}

containers::RingLinks* IconScroller::DestroyWithReply() {
    return panel.DestroyWithReply();
}

IconScroller* IconScroller::Delete(unsigned flags) {
    return DeleteBorrowed(reinterpret_cast<const volatile unsigned char*>(&flags));
}

IconScroller* IconScroller::DeleteBorrowed(const volatile unsigned char* flags) {
    DestroyWithReply();
    if ((*flags & 1u) != 0) {
        memory::runtime::Release(this);
    }
    return this;
}

IconScroller* NFS_THISCALL IconScroller::DeleteStorage(
    IconScroller* scroller, unsigned flags) {
    return scroller->DeleteBorrowed(
        reinterpret_cast<const volatile unsigned char*>(&flags));
}

containers::RingLinks* NFS_THISCALL IconScroller::DestroyStorage(void* storage) {
    return static_cast<IconScroller*>(storage)->DestroyWithReply();
}

void IconScroller::Initialize(const char* screen, const char* masterName,
                              const char* prefix, const char* regionName,
                              float width) {
    void* prefixWord = const_cast<char*>(prefix);
    void* widthWord = reinterpret_cast<void*>(std::bit_cast<unsigned>(width));
    InitializeArguments(screen, masterName, prefixWord, regionName, widthWord);
}

void IconScroller::InitializeArguments(const char* const& screen,
                                       const char* const& masterName,
                                       void* const& prefix,
                                       const char* const& regionName,
                                       void* const& viewportWord) {
    ScrollerConstruction state{this, screen, masterName, prefix, regionName, viewportWord};
    platform::RunWithRuntimeCleanup(ConstructScroller, ReleasePanelCredit, &state);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00528120, nfs::frontend::IconScroller::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x00528120, nfs::frontend::IconScroller::DestroyStorage);

NFS_BIND_CODE(0x0059bae0, nfs::frontend::IconScroller::DeleteStorage);
NFS_DIAGNOSTIC_CODE(0x0059bae0, nfs::frontend::IconScroller::DeleteStorage);
