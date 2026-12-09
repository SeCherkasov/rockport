#if defined(__x86_64__)
#include "game/world/render/matrix_multiply.h"
#include "platform/render/math.h"
#include "game/world/render/screen_projection.h"
#include "game/render/scene/point_projection.h"

namespace nfs::world {
void ProjectScreenPoint(const ScreenProjectionView& source, float* output, const float* point) {
    render::ProjectScenePoint(source.view, output, point, source.width, source.height);
}
void eViewPlatInterface_GetScreenPosition(void* self, void* result, const void* point) {
    ProjectScreenPoint(*static_cast<ScreenProjectionView*>(self), static_cast<float*>(result),
                       static_cast<const float*>(point));
}
void* eMulMatrix(void* result, const void* left, const void* right) {
    return platform::render::MatrixMultiply(result, left, right);
}
} // namespace nfs::world
#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/world/render/matrix_multiply.h"

#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/legacy/eviewplatinterface.h"
#include "core/original_data/shared/objects.h"

namespace nfs::world {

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

// D3DXMatrixMultiply(out, left, right) and D3DXVec4Transform(out, vector,
// matrix), reached through the image's own thunks so that the call goes where
// the original's went.
using Vec4TransformFn = void* NFS_STDCALL(void*, const void*, const void*);

constexpr unsigned kVec4Transform = 0x007e7d64u;

}  // namespace

// 0x006BE940. A point put through the object's projection matrix at
// +0x80 of whatever its first field points at, divided through by w and then
// mapped onto the viewport. The two integers are the viewport extents and the
// two floats the halves that centre it; `fimul` reads them as integers, so
// they are read as integers here.
void NFS_THISCALL eViewPlatInterface_GetScreenPosition(void* self, void* result,
                                         const void* point) {
    float vector[4];
    vector[0] = At<float>(point, 0x00);
    vector[1] = At<float>(point, 0x04);
    vector[2] = At<float>(point, 0x08);
    vector[3] = 1.0f;

    // The matrix does not live in the object itself: its first field points at
    // the record that carries it, and the matrix sits at +0x80 of that record.
    const unsigned char* const record = static_cast<const unsigned char*>(
        static_cast<::nfs::math::eViewPlatInterface*>(self)->field_0);

    float placed[4];
    ::nfs::CodeAt<Vec4TransformFn>(kVec4Transform)(placed, vector,
                                                       record + 0x80);

    const long double inverse = Wide(Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) / placed[3];
    const float alongX = placed[0] * inverse;
    const float alongY = placed[1] * inverse;
    const long double alongZ = Wide(placed[2]) * inverse;

    At<float>(result, 0x00) = (Wide(alongX) + Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) *
                              NFS_OBJ(bss_00982BE4) * Constant(NFS_AT_INT(sharedGeneralHalf));
    At<float>(result, 0x04) = (Wide(alongY) - Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) *
                              NFS_OBJ(bss_00982BE8) * Constant(NFS_AT_INT(sharedFloatNegativeHalf));
    At<float>(result, 0x08) = alongZ;
}

// 0x006BD900. `result = left * right` through D3DXMatrixMultiply, arguments
// in the order they came; the answer is the import's.
void* eMulMatrix(void* result, const void* left, const void* right) {
    // Preserve the relay's raw entry words and volatile registers at the
    // import, including flags before/after its stdcall cleanup. The reply
    // is the import's EAX; it is not replaced by our destination argument.
    void* returned;
    asm volatile(
        "movl %[right], %%eax\n\t"
        "movl %[left], %%ecx\n\t"
        "movl %[result], %%edx\n\t"
        "pushl %%eax\n\t"
        "pushl %%ecx\n\t"
        "pushl %%edx\n\t"
        "call " NFS_ASM_CODE(8289630)
        : "=&a"(returned)
        : [right] "m"(right), [left] "m"(left), [result] "m"(result)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return returned;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x006bd900, nfs::world::eMulMatrix);
NFS_DIAGNOSTIC_CODE(0x006bd900, nfs::world::eMulMatrix);
NFS_BIND_CODE(0x006be940, nfs::world::eViewPlatInterface_GetScreenPosition);
NFS_DIAGNOSTIC_CODE(0x006be940, nfs::world::eViewPlatInterface_GetScreenPosition);
#endif
