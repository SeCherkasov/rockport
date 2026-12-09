#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/screens/pause_menu_screen.h"

#include "game/frontend/widgets/feobject.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { unsigned Hash(const char*); }
namespace nfs::frontend {
void* NFS_THISCALL LookupName(void*, const char*);
void* NFS_THISCALL FindByMatcher(void*, const void*);
void MarkSubtree(void*);
unsigned char ButtonByte_571e80(const char*);

namespace {
FEObject* FindWidget(const char* package, unsigned key) {
    if (package == nullptr) return nullptr;
    void* const registry = *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
    void* const owner = LookupName(registry, package);
    return owner == nullptr ? nullptr
        : static_cast<FEObject*>(FindByMatcher(owner, reinterpret_cast<const void*>(key)));
}
}

bool PauseMenuScreen::PrepareRestrictedSelection() {
    auto* const fields = static_cast<volatile PauseMenuScreen*>(this);
    if (fields->restricted == 0) return false;
    MarkSubtree(FindWidget(fields->menu.base.packageName, 0x812a09d4u));
    if (fields->restricted == 0) return false;
    const char* const package = fields->menu.base.packageName;
    const unsigned key = str::Hash(reinterpret_cast<const char*>(NFS_AT(rdata_0089D33C)));
    auto* const target = FindWidget(package, 0x523250e9u);
    if (target != nullptr) {
        void* const script = target->FindScript(reinterpret_cast<const void*>(key));
        if (script != nullptr) {
            target->MakeScriptCurrent(script, 0);
            *reinterpret_cast<volatile unsigned*>(static_cast<unsigned char*>(script) + 0x10) = 0;
        }
    }
    return fields->restricted != 0;
}

void PauseMenuScreen::RestartSelection() {
    auto* const fields = static_cast<volatile PauseMenuScreen*>(this);
    fields->menu.scroller.suspended = 0;
    fields->menu.scroller.expanding = 1;
    fields->menu.scroller.collapsing = 0;
    fields->menu.selectionWord = 0;
}

void PauseMenuScreen::Refresh() {
    auto* const fields = static_cast<volatile PauseMenuScreen*>(this);
    const unsigned title = fields->restricted != 0 ? 0x376eb982u : 0x6c839fbeu;
    const char* const package = fields->menu.base.packageName;
    CodeAt<void(const char*, unsigned, unsigned)>(0x00525220u)(package, 0x863404b5u, title);
    void* const session = *reinterpret_cast<void* volatile*>(::nfs::race::PublishedRaceStatus::Address());
    const unsigned kind = *reinterpret_cast<volatile unsigned*>(static_cast<unsigned char*>(session) + 0x1964);
    if (kind == 1) menu.AppendWidget();
    else BuildOptions();
    const unsigned flag = ButtonByte_571e80(fields->menu.base.packageName);
    if (fields->menu.active != 0) RestartSelection();
    using Show = void NFS_THISCALL(void*, unsigned);
    void* const table = *reinterpret_cast<void* volatile*>(&menu.scroller);
    auto* const show = static_cast<Show* volatile*>(table)[0x40 / 4];
    show(&menu.scroller, flag);
    using Refresh = void NFS_THISCALL(void*);
    void* const ownTable = *reinterpret_cast<void* volatile*>(this);
    auto* const refresh = static_cast<Refresh* volatile*>(ownTable)[0xc / 4];
    refresh(this);
}
}  // namespace nfs::frontend
