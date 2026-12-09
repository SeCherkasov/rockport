#include "game/sim/interface_registry.h"
#include "game/sim/registered_interface.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::shape19 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// The key is a function's address used as a value, not as a target: the original
// pushes it and never calls it, so our own jump standing at that address changes
// nothing here.
template <sim::RegisteredInterface::Kind Key>
int SoughtIsPresent(void* object) {
    if (object == nullptr) {
        return 0;
    }
    return static_cast<::nfs::sim::InterfaceRegistry*>(At<void*>(object, 4))->Find(sim::RegisteredInterface::Key<Key>()) != nullptr;
}

}  // namespace nfs::shape19

namespace {

NFS_BIND_CODE(0x006f01e0, nfs::shape19::SoughtIsPresent<nfs::sim::RegisteredInterface::Kind::SceneryModel>);
NFS_DIAGNOSTIC_CODE(0x006f01e0, nfs::shape19::SoughtIsPresent<nfs::sim::RegisteredInterface::Kind::SceneryModel>);
NFS_BIND_CODE(0x006f0210, nfs::shape19::SoughtIsPresent<nfs::sim::RegisteredInterface::Kind::PlaceableScenery>);
NFS_DIAGNOSTIC_CODE(0x006f0210, nfs::shape19::SoughtIsPresent<nfs::sim::RegisteredInterface::Kind::PlaceableScenery>);
NFS_BIND_CODE(0x006f0240, nfs::shape19::SoughtIsPresent<nfs::sim::RegisteredInterface::Kind::Vehicle>);
NFS_DIAGNOSTIC_CODE(0x006f0240, nfs::shape19::SoughtIsPresent<nfs::sim::RegisteredInterface::Kind::Vehicle>);

}  // namespace
