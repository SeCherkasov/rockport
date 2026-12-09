#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/widescreen.h"
#include "game/frontend/career/rival_career_flow.h"

#include "core/hook.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/garage/main_screen.h"
#include "game/frontend/screens/main_menu_transition.h"
#include "game/frontend/save/memory_card.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory {
int Format_4647e0(char* buffer, int size, const char* format, ...);
void* BumpAllocate(unsigned size);
}
namespace nfs::message { void* NFS_THISCALL InitId_5117c0(void* self); }
namespace nfs::str { char* CopyN(char* dst, const char* src, unsigned count); }
namespace nfs::frontend {
void* NFS_THISCALL Construct_624360(void* self, int kind);
namespace {
// Retail 5304E8, 530509 and 530538 read this same run through three
// different bases. A save permission callback can change the stage.
const char* volatile rivalStagePackages[] = {
    reinterpret_cast<const char*>(copy::raw::rdata_0089AFFC),
    reinterpret_cast<const char*>(copy::raw::rdata_0089AFE4),
    reinterpret_cast<const char*>(copy::raw::rdata_0089AFC8),
    reinterpret_cast<const char*>(copy::raw::rdata_0089AFBC),
    reinterpret_cast<const char*>(copy::raw::rdata_0089AFA4),
    reinterpret_cast<const char*>(copy::raw::sharedZeroSentinel),
    reinterpret_cast<const char*>(copy::raw::sharedZeroSentinel),
    reinterpret_cast<const char*>(copy::raw::rdata_0089AF84),
    reinterpret_cast<const char*>(copy::raw::rdata_0089AF6C),
    reinterpret_cast<const char*>(copy::raw::rdata_0089AF58),
};

typedef unsigned Word __attribute__((may_alias));
typedef unsigned char Byte __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));
template<class T> volatile T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
void* World() { return Global<Pointer>(NFS_AT(bss_0091CF90)); }
void* Profile(void* world) { return At<Pointer>(world, 0x10); }
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
const char* MovieScreen() {
    return Text(widescreen::UseRetailWidescreenAssets() ? NFS_AT(rdata_00897318) : NFS_AT(rdata_0089732C));
}
}

// Offsets are relative to native body ESP=S-64h, after the saved ESI.
// All named buffers, scratch, stage and outgoing words stay above private calls.
struct RivalCareerFlow::Stack {
    volatile unsigned* native;
    volatile Word& Cell(int offset) const {
        return *reinterpret_cast<volatile Word*>(reinterpret_cast<unsigned>(native) +
            static_cast<unsigned>(offset));
    }
    unsigned Address(int offset) const {
        return reinterpret_cast<unsigned>(native) + static_cast<unsigned>(offset);
    }
    void PublishOpen(const char* name) {
        Cell(-4) = 0;
        Cell(-8) = 0;
        Cell(-12) = 0;
        Cell(-16) = reinterpret_cast<unsigned>(name);
    }
};
struct RivalCareerFlow::Work {
    RivalCareerFlow* self;
    Stack stack;
    unsigned long long result;
};

unsigned RivalCareerFlow::SwitchTo(Stack& stack, const char* name) {
    stack.PublishOpen(name);
    // Default/movie5/native530546 takes the host after publishing the packet.
    auto* const host = static_cast<ScreenPackageStack*>(Global<Pointer>(NFS_AT(publishedFrontendController)));
    return host->OpenBorrowed(ScreenPackageStack::OpenKind::Switch, {&stack.Cell(-16)});
}
unsigned RivalCareerFlow::OpenMovieAt(Stack& stack, void* heldHost, const char* name) {
    stack.Cell(-16) = reinterpret_cast<unsigned>(name);
    return static_cast<ScreenPackageStack*>(heldHost)->OpenBorrowed(
        ScreenPackageStack::OpenKind::Switch, {&stack.Cell(-16)});
}
unsigned RivalCareerFlow::PlayRivalMovie(Stack& stack) {
    void* const profile = Profile(World());
    const unsigned rank = At<Byte>(profile, 0xb0);
    char* const buffer = reinterpret_cast<char*>(stack.Address(0x18));
    const char* const format = Text(NFS_AT(rdata_0089D8C0));
    stack.Cell(-4) = rank;
    stack.Cell(-8) = reinterpret_cast<unsigned>(format);
    stack.Cell(-12) = 64;
    stack.Cell(-16) = reinterpret_cast<unsigned>(buffer);
    memory::Format_4647e0(buffer, 64, format, rank);
    // Native keeps the formatter's four outgoing words until CopyN returns.
    char* const destination = reinterpret_cast<char*>(NFS_AT(data_008F3750));
    stack.Cell(-20) = 64;
    stack.Cell(-24) = reinterpret_cast<unsigned>(buffer);
    stack.Cell(-28) = reinterpret_cast<unsigned>(destination);
    str::CopyN(destination, buffer, 64);
    return SwitchTo(stack, MovieScreen());
}

// Capture the accepted void dispatch provider's full physical EAX reply.
// This does not prove its original residual EAX or other caller-saved residues.
extern "C" unsigned __attribute__((naked, noipa)) RivalFlowDispatchWord() {
    asm volatile(
        "pushl %ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %ebp, -8\n\t"
        "movl %esp, %ebp\n\t.cfi_def_cfa_register %ebp\n\tandl $-16, %esp\n\t"
        "call " NFS_ASM_CODE(5686704) "\n\t"
        "leave\n\t.cfi_def_cfa %esp, 4\n\t.cfi_restore %ebp\n\tret\n\t");
}
unsigned RivalCareerFlow::CompleteRankStep(Stack& stack) {
    void* const world = World();
    void* const profile = Profile(world);
    const unsigned char rank = At<Byte>(profile, 0xb0);
    if (rank == 15) {
        At<Word>(world, 0x12c) &= 0xfffdffffu;
        At<Word>(World(), 0x12c) |= 1;
        GarageMainScreen::QueueReturnEvent();
        void* const settled = Profile(World());
        At<Word>(settled, 0xac) |= 0x20;
        // Each of these two calls takes its host before publishing arguments.
        auto* host = static_cast<ScreenPackageStack*>(Global<Pointer>(NFS_AT(publishedFrontendController)));
        stack.Cell(-4) = 0xffffffffu;
        host->PopBorrowed(&stack.Cell(-4));
        host = static_cast<ScreenPackageStack*>(Global<Pointer>(NFS_AT(publishedFrontendController)));
        stack.PublishOpen(Text(NFS_AT(rdata_0089AF84)));
        const unsigned result = host->OpenBorrowed(ScreenPackageStack::OpenKind::Push,
            {&stack.Cell(-16)});
        At<Word>(this, 4) = 0xffffffffu;
        return result;
    }
    const unsigned flags = At<Word>(profile, 0xac);
    if ((flags & 0x10u) == 0 && rank == 13) {
        At<Word>(this, 4) = 5;
        void* const settled = Profile(World());
        const unsigned currentFlags = At<Word>(settled, 0xac);
        const char* const movie = Text(NFS_AT(rdata_0089D8B0));
        stack.Cell(-4) = reinterpret_cast<unsigned>(movie);
        At<Word>(settled, 0xac) = currentFlags | 0x10u;
        CodeAt<void(const char*)>(0x00517230u)(movie);
        void* const host = Global<Pointer>(NFS_AT(publishedFrontendController));
        stack.Cell(-4) = 0;
        stack.Cell(-8) = 0;
        stack.Cell(-12) = 0;
        const char* const name = CodeAt<const char*()>(0x00517250u)();
        return OpenMovieAt(stack, host, name);
    }
    return RivalFlowDispatchWord();
}
unsigned RivalCareerFlow::FinishSequence(Stack& stack) {
    // Native tag-pointer publication precedes the tag store and InitId call.
    stack.Cell(4) = stack.Address(-4);
    stack.Cell(-4) = 0x20d60dbfu;
    void* const message = ::nfs::message::InitId_5117c0(reinterpret_cast<void*>(stack.Address(8)));
    const unsigned tag = stack.Cell(-4);
    CodeAt<void NFS_THISCALL(void*, unsigned)>(0x00654af0u)(message, tag);
    stack.Cell(-4) = 12;
    void* const event = memory::BumpAllocate(12);
    stack.Cell(4) = reinterpret_cast<unsigned>(event);
    stack.Cell(0x60) = 0;
    if (event != nullptr) {
        stack.Cell(-4) = 0;
        Construct_624360(event, 0);
    }
    void* const world = World();
    At<Word>(world, 0x12c) &= 0xfffdffffu;
    At<Word>(this, 4) = 0xffffffffu;
    return reinterpret_cast<unsigned>(world);
}

// Recursion stays inside the active portable cleanup scope, including any late
// change to the borrowed parent stage/allocation. Its additional private call
// frame changes relative parent-child ESP; no numerical frame identity is
// claimed. Each entry still borrows its own actual named native cells.
unsigned long long RivalCareerFlow::AdvanceSequence(Stack& stack) {
    const unsigned next = At<Word>(this, 4) + 1u;
    At<Word>(this, 4) = next;
    if (next == 5) return PlayRivalMovie(stack);
    if (next == 6) return CompleteRankStep(stack);
    if (next == 7) return FinishSequence(stack);
    if (next == 2) {
        const unsigned nextRank = static_cast<unsigned>(At<Byte>(Profile(World()), 0xb0)) + 1u;
        if (nextRank != 9 && nextRank != 13) return Advance(this);
        const char* const name = rivalStagePackages[2];
        return SwitchTo(stack, name);
    }
    if (next == 3) {
        void* const card = Global<Pointer>(NFS_AT(bss_0091CB20));
        stack.Cell(-4) = 0;
        if (static_cast<unsigned char>(static_cast<MemoryCard*>(card)->IsSaveAllowed(0)) == 0)
            return Advance(this);
        const unsigned currentStep = At<Word>(this, 4);
        const char* const name = rivalStagePackages[currentStep + 1u];
        stack.Cell(-4) = 0;
        stack.Cell(-8) = 0;
        stack.Cell(-12) = 0;
        stack.Cell(-16) = 0;
        stack.Cell(-20) = 0x4000b2u;
        stack.Cell(-24) = reinterpret_cast<unsigned>(name);
        stack.Cell(-28) = 0;
        return MainMenuTransition::RequestBorrowed(&stack.Cell(-28));
    }
    const char* const name = rivalStagePackages[next];
    return SwitchTo(stack, name);
}
void RivalCareerFlow::Execute(void* payload) {
    auto& work = *static_cast<Work*>(payload);
    work.result = work.self->AdvanceSequence(work.stack);
}
void RivalCareerFlow::ReleasePendingEvent(void* payload) {
    auto& work = *static_cast<Work*>(payload);
    if (work.stack.Cell(0x60) == 0xffffffffu) return;
    // Own FuncInfo8D14E4/map8D14DC: state0 -> -1, action86F570 reloads S-60.
    work.stack.Cell(0x60) = 0xffffffffu;
    void* const event = reinterpret_cast<void*>(work.stack.Cell(4));
    CodeAt<void(void*, unsigned)>(0x00627420u)(event, 12);
}
unsigned long long RivalCareerFlow::AdvanceBorrowed(volatile unsigned* nativeFrame) {
    Work work{this, {nativeFrame}, 0};
    platform::RunWithRuntimeCleanup(Execute, ReleasePendingEvent, &work);
    return work.result;
}
extern "C" unsigned long long __attribute__((noipa, force_align_arg_pointer))
RivalFlowAdvanceBody(RivalCareerFlow* self, volatile unsigned* nativeFrame) {
    return self->AdvanceBorrowed(nativeFrame);
}

// S-4 state, S-60 allocation/tag pointer, S-5C message, S-4C format buffer,
// S-64 saved ESI and seven outgoing words S-68..S-80 are borrowed native homes.
// Handler metadata S-8/S-C are reserved private control cells. Private helper
// cells/call-return aliases, caller-saved bookkeeping and fault identity differ.
unsigned NFS_THISCALL __attribute__((naked, noipa))
RivalCareerFlow::Advance(RivalCareerFlow*) {
    asm volatile(
        "pushl $-1\n\t.cfi_adjust_cfa_offset 4\n\t"
        "subl $8, %%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
        "subl $84, %%esp\n\t.cfi_adjust_cfa_offset 84\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi, -104\n\t"
        "movl %%ecx, %%esi\n\tmovl %%esp, %%eax\n\t"
        "subl $28, %%esp\n\t.cfi_adjust_cfa_offset 28\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\taddl $36, %%esp\n\t.cfi_adjust_cfa_offset -36\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\t"
        "addl $96, %%esp\n\t.cfi_adjust_cfa_offset -96\n\tret\n\t"
        :: [body] "i"(&RivalFlowAdvanceBody)
        : "memory");
}
}  // namespace nfs::frontend
NFS_BIND_CODE(0x005302c0, nfs::frontend::RivalCareerFlow::Advance);
NFS_DIAGNOSTIC_CODE(0x005302c0, nfs::frontend::RivalCareerFlow::Advance);
