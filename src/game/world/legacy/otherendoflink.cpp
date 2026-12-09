#include "core/field.h"
#include "game/world/roads/road_network_publication.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// OtherEndOfLink, zWorld2.obj.

namespace nfs::world {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The link record: two node indices, each thirty-two bytes from the base.
inline const char* LinkEnd(const void* record, unsigned which) {
    return reinterpret_cast<char*>(::nfs::world::PublishedRoadNetwork().nodes) +
           (static_cast<unsigned>(At<unsigned short>(record, which * 2u)) << 5);
}

inline const void* LinkRecord(unsigned index) {
    return reinterpret_cast<const char*>(::nfs::world::PublishedRoadNetwork().segments) + index * 0x16u;
}

}  // namespace

// 0x0076DED0. Both ends are computed whether or not they are wanted; the
// original does the same, and neither read can fault -- the table is live for
// as long as the world is.
const char* NFS_STDCALL OtherEndOfLink_76ded0(unsigned link, const void* end) {
    const void* const record = LinkRecord(link);
    const char* const first = LinkEnd(record, 0u);
    const char* const second = LinkEnd(record, 1u);
    return end == first ? second : first;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0076ded0, nfs::world::OtherEndOfLink_76ded0);
NFS_DIAGNOSTIC_CODE(0x0076ded0, nfs::world::OtherEndOfLink_76ded0);
