#if !defined(__x86_64__)
#include "core/original_data/shared/shared_float_operands.h"
#include "game/car/render/car_headlight_projection.h"
#include "game/render/geometry/frame_arena_storage.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"
#include <cstddef>

namespace nfs::math {
void CopyMatrix4x4_444fe0(void* destination, const void* source);
}
namespace nfs::render {
void* NFS_THISCALL Reset_6c0a30(void* record);
void* GetTextureInfo_503400(unsigned key, int warn, int unloaded);
}
namespace nfs::str { unsigned Hash(const char* text); }
namespace nfs::shape27 {
template<unsigned Target>
void* NFS_STDCALL ForwardFourOfFive(void*, void*, void*, void*, void*);
}

namespace nfs::car {
struct __attribute__((may_alias)) CarHeadlightProjection::Matrix {
    volatile float values[16];
};
struct __attribute__((aligned(16), may_alias)) CarHeadlightProjection::Quad {
    struct __attribute__((may_alias)) Vertex {
        volatile float x;
        volatile float y;
        volatile unsigned zBits;
        unsigned unk_0c;
    } vertices[4];
    unsigned char unk_40[0x40];
    volatile unsigned colours[4];
    unsigned char unk_90[0x10];
};

namespace {
template<class T> volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}
float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}
long double Wide(float value) { return value; }
}

CarHeadlightProjection::Matrix* CarHeadlightProjection::CopyPose(const void* pose) {
    static_assert(sizeof(Matrix) == 0x40);
    // This inline arena contract reads limit first, then cursor. Equality
    // exhausts the arena, with the flag published before the missed bytes.
    const unsigned limit = Global<unsigned>(::nfs::render::FrameArenaLimitAddress());
    unsigned cursor = Global<unsigned>(::nfs::render::FrameArenaCursorAddress());
    const unsigned next = cursor + 0x40u;
    if (next < limit) {
        Global<unsigned>(::nfs::render::FrameArenaCursorAddress()) = next;
    } else {
        const unsigned missed = Global<unsigned>(::nfs::render::FrameArenaOverflowBytesAddress()) + 0x40u;
        Global<unsigned>(::nfs::render::FrameArenaOverflowFlagAddress()) = 1u;
        Global<unsigned>(::nfs::render::FrameArenaOverflowBytesAddress()) = missed;
        cursor = 0;
    }
    // Native continues into CopyMatrix even on exhaustion; no new guard.
    auto* matrix = static_cast<Matrix*>(::nfs::Opaque(reinterpret_cast<void*>(cursor)));
    math::CopyMatrix4x4_444fe0(matrix, pose);
    return matrix;
}

bool CarHeadlightProjection::FacesProjection(const Matrix& matrix) {
    const long double x = matrix.values[2];
    const long double z = matrix.values[10];
    const long double y = matrix.values[6];
    const long double lift = (y + x) * Constant(NFS_AT(sharedFloatZero)) + z;
    // The native FCOMP/status gate rejects ordered less, admitting NaN.
    return !(lift < Constant(NFS_AT(sharedFloat0p707)));
}

void CarHeadlightProjection::FillQuad(Quad& quad) {
    static_assert(sizeof(Quad::Vertex) == 0x10);
    static_assert(offsetof(Quad, colours) == 0x80);
    static_assert(offsetof(Quad, unk_90) == 0x90);
    static_assert(sizeof(Quad) == 0xa0);
    // Match the native arithmetic/store sequence, including fourth vertex
    // before third. Each coordinate reaches F32 before it is submitted.
    const long double x0 = Wide(NFS_OBJ(data_009034E4, .field_00)) - NFS_OBJ(data_0090350C);
    const unsigned paint = NFS_OBJ(data_00903524);
    const long double y0 = Wide(NFS_OBJ(bss_009B096C, .field_00)) - NFS_OBJ(data_00903514);
    quad.vertices[0].x = static_cast<float>(x0);
    quad.colours[0] = paint;
    quad.vertices[0].y = static_cast<float>(y0);
    quad.colours[1] = paint;
    const long double x1Left = NFS_OBJ(data_009034FC);
    quad.colours[2] = paint;
    const long double x1 = x1Left + NFS_OBJ(data_009034E4, .field_00);
    quad.colours[3] = paint;
    const long double y1 = Wide(NFS_OBJ(bss_009B096C, .field_00)) - NFS_OBJ(data_00903504);
    quad.vertices[1].x = static_cast<float>(x1);
    quad.vertices[0].zBits = 0;
    quad.vertices[1].y = static_cast<float>(y1);
    quad.vertices[1].zBits = 0;
    const long double x3Left = NFS_OBJ(data_009034E4, .field_00);
    quad.vertices[3].zBits = 0;
    const long double x3 = x3Left - NFS_OBJ(data_00903510);
    quad.vertices[2].zBits = 0;
    const long double y3 = Wide(NFS_OBJ(data_00903518, .field_00)) + NFS_OBJ(bss_009B096C, .field_00);
    quad.vertices[3].x = static_cast<float>(x3);
    quad.vertices[3].y = static_cast<float>(y3);
    const long double x2 = Wide(NFS_OBJ(data_00903500)) + NFS_OBJ(data_009034E4, .field_00);
    const long double y2 = Wide(NFS_OBJ(data_00903508)) + NFS_OBJ(bss_009B096C, .field_00);
    quad.vertices[2].x = static_cast<float>(x2);
    quad.vertices[2].y = static_cast<float>(y2);
}

void CarHeadlightProjection::Render(render::SceneView* /*view*/, const void* pose) {
    auto* const matrix = CopyPose(pose);
    if (!FacesProjection(*matrix)) return;
    Quad quad;
    render::Reset_6c0a30(&quad);
    const unsigned key = str::Hash(reinterpret_cast<const char*>(NFS_AT(rdata_008B4910)));
    void* const texture = render::GetTextureInfo_503400(key, 1, 0);
    FillQuad(quad);
    // Accepted 6BE750 consumes five stack words and forwards the first four.
    // Its incoming ECX is unused; historical view-in-ECX is not replayed.
    shape27::ForwardFourOfFive<0x6d1a40u>(&quad, texture, matrix, nullptr, nullptr);
}

void NFS_STDCALL RenderProjectedCarHeadlights(render::SceneView* view,
                                             const void* pose, unsigned) {
    CarHeadlightProjection::Render(view, pose);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00738180, nfs::car::RenderProjectedCarHeadlights);
NFS_DIAGNOSTIC_CODE(0x00738180, nfs::car::RenderProjectedCarHeadlights);

#endif
