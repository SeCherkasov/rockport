#include "game/frontend/manager/manager.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.


// GarageMainScreen geometry readers (unassigned_02; the EA names are
// GetGeometryXPos and GetGeometryZPos).

namespace nfs::frontend {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00516E10 (msvc/trivial.cpp): cdecl, no arguments, answers the word at
// 0x0091CAE0. 0x00516E20 (msvc/getters.cpp): thiscall, no stack words,
// answers the word at +0x18.
using Manager7a2190Fn = void*();
using Mode7a2190Fn = unsigned NFS_THISCALL(void* self);

}  // namespace

// 0x007A2190, 25 bytes, and byte for byte again at 0x007A21E0. Asks the
// front-end manager (0x00516E10) for its word at +0x18 (0x00516E20); the
// `sub 2; je; dec` that follows changes only eax, and every path ends
// in the same `fld DWORD [0x00890968]`. That float is the answer.
// cdecl, no arguments, `ret`.
float GeometryPos_7a2190() {
    FEManager::Current()->GarageType();
    return NFS_OBJ(sharedFloatZero);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a2190, nfs::frontend::GeometryPos_7a2190);
NFS_DIAGNOSTIC_CODE(0x007a2190, nfs::frontend::GeometryPos_7a2190);
// Byte-identical twin.
NFS_BIND_CODE(0x007a21e0, nfs::frontend::GeometryPos_7a2190);
NFS_DIAGNOSTIC_CODE(0x007a21e0, nfs::frontend::GeometryPos_7a2190);
