#include "game/frontend/input/frontend_reference_height.h"
#include "game/frontend/language/package_text.h"
#include "game/input/bindings/cursor_state.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/online/online_feedback_detail.h"
#include "game/net/rooms/lobbycore.h"
#include "core/hook.h"
#include "game/frontend/widescreen.h"
#include "game/math/original_data/objects.h"
#include "game/string/string.h"
namespace nfs::frontend {
using namespace feedback_detail;
void OnlineFeedbackScreen::PublishSelectedTitle(unsigned row) {
    const char* const package = Package(this);
    const unsigned key = TitleKey(row);
    const char* const text = Text(key);
    FormatPackageText(const_cast<char*>(package), 0xb2980bafu, text, key);
}
void OnlineFeedbackScreen::RefreshSelectedRow(unsigned row) {
    auto* const selected = static_cast<volatile OnlineFeedbackScreen*>(this)->choices.selectedRow;
    if (selected != nullptr) SelectInEveryChild_586760(selected, Key(0x249db7b7u));
    choices.RefreshLayout(1);
    choices.scrollbar.Update(7, 7, __builtin_bit_cast(int, row), -1);
}
void OnlineFeedbackScreen::Step(int delta) {
    if (delta < 0) choices.Previous();
    else if (delta > 0) choices.Next();
    const unsigned row = choices.IndexOfDatum(static_cast<volatile OnlineFeedbackScreen*>(this)->choices.selectedDatum);
    PublishSelectedTitle(row);
    RefreshSelectedRow(row);
}
void OnlineFeedbackScreen::SettleSelection() {
    auto* const fields = static_cast<volatile OnlineFeedbackScreen*>(this);
    const unsigned before = choices.IndexOfDatum(fields->choices.selectedDatum);
    StepListPointer_5a5540(&choices);
    const unsigned after = choices.IndexOfDatum(fields->choices.selectedDatum);
    if (after != before) {
        const unsigned settled = choices.IndexOfDatum(fields->choices.selectedDatum);
        PublishSelectedTitle(settled);
        RefreshSelectedRow(settled);
    }
    const unsigned char clicked = input::CursorState::Published().buttons[0].pressed;
    void* const region = fields->mouseRegion;
    if (clicked == 0) return;
    const long double pointerY = input::CursorState::Published().y;
    const float centerY = Global<float>(NFS_ADDR(::nfs::frontend::FrontendReferenceHalfHeight()));
    volatile float y = pointerY - centerY;
    const long double pointerX = input::CursorState::Published().x;
    volatile float x = pointerX - widescreen::HudHalfWidth();
    if (PointInBounds_54e760(x, y, region)) {
        const char* const package = Package(this);
        void* const engine = Engine();
        ScreenEventQueue::QueueForName(
            reinterpret_cast<const ScreenPackageStack*>(engine), reinterpret_cast<void*>(MouseSubmit),
            package, -1, 0xff);
    }
}
void OnlineFeedbackScreen::SubmitReport() {
    const unsigned row = choices.IndexOfDatum(static_cast<volatile OnlineFeedbackScreen*>(this)->choices.selectedDatum);
    const unsigned kind = row - 1u <= 6u ? row * 0x100u : 0;
    void* const service = sweep13::GetSingleton_796d30();
    net::LobbyCore::PostPlayerReport(service, Recipient(), kind, CodeAddress<void*>(0x00527c40u), this);
    char text[128]{};
    const char* const format = Text(0x5566d903u);
    str::FormatIgnoringSize(text, 128, format, Recipient());
}
} // namespace nfs::frontend
