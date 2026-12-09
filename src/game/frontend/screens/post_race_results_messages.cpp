#include "game/net/sessions/online_manager_storage.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/modal_presentation_state.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/screens/screen_presence.h"
#include "game/frontend/screens/unpause_event.h"
#include "game/frontend/screens/quit_to_frontend_event.h"
#include "game/race/events/restart_race_event.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/net/sessions/sessionrecords.h"
#include "game/net/rooms/lobbycore.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/postraceresultsscreen.h"
#include "game/race/status/race_status.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
void NFS_THISCALL SortAndRankRacers_5fde80(void*);
}
namespace nfs::memory { void* BumpAllocate(unsigned); }
namespace nfs::frontend {
namespace {
void* Screens() { return *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController)); }
const char* PhotoPackage() { return reinterpret_cast<const char*>(NFS_AT(rdata_00897420)); }
using HasChild = unsigned char(const char*, unsigned, unsigned);
using PostRecord = void*(const char*, const char*, unsigned, unsigned, unsigned,
                         unsigned, unsigned, unsigned, unsigned, unsigned);
using Pop = void NFS_THISCALL(void*, unsigned);
bool AnyFinishFlag(PostRaceRacer* racer) {
    if (racer == nullptr) return false;
    auto* const fields = static_cast<volatile PostRaceRacer*>(racer);
    return fields->finished != 0 || fields->disqualified != 0 || fields->busted != 0 ||
           fields->retired != 0 || fields->abandoned != 0;
}
void PostConfirmation(const char* package, unsigned answer, unsigned caption) {
    CodeAt<PostRecord>(0x00598c00u)(package, reinterpret_cast<const char*>(NFS_AT(rdata_0089736C)),
        1, 0x417b2601u, 0x1a294dadu, answer, 0xb4623f67u, 0xb4623f67u, 1, caption);
}
// The native FST narrows into the actual argument cell without popping ST0.
// FCOMP and its C0 test still see the original extended result (NaN refuses).
__attribute__((naked, noinline)) unsigned FormatCountdown(void*, volatile unsigned*, char*) {
    asm volatile(
        "pushl %esi\n\tpushl %edi\n\tmovl 12(%esp), %ecx\n\t"
        "movl 16(%esp), %esi\n\tmovl 20(%esp), %edi\n\t"
        "call nfs_read_online_racer_time_remaining\n\t"
        "fsts (%esi)\n\tfcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
        "fnstsw %ax\n\ttestb $1, %ah\n\tjnz 1f\n\t"
        "pushl (%esi)\n\tmovl %esi, %ecx\n\t"
        "call " NFS_ASM_CODE(5349536) "\n\t"
        "pushl $0\n\tpushl %edi\n\tmovl %esi, %ecx\n\t"
        "call " NFS_ASM_CODE(6637472) "\n\t"
        "movl $1, %eax\n\tjmp 2f\n\t1:\n\txorl %eax, %eax\n\t"
        "2:\n\tpopl %edi\n\tpopl %esi\n\tret\n\t");
}
// Pending zero, then pending callback/owner pair across their singleton readers.
// The roster getter uses the named symbol declared by RosterOwnerPrefix.
__attribute__((naked, noinline)) void RegisterOnlineWait(PostRaceResultsScreen*) {
    asm volatile(
        "pushl %esi\n\tmovl 8(%esp), %esi\n\tpushl $0\n\t"
        "call " NFS_ASM_CODE(7950208) "\n\tmovl %eax, %ecx\n\t"
        "call " NFS_ASM_CODE(7988752) "\n\t"
        "pushl %esi\n\tpushl $" NFS_ASM_CODE(5905536) "\n\t"
        "call nfs_roster_owner_instance\n\tmovl %eax, %ecx\n\t"
        "call " NFS_ASM_CODE(7912352) "\n\tpopl %esi\n\tret\n\t");
}
__attribute__((naked, noinline)) int PostWaitingDialog(const char*) {
    asm volatile(
        "pushl %esi\n\tmovl 8(%esp), %esi\n\tpushl $0x144849c1\n\t"
        "call " NFS_ASM_LOCALIZATION_LOOKUP "\n\t"
        "pushl %eax\n\tpushl $2\n\tpushl $" NFS_ASM_AT(sharedZeroSentinel, +0x0, 0x00890978) "\n\tpushl %esi\n\t"
        "call " NFS_ASM_CODE(5866896) "\n\taddl $20, %esp\n\tpopl %esi\n\tret\n\t");
}
// The same physical key word is pending across InitId and consumed by Post RET4.
__attribute__((naked, noinline)) void SendFinishNotice(void*) {
    asm volatile(
        "movl 4(%esp), %ecx\n\tpushl $0x20d60dbf\n\t"
        "call " NFS_ASM_CODE(5310528) "\n\tmovl %eax, %ecx\n\t"
        "call " NFS_ASM_CODE(6638320) "\n\tret\n\t");
}
// 5A768B..7699 leaves Step's zero pending beneath the allocation size.
__attribute__((naked, noinline)) void* AllocateAfterStep() {
    asm volatile(
        "pushl $0\n\tcall " NFS_ASM_CODE(5336832) "\n\t"
        "pushl $16\n\tcall " NFS_ASM_CODE(6452224) "\n\t"
        "addl $8, %esp\n\tret\n\t");
}
}
void PostRaceResultsScreen::PostNotice() {
    unsigned message[4];
    SendFinishNotice(message);
}
void PostRaceResultsScreen::PublishEvent(volatile unsigned& cell, Event event, unsigned credit) {
    struct Credit {
        volatile unsigned* cell;
        Event event;
        unsigned stage;
        unsigned size;
        volatile bool armed = false;
    } state{&cell, event, credit, event == Event::Leave ? 0x10u : 8u};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& state = *static_cast<Credit*>(payload);
        void* const block = state.stage == 2 ? AllocateAfterStep() : memory::BumpAllocate(state.size);
        *state.cell = reinterpret_cast<unsigned>(block);
        state.armed = true;
        if (block != nullptr) {
            switch (state.event) {
            case Event::Head: ::nfs::frontend::UnpauseEvent::ConstructEntry(block); break;
            case Event::Plain: race::RestartRaceEvent::ConstructEntry(block); break;
            case Event::Leave:
                ::nfs::frontend::QuitToFrontendEvent::ConstructEntry(block, 1, 0);
                break;
            }
        }
        state.armed = false;
    }, [](void* payload) {
        auto& state = *static_cast<Credit*>(payload);
        const bool armed = state.armed;
        state.armed = false;
        if (armed) CodeAt<void(void*, unsigned)>(0x00627420u)(
            reinterpret_cast<void*>(*state.cell), state.size);
    }, &state);
}
void PostRaceResultsScreen::SelectDefaultChild() {
    auto* const fields = static_cast<volatile PostRaceResultsScreen*>(this);
    if (CodeAt<HasChild>(0x00524a10u)(fields->base.packageName, 0x47ff4e7cu, 0x1335f0u) == 0)
        ::nfs::frontend::FEPackage::SelectCurrentObjectScript(fields->base.packageName, 0x47ff4e7cu, 0x1335f0u, 1);
}
void PostRaceResultsScreen::ConfirmFinish() {
    auto* const fields = static_cast<volatile PostRaceResultsScreen*>(this);
    if (CodeAt<HasChild>(0x00524a10u)(fields->base.packageName, 0x57efb2fbu, 0x7de71e0fu) != 0) return;
    auto* const session = static_cast<volatile post_race::Session*>(post_race::CurrentSession());
    if (session->mode == 2 &&
        static_cast<unsigned char>(session->parameters->ReadFlag(0xff5ee5d6u, 5)) != 0) {
        auto* const held = fields->selectedRecord; // after ReadFlag, not before it.
        if (AnyFinishFlag(held) && static_cast<volatile PostRaceRacer*>(held)->place != 1) {
            PostConfirmation(fields->base.packageName, 0x30ed2368u, 0x9887eb98u);
            return;
        }
    }
    SelectDefaultChild();
}
void PostRaceResultsScreen::MoveRacer(bool forward) {
    auto* const fields = static_cast<volatile PostRaceResultsScreen*>(this);
    if (fields->page == 0) return;
    if (forward) {
        const int selected = fields->selectedRacer;
        const int count = fields->racerCount;
        const int next = static_cast<int>(static_cast<unsigned>(selected) + 1u);
        fields->selectedRacer = next;
        if (next >= count) fields->selectedRacer = 0;
    } else {
        const int next = static_cast<int>(static_cast<unsigned>(fields->selectedRacer) - 1u);
        fields->selectedRacer = next;
        if (next < 0) fields->selectedRacer = static_cast<int>(static_cast<unsigned>(fields->racerCount) - 1u);
    }
    Refresh();
}
void PostRaceResultsScreen::CyclePage() {
    auto* const fields = static_cast<volatile PostRaceResultsScreen*>(this);
    const int kind = fields->raceKind;
    const unsigned page = fields->page;
    if (kind == 4) fields->page = (page != 2 ? 1 : 0) + 1;
    else {
        const unsigned next = page + 1;
        fields->page = next;
        if (next == 3) fields->page = 0;
    }
    Refresh();
}
bool PostRaceResultsScreen::PublishCountdown(volatile unsigned& cell) {
    void* const counter = *reinterpret_cast<void* volatile*>(NFS_AT(onlineManagerStorage, 4));
    if (counter == nullptr) return false;
    char text[16];
    if (FormatCountdown(counter, &cell, text) == 0) return false;
    using SetText = int(const char*, unsigned, const char*);
    ::nfs::frontend::FormatPackageText(static_cast<volatile PostRaceResultsScreen*>(this)->base.packageName,
                                0x77ce0364u, text);
    return true;
}
void PostRaceResultsScreen::UpdateWaitingDialog() {
    auto* const fields = static_cast<volatile PostRaceResultsScreen*>(this);
    if (*reinterpret_cast<volatile unsigned char*>(NFS_ADDR(::nfs::frontend::PendingInGameDialogRequest())) == 0 &&
        static_cast<void* const volatile&>(::nfs::frontend::ActiveInGameDialogSlot()) == nullptr &&
        *reinterpret_cast<volatile int*>(NFS_AT(onlineManagerStorage)) == 6 &&
        static_cast<volatile post_race::Database*>(post_race::CurrentDatabase())->onlinePlayers >= 2 &&
        *reinterpret_cast<volatile unsigned char*>(reinterpret_cast<unsigned char*>(::nfs::net::LobbyCore::Global()) + 0x71) != 0) {
        RegisterOnlineWait(this);
        if (fields->waitingDialog == 0) {
            const char* const package = fields->base.packageName;
            fields->waitingDialog = PostWaitingDialog(package);
        }
    } else if (fields->waitingDialog > 0) {
        ::nfs::frontend::OwnedDialogSession::Dismiss(fields->waitingDialog);
        fields->waitingDialog = 0;
    }
}
void PostRaceResultsScreen::UpdateOnline(volatile unsigned& cell) {
    if (!post_race::IsOnline()) return;
    if (!PublishCountdown(cell)) {
        auto* const fields = static_cast<volatile PostRaceResultsScreen*>(this);
        if (CodeAt<HasChild>(0x00524a10u)(fields->base.packageName, 0x7d913050u, 0x33113acu) == 0)
            ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
                fields->base.packageName, 0x7d913050u, 0x33113acu, 1);
    }
    UpdateWaitingDialog();
    attrib::SortAndRankRacers_5fde80(post_race::CurrentSession());
    Refresh();
}
void PostRaceResultsScreen::LeavePhoto(volatile unsigned& cell) {
    PublishEvent(cell, Event::Head, 0);
    if (NameExists_516b50(Screens(), PhotoPackage())) {
        *reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_0091CF40)) = 1;
        return;
    }
    PublishEvent(cell, Event::Plain, 1);
}
void PostRaceResultsScreen::LeaveResults(volatile unsigned& cell) {
    if (post_race::IsOnline()) {
        if (*reinterpret_cast<volatile int*>(NFS_AT(onlineManagerStorage)) != 6) return;
        PublishEvent(cell, Event::Leave, 2);
    }
    if (post_race::IsOnline()) return;
    if (NameExists_516b50(Screens(), PhotoPackage())) {
        ::nfs::frontend::ScreenPackageStack::PopAs<Pop>(Screens(), 1);
        if (NameExists_516b50(Screens(), reinterpret_cast<const char*>(NFS_AT(rdata_0089CC28))))
            ::nfs::frontend::ScreenPackageStack::PopAs<Pop>(Screens(), 1);
        return;
    }
    const bool finished = AnyFinishFlag(static_cast<volatile PostRaceResultsScreen*>(this)->selectedRecord);
    auto* session = post_race::CurrentSession();
    const auto* const parameters = static_cast<volatile post_race::Session*>(session)->parameters;
    bool busy = false;
    if (parameters != nullptr) {
        busy = static_cast<unsigned char>(parameters->ReadFlag(0x8cb01abfu, 4)) != 0;
        session = post_race::CurrentSession();
    }
    if (session != nullptr && static_cast<volatile post_race::Session*>(session)->mode == 2 && !busy) {
        if (finished) {
            race::RaceStatus::ClearBinScoreFlag2(reinterpret_cast<race::RaceStatus*>(session));
            PostNotice();
        }
        PublishEvent(cell, Event::Head, 3);
    } else if (finished) PublishEvent(cell, Event::Leave, 4);
    else PublishEvent(cell, Event::Head, 5);
}
void PostRaceResultsScreen::HandleMessage(unsigned key, volatile unsigned& callerCell) {
    auto* const fields = static_cast<volatile PostRaceResultsScreen*>(this);
    switch (key) {
    case 0x35f8620bu:
        if (post_race::IsOnline()) {
            ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
                fields->base.packageName, 0x812a09d4u, 0x16a259u, 1);
            ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
                fields->base.packageName, 0x5d85a9fu, 0x5079c8f8u, 1);
            CodeAt<void(const char*, unsigned)>(0x00527db0u)(fields->base.packageName, 0xb9a5851fu);
        }
        break;
    case 0x2c0e485au: CodeAt<void(const char*)>(0x00533460u)(fields->base.packageName); break;
    case 0x406415e3u: ConfirmFinish(); break;
    case 0x30ed2368u: SelectDefaultChild(); break;
    case 0x5073ef13u: MoveRacer(false); break;
    case 0xd9feec59u: MoveRacer(true); break;
    case 0xb4623f67u: {
        const char* const package = fields->base.packageName;
        ScreenEventQueue::QueueWithDefaultCommand(
            reinterpret_cast<const ScreenPackageStack*>(Screens()), 0xc6341ff6u, package, 0);
        break;
    }
    case 0xc519bfc3u: CyclePage(); break;
    case 0xc98356bau: UpdateOnline(callerCell); break;
    case 0xc519bfc4u:
        if (!post_race::IsOnline()) PostConfirmation(fields->base.packageName, 0xe1a57d51u, 0x4d3399a8u);
        break;
    case 0xe1a57d51u: LeavePhoto(callerCell); break;
    case 0xe1fde1d1u: LeaveResults(callerCell); break;
    default: break;
    }
}
} // namespace nfs::frontend
