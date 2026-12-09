#if defined(__x86_64__)
#include "game/audio/vehicle/hybrid_motor_controller.h"
namespace nfs::audio {
void HybridMotorController::FeedSamples() { FeedHybridSoundSamples(*this); }
}
#else
#include "game/math/sampling/average.h"
// 0x004B4CA0 -- feed one sample into the ring at self+0x84 and let it redraw.
//
// Two differences are computed first and both are kept on the object: the one
// at +0xAC is how far the counter at [self+0x18]+0x64 has moved since last
// time, and the one at +0xB0 is the gap between the two cells at +0x118 and
// +0x11C of [self+0x28]. The previous value of +0xAC is kept at +0xBC and the
// counter itself at +0xB4, so the next call has something to subtract from.
//
// Which of the two goes into the ring, and by which of the ring's two entry
// points, is what the rest of the body decides:
//
//   * a set flag at [[self+0x18]+0x5C]+0xB4 takes the gap, pushed as one
//     sample;
//   * otherwise the mode at [self+0x30]+0x84 decides, when it is not zero:
//     mode 1 fills the ring with the counter difference, anything else fills
//     it with the gap;
//   * with the mode at zero the kind at [self+0x2C]+0x38 decides. Kind 0
//     pushes the counter difference; kind 5 fills with the gap; a 2 in the
//     word at +0x3C fills with the magnitude of the counter difference; kinds
//     2 and 3 push the magnitude of the gap; anything left pushes the gap.
//
// The original re-reads the kind after its first test of it, which is why the
// zero case cannot be folded into the chain below it: it is answered before
// the second read.
//
// There is no `ret` here. The body ends on `jmp DWORD PTR [edx+0x4]` through
// the ring's own table with the ring in ecx, so whatever that answers is what
// the caller gets.

#include "core/field.h"
#include "core/original.h"
#include "game/audio/vehicle/hybrid_motor_controller.h"




namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The ring's own table, entered at slot one with the ring in ecx.
using RedrawFn = int NFS_THISCALL(void*);

int Redraw(void* ring) {
    void** const table = *reinterpret_cast<void***>(ring);
    return reinterpret_cast<RedrawFn*>(table[1])(ring);
}

}  // namespace

int HybridMotorController::FeedSamples() {
    void* const self = this;
    ::nfs::StoreWord(self, 0xbcu, this->counterDeltaBits);

    // Both differences are stored with `fstp` and read back out of the object
    // afterwards, so both are narrowed here before anything else sees them.
    void* const source = base.car;
    volatile float movedSlot =
        static_cast<float>(static_cast<long double>(At<float>(source, 0x64)) -
                           this->lastCounter);
    const float moved = movedSlot;
    ::nfs::StoreWord(self, 0xacu, moved);

    void* const pair = this->engine;
    volatile float gapSlot =
        static_cast<float>(static_cast<long double>(At<float>(pair, 0x118)) -
                           At<float>(pair, 0x11c));
    const float gap = gapSlot;
    ::nfs::StoreWord(self, 0xb0u, gap);

    ::nfs::StoreWord(self, 0xb4u, At<unsigned>(source, 0x64));

    auto* const ring = &samples;

    if (At<unsigned char>(At<void*>(source, 0x5c), 0xb4) != 0u) {
        ring->Record(__builtin_bit_cast(unsigned, gap));
        return Redraw(ring);
    }

    const int mode = At<int>(this->mode, 0x84);
    if (mode != 0) {
        ring->Flush(__builtin_bit_cast(unsigned, mode == 1 ? moved : gap));
        return Redraw(ring);
    }

    void* const shape = this->shape;
    if (At<int>(shape, 0x38) == 0) {
        ring->Record(__builtin_bit_cast(unsigned, moved));
        return Redraw(ring);
    }

    const int kind = At<int>(shape, 0x38);
    if (kind == 5) {
        ring->Flush(__builtin_bit_cast(unsigned, gap));
        return Redraw(ring);
    }
    if (At<int>(shape, 0x3c) == 2) {
        ring->Flush(__builtin_bit_cast(unsigned, __builtin_fabsf(moved)));
        return Redraw(ring);
    }
    if (kind == 2 || kind == 3) {
        ring->Record(__builtin_bit_cast(unsigned, __builtin_fabsf(gap)));
        return Redraw(ring);
    }
    ring->Record(__builtin_bit_cast(unsigned, gap));
    return Redraw(ring);
}

}  // namespace nfs::audio


#endif
