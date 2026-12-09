#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/race/status/race_publication.h"
#include "game/math/vectors/vector_constants.h"
#include "game/message/events/event_record_storage.h"
#include "game/frontend/screens/unpause_event.h"
#include "game/frontend/screens/quit_to_frontend_event.h"
#include "game/race/events/restart_race_event.h"
#include "game/message/events/vector_event.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/main_menu_transition.h"
#include "game/frontend/save/memory_card.h"
#include "game/frontend/screens/photofinishscreen.h"
#include "game/audio/nis/sound_channel_flags.h"

#include "game/frontend/loading/events.h"
#include "game/race/database/race_bin.h"
#include "game/race/database/race_database.h"
#include "game/race/parameters/race_parameters.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory { void* BumpAllocate(unsigned); }
namespace nfs::frontend {
bool NFS_THISCALL NameExists_516b50(void*, const char*);
bool NFS_THISCALL TestOrClaim_5dca70(void*, unsigned, unsigned);
void* NFS_THISCALL Construct_624360(void*, int);
void* NFS_THISCALL EShowResults_EShowResults(void*, unsigned, unsigned char);
}

namespace nfs::frontend {
namespace {
void* Screens() { return *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController)); }
void* Database() { return *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CF90)); }
void* RaceRegistry() { return *reinterpret_cast<void* volatile*>(::nfs::race::PublishedRaceDatabase::Address()); }
void* RaceSession() { return *reinterpret_cast<void* volatile*>(::nfs::race::PublishedRaceStatus::Address()); }
template<class T> T Read(void* owner, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(owner) + offset);
}

// The third cinematic argument remains on the stack across the zero-argument
// attribute reader; the following RET0xc consumes that same word.
__attribute__((naked, noinline)) void ConstructRaceCinematic(void*, void*) {
    asm volatile(
        "pushl %esi\n\t"
        "movl 8(%esp), %esi\n\t"
        "movl 12(%esp), %ecx\n\t"
        "pushl $0\n\t"
        "call " NFS_ASM_CODE(6278144) "\n\t" // 5FCC00
        "pushl %eax\n\t"
        "pushl $" NFS_ASM_AT(cinematicsResourceToken, +0x0, 0x00894940) "\n\t" // 894940
        "movl %esi, %ecx\n\t"
        "call " NFS_ASM_CODE(6426912) "\n\t" // 621120
        "popl %esi\n\tret\n\t");
}

// 5A7EFC..5A7F0F and the two matching sites: package and zero are
// physically pending while Hash executes; the registry is held across it.
__attribute__((naked, noinline)) void EmitNamedEvent(void*, const char*, const char*) {
    asm volatile(
        "pushl %esi\n\t"
        "movl 8(%esp), %esi\n\t"
        "movl 12(%esp), %eax\n\t"
        "movl 16(%esp), %edx\n\t"
        "pushl $0\n\tpushl %eax\n\tpushl %edx\n\t"
        "call " NFS_ASM_CODE(4590576) "\n\t" // 460BF0
        "addl $4, %esp\n\tpushl %eax\n\t"
        "movl %esi, %ecx\n\t"
        "call " NFS_ASM_CODE(5336208) "\n\t" // 516C90
        "popl %esi\n\tret\n\t");
}
__attribute__((naked, noinline)) void PostNotice(void*, volatile unsigned*) {
    asm volatile(
        "movl 4(%esp), %ecx\n\t"
        "movl 8(%esp), %edx\n\t"
        "pushl $0x20d60dbf\n\t"
        "movl %esp, (%edx)\n\t"
        "call " NFS_ASM_CODE(5314496) "\n\t" // 5117C0
        "movl %eax, %ecx\n\t"
        "call " NFS_ASM_CODE(6638320) "\n\t" // 654AF0 RET4
        "ret\n\t");
}
}

void PhotoFinishScreen::EmitNamed(unsigned name) {
    const char* const package = static_cast<volatile PhotoFinishScreen*>(this)->base.packageName;
    void* const registry = Screens();
    EmitNamedEvent(registry, package, reinterpret_cast<const char*>(name));
}

void PhotoFinishScreen::PublishEvent(volatile unsigned& cell, Event event, unsigned value, unsigned extra) {
    struct Construction {
        volatile unsigned* cell;
        Event event;
        unsigned value;
        unsigned extra;
        unsigned size;
        volatile bool armed = false;
    };
    unsigned size;
    switch (event) {
    case Event::Plain: case Event::ExitSpeedTrap: case Event::Abandon: size = 8; break;
    case Event::Fade: case Event::Start: size = 0xc; break;
    case Event::Cinematic: case Event::CinematicFromRace: size = 0x14; break;
    case Event::Slowdown: size = 0x44; break;
    default: size = 0x10; break;
    }
    Construction state{&cell, event, value, extra, size};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& state = *static_cast<Construction*>(payload);
        void* const block = memory::BumpAllocate(state.size);
        *state.cell = reinterpret_cast<unsigned>(block);
        state.armed = true;
        if (block != nullptr) {
            switch (state.event) {
            case Event::Plain:
                ::nfs::frontend::UnpauseEvent::ConstructEntry(block); break;
            case Event::ExitSpeedTrap:
                ::nfs::message::EventRecordStorage::InitializeHeader<
                    ::nfs::message::QueuedEventHeader::AutoSave>(block); break;
            case Event::Abandon:
                race::RestartRaceEvent::ConstructEntry(block); break;
            case Event::Fade: FadeScreenEvent::Construct(block, 0); break;
            case Event::Start: Construct_624360(block, 2); break;
            case Event::MainMenu:
                ::nfs::frontend::QuitToFrontendEvent::ConstructEntry(
                    block, state.value, reinterpret_cast<const char*>(state.extra)); break;
            case Event::Results: {
                auto* const screen = reinterpret_cast<volatile PhotoFinishScreen*>(state.value);
                const unsigned mode = screen->mode;
                EShowResults_EShowResults(block, mode, 0); break;
            }
            case Event::Cinematic:
                CodeAt<void* NFS_THISCALL(void*, const void*, const void*, void*)>(0x00621120u)(
                    block, reinterpret_cast<const void*>(NFS_AT(cinematicsResourceToken)),
                    reinterpret_cast<const void*>(state.value), nullptr); break;
            case Event::CinematicFromRace: {
                void* const parameters = Read<void*>(RaceSession(), 0x1968);
                ConstructRaceCinematic(block, parameters); break;
            }
            case Event::Sound:
                CodeAt<void* NFS_THISCALL(void*, void*, unsigned)>(0x006253d0u)(
                    block, reinterpret_cast<void*>(7), state.value); break;
            case Event::Slowdown: {
                const unsigned a = ::nfs::math::vectorConstants.ReadZeroWord(0);
                const unsigned b = ::nfs::math::vectorConstants.ReadZeroWord(1);
                const unsigned d = ::nfs::math::vectorConstants.ReadZeroWord(3);
                const unsigned c = ::nfs::math::vectorConstants.ReadZeroWord(2);
                static_cast<::nfs::message::VectorEvent*>(block)->Initialize({{
                    a,b,c,d, a,b,c,d, a,b,c,d, 0,0,0x9fe1ee17u}}); break;
            }
            }
        }
        state.armed = false;
    }, [](void* payload) {
        auto& state = *static_cast<Construction*>(payload);
        if (state.armed) {
            state.armed = false;
            CodeAt<void(void*, unsigned)>(0x00627420u)(reinterpret_cast<void*>(*state.cell), state.size);
        }
    }, &state);
}

void PhotoFinishScreen::SendNotice(volatile unsigned& cell) {
    unsigned char notice[0x10];
    PostNotice(notice, &cell);
}
void PhotoFinishScreen::PopAndStart(volatile unsigned& cell) {
    ::nfs::frontend::ScreenPackageStack::Pop(Screens(), 1);
    PublishEvent(cell, Event::Start);
}
unsigned PhotoFinishScreen::CountRefusedEvents(unsigned rank, volatile unsigned& cell) {
    cell = 0;
    void* const found = reinterpret_cast<const race::RaceDatabase*>(RaceRegistry())->FindBin(rank);
    unsigned index = 0;
    for (;;) {
        const unsigned count = CodeAt<unsigned NFS_THISCALL(void*)>(0x005dcf60u)(found);
        if (index >= count) break;
        void* const registry = RaceRegistry();
        const unsigned key = static_cast<race::RaceBin*>(found)->EventHash(0xd5a174aau, index);
        if (!TestOrClaim_5dca70(registry, key, 2)) ++cell;
        ++index;
    }
    return cell;
}
void PhotoFinishScreen::FinishWithoutRace(volatile unsigned& cell) {
    const unsigned flags = Read<unsigned>(Database(), 0x12c);
    if ((flags & 2) != 0 &&
        static_cast<MemoryCard*>(*reinterpret_cast<void* volatile*>(
            NFS_AT(bss_0091CB20)))->IsSaveAllowed(0) != 0) {
        MainMenuTransition::Request(nullptr, nullptr, 0x100b1u, nullptr, nullptr, nullptr, nullptr);
        return;
    }
    PublishEvent(cell, Event::MainMenu, 1);
}
void PhotoFinishScreen::FinishSpeedTrap(volatile unsigned& cell) {
    PublishEvent(cell, Event::Plain);
    PublishEvent(cell, Event::ExitSpeedTrap);
    SendNotice(cell);
    ::nfs::audio::SoundChannelFlags::Apply(
        0, 0xc, reinterpret_cast<const char*>(NFS_AT(rdata_008A2A24)));
}
void PhotoFinishScreen::FinishRace(volatile unsigned& cell) {
    void* const session = RaceSession();
    if (session == nullptr || Read<int>(session, 0x1964) != 2) {
        FinishWithoutRace(cell);
        return;
    }
    const auto* const parameters = static_cast<const race::RaceParameters*>(Read<void*>(session, 0x1968));
    if (static_cast<unsigned char>(parameters->ReadFlag(0xff5ee5d6u, 5)) == 0) {
        PublishEvent(cell, Event::Plain);
        SendNotice(cell);
        return;
    }
    const unsigned rank = Read<unsigned char>(Read<void*>(Database(), 0x10), 0xb0);
    const unsigned refused = CountRefusedEvents(rank, cell);
    PublishEvent(cell, Event::Fade);
    if (rank == 1) {
        if (refused != 1) PopAndStart(cell);
        else { ::nfs::frontend::ScreenPackageStack::Pop(Screens(), 1); SendNotice(cell); }
    } else if (refused != 0) PopAndStart(cell);
    else PublishEvent(cell, Event::MainMenu, 2, NFS_AT(rdata_0089AFFC));
}
void PhotoFinishScreen::OpenResults(volatile unsigned& cell) {
    EmitNamed(NFS_AT(rdata_008A2A30));
    if (!NameExists_516b50(Screens(), reinterpret_cast<const char*>(NFS_AT(rdata_0089CC28))))
        ::nfs::frontend::ScreenPackageStack::PushAs<void NFS_THISCALL(void*, const char*, void*, void*, char)>(
            Screens(), reinterpret_cast<const char*>(NFS_AT(rdata_0089CC28)), nullptr, nullptr, 0);
    PublishEvent(cell, Event::Results, reinterpret_cast<unsigned>(this));
}
void PhotoFinishScreen::HandleMessage(unsigned key, volatile unsigned& cell) {
    auto* const fields = static_cast<volatile PhotoFinishScreen*>(this);
    switch (key) {
    case 0xc519bfc3u:
        if (fields->mode != 2) OpenResults(cell);
        return;
    case 0x406415e3u:
        if (fields->mode == 2) { FinishSpeedTrap(cell); return; }
        if (CodeAt<bool(const char*, unsigned, unsigned)>(0x00524a10u)(
            fields->base.packageName, 0x286a9cd4u, 0x0016a259u)) return;
        if (CodeAt<bool(const char*, unsigned, unsigned)>(0x00524aa0u)(
            fields->base.packageName, 0x286a9cd4u, 0x5079c8f8u)) return;
        FinishRace(cell);
        return;
    case 0xc519bfc4u:
        if (fields->mode == 2) return;
        CodeAt<void*(const char*, const char*, unsigned, unsigned, unsigned, unsigned,
            unsigned, unsigned, unsigned, unsigned)>(0x00598c00u)(
            fields->base.packageName, reinterpret_cast<const char*>(NFS_AT(rdata_0089736C)),
            1,0x417b2601u,0x1a294dadu,0xe1a57d51u,0xb4623f67u,0xb4623f67u,1,0x4d3399a8u);
        return;
    case 0xe1a57d51u:
        EmitNamed(NFS_AT(rdata_008A2A14));
        *reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_0091CF40)) = 1;
        PublishEvent(cell, Event::Plain);
        return;
    case 0xc98356bau: AdvanceCinematic(cell); return;
    default: return;
    }
}
} // namespace nfs::frontend
