#include "game/render/scene/projection_scale.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/render/geometry/quad_buffers.h"
#include "game/render/scene/frame_matrices.h"
#include "platform/render.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/pools/objpool.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void* NFS_THISCALL UnpackShortRowsToMatrix(const void* self, void* result);
}  // namespace nfs::math
namespace nfs::render {
}  // namespace nfs::render
namespace nfs::sweep12 {
unsigned ValidateAndDispatch_c6cc0(unsigned key, unsigned flags);
}  // namespace nfs::sweep12

namespace nfs::render {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// The x87 keeps everything at stack width until a store rounds it; long double
// is the only C++ type that says so on this target.
inline long double Wide(float value) { return value; }

// kVec4Transform ---

// 0x0045DBF0 and 0x0045DB30: cosine and sine of the low half of a word, both
// answering wide. The rotations below store each at once, so the width goes
// no further than the float cell it lands in.
using CosineFn = long double(int);
using SineFn = long double(int);

constexpr unsigned kCosine = 0x0045dbf0u;
constexpr unsigned kSine = 0x0045db30u;

// 0x006BEEB0: thiscall, the destination on the stack, `ret 4`.
using UnpackRowsFn = void* NFS_THISCALL(const void* self, void* result);

// 0x006C8000 and 0x006C6CC0: cdecl, two words each; ours as
// PublishFrameMatrices_6c8000 and ValidateAndDispatch_c6cc0.
using ValidateFn = unsigned(unsigned key, unsigned flags);
// 0x006C0F80: thiscall over one pointer, `ret 4`.
using SubmitFn = void NFS_THISCALL(void* self, void* item);

// IDirect3DDevice9 at 0x00982BDC: SetTexture(stage, texture) at +0x104 and
// CreateQuery(type, query) at +0x1D8. IDirect3DVertexBuffer9::Lock(offset,
// size, data, flags) at +0x2C. COM, the object first on the stack.

}  // namespace

// 0x006BE9F0. The distance at which half the screen width subtends half the
// packed angle: the word is halved, its sine goes out through a float slot
// and is divided by the cosine at full width. A zero ratio answers the
// constant 10.0 instead. The comparison is mask 0x44 with `jnp`, so only
// "equal" takes the constant and an unordered ratio goes on to the division,
// which is what `==` says. The answer is left on the x87 stack at full width.
long double HalfWidthOverTangent_6be9f0(unsigned angle) {
    return HalfWidthOverTangent(angle, NFS_OBJ(bss_00982BE4));
}

// 0x006BEF90. The rows unpacked into the destination, then the translation
// row from +0x20..+0x28 and a one in the corner. The first word goes across
// as a word and the other two through the x87, which is how the original
// copies them; both loads stand above the first store.
void NFS_THISCALL UnpackRowsWithTranslation_6bef90(const void* self,
                                               void* result) {
    ::nfs::Named<UnpackRowsFn>(&::nfs::math::UnpackShortRowsToMatrix)(self, result);
    const float y = At<float>(self, 0x24);
    const float z = At<float>(self, 0x28);
    At<unsigned>(result, 0x30) = At<unsigned>(self, 0x20);
    At<float>(result, 0x34) = y;
    At<unsigned>(result, 0x3c) = 0x3f800000u;
    At<float>(result, 0x38) = z;
}

// 0x006C1120. Sets the object's first byte, passes the third argument and
// +0x04 of the first to 0x006C8000, the second argument with zero to
// 0x006C6CC0, and then hands the fourth to the queue at 0x0093CAF4 by
// address. The original reuses the first argument's own stack slot for that
// word; a local does the same job here. The answer is always true.
bool NFS_THISCALL MarkAndSubmit_6c1120(void* self, void* first,
                                       unsigned second, void* third,
                                       void* fourth) {
    At<unsigned char>(self, 0x00) = 1u;
    FrameMatrices::Publish(third,
                                                 At<int>(first, 0x04));
    ::nfs::Named<ValidateFn>(&::nfs::sweep12::ValidateAndDispatch_c6cc0)(second, 0u);
    void* slot = fourth;
    ::nfs::CodeAt<SubmitFn>(0x006c0f80u)(
        ::nfs::Opaque(&QuadBuffers::Global()), &slot);
    return true;
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006be9f0, nfs::render::HalfWidthOverTangent_6be9f0);
NFS_DIAGNOSTIC_CODE(0x006be9f0, nfs::render::HalfWidthOverTangent_6be9f0);
NFS_BIND_CODE(0x006bef90, nfs::render::UnpackRowsWithTranslation_6bef90);
NFS_DIAGNOSTIC_CODE(0x006bef90, nfs::render::UnpackRowsWithTranslation_6bef90);
NFS_BIND_CODE(0x006c1120, nfs::render::MarkAndSubmit_6c1120);
NFS_DIAGNOSTIC_CODE(0x006c1120, nfs::render::MarkAndSubmit_6c1120);
