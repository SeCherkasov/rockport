#include "core/original_data/shared/text_tokens.h"
#include "game/runtime/flow/manager.h"
#include "game/race/status/race_publication.h"
#include "game/race/database/race_database.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::race {
}  // namespace nfs::race
namespace nfs::sweep09 {
}  // namespace nfs::sweep09



// StartQuickRace, zFe2.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
using Clear52a600Fn = void NFS_THISCALL(void* self);

}  // namespace

// 0x0056C340, 91 bytes. Starts the quick race: the frontend database at
// 0x0091CF90 gets mode 2 at +0x18; the race hashed from the name at
// 0x008A06FC (0x004519D0, cdecl) is found in the race database at
// 0x0091E004 (0x005FB710), copied into a custom race (0x00603440), made the
// startup race with 0 (0x00600AB0, `ret 0x8`) and the custom copy freed
// (0x005E39E0), all thiscall; then a tail jump to 0x006596E0 on the object
// at 0x00925E70. cdecl, bare `ret`.
using Hash56c340Fn = unsigned(const char* text);
using Race56c340Fn = void* NFS_THISCALL(void* self, unsigned hash);
using Custom56c340Fn = void* NFS_THISCALL(void* self, void* race);
using Startup56c340Fn = void NFS_THISCALL(void* self, void* race,
                                          unsigned flags);
using Free56c340Fn = void NFS_THISCALL(void* self, void* race);

void StartQuickRace_56c340() {
    At<unsigned>(NFS_OBJ(bss_0091CF90, .field_00), 0x18) = 2u;
    void* const database = Global<void*>(::nfs::race::PublishedRaceDatabase::Address());
    const unsigned hash = ::nfs::Named<Hash56c340Fn>(&::nfs::HashString)(
        reinterpret_cast<const char*>(NFS_AT(e3DemoToken)));
    void* const race =
        reinterpret_cast<::nfs::race::RaceDatabase*>(database)->FindByEventHash(__builtin_bit_cast(unsigned, hash));
    void* const custom = ::nfs::race::RaceDatabase::CreateCustomRace(reinterpret_cast<::nfs::race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address())), reinterpret_cast<::nfs::race::RaceParameters*>(race));
    reinterpret_cast<::nfs::race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address()))->SelectCurrentRace(reinterpret_cast<::nfs::race::RaceParameters*>(custom), 0u);
    ::nfs::race::RaceDatabase::RetireCustomRace(reinterpret_cast<::nfs::race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address())), custom);
    ::nfs::CodeAt<Clear52a600Fn>(0x006596e0u)(
        reinterpret_cast<void*>(NFS_AT(publishedGameFlow)));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0056c340, nfs::frontend::StartQuickRace_56c340);
NFS_DIAGNOSTIC_CODE(0x0056c340, nfs::frontend::StartQuickRace_56c340);
