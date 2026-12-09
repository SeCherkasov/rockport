#include "game/frontend/screens/screen_event_post.h"
#include "game/message/events/event_record_storage.h"
#include "game/frontend/database/frontend_database.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/widgets/array_scroller.h"
#include "game/frontend/legacy/uitrackmapstreamer.h"
#include "game/frontend/career/rap_sheet_milestones_detail.h"
#include "platform/runtime_cleanup.h"

namespace nfs::frontend {
using namespace milestones_detail;
namespace {
enum class MilestonesMessage : unsigned {
    Confirm = 0x0c407210u,
    Exit = 0x911ab364u,
    ScrollLeft = 0x72619778u,
    ScrollRight = 0x911c0a4bu,
    ScrollUp = 0x9120409eu,
    ScrollDown = 0xb5971bf1u,
    Activate = 0xc519bfc3u,
    StartSelection = 0xc3960eb9u,
    ResetMap = 0xc98356bau,
    ShowMap = 0xd05fc3a3u
};
void OpenOverview(unsigned name, unsigned payload) {
    ::nfs::frontend::ScreenPackageStack::Switch(Engine(), reinterpret_cast<unsigned char*>(name), Pointer(payload), nullptr, 0);
}
}
void RapSheetMilestonesScreen::ConfirmSelection(unsigned inputMask) {
    auto& fields = *static_cast<volatile RapSheetMilestonesScreen*>(this);
    void* dialog = Global<void*>(NFS_AT(bss_0091CA44));
    if (dialog == nullptr) return;
    if (At<unsigned char>(dialog, 0x17) != 0) {
        Dispatch_4ae8f0(Global<void*>(NFS_AT(bss_00911FA8)), 7);
        return;
    }
    if (fields.inRace == 0) {
        const unsigned bit = static_cast<unsigned>(IndexOfBit_572ff0(inputMask));
        ::nfs::frontend::cFrontendDatabase::SetPlayersJoystickPort(0, bit);
        dialog = Global<void*>(NFS_AT(bss_0091CA44));
    }
    const unsigned name = fields.inRace != 0 ? NFS_AT(rdata_0089736C) : NFS_AT(sharedZeroSentinel);
    unsigned key = 0xa5a8409au;
    if (Slot<AskFn>(dialog, 8)(dialog) != 0) key = 0xbf1dcd38u;
    PostLocalisedRecord_598c00(const_cast<char*>(fields.base.packageName), Pointer(name), Pointer(1),
        Pointer(0x70e01038u), Pointer(0x417b25e4u), Pointer(0xd05fc3a3u),
        Pointer(0x34dc1bcfu), Pointer(0x34dc1bcfu), Pointer(1), key);
}
struct RapSheetMilestonesScreen::StartEvent {
    volatile unsigned& allocationCell;
    bool credited = true;
    static void Construct(void* payload) { ConstructStartEvent(payload); }
    static void Release(void* payload) { ReleaseStartEvent(payload); }
};
void RapSheetMilestonesScreen::ConstructStartEvent(void* payload) {
    auto& event = *static_cast<StartEvent*>(payload);
    void* const block = Pointer(event.allocationCell);
    if (block != nullptr) {
        // Existing enter-race event constructor; allocation has one unwind credit.
        ::nfs::message::EventRecordStorage::InitializeHeader<
            ::nfs::message::QueuedEventHeader::RaceSheetOff>(block);
    }
    event.credited = false;
}
void RapSheetMilestonesScreen::ReleaseStartEvent(void* payload) {
    auto& event = *static_cast<StartEvent*>(payload);
    if (!event.credited) return;
    event.credited = false;
    CodeAt<void(void*, unsigned)>(0x00627420u)(Pointer(event.allocationCell), 8);
}
void RapSheetMilestonesScreen::StartSelection(volatile unsigned& allocationCell, volatile unsigned& flagCell) {
    auto& fields = *static_cast<volatile RapSheetMilestonesScreen*>(this);
    if (fields.inRace != 0)
        sweep07::SelectAndClear(Text(NFS_AT(rdata_0089CC28)), Pointer(0x2716cdbfu));
    SelectChild(fields.base.packageName, 0x001744b3u);
    void* const dialog = Global<void*>(NFS_AT(bss_0091CA44));
    if (dialog == nullptr) return;
    auto& flagByte = reinterpret_cast<volatile unsigned char&>(flagCell);
    flagByte = 0;
    unsigned char milestone = 0;
    unsigned answer;
    if (Slot<AskFn>(dialog, 8)(dialog) == 0) {
        answer = race::ReadWord_5e5640(At<void*>(Global<void*>(NFS_AT(bss_0091CA44)), 0x18));
        milestone = 1;
        flagByte = 1;
    } else {
        answer = race::ReadWord_5e5810(At<void*>(Global<void*>(NFS_AT(bss_0091CA44)), 0x1c));
    }
    if (fields.inRace != 0) {
        allocationCell = reinterpret_cast<unsigned>(memory::BumpAllocate(8));
        StartEvent event{allocationCell};
        platform::RunWithRuntimeCleanup(StartEvent::Construct, StartEvent::Release, &event);
        // Original passes the whole carried word; the accepted callee uses its low BYTE.
        using Carry = void NFS_THISCALL(void*, unsigned, unsigned);
        CodeAt<Carry>(0x005ebc80u)(World(), answer, flagCell);
        return;
    }
    At<unsigned>(World(), 0x11c) = answer;
    if (milestone != 0) {
        void* const world = World();
        At<unsigned char>(world, 0x111) = 1;
        At<unsigned>(world, 0x114) = 0;
    }
    Dispatch_56c5b0();
}
void RapSheetMilestonesScreen::ShowTrackMap() {
    auto& fields = *static_cast<volatile RapSheetMilestonesScreen*>(this);
    void* const profile = Profile();
    const unsigned flags = At<unsigned>(profile, 0xac);
    void* const bits = Field(profile, 0xa8);
    if ((flags & 0x200u) != 0) {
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
    At<unsigned>(bits, 4) |= 0x200u;
}
void RapSheetMilestonesScreen::HandleMessage(volatile unsigned& messageCell, volatile unsigned& firstCell,
                                           volatile unsigned& secondCell, volatile unsigned& thirdCell) {
    const unsigned before = SelectionPosition();
    const unsigned second = secondCell;
    const unsigned first = firstCell;
    const unsigned message = messageCell;
    const unsigned third = thirdCell;
    ArrayScroller::DispatchFromOwner(this, message, first, second, third);
    auto& fields = *static_cast<volatile RapSheetMilestonesScreen*>(this);
    switch (static_cast<MilestonesMessage>(message)) {
        case MilestonesMessage::Confirm:
            ConfirmSelection(second);
            return;
        case MilestonesMessage::Exit:
            if (fields.inRace != 0) OpenOverview(NFS_AT(rdata_0089EB30), 1);
            else OpenOverview(NFS_AT(rdata_0089AF84), 0);
            return;
        case MilestonesMessage::ScrollLeft:
        case MilestonesMessage::ScrollRight:
        case MilestonesMessage::ScrollUp:
        case MilestonesMessage::ScrollDown:
            if (before != SelectionPosition() && fields.milestones.selected != nullptr) PreviewSelection();
            return;
        case MilestonesMessage::Activate:
            if (fields.inRace == 0) {
                SelectChild(fields.base.packageName, 0x0016a259u);
                sweep52::SetPrompt_525d50(PromptName(), fields.base.packageName);
            }
            return;
        case MilestonesMessage::StartSelection:
            StartSelection(secondCell, thirdCell);
            return;
        case MilestonesMessage::ResetMap: {
            void* const map = fields.map;
            if (map != nullptr) ::nfs::frontend::UITrackMapStreamer::InitializeParts(static_cast<::nfs::frontend::UITrackMapStreamer*>(map));
            return;
        }
        case MilestonesMessage::ShowMap:
            ShowTrackMap();
            return;
    }
}
}  // namespace nfs::frontend
