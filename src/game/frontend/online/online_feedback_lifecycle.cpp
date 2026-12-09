#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/online_mixed_operands.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/online/online_feedback_detail.h"
#include "core/hook.h"
#include "game/frontend/widgets/option_rows.h"
#include "game/memory/runtime_memory.h"
#include "game/string/string.h"
#include "platform/runtime_cleanup.h"
namespace nfs::frontend {
using namespace feedback_detail;
struct OnlineFeedbackScreen::Lifetime {
    OnlineFeedbackScreen* screen;
    volatile FeedbackWord* setup;
    int stage = -1;
};
void OnlineFeedbackScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    auto* const fields = static_cast<volatile OnlineFeedbackScreen*>(screen);
    void* const setup = reinterpret_cast<void*>(*state.setup);
    screen->base.Initialize(setup);
    const char* const listPackage = fields->base.packageName;
    state.stage = 0;
    fields->base.table = NFS_AT(onlineFeedbackBaseDispatch);
    fields->dialog = nullptr;
    fields->locked = 0;
    const char* const label = reinterpret_cast<const char*>(NFS_AT(rdata_0089E8AC));
    screen->choices.Initialize(listPackage, label, label, 1, 0, 0, 1);
    const char* const titlePackage = fields->base.packageName;
    state.stage = 1;
    fields->returnArmed = 0;
    fields->errorCode = 0;
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(titlePackage), 0xb2980bb0u, 0x3e10eab2u);
    OptionRows(screen).BuildLabelledRows();
    FormatPackageText(const_cast<char*>(fields->base.packageName), 0x42aa5788u,
        reinterpret_cast<const char*>(NFS_AT(singleStringFormat)), Recipient());
    const unsigned row = screen->choices.IndexOfDatum(fields->choices.selectedDatum);
    const unsigned key = TitleKey(row);
    // 54D5EB reuses the true incoming setup word, not a private held package.
    *state.setup = reinterpret_cast<unsigned>(fields->base.packageName);
    const char* const text = Text(key);
    const char* const package = reinterpret_cast<const char*>(*state.setup);
    FormatPackageText(const_cast<char*>(package), 0xb2980bafu, text, key);
    screen->RefreshSelectedRow(row);
    screen->choices.scrollbar.SetArrowHighlighted(1, 1);
    screen->choices.scrollbar.SetArrowHighlighted(2, 1);
    const char* const heldPackage = fields->base.packageName;
    fields->choices.inputMessage = Submit;
    const unsigned hash = str::HashUpperUnsigned(reinterpret_cast<const char*>(NFS_AT(rdata_0089E980)));
    void* region = nullptr;
    if (heldPackage != nullptr) {
        void* const packageObject = LookupName(Engine(), heldPackage);
        if (packageObject != nullptr) {
            auto* const found = static_cast<OptionWidget*>(FindByMatcher(packageObject, Key(hash)));
            if (found != nullptr && static_cast<volatile OptionWidget*>(found)->kind == 1)
                region = found;
        }
    }
    fields->mouseRegion = region;
    state.stage = -1;
}
void OnlineFeedbackScreen::DestroyBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    auto* const fields = static_cast<volatile OnlineFeedbackScreen*>(screen);
    fields->base.table = NFS_AT(onlineFeedbackBaseDispatch);
    void* const heldDialog = fields->dialog;
    state.stage = 1;
    if (heldDialog != nullptr) {
        ::nfs::frontend::OwnedDialogSession::Dismiss(heldDialog);
        fields->dialog = nullptr;
    }
    state.stage = 0;
    screen->choices.Destroy();
    state.stage = -1;
    screen->base.Destroy();
}
void OnlineFeedbackScreen::ReleaseStages(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.stage < 0) return;
    // Protect the lower native unwind credit while releasing the current one.
    const auto releaseOne = [](void* current) {
        auto& state = *static_cast<Lifetime*>(current);
        if (state.stage == 1) {
            state.stage = 0;
            state.screen->choices.Destroy();
        } else if (state.stage == 0) {
            state.stage = -1;
            state.screen->base.Destroy();
        }
    };
    platform::RunWithRuntimeCleanup(releaseOne, ReleaseStages, payload);
}
OnlineFeedbackScreen* OnlineFeedbackScreen::Initialize(volatile FeedbackWord& setup) {
    Lifetime state{this, &setup};
    platform::RunWithRuntimeCleanup(ConstructBody, ReleaseStages, &state);
    return this;
}
void OnlineFeedbackScreen::Destroy() {
    Lifetime state{this, nullptr};
    platform::RunWithRuntimeCleanup(DestroyBody, ReleaseStages, &state);
}
OnlineFeedbackScreen* OnlineFeedbackScreen::Delete(volatile FeedbackWord& flags) {
    Destroy();
    if ((*reinterpret_cast<volatile unsigned char*>(&flags) & 1u) != 0) memory::runtime::Release(this);
    return this;
}
struct OnlineFeedbackScreen::Allocation {
    volatile FeedbackWord* setup;
    void* block = nullptr;
    OnlineFeedbackScreen* result = nullptr;
    bool armed = false;
};
void OnlineFeedbackScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = memory::runtime::Allocate(0xf4);
    state.armed = true;
    if (state.block != nullptr) {
        // The constructor has its own outgoing word; its scratch publication
        // must not overwrite the factory's incoming setup word.
        FeedbackWord constructorSetup = *state.setup;
        state.result = static_cast<OnlineFeedbackScreen*>(state.block)->Initialize(constructorSetup);
    }
    state.armed = false;
}
void OnlineFeedbackScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.armed) {
        state.armed = false;
        ::nfs::memory::runtime::Release(state.block);
    }
}
OnlineFeedbackScreen* OnlineFeedbackScreen::Create(volatile FeedbackWord& setup) {
    Allocation state{&setup};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}
} // namespace nfs::frontend
