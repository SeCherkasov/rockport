#include "core/original_data/shared/text_tokens.h"
#include "game/time/published_clock_ticks.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "game/frontend/garage/part_style_selection_detail.h"

namespace nfs::frontend {
using namespace part_style_detail;

void PartStyleSelectionScreen::HideEmptyDetails() {
    static constexpr unsigned detailKeys[] = {0x8d1559a4u, 0x5e7b09c9u, 0xf2492598u};
    for (unsigned key : detailKeys) {
        void* const package = Package(this);
        void* const widget = FEPackage::FindCurrentObjectByHash(static_cast<const char*>(package), key);
        MarkSubtree(widget);
    }
}

void PartStyleSelectionScreen::PublishStyleCaption() {
    unsigned caption;
    switch (View(this)->style) {
    case 0:
        caption = 0x01f0e2b2u;
        break;
    case 1:
        caption = 0x0205b328u;
        break;
    case 2:
        caption = 0x09912746u;
        break;
    case 3:
        caption = 0x0e7416fcu;
        break;
    default:
        return;
    }
    ::nfs::frontend::language::SetObjectTextKey(Package(this), 0x78008599u, caption);
}

void PartStyleSelectionScreen::PublishSelectedPart(void* record) {
    const unsigned closeTick = View(this)->parts.closeTick;
    const unsigned tick = Global<unsigned>(NFS_AT(publishedWallClockTicks));
    const int elapsed = __builtin_bit_cast(int, tick - closeTick);
    if (elapsed > 0x4b0) {
        void* const part = At<void*>(record, 0xc);
        void* const owner = At<void*>(record, 0x10);
        static_cast<CarCustomizeManager*>(Menu())->PublishPart(reinterpret_cast<unsigned>(owner), part);
    } else {
        View(this)->parts.closePending = 1;
    }
    void* const heldPart = At<void*>(record, 0xc);
    const unsigned key = str::Hash(reinterpret_cast<const char*>(NFS_AT(rdata_008B7A64)));
    const int hasLanguage = HasAttribute_747a50(heldPart, key);
    void* const package = Package(this);
    if (hasLanguage != 0) {
        void* const part = At<void*>(record, 0xc);
        const unsigned languageKey = str::Hash(
            reinterpret_cast<const char*>(NFS_AT(rdata_008B7A64)));
        const unsigned language = CodeAt<unsigned NFS_THISCALL(void*, unsigned, int)>(
            0x00747ae0u)(part, languageKey, 0);
        ::nfs::frontend::language::SetObjectTextKey(package, 0x5e7b09c9u, language);
    } else {
        void* const part = At<void*>(record, 0xc);
        const unsigned label = CodeAt<unsigned NFS_THISCALL(void*)>(0x00739850u)(part);
        ::nfs::frontend::FormatPackageText(
            package, 0x5e7b09c9u, reinterpret_cast<const char*>(NFS_AT(singleStringFormat)), label);
    }
}

void PartStyleSelectionScreen::RefreshHeader() {
    parts.Rebuild();
    void* const list = reinterpret_cast<unsigned char*>(this) + 0x30;
    const int length = CodeAt<int NFS_THISCALL(void*, int)>(0x0045d3a0u)(list, 0);
    if (length == View(this)->parts.field_ec) {
        HideEmptyDetails();
        return;
    }
    PublishStyleCaption();
    void* const record = Slot<void* NFS_THISCALL(void*)>(this, 0x14)(this);
    PublishSelectedPart(record);
}

} // namespace nfs::frontend
