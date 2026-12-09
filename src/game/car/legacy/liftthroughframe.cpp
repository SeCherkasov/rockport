#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

// LiftThroughFrame, zPhysicsBehaviors.obj.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x005CAEA0, cdecl, three stack arguments, bare `ret`, and it reads no
// register it has not written. The first argument is a four-float rotation,
// the second the vector it writes and the third the vector it reads.
using RotateFn = void(const float* rotation, float* destination,
                      const float* source);
constexpr unsigned kRotate = 0x005CAEA0u;

}  // namespace

// 0x0069AA40, 96 bytes, thiscall, two stack arguments, `ret 0x8`;
// vtable_008AC448[105].
//
// The inverse of the body above, and the original writes it out rather than
// calling it: the origin comes off first when the flag says so, and the
// rotation that is then applied is the conjugate -- the first three floats
// negated and the fourth left alone. The conjugate lives in four words of the
// original's own frame (`sub esp,0x10`, then three `fstp` and one `mov`), so
// it is four floats here and not three: the fourth word is [frame+0xc] moved
// as a word, never through the coprocessor.
void NFS_THISCALL LiftThroughFrame_69aa40(void* self, float* point,
                                          bool with_origin) {
    const float* const frame =
        static_cast<const float*>(At<void*>(At<void*>(self, 0x18), 0x00));

    if (with_origin) {
        point[0] -= frame[4];
        point[1] -= frame[5];
        point[2] -= frame[6];
    }

    float conjugate[4];
    conjugate[0] = -frame[0];
    conjugate[1] = -frame[1];
    conjugate[2] = -frame[2];
    // The fourth word is moved as a word by the original (`mov edx,[eax+0xc]`)
    // and never goes through the coprocessor, so a signalling NaN in it stays
    // signalling. Assigning it as a float would quiet it.
    ::nfs::StoreWord(conjugate, 0xc,
                     *reinterpret_cast<const unsigned*>(frame + 3));

    CodeAt<RotateFn>(kRotate)(conjugate, point, point);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0069aa40, nfs::car::LiftThroughFrame_69aa40);
NFS_DIAGNOSTIC_CODE(0x0069aa40, nfs::car::LiftThroughFrame_69aa40);
