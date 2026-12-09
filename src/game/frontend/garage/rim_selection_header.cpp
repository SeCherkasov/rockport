#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "game/frontend/garage/rim_selection_detail.h"

namespace nfs::frontend {
using namespace rim_selection_detail;

void RimSelectionScreen::HidePartLabels() {
    static constexpr unsigned labels[] = {0x8d1559a4u, 0x5e7b09c9u, 0xf2492598u};
    for (unsigned label : labels) {
        void* const widget = FEPackage::FindCurrentObjectByHash(
            static_cast<const char*>(Package(this)), label);
        MarkSubtree(widget);
    }
}

void RimSelectionScreen::PublishPartLabels(RimOption* option) {
    void* const record = At<void*>(option, 0xc);
    const unsigned index = At<unsigned>(option, 0x10);
    static_cast<CarCustomizeManager*>(Menu())->PublishPart(index, record);

    const int size = View(this)->diameter;
    void* const package = Package(this);
    FormatPackageText(package, 0xe6782841u,
        reinterpret_cast<const char*>(NFS_AT(rdata_008B7A78, 4)), size);
    void* const freshRecord = At<void*>(option, 0xc);
    const char* const name = CodeAt<const char* NFS_THISCALL(void*)>(0x00739850u)(freshRecord);
    char text[0x40];
    memory::Format_4647e0(text, sizeof(text),
        reinterpret_cast<const char*>(NFS_AT(singleStringFormat)), name);
    const int length = CodeAt<int(const char*)>(0x00460c50u)(text);
    const int first = WrappedAdd(length, ~5u);
    volatile char* const bytes = text;
    // Native clears the terminator and the preceding six bytes, in reverse.
    // Its short-name/out-of-buffer boundary is deliberately not changed here.
    for (int i = length; i >= first; i = WrappedAdd(i, ~0u))
        bytes[i] = 0;
    FormatPackageText(Package(this), 0x5e7b09c9u,
        reinterpret_cast<const char*>(NFS_AT(singleStringFormat)), text);
}

void RimSelectionScreen::RefreshHeader() {
    parts.Rebuild();
    const int count = CodeAt<int NFS_THISCALL(void*, int)>(0x0045d3a0u)(
        reinterpret_cast<unsigned char*>(this) + 0x30, 0);
    if (static_cast<unsigned>(count) - static_cast<unsigned>(View(this)->parts.field_ec) == 0) {
        HidePartLabels();
        return;
    }
    auto* const option = static_cast<RimOption*>(
        Slot<void* NFS_THISCALL(void*)>(this, 0x14)(this));
    PublishPartLabels(option);
}

} // namespace nfs::frontend
