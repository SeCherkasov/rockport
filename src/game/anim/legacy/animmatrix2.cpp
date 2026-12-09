#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
float* QuaternionToMatrix3(const float* quaternion, float* result);
void MultiplyMatrix4(const float* a, const float* b, float* out);
}  // namespace nfs::math



// PostRotate, PostTransform, PreRotate, PreTransform, zEAXSound.obj.

namespace nfs::audio {
namespace {// MultiplyMatrix4 (0x00494380, cdecl a, b, out).
using MultiplyFn = void(const float* a, const float* b, float* out);

}  // namespace

// 0x004A2A30, 79 bytes. Post-multiplies the 4x4 matrix by a rotation: the
// axis-angle rotation (AxisAngleToAffine 0x00494210, thiscall, `ret 0x10`)
// is built in a 16-aligned local, self * rotation (MultiplyMatrix4) lands
// in a second one and is copied back, sixteen words. Thiscall, `ret 0x10`.
// The four floats are carried through as words: passing them as `float`
// makes GCC reload each through the FPU, which is not the same word for a
// signalling NaN.
using Rotate4a2a30AffineFn = void NFS_THISCALL(void* result, unsigned angle,
                                               unsigned lead, unsigned across,
                                               unsigned through);

void NFS_THISCALL PostRotate_4a2a30(float* self, unsigned angle,
                                    unsigned lead, unsigned across,
                                    unsigned through) {
    alignas(16) float rotation[16];
    alignas(16) float product[16];
    ::nfs::CodeAt<Rotate4a2a30AffineFn>(0x00494210u)(rotation, angle, lead,
                                                     across, through);
    ::nfs::Named<MultiplyFn>(&::nfs::math::MultiplyMatrix4)(self, rotation, product);
    ::nfs::CopyWords(self, product, 16u);
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004A2C30, 89 bytes. Post-multiplies the 4x4 matrix by a rigid
// transform: the quaternion becomes a rotation (QuaternionToMatrix3
// 0x00492AB0, cdecl quaternion, out), which with the translation makes the
// transform (0x00492790, thiscall, `ret 0x8`); self * transform is written
// over the rotation and copied back, sixteen words. Thiscall, `ret 0x8`.
using Transform4a2c30QuatFn = float*(const float* quaternion, float* result);
using Transform4a2c30ComposeFn = void NFS_THISCALL(float* result,
                                                   const float* rotation,
                                                   const float* translation);

void NFS_THISCALL PostTransform_4a2c30(float* self, const float* quaternion,
                                       const float* translation) {
    alignas(16) float rotation[16];
    alignas(16) float transform[16];
    ::nfs::Named<Transform4a2c30QuatFn>(&::nfs::math::QuaternionToMatrix3)(quaternion, rotation);
    ::nfs::CodeAt<Transform4a2c30ComposeFn>(0x00492790u)(transform, rotation,
                                                         translation);
    ::nfs::Named<MultiplyFn>(&::nfs::math::MultiplyMatrix4)(self, transform, rotation);
    ::nfs::CopyWords(self, rotation, 16u);
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004A9340, 79 bytes. As 0x004A2A30, but pre-multiplies: rotation * self.
// Thiscall, `ret 0x10`.
void NFS_THISCALL PreRotate_4a9340(float* self, unsigned angle,
                                   unsigned lead, unsigned across,
                                   unsigned through) {
    alignas(16) float rotation[16];
    alignas(16) float product[16];
    ::nfs::CodeAt<Rotate4a2a30AffineFn>(0x00494210u)(rotation, angle, lead,
                                                     across, through);
    ::nfs::Named<MultiplyFn>(&::nfs::math::MultiplyMatrix4)(rotation, self, product);
    ::nfs::CopyWords(self, product, 16u);
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004A94F0, 89 bytes. As 0x004A2C30, but pre-multiplies: transform *
// self. Thiscall, `ret 0x8`.
void NFS_THISCALL PreTransform_4a94f0(float* self, const float* quaternion,
                                      const float* translation) {
    alignas(16) float rotation[16];
    alignas(16) float transform[16];
    ::nfs::Named<Transform4a2c30QuatFn>(&::nfs::math::QuaternionToMatrix3)(quaternion, rotation);
    ::nfs::CodeAt<Transform4a2c30ComposeFn>(0x00492790u)(transform, rotation,
                                                         translation);
    ::nfs::Named<MultiplyFn>(&::nfs::math::MultiplyMatrix4)(transform, self, rotation);
    ::nfs::CopyWords(self, rotation, 16u);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004a2a30, nfs::audio::PostRotate_4a2a30);
NFS_DIAGNOSTIC_CODE(0x004a2a30, nfs::audio::PostRotate_4a2a30);
NFS_BIND_CODE(0x004a2c30, nfs::audio::PostTransform_4a2c30);
NFS_DIAGNOSTIC_CODE(0x004a2c30, nfs::audio::PostTransform_4a2c30);
NFS_BIND_CODE(0x004a9340, nfs::audio::PreRotate_4a9340);
NFS_DIAGNOSTIC_CODE(0x004a9340, nfs::audio::PreRotate_4a9340);
NFS_BIND_CODE(0x004a94f0, nfs::audio::PreTransform_4a94f0);
NFS_DIAGNOSTIC_CODE(0x004a94f0, nfs::audio::PreTransform_4a94f0);
