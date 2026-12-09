#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/screens/edit_game_details.h"

#include "core/fill.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL LookupName(void*, const char*);
void* NFS_THISCALL FindByMatcher(void*, const void*);
}
namespace nfs::str {
unsigned HashUpperUnsigned(const char*);
int FormatIgnoringSize(char*, int, const char*, ...);
}

namespace nfs::frontend {
void* EditGameDetails::FindPackageWidget(const char* package, unsigned key) {
    if (package == nullptr) return nullptr;
    void* owner = LookupName(CurrentOptionScreenStack(), package);
    return owner != nullptr ? FindByMatcher(owner, reinterpret_cast<const void*>(key)) : nullptr;
}

void EditGameDetails::PressMouseArrow(unsigned arrowName, unsigned announcement) {
    auto* fields = static_cast<volatile EditGameDetails*>(this);
    // Both hashes use a package snapshot taken before either callback.
    const char* const package = fields->base.packageName;
    const unsigned pressed = str::HashUpperUnsigned(reinterpret_cast<const char*>(NFS_AT(rdata_0089DFDC)));
    const unsigned arrow = str::HashUpperUnsigned(reinterpret_cast<const char*>(arrowName));
    auto* widget = static_cast<FEObject*>(FindPackageWidget(package, arrow));
    if (widget != nullptr) {
        void* script = widget->FindScript(reinterpret_cast<const void*>(pressed));
        if (script != nullptr) {
            widget->MakeScriptCurrent(script, 0);
            static_cast<volatile OptionWidgetEntry*>(script)->elapsed = 0;
        }
    }
    // A matching mouse arrow announces even if its pressed script is absent.
    const char* const target = fields->base.packageName;
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(CurrentOptionScreenStack()), announcement, target, -1,
        0xff);
}

int EditGameDetails::TakeMouseArrow(const unsigned& code) {
    auto* fields = static_cast<volatile EditGameDetails*>(this);
    const auto& incoming = static_cast<const volatile unsigned&>(code);
    const unsigned ordinal = options.IndexOfDatum(fields->options.selectedDatum);
    char name[0x20];
    ZeroWordsBlock(name, 8);

    str::FormatIgnoringSize(name, 0x20, reinterpret_cast<const char*>(NFS_AT(rdata_0089DFE4)), ordinal);
    const char* package = fields->base.packageName;
    unsigned key = str::HashUpperUnsigned(name);
    auto* mouse = static_cast<FEObject*>(FindPackageWidget(package, key));
    if (mouse != nullptr) {
        const unsigned widgetCode = static_cast<volatile FEObject*>(mouse)->field_10;
        // Keep 53CC73's widget load before the incoming-cell comparison.
        asm volatile("" : : "r"(widgetCode) : "memory");
        const unsigned actualCode = incoming;
        if (widgetCode == actualCode) PressMouseArrow(NFS_AT(rdata_0089DFD0), 0x9120409eu);
    }

    // The native right probe reuses both the name buffer and original ordinal.
    str::FormatIgnoringSize(name, 0x20, reinterpret_cast<const char*>(NFS_AT(rdata_0089DFBC)), ordinal);
    package = fields->base.packageName;
    key = str::HashUpperUnsigned(name);
    mouse = static_cast<FEObject*>(FindPackageWidget(package, key));
    if (mouse != nullptr) {
        const unsigned actualCode = incoming;
        // The right probe has the opposite native load order (53CD50/54).
        asm volatile("" : : "r"(actualCode) : "memory");
        const unsigned widgetCode = static_cast<volatile FEObject*>(mouse)->field_10;
        if (widgetCode == actualCode) PressMouseArrow(NFS_AT(rdata_0089DFB0), 0xb5971bf1u);
    }

    const unsigned finalCode = incoming;
    const auto* codes = reinterpret_cast<volatile const unsigned*>(NFS_AT(rdata_0089A4A8));
    for (int slot = 0; slot < 10; ++slot) {
        if (finalCode != codes[slot]) continue;
        // 53CDFF/53CE0B return the found slot unchanged on these branches.
        if (slot <= 2) return slot;
        if (static_cast<volatile RaceModeChoice*>(Opaque(fields->mode))->kind == 1) return slot;
        return slot - 1;
    }
    return -1;
}
}  // namespace nfs::frontend
