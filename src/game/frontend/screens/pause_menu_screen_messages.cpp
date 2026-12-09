#include "game/frontend/screens/modal_presentation_state.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/screens/unpause_event.h"
#include "game/frontend/screens/quit_to_frontend_event.h"
#include "game/race/events/restart_race_event.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/pause_menu_screen.h"

#include "game/frontend/widgets/feobject.h"
#include "game/race/parameters/race_parameters.h"
#include "game/race/status/race_status.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory { void* BumpAllocate(unsigned); }
namespace nfs::frontend {
void* NFS_THISCALL LookupName(void*, const char*);
void* NFS_THISCALL FindByMatcher(void*, const void*);
bool RaiseInGameDialog_549460(unsigned);
void SelectChildByKey_524920(const char*, const void*, const void*, char);

}

namespace nfs::frontend {
namespace {
constexpr unsigned kEntryKey = 0x47ff4e7cu;
constexpr unsigned kChildKey = 0xde6eff34u;
void BindWorld() {
    void* const world = *reinterpret_cast<void* volatile*>(::nfs::race::PublishedRaceStatus::Address());
    if (world != nullptr) race::RaceStatus::ClearBinScoreFlag2(static_cast<race::RaceStatus*>(world));
}
void Open(unsigned name, unsigned payload) {
    void* const registry = *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
    ::nfs::frontend::ScreenPackageStack::Switch(registry, reinterpret_cast<unsigned char*>(name),
                      reinterpret_cast<void*>(payload), nullptr, 0);
}

enum class ArenaMessage { Plain, Tuning, MainMenu, WorldExit, Abandon };
struct MessageConstruction {
    volatile unsigned* cell;
    ArenaMessage message;
    unsigned size;
    volatile bool armed = false;
};
void ReleaseMessage(void* payload) {
    auto& state = *static_cast<MessageConstruction*>(payload);
    if (state.armed) {
        state.armed = false;
        // Every native funclet reads the allocation from the original S+0xc cell.
        void* const allocation = reinterpret_cast<void*>(*state.cell);
        CodeAt<void(void*, unsigned)>(0x00627420u)(allocation, state.size);
    }
}
void ConstructMessage(void* payload) {
    auto& state = *static_cast<MessageConstruction*>(payload);
    void* const allocation = memory::BumpAllocate(state.size);
    *state.cell = reinterpret_cast<unsigned>(allocation);
    state.armed = true;
    if (allocation != nullptr) {
        switch (state.message) {
        case ArenaMessage::Plain:
            ::nfs::frontend::UnpauseEvent::ConstructEntry(allocation);
            break;
        case ArenaMessage::Tuning:
            CodeAt<void NFS_THISCALL(void*, int)>(0x0063ad30u)(allocation, 5);
            break;
        case ArenaMessage::MainMenu:
            ::nfs::frontend::QuitToFrontendEvent::ConstructEntry(
                allocation, 1, reinterpret_cast<const char*>(NFS_AT(rdata_0089AE54)));
            break;
        case ArenaMessage::WorldExit: {
            void* const world = *reinterpret_cast<void* volatile*>(::nfs::race::PublishedRaceStatus::Address());
            const unsigned kind = *reinterpret_cast<volatile unsigned*>(static_cast<unsigned char*>(world) + 0x1964);
            ::nfs::frontend::QuitToFrontendEvent::ConstructEntry(
                allocation, kind == 2 ? 2 : 1, 0);
            break;
        }
        case ArenaMessage::Abandon:
            race::RestartRaceEvent::ConstructEntry(allocation);
            break;
        }
    }
    state.armed = false;
}
void PublishMessage(volatile unsigned& cell, ArenaMessage message, unsigned size) {
    MessageConstruction state{&cell, message, size};
    platform::RunWithRuntimeCleanup(ConstructMessage, ReleaseMessage, &state);
}

// 550351..550369: one physical Post argument survives the Init call. Its address
// is published into the same caller cell previously used for allocations.
__attribute__((naked, noinline)) void PostAbandonment(void*, volatile unsigned*) {
    asm volatile(
        "movl 4(%esp), %ecx\n\t"
        "movl 8(%esp), %edx\n\t"
        "pushl $0x20d60dbf\n\t"
        "movl %esp, (%edx)\n\t"
        "call " NFS_ASM_CODE(5310528) "\n\t"  // 0x510840
        "movl %eax, %ecx\n\t"
        "call " NFS_ASM_CODE(6638320) "\n\t"  // 0x654AF0, RET4
        "ret\n\t");
}
}

void PauseMenuScreen::ClearCurrentChild() {
    const char* const package = static_cast<volatile PauseMenuScreen*>(this)->menu.base.packageName;
    if (package == nullptr) return;
    void* const registry = *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
    void* const owner = LookupName(registry, package);
    if (owner == nullptr) return;
    auto* const entry = static_cast<FEObject*>(FindByMatcher(owner, reinterpret_cast<const void*>(kEntryKey)));
    if (entry == nullptr) return;
    void* const child = entry->FindScript(reinterpret_cast<const void*>(kChildKey));
    if (child == nullptr) return;
    entry->MakeScriptCurrent(child, 0);
    *reinterpret_cast<volatile unsigned*>(static_cast<unsigned char*>(child) + 0x10) = 0;
}

void PauseMenuScreen::ExecutePendingAction(volatile unsigned& allocationCell) {
    auto* const fields = static_cast<volatile PauseMenuScreen*>(this);
    if (fields->menu.pendingMessage == 0x911ab364u) {
        PublishMessage(allocationCell, ArenaMessage::Plain, 8);
        return;
    }
    const unsigned pending = *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_0091CA2C));
    switch (pending) {
    case 0x33195cf0u: {
        void* const database = *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CF90));
        auto* const flags = reinterpret_cast<volatile unsigned*>(static_cast<unsigned char*>(database) + 0x12c);
        *flags = *flags | 0x10u;
        Open(NFS_AT(rdata_00897464), 1);
        return;
    }
    case 0x0506202du:
        PublishMessage(allocationCell, ArenaMessage::Tuning, 0xc);
        return;
    case 0x78f1c035u:
        Open(NFS_AT(rdata_00897394), 0);
        return;
    case 0x85162cb0u:
        BindWorld();
        PublishMessage(allocationCell, ArenaMessage::MainMenu, 0x10);
        return;
    case 0xcdd2635au: {
        PublishMessage(allocationCell, ArenaMessage::Plain, 8);
        BindWorld();
        unsigned carrier[4];
        PostAbandonment(carrier, &allocationCell);
        return;
    }
    case 0xe5c9c609u:
        BindWorld();
        PublishMessage(allocationCell, ArenaMessage::WorldExit, 0x10);
        return;
    case 0xfbdf2ee3u: {
        void* const world = *reinterpret_cast<void* volatile*>(::nfs::race::PublishedRaceStatus::Address());
        if (world != nullptr) {
            const auto* const parameters = *reinterpret_cast<const race::RaceParameters* volatile*>(static_cast<unsigned char*>(world) + 0x1968);
            if (parameters != nullptr && static_cast<unsigned char>(parameters->ReadFlag(0x8cb01abfu, 4u)) != 0) {
                auto* const leave = *reinterpret_cast<unsigned char* volatile*>(NFS_AT(bss_0091CB20));
                static_cast<volatile unsigned char*>(leave)[0x2b] = 1;
            }
        }
        PublishMessage(allocationCell, ArenaMessage::Abandon, 8);
        PublishMessage(allocationCell, ArenaMessage::Plain, 8);
        return;
    }
    case 0xfdae152fu:
        PublishMessage(allocationCell, ArenaMessage::Plain, 8);
        return;
    default: return;
    }
}

void PauseMenuScreen::HandleMessage(unsigned key, unsigned third, volatile unsigned* arguments) {
    auto* const fields = static_cast<volatile PauseMenuScreen*>(this);
    if (key == 0x911ab364u && fields->restricted != 0) return;
    const unsigned second = arguments[2];
    const unsigned first = arguments[1];
    menu.HandleMessage(key, reinterpret_cast<void*>(first), second, third);
    switch (key) {
    case 0x30eb8f53u: case 0x30f32a49u: case 0x43da9fd0u:
    case 0x451e768eu: case 0xc9bfd1c3u: case 0xe1a57d51u:
        ClearCurrentChild();
        return;
    case 0x35f8620bu:
        if (*reinterpret_cast<volatile unsigned char*>(NFS_ADDR(::nfs::frontend::PendingInGameDialogRequest())) == 1)
            RaiseInGameDialog_549460(0);
        return;
    case 0x911ab364u: {
        if (fields->restricted != 0) return;
        ClearCurrentChild();
        const unsigned freshSecond = arguments[2];
        const unsigned freshFirst = arguments[1];
        menu.RememberMessage(0x911ab364u, freshFirst, freshSecond, third);
        return;
    }
    case 0xb4623f67u: {
        RestartSelection();
        const char* const package = fields->menu.base.packageName;
        void* const registry = *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
        ScreenEventQueue::QueueForName(
            reinterpret_cast<const ScreenPackageStack*>(registry), 0xc6341ff6u, package, -4, 0xff);
        return;
    }
    case 0xb5af2461u:
        if (fields->restricted != 0) return;
        *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_0091CA2C)) = 0xfdae152fu;
        SelectChildByKey_524920(fields->menu.base.packageName,
            reinterpret_cast<const void*>(kEntryKey), reinterpret_cast<const void*>(kChildKey), 1);
        return;
    case 0xe1fde1d1u:
        ExecutePendingAction(arguments[2]);
        return;
    default: return;
    }
}
}  // namespace nfs::frontend

extern "C" void PauseMenuDispatch(nfs::frontend::PauseMenuScreen*, volatile unsigned*)
    __asm__("nfs_pause_menu_dispatch");
extern "C" void PauseMenuDispatch(nfs::frontend::PauseMenuScreen* screen, volatile unsigned* arguments) {
    const unsigned third = arguments[3];
    const unsigned key = arguments[0];
    screen->HandleMessage(key, third, arguments);
}
