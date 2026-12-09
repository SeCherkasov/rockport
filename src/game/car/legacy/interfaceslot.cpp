#include "core/hook.h"
#include "core/original.h"
#include "game/sim/registered_interface.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl



// A forward into the vehicle simulation transition interface of an object's UTL::COM list,
// the same interface PVehicle::OnTaskSimulate (car/pvehicle.cpp,
// 0x00686060) looks up and calls through slot 0x1C. Neighbour of
// car/physicshelpers2.cpp (0x006701A0).

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x005D59F0, UTL::COM::Object::_IList::Find: thiscall, the interface id as
// the one stack word, `ret 0x4`; the interface or zero.
using Find6701f0Fn = void* NFS_THISCALL(void* list, unsigned id);

// Slot 0x1C of that interface: thiscall, no stack word. At 0x0068615D the
// original calls it with only ecx set -- nothing pushed after `Find` took
// its own word -- and cleans nothing afterwards, so it takes none.
using Slot1c6701f0Fn = unsigned NFS_THISCALL(void* face);

}  // namespace

// 0x006701F0, 25 bytes. Looks the vehicle simulation transition interface up in the list at
// +0x30 and, when there is one, tail-jumps into its slot 0x1C with the
// interface in ecx and the stack as it came, so the slot's eax is the
// answer; without one the answer is Find's zero. thiscall, no stack word,
// bare `ret` on the empty path. Nothing calls it and no table holds it.
unsigned NFS_THISCALL CallFoundSlot1c_6701f0(void* self) {
    void* const face = ::nfs::Named<Find6701f0Fn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(self, 0x30), sim::RegisteredInterface::Key<sim::RegisteredInterface::Kind::VehicleSimulationTransition>());
    if (face == nullptr) {
        return 0;
    }
    void** const table = *static_cast<void***>(face);
    return reinterpret_cast<Slot1c6701f0Fn*>(table[0x1c / 4])(face);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006701f0, nfs::car::CallFoundSlot1c_6701f0);
NFS_DIAGNOSTIC_CODE(0x006701f0, nfs::car::CallFoundSlot1c_6701f0);
