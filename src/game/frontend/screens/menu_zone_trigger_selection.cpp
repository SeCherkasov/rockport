#include "game/race/status/race_publication.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/screens/menuzonetrigger.h"

#include "core/original.h"
#include "game/race/database/race_database.h"
#include "game/race/parameters/race_parameters.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep31 {
void NFS_THISCALL ResetShiftMeter_569190(void* self);
}

namespace nfs::frontend {
extern "C" unsigned MenuZoneApplyTextureWord(void* object, unsigned texture);
namespace {
constexpr unsigned kSelected = 0x5079c8f8u;
constexpr unsigned kAlternate = 0x0280164fu;
using Running = unsigned char(void*, unsigned);
using Notify = void NFS_THISCALL(void*, int);
using IconForKey = unsigned NFS_THISCALL(void*, int);

template<class T> T ReadGlobal(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
}

// The old icon is held before the active/selection stores and the refresh.
// The package and final target are fresh reads after the intervening callbacks.
void MenuZoneTrigger::AnimateSelection(void* heldIcon) {
    if (heldIcon != nullptr &&
        CodeAt<Running>(0x00514da0u)(heldIcon, kSelected) == 0 &&
        CodeAt<Running>(0x00514da0u)(heldIcon, kAlternate) == 0) {
        ::nfs::frontend::FEObject::SelectScriptByHash(
            reinterpret_cast<::nfs::frontend::FEObject*>(heldIcon), kSelected, 1);
    }
    auto* const fields = static_cast<volatile MenuZoneTrigger*>(this);
    void* const glow = FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(fields->package), 0x0a729b1bu);
    if (glow != nullptr &&
        CodeAt<Running>(0x00514da0u)(glow, kSelected) == 0) {
        ::nfs::frontend::FEObject::SelectScriptByHash(
            reinterpret_cast<::nfs::frontend::FEObject*>(glow), kSelected, 1);
        CodeAt<Notify>(0x004ae8f0u)(
            ReadGlobal<void*>(NFS_AT(bss_00911FA8)), 0x13);
    }
}

unsigned MenuZoneTrigger::ApplySelectionTexture(unsigned texture) {
    auto* const fields = static_cast<volatile MenuZoneTrigger*>(this);
    // Preserve the full reply of the existing raw texture boundary. Its
    // provider's residual EAX is not redefined as a new semantic result.
    return MenuZoneApplyTextureWord(fields->icon, texture);
}

unsigned MenuZoneTrigger::AcceptActivitySelection(void* heldIcon,
                                                void* activity) {
    auto* const fields = static_cast<volatile MenuZoneTrigger*>(this);
    fields->selectionActive = 1;
    fields->activity = activity;
    sweep31::ResetShiftMeter_569190(this);
    AnimateSelection(heldIcon);
    void* const currentActivity = fields->activity;
    auto* const database = ReadGlobal<const race::RaceDatabase*>(
        ::nfs::race::PublishedRaceDatabase::Address());
    const auto* const parameters = reinterpret_cast<const race::RaceParameters*>(
        database->FindForActivity(reinterpret_cast<const race::GameplayActivity*>(
            currentActivity)));
    const int grade = static_cast<int>(parameters->RaceType());
    const unsigned texture = CodeAt<IconForKey>(0x0056e090u)(
        ReadGlobal<void*>(NFS_AT(bss_0091CF90)), grade);
    return ApplySelectionTexture(texture);
}

unsigned MenuZoneTrigger::SelectSafehouseSelection(void* heldIcon, int key) {
    auto* const fields = static_cast<volatile MenuZoneTrigger*>(this);
    fields->selectionActive = 1;
    fields->selectionKey = static_cast<unsigned>(key);
    sweep31::ResetShiftMeter_569190(this);
    AnimateSelection(heldIcon);
    const unsigned texture = CodeAt<IconForKey>(0x0056e100u)(
        ReadGlobal<void*>(NFS_AT(bss_0091CF90)), key);
    return ApplySelectionTexture(texture);
}

}  // namespace nfs::frontend
