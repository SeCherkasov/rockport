#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/safehouse_region_unlock_screen.h"

#include "core/hook.h"
#include "game/frontend/language/language_services.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
// Existing providers and their accepted packets; no provider implementation moves.
void* NFS_THISCALL LookupName(void* self, const char* name);
void* NFS_THISCALL FindByMatcher(void* self, const void* key);
void MarkSubtree(void* node);

namespace {
template <class T>
const volatile T& Read(const void* storage, unsigned offset) {
    return *reinterpret_cast<const volatile T*>(
        static_cast<const unsigned char*>(storage) + offset);
}

void* FindWidget(const char* package, unsigned key) {
    if (package == nullptr) return nullptr;
    void* const volatile& manager = Read<void*>(reinterpret_cast<const void*>(NFS_AT(publishedFrontendController)), 0);
    void* const node = LookupName(manager, package);
    if (node == nullptr) return nullptr;
    void* const found = FindByMatcher(node, reinterpret_cast<const void*>(key));
    if (found == nullptr || Read<unsigned>(found, 0x18) != 1u) return nullptr;
    return found;
}

unsigned CurrentRivalIndex() {
    // The global's remaining layout is outside this screen. Keep only the
    // established pointer/byte reads used by native54854C and54858C.
    void* const volatile& current = Read<void*>(reinterpret_cast<const void*>(NFS_AT(bss_0091CF90)), 0);
    const void* const state = current;
    const void* const profile = Read<void*>(state, 0x10);
    return Read<unsigned char>(profile, 0xb0) + 1u;
}
}  // namespace

void SafehouseRegionUnlockScreen::ResolveWidgets() {
    auto* const fields = static_cast<volatile SafehouseRegionUnlockScreen*>(this);
    // Each lookup consumes a fresh package name and publishes before the next.
    fields->portraitWidget = FindWidget(fields->base.packageName, 0xc1f62308u);
    fields->descriptionWidget = FindWidget(fields->base.packageName, 0xf5a2a087u);
    fields->extraWidget = FindWidget(fields->base.packageName, 0x2cbe1dd0u);
}

void SafehouseRegionUnlockScreen::PublishRegionHeading() {
    const unsigned index = CurrentRivalIndex();
    unsigned textKey;
    if (index == 13u) textKey = 0x29e4b193u;
    else if (index == 9u) textKey = 0x2b0bca2du;
    else return;
    const char* const package =
        static_cast<volatile SafehouseRegionUnlockScreen*>(this)->base.packageName;
    language::SetObjectTextKey(const_cast<char*>(package), 0xd6c0e097u, textKey);
}

void SafehouseRegionUnlockScreen::BindRivalWidgets() {
    auto* const fields = static_cast<volatile SafehouseRegionUnlockScreen*>(this);
    const unsigned index = CurrentRivalIndex();
    // Native54859C/59F/5A2 reload these after the heading callback, in this order.
    void* const portrait = fields->portraitWidget;
    void* const extra = fields->extraWidget;
    void* const description = fields->descriptionWidget;
    auto* const reader = static_cast<volatile RapSheetRivalStreamer*>(&rivals);
    reader->rivalIndex = index;
    reader->portrait = portrait;
    reader->description = description;
    reader->extra = extra;
    MarkSubtree(portrait);
    MarkSubtree(reader->description);
    MarkSubtree(reader->extra);
    if (reader->busy == 0) rivals.LoadTextures();
}

// Whole native5484B0..5485E1; thiscall0/bareRET, formal void. No own EH/x87.
// No contract is asserted for caller-saved residues or native private frames.
void NFS_THISCALL SafehouseRegionUnlockScreen::Rebind(SafehouseRegionUnlockScreen* self) {
    self->ResolveWidgets();
    self->PublishRegionHeading();
    self->BindRivalWidgets();
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005484b0, nfs::frontend::SafehouseRegionUnlockScreen::Rebind);
NFS_DIAGNOSTIC_CODE(0x005484b0, nfs::frontend::SafehouseRegionUnlockScreen::Rebind);
