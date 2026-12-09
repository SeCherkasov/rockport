#include "game/sim/interface_list_storage.h"
#include "game/runtime/flow/manager.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/time/published_clock_ticks.h"
#include "game/frontend/loading/package_names.h"
#include "game/sim/world.h"
#include "game/sim/system_publication.h"
#include "game/init/game_load_completion.h"
#include "game/init/world_load_names.h"
#include "game/init/loading_screen_dismissal.h"
#include "game/frontend/loading/events.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/file/archives/resource_file.h"
#include "game/file/cache/resident_catalog.h"
#include "game/world/streaming/carloader.h"
#include "game/init/original_data/objects.h"
#include "game/time/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::file {
unsigned THREAD_yield(unsigned milliseconds);
}
namespace nfs::memory {
void HeapFree(void* block);
unsigned HeapLargestFreeBlock(unsigned flags);
}
namespace nfs::world {
unsigned NFS_THISCALL CarLoader_DefragmentPool(void* loader);
unsigned NFS_THISCALL Reset14_627860(void* scheduler, void* count);
}
namespace nfs::frontend {
unsigned char NFS_THISCALL NameMatches_516b90(void* engine, const char* package);
}
namespace nfs::init {

namespace {

template <class T>
volatile T& Cell(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

struct CompletionFlow {
    unsigned volatile callback;
    unsigned volatile context;
    const char* volatile name;
    unsigned char unk_0c[8];
    unsigned char volatile scopeActive;
    unsigned char unk_15[11];
    unsigned volatile waitReason;
};
static_assert(offsetof(CompletionFlow, context) == 4);
static_assert(offsetof(CompletionFlow, name) == 8);
static_assert(offsetof(CompletionFlow, scopeActive) == 0x14);
static_assert(offsetof(CompletionFlow, waitReason) == 0x20);

CompletionFlow& Flow() {
    return *reinterpret_cast<CompletionFlow*>(NFS_AT(publishedGameFlow));
}

struct TransientLinks {
    TransientLinks* next;
    TransientLinks* previous;
};
static_assert(sizeof(TransientLinks) == 8);

#define COMPLETION_FRAME \
    volatile unsigned frameAnchor = 0; \
    asm volatile("" : : "m"(frameAnchor) : "memory")
#define COMPLETION_X87 \
    "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)"

// The yield timeout is retired before the no-argument service call. Keeping
// both calls in one framed kernel prevents compiler outgoing-slot reuse.
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
YieldAndServiceLoads() {
    COMPLETION_FRAME;
    asm volatile("lea %[frame], %%eax\n\tpush $8\n\t"
        "call %P[yield]\n\tadd $4, %%esp\n\tcall %P[service]"
        : : [frame] "m"(frameAnchor), [yield] "i"(&file::THREAD_yield),
            [service] "i"(&file::ResourceLoading::Service)
        : "eax", "ecx", "edx", "cc", "memory", COMPLETION_X87);
}

// The free argument is already pending when the second link is published.
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
UnlinkAndFree(TransientLinks* block) {
    COMPLETION_FRAME;
    asm volatile("mov (%%esi), %%ecx\n\tmov 4(%%esi), %%eax\n\t"
        "mov %%ecx, (%%eax)\n\tpush %%esi\n\tmov %%eax, 4(%%ecx)\n\t"
        "call %P[refresh]\n\tcall %P[free]\n\tadd $4, %%esp"
        : : "S"(block), [refresh] "i"(&file::ResidentFileCatalog::Refresh),
            [free] "i"(&memory::HeapFree)
        : "eax", "ecx", "edx", "cc", "memory", COMPLETION_X87);
}

// The first package is pending before the engine load. The second test loads
// the engine first; keeping both shapes preserves the native read boundaries.
unsigned char __attribute__((noipa, optimize("no-omit-frame-pointer")))
PrimaryPackageInControl(unsigned package) {
    COMPLETION_FRAME;
    unsigned result;
    asm volatile("push %%edi\n\tmov %c[engine], %%ecx\n\tcall %P[test]"
        : "=a"(result)
        : "D"(package), [engine] "i"(NFS_AT(publishedFrontendController)),
          [test] "i"(&frontend::NameMatches_516b90)
        : "ecx", "edx", "cc", "memory", COMPLETION_X87);
    return static_cast<unsigned char>(result);
}

unsigned char __attribute__((noipa, optimize("no-omit-frame-pointer")))
AlternatePackageInControl(unsigned package) {
    COMPLETION_FRAME;
    unsigned result;
    asm volatile("mov %c[engine], %%ecx\n\tpush %%edi\n\tcall %P[test]"
        : "=a"(result)
        : "D"(package), [engine] "i"(NFS_AT(publishedFrontendController)),
          [test] "i"(&frontend::NameMatches_516b90)
        : "ecx", "edx", "cc", "memory", COMPLETION_X87);
    return static_cast<unsigned char>(result);
}

}  // namespace

void GameLoadCompletion::DrainCarLoads() {
    auto& cars = world::CarLoader::Current();
    unsigned busy = *reinterpret_cast<volatile unsigned*>(&cars.pendingState);
    Flow().waitReason = 6;
    while (busy != 0) {
        YieldAndServiceLoads();
        busy = *reinterpret_cast<volatile unsigned*>(&cars.pendingState);
    }
}

void GameLoadCompletion::ReleaseTransientMemory() {
    auto* const block = Cell<TransientLinks*>(NFS_AT(bss_009258A0));
    if (block != nullptr) {
        UnlinkAndFree(block);
    }
    Cell<TransientLinks*>(NFS_AT(bss_009258A0)) = nullptr;
    world::CarLoader_DefragmentPool(&world::CarLoader::Current());
}

void GameLoadCompletion::ResetLoadClock() {
    const unsigned count = Cell<unsigned>(NFS_AT(publishedWallClockTicks));
    auto* const scheduler = sim::ReadPublishedScheduler();
    world::Reset14_627860(scheduler, reinterpret_cast<void*>(count));
}

void GameLoadCompletion::ClearLoadingScreen() {
    const unsigned alternate = reinterpret_cast<unsigned>(::nfs::frontend::LoadingScreenEvent::CurrentPackageName());
    const unsigned primary = reinterpret_cast<unsigned>(static_cast<const char* volatile&>(frontend::PrimaryLoadingPackageNameSlot()));
    if (PrimaryPackageInControl(primary) != 0 ||
        AlternatePackageInControl(alternate) != 0) {
        LoadingScreenDismissal::Queue();
    }
}

void GameLoadCompletion::FinalizeReceivers() {
    // Addresses use unsigned arithmetic, including the native wrap at 32 bits.
    unsigned cursor = Cell<unsigned>(NFS_AT(loadReceiverRegistry, 4));
    const unsigned count = Cell<unsigned>(NFS_AT(loadReceiverRegistry, 12));
    const unsigned completed = Cell<unsigned>(NFS_AT(publishedWallClockTicks));
    unsigned end = cursor + count * 4u;
    Cell<unsigned>(NFS_AT(bss_009883A4)) = completed;
    Cell<unsigned>(NFS_AT(bss_009883A4, 8)) = 0;
    using FinishReceiver = void NFS_THISCALL(void* receiver);
    while (cursor != end) {
        void* const receiver = Cell<void*>(cursor);
        void* const table = Cell<void*>(reinterpret_cast<unsigned>(receiver));
        auto* const finish = Cell<FinishReceiver*>(reinterpret_cast<unsigned>(table) + 0x24);
        finish(receiver);
        const unsigned base = Cell<unsigned>(NFS_AT(loadReceiverRegistry, 4));
        const unsigned freshCount = Cell<unsigned>(NFS_AT(loadReceiverRegistry, 12));
        cursor += 4;
        end = base + freshCount * 4u;
    }
}

unsigned NFS_THISCALL StoreDemoExitCode(volatile copy::Bss_009883A4* state,
                                      unsigned code) {
    state->unk_0C = code;
    return code;
}

void GameLoadCompletion::RememberDemoExitCode(unsigned code) {
    StoreDemoExitCode(
        reinterpret_cast<volatile copy::Bss_009883A4*>(NFS_AT(bss_009883A4)), code);
}

unsigned __attribute__((noipa, optimize("no-omit-frame-pointer")))
GameLoadCompletion::SnapshotCompletedMemory() {
    COMPLETION_FRAME;
    unsigned result;
    asm volatile("push $0\n\tcall %P[largest]\n\t"
        "mov %%eax, %c[free]\n\tmov %c[configuration], %%eax\n\t"
        "add $4, %%esp\n\tmov %%eax, %c[saved]"
        : "=a"(result)
        : [largest] "i"(&memory::HeapLargestFreeBlock),
          [free] "i"(NFS_AT(bss_00925884)),
          [configuration] "i"(NFS_AT(realTimeTicks)),
          [saved] "i"(NFS_AT(bss_00925888))
        : "ecx", "edx", "cc", "memory", COMPLETION_X87);
    return result;
}

unsigned GameLoadCompletion::Finish() {
    DrainCarLoads();
    ReleaseTransientMemory();
    ResetLoadClock();
    ClearLoadingScreen();
    FinalizeReceivers();
    return SnapshotCompletedMemory();
}

unsigned GameLoadCompletion::WaitForSimulation() {
    const int state = __builtin_bit_cast(int, ::nfs::sim::SimulationWorld::CurrentState());
    auto& flow = Flow();
    const unsigned char active = flow.scopeActive;
    if (active != 0) {
        flow.scopeActive = 0;
    }
    if (state > 1) {
        flow.callback = reinterpret_cast<unsigned>(&Finish);
        flow.name = world_load_names::FinishedGameLoading.Text();
    } else {
        flow.callback = reinterpret_cast<unsigned>(&WaitForSimulation);
        flow.name = world_load_names::WaitForSimulation.Text();
    }
    flow.context = 0;
    return 0;
}

}  // namespace nfs::init

NFS_BIND_CODE(0x006627E0, nfs::init::GameLoadCompletion::Finish);
NFS_DIAGNOSTIC_CODE(0x006627E0, nfs::init::GameLoadCompletion::Finish);
NFS_BIND_CODE(0x006628F0, nfs::init::GameLoadCompletion::WaitForSimulation);
NFS_BIND_CODE(0x006bccc0, nfs::init::StoreDemoExitCode);
NFS_DIAGNOSTIC_CODE(0x006bccc0, nfs::init::StoreDemoExitCode);
NFS_DIAGNOSTIC_CODE(0x006628F0, nfs::init::GameLoadCompletion::WaitForSimulation);
