#include "game/frontend/map/world_icon_latch.h"
#include "game/sim/interface_index_storage.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/map/world_map_detail.h"
namespace nfs::frontend {
namespace {

using RefreshFn = void NFS_THISCALL(void* self);

using PublishFn = void NFS_THISCALL(void* self);

using SelectFn = void(const char* screen, const void* key,
                      const void* childKey, char alsoClear);

using AskFn = unsigned NFS_THISCALL(void* self);

}  // namespace

void WorldMapScreen::PublishPrompts() {
    auto* const self = this;
    auto* const fields = View(self);
    const char* const screen = Package(self);

    switch (View(self)->category) {
        case 0:
            ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(screen), 0xd259525fu,
                                                   0xbf55e8b2u);
            break;
        case 1:
            ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(screen), 0xd259525fu,
                                                   0xdfd23484u);
            break;
        case 2:
            ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(screen), 0xd259525fu,
                                                   0xf74b357du);
            break;
        case 3:
            ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(screen), 0xd259525fu,
                                                   0xfea872d4u);
            break;
        default:
            break;
    }

    unsigned second = 0x213587bfu;
    switch (View(self)->zoomLevel) {
        case 1:
            second = 0x0a9be7d7u;
            break;
        case 2:
            second = 0x0a9be7d8u;
            break;
        case 3:
            second = 0x0a9be7dau;
            break;
        default:
            break;
    }
    ::nfs::frontend::language::SetObjectTextKey(
        const_cast<char*>(Package(self)), 0xcb76ce5bu, second);

    if (View(self)->selectedIcon != nullptr) {
        ::nfs::Named<RefreshFn>(&::nfs::frontend::RefreshIcon_5316a0)(self);
        ::nfs::Named<PublishFn>(&::nfs::frontend::PublishRangeToTarget_531760)(self);
    } else {
        FormatPackageText(
            const_cast<char*>(Package(self)), 0x9331fd4fu,
            reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)));
        FormatPackageText(
            const_cast<char*>(Package(self)), 0xfeeeb39bu,
            reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)));
    }

    void* const style = fields->menu.selectedItem;
    if (style != nullptr && fields->placing != 0) {
        const unsigned pair = At<unsigned char>(style, 0x48) != 0
                                  ? 0x2c35ec64u
                                  : 0xba0a6a2bu;
        ::nfs::Named<SelectFn>(&::nfs::frontend::SelectChildByKey_524920)(
            const_cast<char*>(Package(self)),
            reinterpret_cast<const void*>(0x5ee23227u),
            reinterpret_cast<const void*>(0x6ebbfb68u), 1);
        ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(Package(self)),
                                               0x9acd367au, pair);
        ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(Package(self)),
                                               0x51f0064fu, 0x58b828edu);
        return;
    }

    if (Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) == 0) {
        return;
    }

    void* const holder = At<void*>(Global<void*>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset)), 0);
    if (holder == nullptr) {
        return;
    }
    void** const table = *reinterpret_cast<void***>(holder);
    if (reinterpret_cast<AskFn*>(table[1])(holder) == 0) {
        return;
    }

    void* const list = View(self)->selectedIcon;
    unsigned prompt = 0x6ebbfb68u;
    if (list != nullptr && At<void*>(list, 0x30) != nullptr) {
        ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(Package(self)),
                                               0x9acd367au, 0x43512519u);
    } else if (Global<void*>(NFS_ADDR(::nfs::frontend::LatchedWorldIconSlot())) != nullptr) {
        ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(Package(self)),
                                               0x9acd367au, 0xf1d0d8a5u);
    } else {
        ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(Package(self)),
                                               0x9acd367au, 0x43512519u);
        prompt = 0x00163c76u;
    }

    ::nfs::Named<SelectFn>(&::nfs::frontend::SelectChildByKey_524920)(
        const_cast<char*>(Package(self)),
        reinterpret_cast<const void*>(0x5ee23227u),
        reinterpret_cast<const void*>(prompt), 1);
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(Package(self)),
                                           0x51f0064fu, 0x001335f0u);
}

}  // namespace nfs::frontend
