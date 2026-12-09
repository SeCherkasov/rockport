#include "game/sim/interface_list_storage.h"
#include "game/message/sequencer/event_client_decompression_storage.h"
#include "game/sim/bound_interface_registry.h"
#include "core/hook.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



namespace nfs::stl {

struct Pair;
struct PairVector;
Pair* NFS_THISCALL EraseRange(PairVector* self, Pair* first, Pair* last);

}  // namespace nfs::stl

namespace nfs::shape16 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using EraseRangeFn = decltype(::nfs::stl::EraseRange);

// One entry found in a global vector of pairs and taken out of it. The end of
// the vector is its base plus its count, both read from globals, and the key is
// the first word of the object. What comes back from the find is where the
// erase starts, and it erases one pair.
template <auto Count, auto Base, auto Container>
void NFS_THISCALL EraseFound(void* self) {
    unsigned char* const first = *reinterpret_cast<unsigned char**>(Base.Address());
    unsigned char* const last =
        first + *reinterpret_cast<unsigned*>(Count.Address()) * 8u;
    unsigned char* const found =
        static_cast<unsigned char*>(
            ::nfs::CodeAt<void*(void*, void*, void*)>(0x005d51f0u)(
                first, last, At<void*>(self, 0)));
    // A pair is eight bytes, and the original says so with `lea ecx,[eax+8]`
    // rather than with a type. Written the same way here: the pair itself is
    // nowhere else in this file, and declaring it to get one increment would
    // be declaring a layout this file has no other reason to know.
    CodeAt<EraseRangeFn>(0x0041c130u)(
        reinterpret_cast<::nfs::stl::PairVector*>(Container.Address()),
        reinterpret_cast<::nfs::stl::Pair*>(found),
        reinterpret_cast<::nfs::stl::Pair*>(found + 8));
}

}  // namespace nfs::shape16

namespace {

NFS_BIND_CODE(0x0042ca40, nfs::shape16::EraseFound<NFS_COPY_LOCATION(pursuitCauseIdRegistry, 0xc), NFS_COPY_LOCATION(pursuitCauseIdRegistry, 0x4), NFS_COPY_LOCATION(pursuitCauseIdRegistry)>);
NFS_DIAGNOSTIC_CODE(0x0042ca40, nfs::shape16::EraseFound<NFS_COPY_LOCATION(pursuitCauseIdRegistry, 0xc), NFS_COPY_LOCATION(pursuitCauseIdRegistry, 0x4), NFS_COPY_LOCATION(pursuitCauseIdRegistry)>);
NFS_BIND_CODE(0x00643560, nfs::shape16::EraseFound<::nfs::message::kEventClientRegistryCount, ::nfs::message::kEventClientRegistryData, ::nfs::message::kEventClientRegistryHeader>);
NFS_DIAGNOSTIC_CODE(0x00643560, nfs::shape16::EraseFound<::nfs::message::kEventClientRegistryCount, ::nfs::message::kEventClientRegistryData, ::nfs::message::kEventClientRegistryHeader>);
NFS_BIND_CODE(0x0067c8b0, nfs::shape16::EraseFound<::nfs::sim::kBoundInterfaceRegistryCount, ::nfs::sim::kBoundInterfaceRegistryData, ::nfs::sim::kBoundInterfaceRegistryHeader>);
NFS_DIAGNOSTIC_CODE(0x0067c8b0, nfs::shape16::EraseFound<::nfs::sim::kBoundInterfaceRegistryCount, ::nfs::sim::kBoundInterfaceRegistryData, ::nfs::sim::kBoundInterfaceRegistryHeader>);
NFS_BIND_CODE(0x006b4d80, nfs::shape16::EraseFound<NFS_COPY_LOCATION(carModelIdRegistry, 0xc), NFS_COPY_LOCATION(carModelIdRegistry, 0x4), NFS_COPY_LOCATION(carModelIdRegistry)>);
NFS_DIAGNOSTIC_CODE(0x006b4d80, nfs::shape16::EraseFound<NFS_COPY_LOCATION(carModelIdRegistry, 0xc), NFS_COPY_LOCATION(carModelIdRegistry, 0x4), NFS_COPY_LOCATION(carModelIdRegistry)>);
NFS_BIND_CODE(0x006f5990, nfs::shape16::EraseFound<NFS_COPY_LOCATION(activityIdRegistry, 0xc), NFS_COPY_LOCATION(activityIdRegistry, 0x4), NFS_COPY_LOCATION(activityIdRegistry)>);
NFS_DIAGNOSTIC_CODE(0x006f5990, nfs::shape16::EraseFound<NFS_COPY_LOCATION(activityIdRegistry, 0xc), NFS_COPY_LOCATION(activityIdRegistry, 0x4), NFS_COPY_LOCATION(activityIdRegistry)>);

}  // namespace
