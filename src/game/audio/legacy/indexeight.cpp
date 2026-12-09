#include "game/audio/state/listener_vectors.h"
#include "core/hook.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "game/audio/original_data/objects.h"

namespace nfs::shape5 {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Keep the original unsigned address calculation at the cdecl entries.
template <auto Owner, auto Positions>
void* ListenerPlanarPosition(unsigned index) {
    return reinterpret_cast<void*>(NFS_ADDR(Owner().*Positions) + index * 8u);
}

// The address of the entry at the index in a fixed array.
template <unsigned Stride, auto Base>
void* IndexScaled(unsigned index) {
    return reinterpret_cast<void*>(index * Stride + Base.Address());
}

void* CarListenerPlanarPosition(unsigned index) {
    return reinterpret_cast<void*>(
        NFS_ADDR(::nfs::audio::ListenerCarPlanarPositions()) + index * 8u);
}

}  // namespace nfs::shape5

namespace {

using nfs::audio::ListenerProjectionStorage;
using nfs::audio::ListenerProjections;
using nfs::audio::ListenerReferenceStorage;
using nfs::audio::ListenerReferences;
using nfs::shape5::ListenerPlanarPosition;

NFS_BIND_CODE(0x004abb40, ListenerPlanarPosition<ListenerProjections, &ListenerProjectionStorage::flatDirections>);
NFS_DIAGNOSTIC_CODE(0x004abb40, ListenerPlanarPosition<ListenerProjections, &ListenerProjectionStorage::flatDirections>);
NFS_BIND_CODE(0x004abb50, ListenerPlanarPosition<ListenerReferences, &ListenerReferenceStorage::flatCarPlaces>);
NFS_DIAGNOSTIC_CODE(0x004abb50, ListenerPlanarPosition<ListenerReferences, &ListenerReferenceStorage::flatCarPlaces>);
NFS_BIND_CODE(0x004abb60, ListenerPlanarPosition<ListenerProjections, &ListenerProjectionStorage::points>);
NFS_DIAGNOSTIC_CODE(0x004abb60, ListenerPlanarPosition<ListenerProjections, &ListenerProjectionStorage::points>);
NFS_BIND_CODE(0x004abb70, ListenerPlanarPosition<ListenerReferences, &ListenerReferenceStorage::directionCopies>);
NFS_DIAGNOSTIC_CODE(0x004abb70, ListenerPlanarPosition<ListenerReferences, &ListenerReferenceStorage::directionCopies>);
NFS_BIND_CODE(0x004abb80, nfs::shape5::CarListenerPlanarPosition);
NFS_DIAGNOSTIC_CODE(0x004abb80, nfs::shape5::CarListenerPlanarPosition);
NFS_BIND_CODE(0x004abb90, ListenerPlanarPosition<ListenerReferences, &ListenerReferenceStorage::pointCopies>);
NFS_DIAGNOSTIC_CODE(0x004abb90, ListenerPlanarPosition<ListenerReferences, &ListenerReferenceStorage::pointCopies>);
NFS_BIND_CODE(0x004abba0, ListenerPlanarPosition<ListenerReferences, &ListenerReferenceStorage::carDeltas>);
NFS_DIAGNOSTIC_CODE(0x004abba0, ListenerPlanarPosition<ListenerReferences, &ListenerReferenceStorage::carDeltas>);
NFS_BIND_CODE(0x004ae1b0, nfs::shape5::IndexScaled<0x168u, NFS_COPY_LOCATION(bss_009123E0)>);
NFS_DIAGNOSTIC_CODE(0x004ae1b0, nfs::shape5::IndexScaled<0x168u, NFS_COPY_LOCATION(bss_009123E0)>);

}  // namespace
