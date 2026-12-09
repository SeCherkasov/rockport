#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/screens/trailers_options_screen.h"

#include "core/hook.h"
#include "game/frontend/engine/fengine.h"
#include "game/frontend/garage/main_screen.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
unsigned char ButtonByte_571e80(const char* package);

}
namespace nfs::shape5 {
template <unsigned Argument, unsigned Target> unsigned CallWithConst();
}

namespace nfs::frontend {
namespace {
template <class T> volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
template <class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
#define TRAILERS_PUSH(word) "pushl " word "\n\t.cfi_adjust_cfa_offset 4\n\t"
#define TRAILERS_ADD(bytes) "addl $" bytes ", %%esp\n\t.cfi_adjust_cfa_offset -" bytes "\n\t"
constexpr unsigned kPlaybackReset = 0x0c407210u;
constexpr unsigned kPlaybackForward = 0xd05fc3a3u;
constexpr unsigned kReturnToMenu = 0xe1fde1d1u;
constexpr unsigned kRememberRequest = 0x911ab364u;
}

struct TrailersOptionsScreen::Construction {
    TrailersOptionsScreen* screen;
    void* setup;
    volatile bool baseCredit = false;
};
struct TrailersOptionsScreen::Allocation {
    void* const& setup;
    TrailersOptionsScreen* volatile block = nullptr;
    TrailersOptionsScreen* result = nullptr;
    volatile bool allocationCredit = false;
};
struct TrailersOptionsScreen::Tail {
    void* engine;
    unsigned pending;
};

void TrailersOptionsScreen::ReleaseConstruction(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.baseCredit) {
        state.baseCredit = false;
        state.screen->menu.Destroy();
    }
}
void TrailersOptionsScreen::ConstructStorage(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    state.screen->menu.Initialize(state.setup);
    state.baseCredit = true;
    static_cast<volatile TrailersOptionsScreen*>(state.screen)->menu.base.table =
        NFS_AT(rdata_0089E58C);
    Configure(state.screen);
    state.baseCredit = false;
}
TrailersOptionsScreen* NFS_THISCALL TrailersOptionsScreen::Initialize(
    TrailersOptionsScreen* screen, void* setup) {
    Construction state{screen, setup};
    platform::RunWithRuntimeCleanup(ConstructStorage, ReleaseConstruction, &state);
    return state.screen;
}
void TrailersOptionsScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.allocationCredit) {
        state.allocationCredit = false;
        // Factory native cleanup871600 retains its original three-word packet.
        ::nfs::memory::runtime::Release(state.block);
    }
}
void TrailersOptionsScreen::AllocateStorage(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<TrailersOptionsScreen*>(memory::runtime::Allocate(0x148));
    state.allocationCredit = true;
    TrailersOptionsScreen* const block = state.block;
    if (block != nullptr) {
        void* const setup = static_cast<void* const volatile&>(state.setup);
        state.result = Initialize(block, setup);
    }
    state.allocationCredit = false;
}
TrailersOptionsScreen* TrailersOptionsScreen::Create(void* const& setup) {
    Allocation state{setup};
    platform::RunWithRuntimeCleanup(AllocateStorage, ReleaseAllocation, &state);
    return state.result;
}
void NFS_THISCALL TrailersOptionsScreen::Destroy(TrailersOptionsScreen*) {
    // Native teardown only restores the derived table, then reuses the menu.
    asm volatile("movl %[table], (%%ecx)\n\tjmp %P[base]"
        : : [table] "i"(NFS_AT(rdata_0089E58C)),
            [base] "i"(&IconScrollerMenu::DestroyStorage) : "memory");
}
TrailersOptionsScreen* TrailersOptionsScreen::DeleteArguments(
    TrailersOptionsScreen* screen, const volatile unsigned char* flags) {
    Destroy(screen);
    if ((*flags & 1u) != 0) {
        memory::runtime::Release(screen);
    }
    return screen;
}
TrailersOptionsScreen* NFS_THISCALL TrailersOptionsScreen::Delete(
    TrailersOptionsScreen*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\t"
        TRAILERS_PUSH("%%eax") TRAILERS_PUSH("%%ecx")
        "call %P[body]\n\t" TRAILERS_ADD("8") "ret $4"
        : : [body] "i"(&DeleteArguments) : "memory");
}

unsigned __attribute__((noipa, optimize("no-omit-frame-pointer")))
TrailersOptionsScreen::ReadVisibilityState() {
    volatile unsigned frameAnchor = 0;
    asm volatile("" : : "m"(frameAnchor) : "memory");
    unsigned result;
    // The active byte is read while the package word is still pending.
    asm volatile("pushl 16(%%esi)\n\tcall %P[query]\n\t"
        "movb 297(%%esi), %%cl\n\taddl $4, %%esp\n\t"
        "movzbl %%al, %%eax\n\tmovzbl %%cl, %%ecx\n\t"
        "shll $8, %%ecx\n\torl %%ecx, %%eax"
        : "=a"(result) : "S"(this), [query] "i"(&ButtonByte_571e80)
        : "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
TrailersOptionsScreen::ResetGarageCaptionAndRefresh() {
    volatile unsigned frameAnchor = 0;
    asm volatile("" : : "m"(frameAnchor) : "memory");
    // Keep the language hash pending during the garage byte publication.
    asm volatile("call %P[garage]\n\tpushl $0xb65a46d8\n\t"
        "movb $0, %c[posesPending](%%eax)\n\tmovl 16(%%esi), %%eax\n\t"
        "pushl $0xb71b576d\n\tpushl %%eax\n\tcall %P[caption]\n\t"
        "movl (%%esi), %%edx\n\taddl $12, %%esp\n\t"
        "movl %%esi, %%ecx\n\tcall *12(%%edx)"
        : : "S"(this),
            [garage] "i"(&::nfs::shape5::CallWithConst<0x0089b2c8u, 0x00591e90u>),
            [caption] "i"(&::nfs::frontend::language::SetObjectTextKey),
            [posesPending] "i"(offsetof(GarageMainScreen, posesPending))
        : "eax", "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
void NFS_THISCALL TrailersOptionsScreen::Configure(TrailersOptionsScreen* screen) {
    const unsigned visibility = screen->ReadVisibilityState();
    auto* const fields = static_cast<volatile TrailersOptionsScreen*>(screen);
    if ((visibility >> 8) != 0) {
        fields->menu.scroller.suspended = 0;
        fields->menu.scroller.expanding = 1;
        fields->menu.scroller.collapsing = 0;
        fields->menu.selectionWord = 0;
    }
    using Show = void NFS_THISCALL(void*, int);
    void* const part = &screen->menu.scroller;
    void* const table = Field<void*>(part, 0);
    Field<Show*>(table, 0x40)(part, static_cast<int>(visibility & 0xffu));
    screen->ResetGarageCaptionAndRefresh();
}

void TrailersOptionsScreen::BroadcastPlaybackReset() {
    void* const registry = Global<void*>(NFS_AT(publishedFrontendController));
    const unsigned head = reinterpret_cast<unsigned>(Field<void*>(registry, 0)) + 0xd8u;
    if (head == 0) {
        return;
    }
    void* node = Field<void*>(reinterpret_cast<void*>(head), 8);
    while (node != nullptr) {
        auto* const engine = static_cast<FEngine*>(Field<void*>(registry, 0));
        engine->QueueMessage(reinterpret_cast<void*>(0x8cb81f09u), nullptr, node,
                             reinterpret_cast<void*>(0xfffffffcu), nullptr);
        node = Field<void*>(node, 4);
    }
}
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
TrailersOptionsScreen::ForwardPlaybackMessage(
    unsigned message, const volatile unsigned* first, unsigned second, unsigned third) {
    volatile unsigned frameAnchor = 0;
    asm volatile("" : : "m"(frameAnchor) : "memory");
    const volatile unsigned packet[3]{message, second, third};
    // Reset supplies the original first cell; forward supplies its early held
    // value. Consume that cell after pending2, then read the package.
    asm volatile("movl 56(%%esi), %%ecx\n\tmovl (%%ecx), %%edx\n\t"
        "pushl 8(%%edi)\n\tpushl 4(%%edi)\n\tpushl (%%ebx)\n\t"
        "movl 16(%%esi), %%eax\n\tpushl (%%edi)\n\tpushl %%eax\n\t"
        "call *4(%%edx)"
        : : "S"(this), "b"(first), "D"(packet)
        : "eax", "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
void TrailersOptionsScreen::Route(TrailersOptionsScreen* screen,
                                  volatile unsigned* arguments, Tail* tail) {
    // Native holds second/third/message before the base callback. Reset keeps
    // first borrowed; forward captures it after base. Reset also reloads second.
    volatile unsigned second = arguments[2];
    volatile unsigned third = arguments[3];
    volatile unsigned message = arguments[0];
    tail->pending = 0;
    if (message != kPlaybackReset) {
        HandleListPageMessage_587d30(screen, message,
            reinterpret_cast<void*>(arguments[1]), second, third);
    }
    switch (message) {
    case kRememberRequest: {
        IconScrollerMenu_RememberMessage_573840(screen, message, arguments[1], second, third);
        const char* const package = static_cast<volatile TrailersOptionsScreen*>(screen)->menu.base.packageName;
        void* const engine = Global<void*>(NFS_AT(publishedFrontendController));
        ScreenEventQueue::QueueForName(
            reinterpret_cast<const ScreenPackageStack*>(engine), 0x587c018bu, package, -4, 0xff);
        return;
    }
    case kPlaybackReset:
        screen->BroadcastPlaybackReset();
        screen->ForwardPlaybackMessage(kPlaybackReset, arguments + 1, arguments[2], third);
        return;
    case kPlaybackForward: {
        // Native52A50D holds first before reading the destination/table.
        const unsigned first = arguments[1];
        screen->ForwardPlaybackMessage(kPlaybackForward, &first, second, third);
        return;
    }
    case kReturnToMenu:
        if (static_cast<volatile TrailersOptionsScreen*>(screen)->menu.pendingMessage != kRememberRequest) {
            return;
        }
        Field<unsigned>(Global<void*>(NFS_AT(bss_0091CF90)), 0x12c) &= 0xfffff7ffu;
        Field<unsigned>(Field<void*>(Global<void*>(NFS_AT(bss_0091CF90)), 0x10), 0x24) = 0xffffffffu;
        tail->engine = Global<void*>(NFS_AT(publishedFrontendController));
        arguments[3] = 0;
        arguments[2] = 0;
        arguments[1] = 0;
        arguments[0] = NFS_AT(rdata_0089D1F0);
        tail->pending = 1;
        return;
    default:
        return;
    }
}
void NFS_THISCALL TrailersOptionsScreen::Notify(
    TrailersOptionsScreen*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("subl $8, %%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
        "leal 12(%%esp), %%eax\n\tleal (%%esp), %%edx\n\t"
        TRAILERS_PUSH("%%edx") TRAILERS_PUSH("%%eax") TRAILERS_PUSH("%%ecx")
        "call %P[body]\n\t" TRAILERS_ADD("12")
        "movl (%%esp), %%ecx\n\tmovl 4(%%esp), %%eax\n\t" TRAILERS_ADD("8")
        "testl %%eax, %%eax\n\tjnz 1f\n\tret $16\n\t1: jmp %P[open]"
        : : [body] "i"(&Route), [open] "i"(&::nfs::frontend::screen_stack_entries::Switch) : "memory");
}

NFS_BIND_CODE(0x00545e30, TrailersOptionsScreen::Initialize);
NFS_DIAGNOSTIC_CODE(0x00545e30, TrailersOptionsScreen::Initialize);
NFS_BIND_CODE(0x00545e80, TrailersOptionsScreen::Delete);
NFS_DIAGNOSTIC_CODE(0x00545e80, TrailersOptionsScreen::Delete);
NFS_BIND_CODE(0x00545ea0, TrailersOptionsScreen::Destroy);
NFS_DIAGNOSTIC_CODE(0x00545ea0, TrailersOptionsScreen::Destroy);
NFS_BIND_CODE(0x0052a440, TrailersOptionsScreen::Notify);
NFS_DIAGNOSTIC_CODE(0x0052a440, TrailersOptionsScreen::Notify);
NFS_BIND_CODE(0x0052a590, TrailersOptionsScreen::Configure);
NFS_DIAGNOSTIC_CODE(0x0052a590, TrailersOptionsScreen::Configure);
}  // namespace nfs::frontend
