#include "game/frontend/screens/screen_event_post.h"
#include "game/message/events/event_record_storage.h"
#include "game/frontend/database/frontend_database.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/widgets/array_scroller.h"
#include "game/frontend/legacy/uitrackmapstreamer.h"
#include "game/frontend/career/rap_sheet_race_events_detail.h"
#include "platform/runtime_cleanup.h"
#include <bit>

namespace nfs::frontend {
using namespace race_events_detail;
namespace {
enum class RaceEventsMessage : unsigned {
    Confirm = 0x0c407210u,
    Exit = 0x911ab364u,
    ScrollLeft = 0x72619778u,
    ScrollRight = 0x911c0a4bu,
    ScrollUp = 0x9120409eu,
    ScrollDown = 0xb5971bf1u,
    ActivatePrompt = 0xc519bfc3u,
    StartSelection = 0xc3960eb9u,
    ResetMap = 0xc98356bau,
    ShowMap = 0xd05fc3a3u
};
void OpenOverview(unsigned name, unsigned payload) {
    ::nfs::frontend::ScreenPackageStack::Switch(Engine(), reinterpret_cast<unsigned char*>(name), Pointer(payload), nullptr, 0);
}
}
void RapSheetRaceEventsScreen::ConfirmSelection(unsigned inputMask) {
    auto& fields = *static_cast<volatile RapSheetRaceEventsScreen*>(this);
    void* const row = fields.events.selected;
    if (std::bit_cast<int>(Count(&events.data)) <= 0) return;
    if (At<unsigned char>(row, 0x16) != 0) return;
    if (fields.inRace == 0) {
        const unsigned bit = static_cast<unsigned>(IndexOfBit_572ff0(inputMask));
        ::nfs::frontend::cFrontendDatabase::SetPlayersJoystickPort(0, bit);
    }
    const unsigned dialog = fields.inRace != 0 ? NFS_AT(rdata_0089736C) : NFS_AT(sharedZeroSentinel);
    PostLocalisedRecord_598c00(const_cast<char*>(fields.base.packageName), Pointer(dialog), Pointer(1),
        Pointer(0x70e01038u), Pointer(0x417b25e4u), Pointer(0xd05fc3a3u),
        Pointer(0x34dc1bcfu), Pointer(0x34dc1bcfu), Pointer(1), 0xcd195d0bu);
}
struct RapSheetRaceEventsScreen::EventConstruction {
    volatile unsigned& allocationCell;
    bool credited = true;
};
void RapSheetRaceEventsScreen::ConstructEvent(void* payload) {
    auto& state = *static_cast<EventConstruction*>(payload);
    void* const block = Pointer(state.allocationCell);
    if (block != nullptr) ::nfs::message::EventRecordStorage::InitializeHeader<
        ::nfs::message::QueuedEventHeader::RaceSheetOff>(block);
    state.credited = false;
}
void RapSheetRaceEventsScreen::ReleaseEvent(void* payload) {
    auto& state = *static_cast<EventConstruction*>(payload);
    if (!state.credited) return;
    state.credited = false;
    CodeAt<void(void*, unsigned)>(0x00627420u)(Pointer(state.allocationCell), 8);
}
void RapSheetRaceEventsScreen::StartSelection(volatile unsigned& allocationCell) {
    auto& fields = *static_cast<volatile RapSheetRaceEventsScreen*>(this);
    if (fields.promptActive != 0) {
        const char* const package = fields.base.packageName;
        fields.promptActive = 0;
        SelectChild(package, 0x001744b3u);
        return;
    }
    if (fields.inRace != 0) {
        sweep07::SelectAndClear(Text(NFS_AT(rdata_0089CC28)), Pointer(0x2716cdbfu));
        void* const selected = Global<void*>(NFS_AT(bss_0091C2B0));
        using Carry = void NFS_THISCALL(void*, void*, unsigned);
        CodeAt<Carry>(0x005ebc80u)(World(), selected, 1);
        allocationCell = reinterpret_cast<unsigned>(memory::BumpAllocate(8));
        EventConstruction state{allocationCell};
        platform::RunWithRuntimeCleanup(ConstructEvent, ReleaseEvent, &state);
        return;
    }
    void* const selected = Global<void*>(NFS_AT(bss_0091C2B0));
    At<void*>(World(), 0x11c) = selected;
    void* const world = World();
    At<unsigned char>(world, 0x111) = 1;
    At<unsigned>(world, 0x114) = 0;
    Dispatch_56c5b0();
}
void RapSheetRaceEventsScreen::ShowTrackMap() {
    auto& fields = *static_cast<volatile RapSheetRaceEventsScreen*>(this);
    void* const profile = Profile();
    const unsigned flags = At<unsigned>(profile, 0xac);
    void* const bits = Field(profile, 0xa8);
    if ((flags & 0x400u) != 0) {
        ScreenEventQueue::QueueForName(
            reinterpret_cast<const ScreenPackageStack*>(Engine()), Pointer(0xc3960eb9u),
            fields.base.packageName, -1, 0xff);
        return;
    }
    if (fields.inRace != 0) {
        void* const map = fields.map;
        if (map != nullptr) Slot<DropFn>(map, 0)(map, 1);
        const char* const package = fields.base.packageName;
        fields.map = nullptr;
        PublishNames_57e5b0(PromptName(), package);
        sweep07::SelectAndMark(Text(NFS_AT(rdata_0089CC28)), Pointer(0x2716cdbfu));
    } else {
        sweep52::SetPrompt_525d50(PromptName(), fields.base.packageName);
    }
    SelectChild(fields.base.packageName, 0x0016a259u);
    const char* const package = fields.base.packageName;
    const unsigned key = str::HashFormatted(Text(NFS_AT(rdata_0089B148)));
    sweep07::SelectAndMark(package, Pointer(key));
    At<unsigned>(bits, 4) |= 0x400u;
}
void RapSheetRaceEventsScreen::HandleMessage(volatile unsigned& messageCell, volatile unsigned& firstCell,
                                           volatile unsigned& secondCell, volatile unsigned& thirdCell) {
    const unsigned before = SelectionPosition();
    const unsigned second = secondCell;
    const unsigned first = firstCell;
    const unsigned message = messageCell;
    const unsigned third = thirdCell;
    ArrayScroller::DispatchFromOwner(this, message, first, second, third);
    auto& fields = *static_cast<volatile RapSheetRaceEventsScreen*>(this);
    switch (static_cast<RaceEventsMessage>(message)) {
        case RaceEventsMessage::Confirm:
            ConfirmSelection(second);
            return;
        case RaceEventsMessage::Exit:
            if (fields.inRace != 0) OpenOverview(NFS_AT(rdata_0089EB30), 1);
            else OpenOverview(NFS_AT(rdata_0089AF84), 0);
            return;
        case RaceEventsMessage::ScrollLeft:
        case RaceEventsMessage::ScrollRight:
        case RaceEventsMessage::ScrollUp:
        case RaceEventsMessage::ScrollDown:
            if (before != SelectionPosition() && fields.events.selected != nullptr) PreviewSelection();
            return;
        case RaceEventsMessage::ActivatePrompt:
            if (fields.inRace == 0) {
                const char* const package = fields.base.packageName;
                fields.promptActive = 1;
                SelectChild(package, 0x0016a259u);
                sweep52::SetPrompt_525d50(PromptName(), fields.base.packageName);
            }
            return;
        case RaceEventsMessage::StartSelection:
            StartSelection(thirdCell);
            return;
        case RaceEventsMessage::ResetMap: {
            void* const map = fields.map;
            if (map != nullptr) ::nfs::frontend::UITrackMapStreamer::InitializeParts(static_cast<::nfs::frontend::UITrackMapStreamer*>(map));
            return;
        }
        case RaceEventsMessage::ShowMap:
            ShowTrackMap();
            return;
    }
}
}  // namespace nfs::frontend
