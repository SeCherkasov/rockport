#include "game/world/collision/wcollisionpack.h"

#include "core/hook.h"

namespace nfs::world {
namespace {

using Word = unsigned __attribute__((may_alias));
using Half = unsigned short __attribute__((may_alias));

volatile Word& WordAt(unsigned address) {
    return *reinterpret_cast<volatile Word*>(address);
}
volatile Half& HalfAt(unsigned address) {
    return *reinterpret_cast<volatile Half*>(address);
}
volatile unsigned char& ByteAt(unsigned address) {
    return *reinterpret_cast<volatile unsigned char*>(address);
}

}  // namespace

struct WCollisionPack::InstanceFlags {
    const unsigned owner;

    static unsigned SampleMask(unsigned instance) {
        return HalfAt(instance + 0x18u) != 0 ? 0xc0u : 0u;
    }

    static void PublishInstance(unsigned instance, unsigned shape,
                                unsigned mask) {
        if (shape != 0 && HalfAt(shape) == 0) {
            // Native still performs this WORD RMW when the held mask is zero.
            HalfAt(instance + 0x12u) |= static_cast<unsigned short>(mask);
        }
    }

    static void PublishFaces(unsigned instance, unsigned shape, unsigned mask) {
        if (mask == 0 || shape == 0) return;
        const unsigned faceOffset = HalfAt(shape + 2u);
        unsigned cursor = shape + faceOffset + 0x10u + 0xdu;
        if (HalfAt(shape + 4u) == 0) return;
        int index = 0;
        for (;;) {
            ByteAt(cursor) |= static_cast<unsigned char>(mask);
            // A face write may overlap the instance's shape or its count.
            // Keep the cursor held, but reload both bound operands afterward.
            const unsigned reachedShape = WordAt(instance + 0x1cu);
            const int count = HalfAt(reachedShape + 4u);
            cursor += 0x20u;
            ++index;
            if (index >= count) break;
        }
    }

    void PublishAll() const {
        unsigned instance = WordAt(owner + 8u);
        unsigned index = 0;
        while (instance != 0) {
            if (index >= WordAt(owner + 4u)) return;
            const unsigned mask = SampleMask(instance);
            const unsigned shape = WordAt(instance + 0x1cu);
            PublishInstance(instance, shape, mask);
            PublishFaces(instance, shape, mask);
            // Native uses the full counter for the bound, but only its low
            // halfword for the record displacement after a fresh base load.
            const unsigned first = WordAt(owner + 8u);
            ++index;
            instance = first + (static_cast<unsigned short>(index) << 6);
        }
    }
};

__attribute__((noipa, force_align_arg_pointer)) void NFS_STDCALL
WCollisionPack::FlagInstanceSurfaces(void* pack) {
    // 76C6A1 holds original S+4 once. Incoming ECX is never consumed.
    if (pack == nullptr) return;
    InstanceFlags{reinterpret_cast<unsigned>(pack)}.PublishAll();
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0076c6a0, nfs::world::WCollisionPack::FlagInstanceSurfaces);
NFS_DIAGNOSTIC_CODE(0x0076c6a0, nfs::world::WCollisionPack::FlagInstanceSurfaces);
