#include "game/message/events/event_record_storage.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/career/rap_sheet_main_detail.h"
#include "platform/runtime_cleanup.h"

namespace nfs::frontend {
using namespace rap_sheet_detail;
namespace {
enum Message : unsigned {
    AdvanceRival = 0x72619778u,
    PreviousRival = 0x911c0a4bu,
    ChallengeRival = 0xc519bfc3u,
    TransitionFinished = 0xe1fde1d1u,
    OpenSelectedPage = 0x0c407210u,
    ExitSheet = 0x911ab364u,
};
void Open(unsigned address, bool inRace) {
    ::nfs::frontend::ScreenPackageStack::Switch(Engine(), reinterpret_cast<unsigned char*>(address),
        reinterpret_cast<void*>(static_cast<unsigned>(inRace)), nullptr, 0);
}
}
void RapSheetMainScreen::ScrollRival(int direction) {
    void* const world = World();
    if (At<unsigned char>(At<void*>(world, 0x10), 0xb0) == 0x0f) return;
    const unsigned previous = RivalIndex();
    unsigned next;
    if (direction == 1) {
        next = previous - 1u;
        RivalIndex() = next;
        if (__builtin_bit_cast(int, next) < 0 ||
            __builtin_bit_cast(int, next) < static_cast<int>(
                At<unsigned char>(At<void*>(world, 0x10), 0xb0))) {
            next = 0x0f;
            RivalIndex() = next;
        }
    } else if (direction == -1) {
        next = previous + 1u;
        RivalIndex() = next;
        if (__builtin_bit_cast(int, next) > 0x0f) {
            next = At<unsigned char>(At<void*>(world, 0x10), 0xb0);
            RivalIndex() = next;
        }
    } else {
        return;
    }
    if (previous == next) return;
    unsigned index = next;
    if (direction == 1) {
        const char* const package = Package(this);
        if (package != nullptr) {
            SelectAndClear(package, 0xc1f62308u, 0xaf9d73f2u);
            index = RivalIndex();
        }
    } else {
        SelectChildByKey_524920(Package(this), Key(0xc1f62308u), Key(0x9e5e6b5fu), 1);
        index = RivalIndex();
    }
    void* const second = Fields(this).descriptionWidget;
    void* const first = Fields(this).rivalWidget;
    rival.SetRival(index, first, second, nullptr);
    RefreshRival();
}
void RapSheetMainScreen::OpenChallenge() {
    if (Fields(this).challengeLocked != 0 || Fields(this).challengeAvailable == 0) return;
    const bool racing = Fields(this).inRace != 0;
    Open(racing ? NFS_AT(rdata_0089EE90) : NFS_AT(rdata_0089AFFC), racing);
}
void RapSheetMainScreen::OpenPendingPage() {
    const unsigned page = Global<unsigned>(NFS_AT(bss_0091CA38));
    if (page != 0 && page != 1 && page != 2 && page != 4) return;
    const bool racing = Fields(this).inRace != 0;
    unsigned address;
    switch (page) {
    case 0: address = racing ? NFS_AT(rdata_008971C0) : NFS_AT(rdata_0089EE78); break;
    case 1: address = racing ? NFS_AT(rdata_008971E8) : NFS_AT(rdata_0089EE60); break;
    case 2: address = racing ? NFS_AT(rdata_008971D4) : NFS_AT(rdata_0089EE4C); break;
    default: address = racing ? NFS_AT(rdata_0089EE38) : NFS_AT(rdata_0089AFA4); break;
    }
    Open(address, racing);
}
struct RapSheetMainScreen::ExitEvent {
    volatile unsigned& cell;
    void* block = nullptr;
    bool credited = false;
};
void RapSheetMainScreen::ReleaseExitEvent(void* payload) {
    auto& state = *static_cast<ExitEvent*>(payload);
    if (!state.credited) return;
    state.credited = false;
    // Native 870D10 reads the physical fourth argument, not a private block.
    CodeAt<void(void*, unsigned)>(0x00627420u)(reinterpret_cast<void*>(state.cell), 8);
}
void RapSheetMainScreen::ConstructExitEvent(void* payload) {
    auto& state = *static_cast<ExitEvent*>(payload);
    state.block = memory::BumpAllocate(8);
    state.cell = reinterpret_cast<unsigned>(state.block);
    state.credited = true;
    if (state.block != nullptr)
        ::nfs::message::EventRecordStorage::InitializeHeader<
            ::nfs::message::QueuedEventHeader::RaceSheetOff>(state.block);
    state.credited = false;
}
void RapSheetMainScreen::FinishExit(volatile unsigned& fourth) {
    if (Fields(this).inRace == 0) {
        Open(NFS_AT(rdata_0089D1F0), false);
        return;
    }
    ExitEvent state{fourth};
    platform::RunWithRuntimeCleanup(ConstructExitEvent, ReleaseExitEvent, &state);
}
void RapSheetMainScreen::HandleMessage(unsigned message, void* payload, unsigned third,
                                      volatile unsigned& fourth) {
    // The base receives a copy; the derived branch keeps the original message.
    const unsigned fourthValue = fourth;
    menu.HandleMessage(message, payload, third, fourthValue);
    switch (message) {
    case PreviousRival:
        ScrollRival(1);
        return;
    case AdvanceRival: {
        void* const world = World();
        if (At<unsigned char>(At<void*>(world, 0x10), 0xb0) == 0x0f) return;
        const unsigned previous = RivalIndex();
        unsigned next = previous + 1u;
        RivalIndex() = next;
        if (__builtin_bit_cast(int, next) > 0x0f) {
            next = At<unsigned char>(At<void*>(world, 0x10), 0xb0);
            RivalIndex() = next;
        }
        if (previous == next) return;
        SelectChildByKey_524920(Package(this), Key(0xc1f62308u), Key(0x9e5e6b5fu), 1);
        // Notify's callback continuation reads the widgets before the index;
        // ScrollRival has the opposite, separately preserved, read order.
        void* const second = Fields(this).descriptionWidget;
        void* const first = Fields(this).rivalWidget;
        const unsigned index = RivalIndex();
        rival.SetRival(index, first, second, nullptr);
        RefreshRival();
        return;
    }
    case ChallengeRival:
        OpenChallenge();
        return;
    case TransitionFinished: {
        const unsigned pending = Fields(this).menu.pendingMessage;
        if (pending == OpenSelectedPage) OpenPendingPage();
        else if (pending == ExitSheet) FinishExit(fourth);
        return;
    }
    default:
        return;
    }
}
}  // namespace nfs::frontend
