#include "game/frontend/language/package_text.h"
#include "game/attrib/profiles/user_profile.h"
#include "game/frontend/screens/profile_selection_detail.h"

namespace nfs::frontend {
using namespace profile_selection_detail;

void ProfileSelectionScreen::UpdateProfileAvailability() {
    const unsigned char signedIn = At<unsigned char>(ProfileManager(), 3);
    auto* const row = static_cast<volatile ProfileSelectionScreen*>(this)->profileRow;
    static_cast<volatile IconPanelItem*>(row)->disabled = signedIn != 0 ? 0 : 1;
}
void ProfileSelectionScreen::PublishProfileName() {
    // The second sign-in read and package are held across hashing/lookup.
    const unsigned char signedIn = At<unsigned char>(ProfileManager(), 3);
    const char* const package = static_cast<volatile ProfileSelectionScreen*>(this)->base.base.packageName;
    const unsigned group = str::HashUpperUnsigned(
        reinterpret_cast<const char*>(NFS_AT(rdata_0089CE44)));
    void* const collection = FindGroup(package, group);
    if (signedIn != 0) {
        ClearSubtree(collection);
        void* const profile = At<void*>(ProfileManager(), 0x10);
        // Native 5431f9 captures the fresh package before the profile getter.
        const char* const labelPackage = static_cast<volatile ProfileSelectionScreen*>(this)->base.base.packageName;
        const char* const name = attrib::UserProfile::Name(
            reinterpret_cast<const attrib::UserProfile*>(profile));
        FormatPackageText(const_cast<char*>(labelPackage), 0xeb406fecu, name);
    } else {
        MarkSubtree(collection);
    }
}
void ProfileSelectionScreen::UpdateProfileColor() {
    auto* const row = static_cast<volatile ProfileSelectionScreen*>(this)->profileRow;
    void* const image = static_cast<volatile IconPanelItem*>(row)->image;
    const unsigned color = static_cast<volatile IconPanelItem*>(row)->color;
    if (image != nullptr) {
        FEColorChannels channels;
        channels.AssignPacked(color);
        static_cast<FEObject*>(image)->SetColor(channels.components, 0);
    }
}
void ProfileSelectionScreen::RefreshThroughTable() {
    using Refresh = void NFS_THISCALL(void*);
    void* const table = Pointer(At<unsigned>(this));
    Refresh* const refresh = At<Refresh*>(table, 0xc);
    refresh(this);
}
void ProfileSelectionScreen::RefreshNameGroup() {
    UpdateProfileAvailability();
    PublishProfileName();
    UpdateProfileColor();
    RefreshThroughTable();
}
}  // namespace nfs::frontend
