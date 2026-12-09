#include "game/frontend/career/rival_career_flow.h"
#include "game/frontend/career/career_rival_selection_detail.h"

namespace nfs::frontend {
using namespace rival_selection_detail;
namespace {
enum class Message : unsigned {
    Hover = 0x55d1e635u,
    Focus = 0xabc08912u,
    DefaultChoice = 0x35f8620bu,
    Pick = 0x0c407210u,
    Repaint = 0xbb3e313du,
    Refresh = 0xf0966d46u,
    Advance = 0xe1fde1d1u,
};
}

void CareerRivalSelectionScreen::UpdatePickWidget(const volatile unsigned* arguments,
                                                 bool focusChanged) {
    const char* const package = Package();
    void* const owner = LookupName(Engine(), package);
    if (At<unsigned char>(owner, 0x28) == 0) {
        return;
    }
    // LookupName may change the original sender cell; hold its subsequent value.
    void* const widget = Pointer(arguments[1]);
    const int index = IndexOfWidget_7a7580(this, At<unsigned>(widget, 0x10));
    const bool selected = Pick(index)->selected != 0;
    const unsigned key = focusChanged ? (selected ? 0x6b718fa1u : 0x249db7b7u)
                                      : (selected ? 0xc5decc84u : 0x7ab5521au);
    SelectEntryByKey(widget, Pointer(key), 1);
    if (focusChanged) {
        PublishPromptBar_7a77f0(this);
    }
}

void CareerRivalSelectionScreen::ApplySelectedReward(const volatile unsigned* arguments) {
    if (CountSelected() >= 2) {
        PostRequest(0x587c018bu);
        return;
    }
    const int index = SelectedIndex_7a75e0(this);
    auto* const row = Pick(index);
    if (row->selected != 0) {
        return;
    }
    void* const widget = Pointer(arguments[1]);
    SelectEntryByKey(widget, Pointer(0x0015970au), 1);
    row->selected = 1;
    const unsigned identifier = row->identifier;
    if (identifier == 0x12u) {
        void* const database = Database();
        const unsigned amount = row->amount;
        void* const player = At<void*>(database, 0x10);
        AwardRivalCar_5a41e0(Field(player, 0x414), amount);
    } else if (identifier == 0x13u) {
        void* const player = At<void*>(Database(), 0x10);
        const unsigned amount = row->amount;
        At<unsigned>(player, 0xb4) = At<unsigned>(player, 0xb4) + amount;
    } else {
        const unsigned amount = row->amount;
        Reserve_576c50(RewardRegistry(), Pointer(identifier), Pointer(amount));
    }
    if (CountSelected() >= 2) {
        PublishCaptions(0x8098a54cu);
    }
}

void CareerRivalSelectionScreen::HandleMessage(const volatile unsigned* arguments) {
    const auto message = static_cast<Message>(arguments[0]);
    switch (message) {
        case Message::Hover:
            UpdatePickWidget(arguments, false);
            break;
        case Message::Focus:
            UpdatePickWidget(arguments, true);
            break;
        case Message::DefaultChoice:
            SelectAttachedByKey_515e90(Package(), Pointer(0xcda0a66bu));
            break;
        case Message::Pick:
            ApplySelectedReward(arguments);
            break;
        case Message::Repaint:
        case Message::Refresh:
            PublishPromptBar_7a77f0(this);
            break;
        case Message::Advance: {
            straight::ClearRun_576bd0(RewardRegistry());
            auto* const owner = RivalCareerFlow::Current();
            RivalCareerFlow::Advance(owner);
            break;
        }
        default:
            break;
    }
}
}  // namespace nfs::frontend
