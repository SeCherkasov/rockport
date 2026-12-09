#include "game/world/scenery/visible_section_directory.h"
#include "game/hash/crc32.h"

#include "core/hook.h"
#include "core/opaque.h"

namespace nfs::world {
namespace {
template<class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00729850. Keep the incoming count as the append slot, but re-read the
// count during duplicate detection and after publication for the high-water byte.
void NFS_THISCALL VisibleSectionRegion::AddWord(VisibleSectionRegion* self, int number) {
    const int capacity = At<signed char>(self, 0xf);
    const int count = At<short>(self, 0x10);
    if (count >= capacity) {
        return;
    }
    if (count > 0) {
        int index = 0;
        do {
            if (At<short>(self, 0x12 + static_cast<unsigned>(index) * 2) ==
                number) {
                return;
            }
            ++index;
        } while (index < At<short>(self, 0x10));
    }
    At<short>(self, 0x12 + static_cast<unsigned>(count) * 2) =
        static_cast<short>(number);
    ++At<short>(self, 0x10);
    const int now = At<short>(self, 0x10);
    if (now > At<signed char>(self, 0xe)) {
        At<signed char>(self, 0xe) = static_cast<signed char>(now);
    }
}

// 0x00729CE0. Look up a region in this directory by its signed key word.
void* NFS_THISCALL VisibleSectionDirectory::FindRegionByKey(VisibleSectionDirectory* self, int number) {
    void* const head = static_cast<unsigned char*>(static_cast<void*>(self)) + 0x10;
    void* node = At<void*>(self, 0x10);
    while (node != head) {
        if (At<short>(node, 0xc) == number) {
            return node;
        }
        node = At<void*>(node, 0x0);
    }
    return nullptr;
}

// 0x00729D10. Each matching region contributes the same block measurement
// once per corner. Keep both the repeated call and the fresh signed corner bound.
unsigned NFS_THISCALL VisibleSectionDirectory::MeasureRegionBlocks(VisibleSectionDirectory* self, int number) {
    unsigned total = 0;
    void* const head = static_cast<unsigned char*>(static_cast<void*>(self)) + 0x10;
    void* node = At<void*>(self, 0x10);
    while (node != head) {
        const int count = At<short>(node, 0x10);
        for (int index = 0; index < count; ++index) {
            if (At<short>(node, 0x12 + static_cast<unsigned>(index) * 2) !=
                number) {
                continue;
            }
            void* const record = At<void*>(node, 0x8);
            int corner = 0;
            while (corner < At<signed char>(record, 0xa)) {
                total += hash::Crc32::Calculate(&At<unsigned char>(record, 0x24),
                                      At<signed char>(record, 0xa) * 8,
                                      0xffffffffu);
                ++corner;
            }
            break;
        }
        node = At<void*>(node, 0x0);
    }
    return total;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00729850, nfs::world::VisibleSectionRegion::AddWord);
NFS_DIAGNOSTIC_CODE(0x00729850, nfs::world::VisibleSectionRegion::AddWord);
NFS_BIND_CODE(0x00729ce0, nfs::world::VisibleSectionDirectory::FindRegionByKey);
NFS_DIAGNOSTIC_CODE(0x00729ce0, nfs::world::VisibleSectionDirectory::FindRegionByKey);
NFS_BIND_CODE(0x00729d10, nfs::world::VisibleSectionDirectory::MeasureRegionBlocks);
NFS_DIAGNOSTIC_CODE(0x00729d10, nfs::world::VisibleSectionDirectory::MeasureRegionBlocks);
