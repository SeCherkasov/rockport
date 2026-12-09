#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/packages/package_manager.h"
#include "game/frontend/career/rap_sheet_pursuit_levels.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void SelectAttachedByKey_515e90(const char*, const void*);
void SetLastButton_571eb0(const char*, unsigned char);

namespace {
template<class T> volatile T& At(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
void* Engine() { return *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController)); }
const char* Package(const volatile RapSheetPursuitLevelsScreen* screen) {
    return screen->base.packageName;
}
enum class Message : unsigned {
    RestoreSelection = 0x08b84a5cu,
    Activate = 0x0c407210u,
    RestoreCurrentButton = 0x35f8620bu,
    PreviewSelection = 0x7eabca56u,
    RememberFocus = 0xabc08912u,
    ToggleLifetime = 0xc519bfc4u,
    OpenStatistic = 0xe1fde1d1u,
};
}
void RapSheetPursuitLevelsScreen::RestoreSelection() {
    // Native captures the package before querying the existing entry-table global.
    const char* const package = Package(this);
    void* const entry = FEPackageManager::Current()->FindPackage(package);
    void* const selected = entry != nullptr ? At<void*>(entry, 0x8c) : nullptr;
    // Native dereferences selected even when the lookup did not find an entry.
    static_cast<volatile RapSheetPursuitLevelsScreen*>(this)->selectedKey =
        At<unsigned>(selected, 0x10);
}
void RapSheetPursuitLevelsScreen::PreviewSelection(void* payload) {
    const unsigned wanted = At<unsigned>(payload, 0x10);
    auto* const fields = static_cast<volatile RapSheetPursuitLevelsScreen*>(this);
    if (fields->focusedKey != wanted) {
        const char* const package = Package(this);
        SelectAttachedByKey_515e90(package, reinterpret_cast<const void*>(wanted));
        return;
    }
    const char* const package = Package(this);
    void* const engine = Engine();
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(engine), 0x0c407210u, package,
        static_cast<int>(reinterpret_cast<unsigned>(payload)), 0xff);
}
void RapSheetPursuitLevelsScreen::OpenSelectedStatistic() {
    const unsigned key = static_cast<volatile RapSheetPursuitLevelsScreen*>(this)->selectedKey;
    unsigned statistic;
    switch (key) {
    case 0xcda0a66bu: statistic = 0; break;
    case 0xcda0a66cu: statistic = 1; break;
    case 0xcda0a66du: statistic = 2; break;
    case 0xcda0a66eu: statistic = 3; break;
    case 0xcda0a66fu: statistic = 5; break;
    case 0xcda0a670u: statistic = 4; break;
    case 0xcda0a671u: statistic = 7; break;
    case 0xcda0a672u: statistic = 8; break;
    case 0xcda0a673u: statistic = 6; break;
    case 0x81b573fbu: statistic = 9; break;
    default: {
        ::nfs::frontend::ScreenPackageStack::Switch(Engine(), reinterpret_cast<unsigned char*>(NFS_AT(rdata_0089D370)),
                          nullptr, nullptr, 0);
        SetLastButton_571eb0(Package(this), 0);
        return;
    }
    }
    const unsigned char mode = *reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_0091CA34));
    void* const engine = Engine();
    *reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_0091CA35)) = mode;
    ::nfs::frontend::ScreenPackageStack::Switch(engine, reinterpret_cast<unsigned char*>(NFS_AT(rdata_0089EB04)),
                      reinterpret_cast<void*>(statistic), nullptr, 0);
    SetLastButton_571eb0(Package(this), static_cast<unsigned char>(statistic));
}
void RapSheetPursuitLevelsScreen::HandleMessage(unsigned message, void* payload) {
    auto* const fields = static_cast<volatile RapSheetPursuitLevelsScreen*>(this);
    switch (static_cast<Message>(message)) {
    case Message::RestoreCurrentButton: {
        const unsigned key = fields->currentButtonKey;
        const char* const package = Package(this);
        SelectAttachedByKey_515e90(package, reinterpret_cast<const void*>(key));
        return;
    }
    case Message::Activate: fields->selectedKey = At<unsigned>(payload, 0x10); return;
    case Message::RestoreSelection: RestoreSelection(); return;
    case Message::PreviewSelection: PreviewSelection(payload); return;
    case Message::RememberFocus: fields->focusedKey = At<unsigned>(payload, 0x10); return;
    case Message::ToggleLifetime: {
        auto& mode = *reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_0091CA34));
        mode = mode == 0 ? 1 : 0;
        PublishRows();
        return;
    }
    case Message::OpenStatistic: OpenSelectedStatistic(); return;
    }
}
}
