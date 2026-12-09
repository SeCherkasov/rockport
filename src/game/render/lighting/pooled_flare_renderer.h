#if defined(__x86_64__)
#include "game/render/lighting/outer_flare.h"
#else
#pragma once

#include <cstddef>

namespace nfs::render {

struct SceneView;

struct PooledFlareControl {
    unsigned count;
    unsigned gates[3];
};
static_assert(sizeof(PooledFlareControl) == 0x10);
static_assert(offsetof(PooledFlareControl, gates[0]) == 0x4);
static_assert(offsetof(PooledFlareControl, gates[2]) == 0xc);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace detail {
extern PooledFlareControl pooledFlareControl;
}
#endif

class PooledFlareRenderer final {
public:
    static constexpr unsigned SlotCapacity = 50;

    static PooledFlareControl& Control() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return detail::pooledFlareControl;
#else
        return *reinterpret_cast<PooledFlareControl*>(0x00916018u);
#endif
    }

    static void InitializeRecords();
    static void* TakeSlot(unsigned viewMask);
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static char* RecordStorage(unsigned index = 0);
#else
    static char* RecordStorage(unsigned index = 0) {
        return reinterpret_cast<char*>(0x00916a78u + index * 0x30u);
    }
#endif
    static void Render(SceneView& view);
    static void SetViewMask(unsigned index, unsigned mask) {
        ViewMaskAt(index) = mask;
    }

private:
    static unsigned& ViewMaskAt(unsigned index) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        static unsigned masks[SlotCapacity]{};
        static_assert(sizeof(masks) == 0xc8);
        return masks[index];
#else
        // The comparison fixture also exercises the original overflow path.
        return *reinterpret_cast<unsigned*>(0x00915aa8u + index * 4u);
#endif
    }

    struct Record;
    static bool PassesGate(Record& record, unsigned char kind);
    static float ResolveAmount(unsigned char kind);
    static void Draw(SceneView& view, Record& record, float amount);
};

}  // namespace nfs::render

#endif
