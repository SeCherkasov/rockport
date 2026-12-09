#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/base_screen.h"
#include "core/original_data/unreferenced/objects.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/screens/scroll_text_screen.h"

#include <bit>
#include "core/hook.h"
#include "game/frontend/text/fewidestring.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL ConstructBaseScreen_586290(void*, void*);
unsigned FindOrFallback(unsigned);
void NFS_THISCALL SetUpDialogButtons_78d6d0(void*, unsigned, const void* const*, int);
void SelectChildByKey_524920(const char*, const void*, const void*, char);
void* SelectNodeOfKind2_5251e0(const char*, const void*);
void* SelectByName(const char*, const void*);
void MarkSubtree(void*);
void* FindKeyed_585b50(unsigned);
}
namespace nfs::str { unsigned HashUpperUnsigned(const char*); }
namespace nfs::frontend {
namespace {
template<class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
void* Interior(void* base, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(base) + offset);
}
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
void BindScript(const char* package, unsigned key) {
    SelectChildByKey_524920(package, reinterpret_cast<const void*>(key),
                          reinterpret_cast<const void*>(0x16a259u), 1);
}
void* FrontendManager() {
    return *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
}
}

struct ScrollTextScreen::Lifetime {
    ScrollTextScreen* owner;
    volatile unsigned* setup;
    volatile int stage = -1;
};
struct ScrollTextScreen::Creation {
    volatile unsigned* setup;
    ScrollTextScreen* result;
    void* allocation;
    volatile int stage = -1;
};

ScrollTextScreen* NFS_THISCALL ScrollTextScreen::Initialize(void*, void*) {
    // MSVC reuses the actual incoming setup word as the caption-array cell.
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&ScrollTextScreen::InitializeArguments));
}
ScrollTextScreen* ScrollTextScreen::InitializeArguments(ScrollTextScreen* self,
                                                       volatile unsigned* setup) {
    Lifetime state{self, setup};
    platform::RunWithRuntimeCleanup(ConstructStorage, ReleaseConstruction, &state);
    return self;
}
void ScrollTextScreen::ConstructStorage(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    ScrollTextScreen* const self = state.owner;
    auto* const fields = static_cast<volatile ScrollTextScreen*>(self);
    ConstructBaseScreen_586290(self, reinterpret_cast<void*>(*state.setup));
    fields->buttonCount = 0;
    const char* package = fields->base.packageName;
    state.stage = 0;
    fields->base.table = NFS_AT(rdata_008B69D4, 0xc);
    self->scrollBar.Initialize(const_cast<char*>(package), Text(NFS_AT(rdata_0089E490)), 1, 0, 0);
    self->text.Initialize();
    state.stage = 1;

    const unsigned caption = FindOrFallback(0x417b2601u);
    *state.setup = caption;
    SetUpDialogButtons_78d6d0(self, 1,
        reinterpret_cast<const void* const*>(const_cast<const unsigned*>(state.setup)), 0);

    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(fields->base.packageName), 0x42adb44cu, 0x18d812beu);
    package = fields->base.packageName;
    unsigned key = str::HashUpperUnsigned(Text(NFS_AT(rdata_008B69D4)));
    BindScript(package, key);
    BindScript(fields->base.packageName, 0x3df39a82u);
    BindScript(fields->base.packageName, 0xfcd5b255u);

    package = fields->base.packageName;
    key = str::HashUpperUnsigned(Text(NFS_AT(rdata_008B6978)));
    void* const label = SelectNodeOfKind2_5251e0(package, reinterpret_cast<const void*>(key));
    static_cast<FEWideString*>(Interior(label, 0x64))->AssignNarrow(Text(NFS_AT(sharedZeroSentinel)));
    At<unsigned>(label, 0x1c) = At<unsigned>(label, 0x1c) | 0x400000u;
    MarkSubtree(SelectByName(fields->base.packageName, reinterpret_cast<const void*>(0xc0a32823u)));

    package = fields->base.packageName;
    key = str::HashUpperUnsigned(Text(NFS_AT(rdata_008B6968)));
    void* const line = SelectNodeOfKind2_5251e0(package, reinterpret_cast<const void*>(key));
    void* const font = FindKeyed_585b50(At<unsigned>(line, 0x24));
    // Native reads the width after the font lookup callback has returned.
    const unsigned width = At<unsigned>(line, 0x74);
    self->text.Configure(self, std::bit_cast<int>(width), 11,
                         Text(NFS_AT(rdata_008B6958)), font);
    fields->text.scrollBar = &self->scrollBar;
    self->text.ShowByHash(0x27b12668u);
    state.stage = -1;
}
void ScrollTextScreen::ReleaseConstruction(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.stage == 1) {
        // Native state1 -> state0 before TextScroller destruction. The
        // remaining base credit also survives an exception from that action.
        state.stage = 0;
        platform::RunWithRuntimeCleanup(DestroyTextForUnwind, ReleaseExceptionalBase, &state);
    } else {
        ReleaseExceptionalBase(&state);
    }
}
void ScrollTextScreen::DestroyTextForUnwind(void* payload) {
    static_cast<Lifetime*>(payload)->owner->text.Destroy();
}
void ScrollTextScreen::ReleaseExceptionalBase(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    const int stage = state.stage;
    state.stage = -1;
    if (stage == 0) state.owner->base.Destroy();
}

void NFS_THISCALL ScrollTextScreen::Notify(ScrollTextScreen* self, unsigned message,
                                          void*, unsigned, unsigned) {
    TextScroller* const text = &self->text;
    text->HandleMessage(message);
    if (message == 0xe1fde1d1u) {
        ::nfs::frontend::ScreenPackageStack::Pop(FrontendManager(), 1);
        PostScreenEvent(FrontendManager(), reinterpret_cast<void*>(0x24c7be5cu), nullptr, 0xff);
    } else if (message == 0xd9feec59u) {
        for (unsigned count = 0; count < 10; ++count) text->HandleMessage(0x911c0a4bu);
    } else if (message == 0x5073ef13u) {
        for (unsigned count = 0; count < 10; ++count) text->HandleMessage(0x72619778u);
    }
}
void NFS_THISCALL ScrollTextScreen::Destroy(ScrollTextScreen* self) {
    Lifetime state{self, nullptr};
    platform::RunWithRuntimeCleanup(DestroyStorage, ReleaseExceptionalBase, &state);
}
void ScrollTextScreen::DestroyStorage(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    state.stage = 0;
    state.owner->text.Destroy();
    state.stage = -1;
    reinterpret_cast<::nfs::frontend::BaseScreen*>(state.owner)->Destroy();
}

void ScrollTextScreen::CleanupAllocation(void*, unsigned, unsigned) {
    asm volatile("push 12(%%esp)\n\tpush 12(%%esp)\n\tpush 12(%%esp)\n\t"
                 "call %P0\n\tadd $12,%%esp\n\tret" :: "i"(&::nfs::memory::runtime::Release));
}
ScrollTextScreen* ScrollTextScreen::Create(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret" :: "i"(&ScrollTextScreen::CreateArguments));
}
ScrollTextScreen* ScrollTextScreen::CreateArguments(volatile unsigned* setup) {
    Creation state{setup, nullptr, nullptr};
    platform::RunWithRuntimeCleanup(CreateStorage, ReleaseCreation, &state);
    return state.result;
}
void ScrollTextScreen::CreateStorage(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    void* const allocation = ::nfs::memory::runtime::Allocate(0xf8);
    state.allocation = allocation;
    state.stage = 0;
    if (allocation != nullptr) state.result = Initialize(allocation, reinterpret_cast<void*>(*state.setup));
    state.stage = -1;
}
void ScrollTextScreen::ReleaseCreation(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    const int stage = state.stage;
    state.stage = -1;
    if (stage == 0) CleanupAllocation(state.allocation, NFS_AT(rdata_008B69EC), 0);
}
ScrollTextScreen* NFS_THISCALL ScrollTextScreen::Delete(ScrollTextScreen*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4" :: "i"(&ScrollTextScreen::DeleteArguments));
}
ScrollTextScreen* ScrollTextScreen::DeleteArguments(ScrollTextScreen* self, volatile unsigned* flags) {
    Destroy(self);
    if ((*flags & 1u) != 0) ::nfs::memory::runtime::Release(self);
    return self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0078e160, nfs::frontend::ScrollTextScreen::Initialize);
NFS_DIAGNOSTIC_CODE(0x0078e160, nfs::frontend::ScrollTextScreen::Initialize);
NFS_BIND_CODE(0x0078e2e0, nfs::frontend::ScrollTextScreen::Notify);
NFS_DIAGNOSTIC_CODE(0x0078e2e0, nfs::frontend::ScrollTextScreen::Notify);
NFS_BIND_CODE(0x00791a50, nfs::frontend::ScrollTextScreen::Destroy);
NFS_DIAGNOSTIC_CODE(0x00791a50, nfs::frontend::ScrollTextScreen::Destroy);
NFS_BIND_CODE(0x0078e380, nfs::frontend::ScrollTextScreen::Create);
NFS_DIAGNOSTIC_CODE(0x0078e380, nfs::frontend::ScrollTextScreen::Create);
NFS_BIND_CODE(0x00791a30, nfs::frontend::ScrollTextScreen::Delete);
NFS_DIAGNOSTIC_CODE(0x00791a30, nfs::frontend::ScrollTextScreen::Delete);
