#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void SineAndCosineFromWord(void* sine, void* cosine, unsigned short turn);
}  // namespace nfs::math



// SphericalToCartesian, zEcstasy.obj.

namespace nfs::render {
namespace {
// 0x0045DC10. The sine and the cosine of an angle given as a whole turn cut
// into 65536.
using SineCosineFn = void(void*, void*, unsigned short);

}  // namespace

// 0x004FC320. Turns a heading, a pitch and a length into a vector. Both
// angles arrive in degrees and are turned into the word the sine table wants
// the way the original does it -- truncate the product with 65536 to an
// integer first, divide by 360 second.
//
// The original hands the second sine back into the stack slot of its own
// second argument; the slot is dead by then and a local says the same thing.
void SphericalToCartesian(float* result, float heading, float pitch, float length) {
    float heading_sine = 0.0f;
    float heading_cosine = 0.0f;
    ::nfs::Named<SineCosineFn>(&::nfs::math::SineAndCosineFromWord)(
        &heading_sine, &heading_cosine,
        static_cast<unsigned short>(static_cast<int>(heading * 65536.0f) / 360));

    float pitch_sine = 0.0f;
    float pitch_cosine = 0.0f;
    ::nfs::Named<SineCosineFn>(&::nfs::math::SineAndCosineFromWord)(
        &pitch_sine, &pitch_cosine,
        static_cast<unsigned short>(static_cast<int>(pitch * 65536.0f) / 360));

    result[0] = pitch_sine * heading_cosine * length;
    result[1] = pitch_sine * heading_sine * length;
    result[2] = pitch_cosine * length;
}

}  // namespace nfs::render

NFS_BIND_CODE(0x004fc320, nfs::render::SphericalToCartesian);
NFS_DIAGNOSTIC_CODE(0x004fc320, nfs::render::SphericalToCartesian);
