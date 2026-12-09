#include "core/hook.h"
#include "core/original.h"

// One point of a physics behaviour, pulled out of the record it belongs to and
// then displaced by however much the object the behaviour hangs off says.
// Five copies, one per behaviour class, and each is slot 7 of its own vtable.
//
// Two offsets tell them apart and nothing else does. The first is where the
// array of record pointers begins; the second is where the object that
// supplies the displacement is kept. Both are members of the behaviour, both
// are read straight off `this`, and both are in the disassembly as immediates
// -- there is no third thing that varies, which is what makes one body enough
// for the five.
//
// The point itself sits at +0x4C of the record. It is read whole before the
// displacement is even asked for, and that order is kept here: the original
// loads all three words into registers in the first dozen instructions,
// before the test that decides whether there is a displacement at all.
//
// The two virtual calls are the whole of the arithmetic. Slot 0x68 on the
// behaviour takes the same index and answers with a scalar; slot 0xA0 on the
// other object takes nothing and answers with a pointer to three floats. The
// result is the point plus the scalar times those three.

namespace nfs::car {
namespace {

// Slot 0x68 of the behaviour's own vtable: the index in, a scalar out.
using ScaleFn = float NFS_THISCALL(void*, unsigned);

// Slot 0xA0 of the other object's vtable: no arguments, and the answer is a
// pointer to three floats rather than the floats themselves.
using DirectionFn = const float* NFS_THISCALL(void*);

// The point inside one record.
constexpr unsigned kPointInRecord = 0x4cu;

template <class T>
T Field(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

void* const* VtableOf(void* object) {
    return *reinterpret_cast<void* const* const*>(object);
}

}  // namespace

template <unsigned Records, unsigned Other>
float* NFS_THISCALL AnchorPoint(void* self, float* result, unsigned index) {
    const float* const point = reinterpret_cast<const float*>(
        Field<unsigned char*>(self, Records + index * 4u) + kPointInRecord);
    const float x = point[0];
    const float y = point[1];
    const float z = point[2];

    void* const other = Field<void*>(self, Other);
    if (other == nullptr) {
        result[0] = x;
        result[1] = y;
        result[2] = z;
        return result;
    }

    const float scale =
        reinterpret_cast<ScaleFn*>(VtableOf(self)[0x68 / 4])(self, index);
    const float* const direction =
        reinterpret_cast<DirectionFn*>(VtableOf(other)[0xa0 / 4])(other);

    // All three of the direction's words are read before the first of the
    // answer's is written, which is what the original does and what makes a
    // result that overlaps the direction come out the same either way.
    const float nx = x + scale * direction[0];
    const float ny = y + scale * direction[1];
    const float nz = z + scale * direction[2];
    result[0] = nx;
    result[1] = ny;
    result[2] = nz;
    return result;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0068e740, nfs::car::AnchorPoint<0x168u, 0xa0u>);
NFS_DIAGNOSTIC_CODE(0x0068e740, nfs::car::AnchorPoint<0x168u, 0xa0u>);
NFS_BIND_CODE(0x0068fad0, nfs::car::AnchorPoint<0xb0u, 0x98u>);
NFS_DIAGNOSTIC_CODE(0x0068fad0, nfs::car::AnchorPoint<0xb0u, 0x98u>);
NFS_BIND_CODE(0x00690230, nfs::car::AnchorPoint<0xe0u, 0xa0u>);
NFS_DIAGNOSTIC_CODE(0x00690230, nfs::car::AnchorPoint<0xe0u, 0xa0u>);
NFS_BIND_CODE(0x00690a70, nfs::car::AnchorPoint<0xa8u, 0x88u>);
NFS_DIAGNOSTIC_CODE(0x00690a70, nfs::car::AnchorPoint<0xa8u, 0x88u>);
NFS_BIND_CODE(0x00691550, nfs::car::AnchorPoint<0x134u, 0x8cu>);
NFS_DIAGNOSTIC_CODE(0x00691550, nfs::car::AnchorPoint<0x134u, 0x8cu>);
