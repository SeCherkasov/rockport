#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void NormalisePlanar(float* result, const float* source);
}  // namespace nfs::math



// PublishFacingSegment, zWorld.obj.

// 0x0074A160 -- which of the two stored segments faces the first live node,
// published to the object at +0x68 of the owner's sub-object.
//
// The walk at the head is a circular list: the head cell is [self+0x288]+0x44,
// and a node equal to it means the list is empty. Three guards follow before
// anything is computed -- the node itself, the node less four, and the answer
// of the virtual at slot +0x10 of that element -- and each of them returns
// without touching a thing.
//
// What is compared is a direction and a bearing, both two-dimensional and both
// normalised in place by 0x0045F3C0. The bearing is the pair at +0x50 of
// [self+0x288]+0x40; the direction runs from the element's own point at +0x20
// to the midpoint of the first segment, and the midpoint is rounded on its way
// into the frame -- `fmul ds:0x8933D4; fstp [esp+0x18]` -- before the point is
// subtracted, so the two halves of that expression are not the same width.
//
// The sign of the dot product picks the segment: `test ah,0x41` with `jne`
// past the first arm leaves the fall-through to the strictly positive answer
// alone, so an unordered dot takes the second arm with the negative ones. The
// first arm is the four words at +0x3808, the second the four at +0x3818, and
// both are published as four three-word points -- the pair, raised by the ten
// at 0x009031F0, then the pair at the element's own height. 0x00749FB0 ends
// `ret 0x30`: it takes its owner in ecx and cleans its twelve words itself.

namespace nfs::math {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double Wide(float value) { return value; }

// 0x0045F3C0 -- normalise two words; cdecl, bare `ret`, destination first and
// source second.
using NormaliseTwoFn = void(float* destination, const float* source);

// The virtual at slot +0x10 of the list element; thiscall, bare `ret`, no
// stack arguments. It answers the element the rest of the body reads.
using ElementFn = void* NFS_THISCALL(void* node);

// 0x00749FB0 -- thiscall, `ret 0x30`: the owner in ecx and twelve words on the
// stack, stored at +0x3830 and measured into +0x3870.
using SubmitFn = void NFS_THISCALL(void* owner, float firstX, float firstY,
                                   float firstZ, float secondX, float secondY,
                                   float secondZ, float thirdX, float thirdY,
                                   float thirdZ, float fourthX, float fourthY,
                                   float fourthZ);

}  // namespace

// 0x0074A160, 444 bytes. thiscall, bare `ret`; the object arrives in ecx and
// there are no stack arguments, so nothing is cleaned by either side.
void NFS_THISCALL PublishFacingSegment_74a160(void* self) {
    void* const group = At<void*>(self, 0x288u);
    void* const node = At<void*>(group, 0x44u);
    if (node == static_cast<unsigned char*>(group) + 0x44u) {
        return;
    }
    if (node == nullptr) {
        return;
    }
    void* const cell = static_cast<unsigned char*>(node) - 4u;
    if (cell == nullptr) {
        return;
    }

    void* const* const table = *static_cast<void* const* const*>(cell);
    void* const element =
        reinterpret_cast<ElementFn*>(table[0x10u / 4u])(cell);
    if (element == nullptr) {
        return;
    }

    void* const source = At<void*>(At<void*>(self, 0x288u), 0x40u);
    float bearing[2];
    ::nfs::StoreWord(bearing, 0x0u, At<unsigned>(source, 0x50u));
    bearing[1] = At<float>(source, 0x54u);
    ::nfs::Named<NormaliseTwoFn>(&::nfs::math::NormalisePlanar)(bearing, bearing);

    const float anchorX = At<float>(element, 0x20u);
    const float anchorY = At<float>(element, 0x24u);
    const float anchorZ = At<float>(element, 0x28u);

    // The two halves of the midpoint are stored as floats before the anchor is
    // taken off them: `fstp [esp+0x18]` and `fstp [esp+0x1C]` at 0x0074A202
    // and 0x0074A20C round, and the subtraction that follows reads the rounded
    // words back.
    volatile float middleXSlot = static_cast<float>(
        (Wide(At<float>(self, 0x3808u)) + At<float>(self, 0x3810u)) *
        Constant(NFS_AT(sharedGeneralHalf)));
    const float middleX = middleXSlot;
    volatile float middleYSlot = static_cast<float>(
        (Wide(At<float>(self, 0x3814u)) + At<float>(self, 0x380cu)) *
        Constant(NFS_AT(sharedGeneralHalf)));
    const float middleY = middleYSlot;

    float direction[2];
    direction[0] = static_cast<float>(Wide(middleX) - anchorX);
    direction[1] = static_cast<float>(Wide(middleY) - anchorY);
    ::nfs::Named<NormaliseTwoFn>(&::nfs::math::NormalisePlanar)(direction, direction);

    const long double facing = Wide(bearing[1]) * direction[1] +
                               Wide(direction[0]) * bearing[0];

    void* const sink = At<void*>(At<void*>(self, 0x288u), 0x68u);
    if (sink == nullptr) {
        return;
    }

    // The raised height is rounded the same way: `fstp [esp+0x10]` parks it
    // and the four pushes read the word back.
    volatile float raisedSlot =
        static_cast<float>(Wide(Constant(NFS_AT(data_009031F0))) + anchorZ);
    const float raised = raisedSlot;

    const unsigned first = facing > Constant(NFS_AT(sharedFloatZero)) ? 0x3808u : 0x3818u;
    const float leftX = At<float>(self, first);
    const float leftY = At<float>(self, first + 4u);
    const float rightX = At<float>(self, first + 8u);
    const float rightY = At<float>(self, first + 12u);

    ::nfs::CodeAt<SubmitFn>(0x00749fb0u)(sink, leftX, leftY, raised, rightX,
                                         rightY, raised, leftX, leftY, anchorZ,
                                         rightX, rightY, anchorZ);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0074a160, nfs::math::PublishFacingSegment_74a160);
NFS_DIAGNOSTIC_CODE(0x0074a160, nfs::math::PublishFacingSegment_74a160);
