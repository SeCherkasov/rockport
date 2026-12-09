#include "game/race/parameters/race_parameters.h"
#include <stdarg.h>
#include "core/hash.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/string/string.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// TailDelegate, zAI.obj.

namespace nfs::sweep06 {

namespace {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}
template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(self) +
                                       offset);
}

}  // namespace

// 0x00404A70, thiscall, no stack arguments, bare ret: a getter that reads a
// pointer out of the object at +0x1968 and, if it is set, tails into
// 0x005FAA20 with that pointer as `this` -- game/frontend/legacy/hudobjects.cpp
// already calls that address through OriginalAt with this exact
// `unsigned NFS_THISCALL(void*)` signature. Otherwise it answers -1.
unsigned NFS_THISCALL TailDelegate_404a70(void* self) {
    void* const target = At<void*>(self, 0x1968);
    if (target == nullptr) {
        return 0xffffffffu;
    }
    return static_cast<unsigned>(reinterpret_cast<const ::nfs::race::RaceParameters*>(target)->RaceType());
}

}  // namespace nfs::sweep06

NFS_BIND_CODE(0x00404a70, nfs::sweep06::TailDelegate_404a70);
NFS_DIAGNOSTIC_CODE(0x00404a70, nfs::sweep06::TailDelegate_404a70);
