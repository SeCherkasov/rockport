#include "core/hook.h"
#include "core/original.h"
#include "game/render/legacy/defragfixer.h"
#include "game/render/lighting/sun_resources.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {

namespace {

constinit DefragRelocationMap defragRelocationMap{};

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

}  // namespace

// 0x004FD330. The bounds of a block of the given header taken down: its body
// starts sixteen-byte aligned past the header. Count complete sun records only.
int MeasureBlock(const void* header) {
    if (At<unsigned>(header, 0x0) != 0x34202u) return 0;
    const unsigned start =
        (reinterpret_cast<unsigned>(header) + 0x17u) & 0xfffffff0u;
    Global<unsigned>(NFS_AT(bss_0091604C)) = start;
    const unsigned left = At<unsigned>(header, 0x4)
        - start + reinterpret_cast<unsigned>(header) + 0x8u;
    NFS_OBJ(bss_00916050) = left / SunResources::PositionRecordBytes;
    return 1;
}

DefragRelocationMap& CurrentDefragRelocationMap() {
    return defragRelocationMap;
}

// 0x004FD5E0. The given address carried through the map: the first window that
// holds it moves it by its own third word, and an address outside every window
// -- or outside the whole map -- comes back as it was.
unsigned NFS_THISCALL DefragFixer_Fix(DefragFixer* self, unsigned address) {
    const DefragFixer* const defragfixer = self;
    if (address < defragfixer->low) return address;
    if (address >= defragfixer->high) return address;
    const int windows = defragfixer->rangeCount;
    unsigned range_address = reinterpret_cast<unsigned>(self) + 0x0cu;
    for (int index = 0; index < windows;
         ++index, range_address += sizeof(DefragRange)) {
        const auto* const window =
            reinterpret_cast<const DefragRange*>(range_address);
        if (address < window->low) continue;
        if (address >= window->high) continue;
        return window->delta + address;
    }
    return address;
}

}  // namespace nfs::render

NFS_BIND_CODE(0x004fd330, nfs::render::MeasureBlock);
NFS_DIAGNOSTIC_CODE(0x004fd330, nfs::render::MeasureBlock);
NFS_BIND_CODE(0x004fd5e0, nfs::render::DefragFixer_Fix);
NFS_DIAGNOSTIC_CODE(0x004fd5e0, nfs::render::DefragFixer_Fix);
