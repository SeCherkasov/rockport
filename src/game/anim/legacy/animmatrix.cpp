#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::render {
void* NFS_STDCALL MatrixMultiply_7e7d5e(void* out, const void* first, const void* second);
}  // namespace nfs::render
namespace nfs::sweep39 {
}  // namespace nfs::sweep39



// Invert, Multiply, MultiplyLeft, MultiplyRight and others, zEAXSound.obj.

namespace nfs::audio {
namespace {
// 0x007E7D5E is the thunk `jmp [0x008904B0]`, D3DXMatrixMultiply
// (d3dx9_26.dll): stdcall, out, first, second; answers out.
using MultiplyFn_4a05a0 = void* NFS_STDCALL(void* out, const void* first,
                                            const void* second);

}  // namespace

// 0x004A05A0, 21 bytes. D3DXMatrixMultiply through its thunk 0x007E7D5E
// with the last two words swapped: pushes are the second, third and first
// words (0x004A05AC..0x004A05AE). Cdecl, `ret`; eax is the callee's.
void* MultiplySwapped_4a05a0(void* out, const void* second,
                             const void* first) {
    return ::nfs::Named<MultiplyFn_4a05a0>(&::nfs::render::MatrixMultiply_7e7d5e)(out, first, second);
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {using MatrixFn_4a28c0 = void(const void* first, const void* second,
                             void* out);

}  // namespace

// 0x004A28C0, 22 bytes. Multiplies this 4x4 matrix by the first word into
// the second (0x00494380, cdecl: this, first, second). Thiscall, two
// stack words, `ret 0x8`.
void NFS_THISCALL Multiply_4a28c0(void* self, const void* other, void* out) {
    ::nfs::CodeAt<MatrixFn_4a28c0>(0x00494380u)(self, other, out);
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {// 0x00494380, MultiplyMatrix4: cdecl (a, b, out), sixteen floats each.
using MultiplyFn = void(const void* a, const void* b, void* out);

}  // namespace

// 0x004A28E0, 50 bytes. this = this * argument: the product (0x00494380,
// a = this, b = argument) goes into an aligned local of sixteen words and
// is copied over this by `rep movsd`. thiscall, `ret 0x4`.
void NFS_THISCALL MultiplyRight_4a28e0(void* self, const void* other) {
    alignas(16) unsigned product[16];
    ::nfs::CodeAt<MultiplyFn>(0x00494380u)(self, other, product);
    ::nfs::CopyWords(self, product, 16u);
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004A2940, 48 bytes. Invert this in place: copy the sixteen words to an
// aligned local (`rep movsd`) and invert that into this (0x00493B00,
// cdecl: matrix, result; its float answer is dropped). thiscall, bare
// `ret`.
using Invert4a2940Fn = long double(const void* matrix, void* result);

void NFS_THISCALL Invert_4a2940(void* self) {
    alignas(16) unsigned copy[16];
    ::nfs::CopyWords(copy, self, 16u);
    static_cast<void>(::nfs::CodeAt<Invert4a2940Fn>(0x00493b00u)(copy, self));
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004A2BE0, 72 bytes. Post-multiply by a matrix: the argument's 16
// words are copied into an aligned local (`rep movs` at 0x004A2C01),
// MultiplyMatrix4 (0x00494380, cdecl a, b, out) forms self * copy, and
// the product is copied back over self. No referrer reads the answer.
// thiscall, `ret 0x4`.
using Multiply4a2be0Fn = void(const float* a, const float* b, float* out);

// 0x004A2B40, 71 bytes. Post-multiply by a rigid transform built from a
// rotation and a translation (0x00492790, thiscall, `ret 0x8`, into an
// aligned local): self * transform through MultiplyMatrix4 (0x00494380,
// cdecl a, b, out), and the product copied back over self. thiscall,
// `ret 0x8`.
using Compose4a2b40Fn = void NFS_THISCALL(float* result, const void* first,
                                          const void* second);

void NFS_THISCALL PostCompose_4a2b40(float* self, const void* first,
                                     const void* second) {
    alignas(16) float transform[16];
    alignas(16) float product[16];
    ::nfs::CodeAt<Compose4a2b40Fn>(0x00492790u)(transform, first, second);
    ::nfs::CodeAt<Multiply4a2be0Fn>(0x00494380u)(self, transform, product);
    ::nfs::CopyWords(self, product, 16u);
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004A2B90, 71 bytes. As 0x004A2B40 with the transform built by
// 0x00492800 (thiscall, `ret 0x8`) instead. thiscall, `ret 0x8`.
void NFS_THISCALL PostBuild_4a2b90(float* self, const void* first,
                                   const void* second) {
    alignas(16) float transform[16];
    alignas(16) float product[16];
    ::nfs::CodeAt<Compose4a2b40Fn>(0x00492800u)(transform, first, second);
    ::nfs::CodeAt<Multiply4a2be0Fn>(0x00494380u)(self, transform, product);
    ::nfs::CopyWords(self, product, 16u);
}

}  // namespace nfs::audio

namespace nfs::audio {
void NFS_THISCALL PostMultiply_4a2be0(float* self, const float* matrix) {
    alignas(16) float copy[16];
    alignas(16) float product[16];
    ::nfs::CopyWords(copy, matrix, 16u);
    ::nfs::CodeAt<Multiply4a2be0Fn>(0x00494380u)(self, copy, product);
    ::nfs::CopyWords(self, product, 16u);
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004A2C90, 50 bytes. this = argument * this, as 0x004A28E0 with the
// factors swapped. thiscall, `ret 0x4`.
void NFS_THISCALL MultiplyLeft_4a2c90(void* self, const void* other) {
    alignas(16) unsigned product[16];
    ::nfs::CodeAt<MultiplyFn>(0x00494380u)(other, self, product);
    ::nfs::CopyWords(self, product, 16u);
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00494380: 4x4 product, cdecl (left, right, out).
using Multiply4a84b0Fn = void(const float* left, const float* right,
                              float* out);

// 0x004A84B0, 58 bytes. Multiplies the matrix of slot `index` (0x70 bytes
// apiece from +0x40) by `right` into a 16-aligned local of 64 bytes and
// copies the product back over the slot, sixteen words. Thiscall, `ret 0x8`.
void NFS_THISCALL Transform_4a84b0(void* self, int index, const float* right) {
    alignas(16) float product[16];
    static_assert(sizeof(product) == 0x40, "0x00494380 writes 16 floats");
    float* const slot = &At<float>(self, index * 0x70 + 0x40);
    ::nfs::CodeAt<Multiply4a84b0Fn>(0x00494380u)(slot, right, product);
    ::nfs::CopyWords(slot, product, 16);
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004A9450, 71 bytes. As 0x004A2B40, but pre-multiplies: transform *
// self (the pushes at 0x004A9475..0x004A947B put the local first).
// thiscall, `ret 0x8`.
void NFS_THISCALL PreCompose_4a9450(float* self, const void* first,
                                    const void* second) {
    alignas(16) float transform[16];
    alignas(16) float product[16];
    ::nfs::CodeAt<Compose4a2b40Fn>(0x00492790u)(transform, first, second);
    ::nfs::CodeAt<Multiply4a2be0Fn>(0x00494380u)(transform, self, product);
    ::nfs::CopyWords(self, product, 16u);
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004A94A0, 72 bytes. As 0x004A2BE0, but pre-multiplies: copy * self
// (the pushes at 0x004A94B8..0x004A94C9 put the copy first). thiscall,
// `ret 0x4`.
void NFS_THISCALL PreMultiply_4a94a0(float* self, const float* matrix) {
    alignas(16) float copy[16];
    alignas(16) float product[16];
    ::nfs::CopyWords(copy, matrix, 16u);
    ::nfs::CodeAt<Multiply4a2be0Fn>(0x00494380u)(copy, self, product);
    ::nfs::CopyWords(self, product, 16u);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004a05a0, nfs::audio::MultiplySwapped_4a05a0);
NFS_DIAGNOSTIC_CODE(0x004a05a0, nfs::audio::MultiplySwapped_4a05a0);
NFS_BIND_CODE(0x004a28c0, nfs::audio::Multiply_4a28c0);
NFS_DIAGNOSTIC_CODE(0x004a28c0, nfs::audio::Multiply_4a28c0);
NFS_BIND_CODE(0x004a28e0, nfs::audio::MultiplyRight_4a28e0);
NFS_DIAGNOSTIC_CODE(0x004a28e0, nfs::audio::MultiplyRight_4a28e0);
NFS_BIND_CODE(0x004a2940, nfs::audio::Invert_4a2940);
NFS_DIAGNOSTIC_CODE(0x004a2940, nfs::audio::Invert_4a2940);
NFS_BIND_CODE(0x004a2b40, nfs::audio::PostCompose_4a2b40);
NFS_DIAGNOSTIC_CODE(0x004a2b40, nfs::audio::PostCompose_4a2b40);
NFS_BIND_CODE(0x004a2b90, nfs::audio::PostBuild_4a2b90);
NFS_DIAGNOSTIC_CODE(0x004a2b90, nfs::audio::PostBuild_4a2b90);
NFS_BIND_CODE(0x004a2be0, nfs::audio::PostMultiply_4a2be0);
NFS_DIAGNOSTIC_CODE(0x004a2be0, nfs::audio::PostMultiply_4a2be0);
NFS_BIND_CODE(0x004a2c90, nfs::audio::MultiplyLeft_4a2c90);
NFS_DIAGNOSTIC_CODE(0x004a2c90, nfs::audio::MultiplyLeft_4a2c90);
NFS_BIND_CODE(0x004a84b0, nfs::audio::Transform_4a84b0);
NFS_DIAGNOSTIC_CODE(0x004a84b0, nfs::audio::Transform_4a84b0);
NFS_BIND_CODE(0x004a9450, nfs::audio::PreCompose_4a9450);
NFS_DIAGNOSTIC_CODE(0x004a9450, nfs::audio::PreCompose_4a9450);
NFS_BIND_CODE(0x004a94a0, nfs::audio::PreMultiply_4a94a0);
NFS_DIAGNOSTIC_CODE(0x004a94a0, nfs::audio::PreMultiply_4a94a0);
