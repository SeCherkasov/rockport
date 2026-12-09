#include "game/frontend/garage/state_storage.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "game/frontend/screens/car_part_browser_screen.h"

#include <bit>
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void DumpPreset_7a7530();
}

namespace nfs::frontend {
namespace {
template<class T>
volatile T& Field(const void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(object) + offset);
}

template<class T>
volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

BrowserNode* Step(BrowserNode* node, BrowserNode* sentinel, bool forward) {
    auto* const fields = static_cast<volatile BrowserNode*>(node);
    BrowserNode* next = forward ? fields->previous : fields->next;
    if (next == sentinel) {
        auto* const head = static_cast<volatile BrowserNode*>(sentinel);
        next = forward ? head->previous : head->next;
    }
    return next;
}
}  // namespace

void CarPartBrowserScreen::Rotate(BrowserRing& ring, BrowserNode* volatile& cursor,
                                  bool forward) {
    auto* const fields = static_cast<volatile CarPartBrowserScreen*>(this);
    auto* const sentinel = reinterpret_cast<BrowserNode*>(&ring);
    for (unsigned turn = 0; std::bit_cast<int>(turn) < fields->scrollStep; ++turn) {
        cursor = Step(cursor, sentinel, forward);
    }
}

void CarPartBrowserScreen::Scroll(unsigned key, bool forward) {
    auto* const fields = static_cast<volatile CarPartBrowserScreen*>(this);
    switch (key - 0x036db742u) {
    case 0: {
        void* const settings = Global<void*>(NFS_AT(bss_0091CF90));
        BrowserNode* const car = fields->currentCar;
        void* const database = reinterpret_cast<void*>(
            reinterpret_cast<unsigned>(Field<void*>(settings, 0x10)) + 0x414u);
        const unsigned handle = static_cast<volatile BrowserNode*>(car)->carHandle;
        using FindRecord = void* NFS_THISCALL(void*, unsigned);
        void* const record = CodeAt<FindRecord>(0x0056ecc0u)(database, handle);
        if (fields->hadCustomization == 0) {
            Field<unsigned char>(record, 0x10) = 0xff;
        }
        Rotate(cars, fields->currentCar, forward);
        auto* const sentinel = reinterpret_cast<BrowserNode*>(&carOptions);
        fields->currentCarOption = Step(fields->currentCarOption, sentinel, forward);
        RefreshCar();
        RebuildPartList();
        break;
    }
    case 1:
        Rotate(lookupOptions, fields->currentLookupOption, forward);
        RebuildPartList();
        break;
    case 4:
        if (fields->parts.first == reinterpret_cast<BrowserNode*>(&parts)) {
            break;
        }
        Rotate(parts, fields->currentPart, forward);
        PreviewPart();
        break;
    default:
        break;
    }
    RefreshPartInfo();
}

void CarPartBrowserScreen::HandleMessage(unsigned message, void* data) {
    auto* const fields = static_cast<volatile CarPartBrowserScreen*>(this);
    if (message > 0xc519bfbfu) {
        if (message == 0xc519bfc0u) {
            DumpPreset_7a7530();
        } else if (message == 0xc519bfc2u) {
            fields->scrollStep = 10;
        } else if (message == 0xe086d2e6u) {
            fields->scrollStep = 1;
        }
        return;
    }
    if (message == 0xc519bfbfu) {
        if (fields->parts.first != reinterpret_cast<BrowserNode*>(&parts)) {
            using Prepare = void NFS_THISCALL(void*);
            CodeAt<Prepare>(0x007af060u)(reinterpret_cast<void*>(NFS_AT(carCustomizationStorage)));
            PreviewPart();
        }
        return;
    }
    if (message > 0x9120409eu) {
        if (message == 0xb5971bf1u) {
            Scroll(Field<unsigned>(data, 0x10), false);
        }
        return;
    }
    if (message == 0x9120409eu) {
        Scroll(Field<unsigned>(data, 0x10), true);
        return;
    }
    if (message == 0x406415e3u) {
        ApplyPart();
        return;
    }
    if (message == 0x911ab364u) {
        CarCustomizeManager::Instance()->ReleaseAttachedPreview();
        void* const engine = Global<void*>(NFS_AT(publishedFrontendController));
        using Queue = void NFS_THISCALL(void*, const char*, int, int, int);
        ::nfs::frontend::ScreenPackageStack::SwitchAs<Queue>(engine,
            reinterpret_cast<const char*>(NFS_AT(rdata_0089AE54)), 0, 0, 0);
    }
}
}  // namespace nfs::frontend
