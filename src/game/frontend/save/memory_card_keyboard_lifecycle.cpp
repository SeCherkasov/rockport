#include "game/memory/scalar_deleting_entry.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "game/frontend/save/memory_card_keyboard_detail.h"

namespace nfs::frontend {
using namespace memory_card_keyboard_detail;

struct MemoryCardKeyboardScreen::Construction {
    MemoryCardKeyboardScreen* screen;
    void* setup;
    volatile bool baseCredited = false;
};

void MemoryCardKeyboardScreen::ReleaseBase(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.baseCredited) {
        state.baseCredited = false;
        state.screen->base.Destroy();
    }
}

void* MemoryCardKeyboardScreen::ResolveObject(const char* package, unsigned key) {
    if (package == nullptr) {
        return nullptr;
    }
    void* const owner = LookupName(Engine(), package);
    if (owner == nullptr) {
        return nullptr;
    }
    return FindByMatcher(owner, Pointer(key));
}

void MemoryCardKeyboardScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    auto* const screen = state.screen;
    auto* const live = static_cast<volatile MemoryCardKeyboardScreen*>(screen);
    screen->base.Initialize(state.setup);
    const char* const initialPackage = live->base.packageName;
    state.baseCredited = true;
    live->base.table = NFS_AT(rdata_0089B660);

    void* const keyboard = ResolveObject(initialPackage, 0x1e2640fa);
    // Native 527430 holds this name before publishing +0x30 and hashing.
    const char* const shadowPackage = live->base.packageName;
    live->keyboardPanel = keyboard;
    const unsigned shadowKey = str::HashUpperUnsigned(
        reinterpret_cast<const char*>(NFS_AT(rdata_0089CDC8)));
    live->messageShadow = ResolveObject(shadowPackage, shadowKey);
    live->messageBlurb = ResolveObject(live->base.packageName, 0x426c7b4d);
    live->leftSummary = ResolveObject(live->base.packageName, kLeftSummary);
    live->rightSummary = ResolveObject(live->base.packageName, kRightSummary);
    state.baseCredited = false;
}

MemoryCardKeyboardScreen* MemoryCardKeyboardScreen::Initialize(void* setup) {
    Construction state{this, setup};
    // Native 8D0DEC: state0 -> base cleanup 86E9F0 -> 572360.
    platform::RunWithRuntimeCleanup(ConstructBody, ReleaseBase, &state);
    return this;
}

void MemoryCardKeyboardScreen::Abort() {
}


namespace {
static_assert(offsetof(MemoryCardKeyboardScreen, base) == 0);

// Each inactive base action keeps its original table identity.
template <unsigned Slot>
__attribute__((naked, noipa)) unsigned NFS_THISCALL MemoryCardKeyboardDefaultWord(const MemoryCardKeyboardScreen*) {
    asm volatile("xorl %%eax, %%eax\n\tret" ::: "eax", "cc");
}

__attribute__((naked, noipa, no_icf))
unsigned NFS_THISCALL DestroyMemoryCardKeyboardScreen(MemoryCardKeyboardScreen*) {
    asm volatile("movl %[table], (%%ecx)\n\tjmp %P[base]"
        : : [table] "i"(NFS_AT(rdata_0089B660)),
            [base] "i"(&BaseScreen::DestroyStorage) : "memory");
}

__attribute__((naked, noipa, no_icf))
MemoryCardKeyboardScreen* NFS_THISCALL DeleteMemoryCardKeyboardScreen(MemoryCardKeyboardScreen*, unsigned) {
    NFS_DELETE_AFTER_OWNED_DESTRUCTION(&DestroyMemoryCardKeyboardScreen, &memory::runtime::Release);
}

}  // namespace
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00517bc0, nfs::frontend::DestroyMemoryCardKeyboardScreen);
NFS_DIAGNOSTIC_CODE(0x00517bc0, nfs::frontend::DestroyMemoryCardKeyboardScreen);
NFS_BIND_CODE(0x00517be0, nfs::frontend::DeleteMemoryCardKeyboardScreen);
NFS_DIAGNOSTIC_CODE(0x00517be0, nfs::frontend::DeleteMemoryCardKeyboardScreen);

NFS_BIND_CODE(0x00517c90, nfs::frontend::MemoryCardKeyboardDefaultWord<6>);
NFS_DIAGNOSTIC_CODE(0x00517c90, nfs::frontend::MemoryCardKeyboardDefaultWord<6>);

NFS_BIND_CODE(0x00517ca0, nfs::frontend::MemoryCardKeyboardDefaultWord<7>);
NFS_DIAGNOSTIC_CODE(0x00517ca0, nfs::frontend::MemoryCardKeyboardDefaultWord<7>);

NFS_BIND_CODE(0x00517cc0, nfs::frontend::MemoryCardKeyboardDefaultWord<11>);
NFS_DIAGNOSTIC_CODE(0x00517cc0, nfs::frontend::MemoryCardKeyboardDefaultWord<11>);

NFS_BIND_CODE(0x00517cd0, nfs::frontend::MemoryCardKeyboardDefaultWord<12>);
NFS_DIAGNOSTIC_CODE(0x00517cd0, nfs::frontend::MemoryCardKeyboardDefaultWord<12>);
