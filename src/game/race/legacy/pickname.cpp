#include "game/race/status/race_publication.h"
#include "game/frontend/language/language_services.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
unsigned NFS_THISCALL GRacerInfo_ChooseRacerName(void* self);
}  // namespace nfs::attrib



// PickName, zGameplay.obj.

namespace nfs::race {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x005DD2A0, GRacerInfo::ChooseRacerName: thiscall, bare `ret`, a hash.
using Choose5e3500Fn = unsigned NFS_THISCALL(void* info);
// 0x0056BC10, GetLocalizedString: cdecl (hash).

// 0x005E3500, 53 bytes. When the race status stored at 0x0091E000 exists
// and its +0x1964 is 2, picks a racer name for the info at +0x4; a non-zero
// hash is localized into +0x8 and true answered. Otherwise false.
// Thiscall, bare `ret`, al.
bool NFS_THISCALL PickName_5e3500(void* self) {
    void* const status = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
    if (status == nullptr || At<int>(status, 0x1964u) != 2) {
        return false;
    }
    const unsigned hash =
        ::nfs::Named<Choose5e3500Fn>(&::nfs::attrib::GRacerInfo_ChooseRacerName)(At<void*>(self, 0x4u));
    if (hash == 0u) {
        return false;
    }
    At<const char*>(self, 0x8u) =
        ::nfs::frontend::language::LookupText(hash);
    return true;
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005e3500, nfs::race::PickName_5e3500);
NFS_DIAGNOSTIC_CODE(0x005e3500, nfs::race::PickName_5e3500);
