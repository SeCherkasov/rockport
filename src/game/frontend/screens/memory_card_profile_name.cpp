#include "game/frontend/language/package_text.h"
#include "game/attrib/profiles/user_profile.h"
#include "game/frontend/screens/memory_card_profile_detail.h"

namespace nfs::frontend {
using namespace memory_card_profile_detail;

void MemoryCardProfileScreen::PublishProfileName() {
    const unsigned char signedIn = At<unsigned char>(ProfileManager(), 3);
    const char* const package = static_cast<volatile MemoryCardProfileScreen*>(this)->base.base.packageName;
    const unsigned group = str::HashUpperUnsigned(
        reinterpret_cast<const char*>(NFS_AT(rdata_0089CE44)));
    void* const collection = FindGroup(package, group);
    if (signedIn != 0) {
        ClearSubtree(collection);
        void* const profile = At<void*>(ProfileManager(), 0x10);
        // Native 5434f4 holds the fresh package before the profile-name getter.
        const char* const labelPackage = static_cast<volatile MemoryCardProfileScreen*>(this)->base.base.packageName;
        const char* const name = attrib::UserProfile::Name(
            reinterpret_cast<const attrib::UserProfile*>(profile));
        FormatPackageText(const_cast<char*>(labelPackage), 0xeb406fecu, name);
    } else {
        MarkSubtree(collection);
    }
}
void MemoryCardProfileScreen::RefreshThroughTable() {
    using Refresh = void NFS_THISCALL(void*);
    void* const table = Pointer(At<unsigned>(this));
    Refresh* const refresh = At<Refresh*>(table, 0xc);
    refresh(this);
}
void MemoryCardProfileScreen::RefreshNameGroup() {
    PublishProfileName();
    RefreshThroughTable();
    ShowRide_5a3b60(ProfileManager());
}
}  // namespace nfs::frontend
