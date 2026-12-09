#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/race/status/race_publication.h"
#include "game/message/events/event_record_storage.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/widgets/array_scroller.h"
#include "game/frontend/legacy/uitrackmapstreamer.h"
#include "game/frontend/career/safehouse_race_sheet.h"

#include "game/attrib/vaults/gameplay_manager.h"
#include "game/race/database/race_database.h"
#include "game/race/parameters/race_parameters.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory { void* BumpAllocate(unsigned); }
namespace nfs::frontend {
int IndexOfBit_572ff0(unsigned);
void Teardown_57eca0();
namespace {
enum class RaceMessage : unsigned {
    ConfirmSelection = 0x0c407210u,
    RefreshSelection = 0x72619778u,
    ReturnToParent = 0x911ab364u,
    RefreshAfterInput = 0x911c0a4bu,
    RefreshAfterScroll = 0x9120409eu,
    RefreshAfterChange = 0xb5971bf1u,
    AdvanceMap = 0xc98356bau,
    StartSelectedRace = 0xd05fc3a3u
};
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
}
void SafehouseRaceSheet::ConfirmSelection(unsigned inputMask) {
    if (Global<void*>(NFS_AT(bss_0091CA40)) == nullptr) return;
    auto* const fields = static_cast<volatile SafehouseRaceSheet*>(this);
    if (fields->inRace == 0) {
        const int port = IndexOfBit_572ff0(inputMask);
        using SetPort = void NFS_THISCALL(void*, int, unsigned);
        CodeAt<SetPort>(0x0056dba0u)(Global<void*>(NFS_AT(bss_0091CF90, 0)), 0,
                                    static_cast<unsigned>(port));
    }
    const char* const text = fields->inRace != 0
        ? reinterpret_cast<const char*>(NFS_AT(rdata_0089736C))
        : reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
    using Dialog = void(void*, const char*, unsigned, unsigned, unsigned,
                        unsigned, unsigned, unsigned, unsigned, unsigned);
    CodeAt<Dialog>(0x00598c00u)(const_cast<char*>(fields->base.packageName), text,
        1, 0x70e01038u, 0x417b25e4u, 0xd05fc3a3u, 0x34dc1bcfu, 0x34dc1bcfu,
        1, 0x77cf03c5u);
}
struct SafehouseRaceSheet::StartEvent {
    void* block;
    bool credited = true;
};
void SafehouseRaceSheet::ReleaseStartEvent(void* payload) {
    auto& state = *static_cast<StartEvent*>(payload);
    if (state.credited) {
        state.credited = false;
        using Release = void(void*, unsigned);
        CodeAt<Release>(0x00627420u)(state.block, 8);
    }
}
void SafehouseRaceSheet::ConstructStartEvent(void* payload) {
    auto& state = *static_cast<StartEvent*>(payload);
    if (state.block != nullptr) {
        ::nfs::message::EventRecordStorage::InitializeHeader<
            ::nfs::message::QueuedEventHeader::RaceSheetOff>(state.block);
    }
    state.credited = false;
}
void SafehouseRaceSheet::StartSelectedRace(volatile unsigned& scratch) {
    if (static_cast<volatile SafehouseRaceSheet*>(this)->inRace != 0) {
        void* const block = memory::BumpAllocate(8);
        scratch = reinterpret_cast<unsigned>(block);
        StartEvent event{block};
        platform::RunWithRuntimeCleanup(ConstructStartEvent, ReleaseStartEvent, &event);
        auto* const selected = Global<race::RaceParameters*>(NFS_AT(bss_0091CA40));
        void* manager = ::nfs::attrib::GameplayManager::Current();
        asm volatile("" : "+r"(manager) : : "memory");
        const unsigned hash = static_cast<unsigned>(selected->EventHash());
        asm volatile("" : "+r"(manager) : : "memory");
        attrib::GameplayManager::StartRaceFromInGame(
            static_cast<attrib::GameplayManager*>(manager), hash);
        return;
    }
    auto* const selected = Global<race::RaceParameters*>(NFS_AT(bss_0091CA40));
    void* const customRace = race::RaceDatabase::CreateCustomRace(
        Global<race::RaceDatabase*>(::nfs::race::PublishedRaceDatabase::Address()), selected);
    Global<race::RaceDatabase*>(::nfs::race::PublishedRaceDatabase::Address())->SelectCurrentRace(
        static_cast<race::RaceParameters*>(customRace), 2);
    race::RaceDatabase::RetireCustomRace(
        Global<race::RaceDatabase*>(::nfs::race::PublishedRaceDatabase::Address()), customRace);
    Teardown_57eca0();
}
void SafehouseRaceSheet::HandleMessage(unsigned message, unsigned object,
                                       unsigned first, volatile unsigned& secondCell) {
    // ESI/EBX hold these two values across the base handler in the original.
    asm volatile("" : "+r"(message), "+r"(first) : : "memory");
    const unsigned second = secondCell;
    ArrayScroller::DispatchFromOwner(this, message, object, first, second);
    asm volatile("" : "+r"(message), "+r"(first) : : "memory");
    switch (static_cast<RaceMessage>(message)) {
    case RaceMessage::ConfirmSelection:
        ConfirmSelection(first);
        return;
    case RaceMessage::RefreshSelection:
    case RaceMessage::RefreshAfterInput:
    case RaceMessage::RefreshAfterScroll:
    case RaceMessage::RefreshAfterChange: {
        using Refresh = void NFS_THISCALL(void*);
        auto* const fields = static_cast<volatile SafehouseRaceSheet*>(this);
        auto* const table = reinterpret_cast<Refresh* volatile*>(fields->races.table);
        table[2](&races);
        return;
    }
    case RaceMessage::ReturnToParent: {
        const bool inRace = static_cast<volatile SafehouseRaceSheet*>(this)->inRace != 0;
        void* const engine = Global<void*>(NFS_AT(publishedFrontendController));
        if (inRace)
            ::nfs::frontend::ScreenPackageStack::Switch(engine, reinterpret_cast<unsigned char*>(NFS_AT(rdata_0089EB30)),
                              reinterpret_cast<void*>(1), nullptr, 0);
        else
            ::nfs::frontend::ScreenPackageStack::Switch(engine, reinterpret_cast<unsigned char*>(NFS_AT(rdata_0089AF84)),
                              nullptr, nullptr, 0);
        return;
    }
    case RaceMessage::AdvanceMap:
        ::nfs::frontend::UITrackMapStreamer::InitializeParts(
            static_cast<::nfs::frontend::UITrackMapStreamer*>(&map));
        return;
    case RaceMessage::StartSelectedRace:
        StartSelectedRace(secondCell);
        return;
    }
}
}  // namespace nfs::frontend
