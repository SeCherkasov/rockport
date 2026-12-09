#include "game/race/status/race_publication.h"
#include "game/race/parameters/race_parameters.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep09 {
unsigned NFS_THISCALL SumFields04(void* self);;
using SumFields04Fn = unsigned NFS_THISCALL(void* self);;
}  // namespace nfs::sweep09

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend
namespace nfs::sweep09 {
}  // namespace nfs::sweep09



// PickRace, zFe2.obj.

namespace nfs::frontend {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0056dc40, 110 bytes. Picks a random race from the race database held
// at 0x91e004 whose type (0x5faa20) is not 8, 9 or 10 and, unless the
// wanted type is -1, equals it; wanted types above 11 answer null at once.
// The type is asked afresh for every test, as the original does. Stdcall,
// ret 0x4.
void* NFS_STDCALL PickRace_56dc40(int wanted) {
    using CountFn = unsigned NFS_THISCALL (void*);
    using RandomFn = unsigned (int);
    using RaceFn = void* NFS_THISCALL(void*, int);
    if (wanted > 0xb) {
        return nullptr;
    }
    for (;;) {
        const int count =
            ::nfs::Named<::nfs::sweep09::SumFields04Fn>(&::nfs::sweep09::SumFields04)(Global<void*>(::nfs::race::PublishedRaceDatabase::Address()));
        const int index = ::nfs::CodeAt<RandomFn>(0x0045da30u)(count);
        void* const race =
            ::nfs::CodeAt<RaceFn>(0x005dc930u)(Global<void*>(::nfs::race::PublishedRaceDatabase::Address()), index);
        if (static_cast<int>(reinterpret_cast<const ::nfs::race::RaceParameters*>(race)->RaceType()) == 0xa) {
            continue;
        }
        if (static_cast<int>(reinterpret_cast<const ::nfs::race::RaceParameters*>(race)->RaceType()) == 0x9) {
            continue;
        }
        if (static_cast<int>(reinterpret_cast<const ::nfs::race::RaceParameters*>(race)->RaceType()) == 0x8) {
            continue;
        }
        if (wanted == -1 ||
            wanted == static_cast<int>(reinterpret_cast<const ::nfs::race::RaceParameters*>(race)->RaceType())) {
            return race;
        }
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0056dc40, nfs::frontend::PickRace_56dc40);
NFS_DIAGNOSTIC_CODE(0x0056dc40, nfs::frontend::PickRace_56dc40);
