#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/language/package_text.h"
#include "game/attrib/profiles/user_profile.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/career/career_session_detail.h"

namespace nfs::frontend {
using namespace career_session_detail;
void CareerSessionScreen::ResetSelection() {
    auto& fields = *static_cast<volatile CareerSessionScreen*>(this);
    fields.menu.scroller.suspended = 0;
    fields.menu.scroller.expanding = 1;
    fields.menu.scroller.collapsing = 0;
    fields.menu.selectionWord = 0;
}
void CareerSessionScreen::ConfigureNavigation(void* finalChoice) {
    using Select = unsigned NFS_THISCALL(void*, void*);
    using Show = void NFS_THISCALL(void*, unsigned);
    auto& fields = *static_cast<volatile CareerSessionScreen*>(this);
    unsigned selection;
    if ((At<unsigned>(Profile(), 0xAC) & 0x800u) != 0) {
        const char* const package = Package(this);
        const unsigned backKey = str::HashUpperUnsigned(Text(NFS_AT(rdata_0089DA84)));
        void* back = nullptr;
        if (package != nullptr) {
            void* const owner = LookupName(Engine(), package);
            if (owner != nullptr) back = FindByMatcher(owner, Pointer(backKey));
        }
        MarkSubtree(back);
        void* const table = Pointer(fields.menu.scroller.table);
        selection = At<Select*>(table, 0x24)(&menu.scroller, finalChoice);
    } else {
        selection = ButtonByte_571e80(Package(this));
    }
    if (fields.menu.active != 0) ResetSelection();
    void* const table = Pointer(fields.menu.scroller.table);
    At<Show*>(table, 0x40)(&menu.scroller, selection);
}
void CareerSessionScreen::PublishPlayerName() {
    const char* const package = Package(this);
    if (package != nullptr) {
        void* const owner = LookupName(Engine(), package);
        if (owner != nullptr) {
            void* const holder = FindByMatcher(owner, Pointer(0xC87422F7u));
            if (holder != nullptr) {
                void* const entry = static_cast<::nfs::frontend::FEObject*>(holder)->FindScript(Pointer(0x001CA7C0u));
                if (entry != nullptr) {
                    static_cast<::nfs::frontend::FEObject*>(holder)->MakeScriptCurrent(entry, 0);
                    At<unsigned>(entry, 0x10) = 0;
                }
            }
        }
    }
    void* const profile = Profile();
    const char* const heldPackage = Package(this);
    const char* const playerName = attrib::UserProfile::Name(
        reinterpret_cast<const attrib::UserProfile*>(profile));
    FormatPackageText(const_cast<char*>(heldPackage), 0xEB406FECu,
                  Text(NFS_AT(singleStringFormat)), playerName);
}
}  // namespace nfs::frontend
