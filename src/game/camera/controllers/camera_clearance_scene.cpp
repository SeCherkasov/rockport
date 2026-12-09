#include "game/camera/controllers/camera_registry_storage.h"
#include "game/camera/controllers/camera_clearance_scene.h"
#include "game/containers/linked_list.h"
#include "game/memory/pools/fast_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/camera/original_data/objects.h"

namespace nfs::math {
void PermuteMatrixAxes(float*, const float*);
void* eMulVector3(void*, const void*, const void*);
}
namespace nfs::camera {
void* InvertRigidTransform_6bde60(void*, const void*);
namespace {
using ShapeOutput = void NFS_THISCALL(CameraClearanceShape*, float*);
CameraClearanceScene* volatile& GlobalScene() {
    return *reinterpret_cast<CameraClearanceScene* volatile*>(
        ::nfs::camera::CameraMembershipListAddress());
}
struct SceneConstruction {
    CameraClearanceScene* block;
    CameraClearanceNode* reply;
    bool complete;
    static void Run(void* payload) {
        auto& operation = *static_cast<SceneConstruction*>(payload);
        operation.reply = static_cast<CameraClearanceNode*>(
            containers::NodeList::CreateSentinel(12));
        operation.block->head = operation.reply;
        operation.block->count = 0;
        GlobalScene() = operation.block;
        operation.complete = true;
    }
    static void Unwind(void* payload) {
        auto& operation = *static_cast<SceneConstruction*>(payload);
        if (!operation.complete) memory::FastMem::ReleaseBlock(operation.block, 12);
    }
};
__attribute__((noipa)) long double ProbeIncoming(
    const float* const volatile* actual) {
    return CameraClearanceScene::Probe(*actual);
}
} // namespace

CameraClearanceScene* CameraClearanceScene::Global() { return GlobalScene(); }
CameraClearanceNode* CameraClearanceScene::CreateGlobal() {
    auto* const block = static_cast<CameraClearanceScene*>(
        memory::FastMem::Global().Allocate(12, nullptr));
    if (block == nullptr) {
        GlobalScene() = nullptr;
        return nullptr;
    }
    SceneConstruction operation{block, nullptr, false};
    platform::RunWithRuntimeCleanup(&SceneConstruction::Run,
                                    &SceneConstruction::Unwind, &operation);
    return operation.reply;
}
void CameraClearanceShape::WriteTransform(float* result) {
    const auto* held = table;
    reinterpret_cast<ShapeOutput*>(held[1])(this, result);
}
void CameraClearanceShape::WriteExtents(float* result) {
    const auto* held = table;
    reinterpret_cast<ShapeOutput*>(held[4])(this, result);
}
void CameraClearanceQuery::CaptureShape(CameraClearanceShape& shape) {
    shape.WriteTransform(raw_);
    math::PermuteMatrixAxes(placed_, raw_);
    MeasureSeparation();
    shape.WriteExtents(extent_);
}
void CameraClearanceQuery::MeasureSeparation() {
    // Y keeps its wide difference while multiplying by its rounded copy.
    // X, flat distance and rise each cross their own F32 boundary.
    asm volatile("flds 48(%[matrix])\n\tfsubs 0(%[point])\n\tfstps %[x]\n\t"
                 "flds 52(%[matrix])\n\tfsubs 4(%[point])\n\tfsts %[y]\n\t"
                 "fmuls %[y]\n\tflds %[x]\n\tfmuls %[x]\n\tfaddp\n\tfstps %[flat]\n\t"
                 "flds 56(%[matrix])\n\tfsubs 8(%[point])\n\tfstps %[rise]"
        : [x] "=m"(across_), [y] "=m"(along_), [flat] "=m"(flat_),
          [rise] "=m"(rise_)
        : [matrix] "r"(placed_), [point] "r"(point_)
        : "memory", "st", "st(1)");
}
bool CameraClearanceQuery::IntersectsBounds() {
    // Extents are widened by the native F32 margin before squaring, without
    // first rounding the enlarged width/depth. Reach's FST keeps ST0 wide.
    const float margin = *reinterpret_cast<const volatile float*>(NFS_AT_INT(rdata_0089460C));
    unsigned char hit;
    asm volatile("flds 8(%[extent])\n\tfadds %[margin]\n\t"
                 "flds 0(%[extent])\n\tfadds %[margin]\n\t"
                 "flds 4(%[extent])\n\tfadds %[margin]\n\tfstps %[height]\n\t"
                 "fld %%st(0)\n\tfmul %%st(1),%%st\n\tfstps %[width]\n\tfstp %%st(0)\n\t"
                 "fld %%st(0)\n\tfmul %%st(1),%%st\n\tfstps %[depth]\n\tfstp %%st(0)\n\t"
                 "flds %[width]\n\tfadds %[depth]\n\tfsqrt\n\tfsts %[reach]\n\t"
                 "fmuls %[reach]\n\tfcomps %[flat]\n\tfnstsw %%ax\n\t"
                 "testb $0x41,%%ah\n\tjnz 1f\n\t"
                 "flds %[rise]\n\tfabs\n\tflds %[height]\n\tfadd %%st(0),%%st\n\t"
                 "fcompp\n\tfnstsw %%ax\n\ttestb $0x41,%%ah\n\tsete %[hit]\n\tjmp 2f\n\t"
                 "1: movb $0,%[hit]\n\t2:"
        : [height] "=m"(height_), [width] "=m"(widthSquared_),
          [depth] "=m"(depthSquared_), [reach] "=m"(reach_), [hit] "=qm"(hit)
        : [extent] "r"(extent_), [margin] "m"(margin),
          [flat] "m"(flat_), [rise] "m"(rise_)
        : "eax", "cc", "memory", "st", "st(1)", "st(2)");
    return hit;
}
bool CameraClearanceQuery::ProjectSurface() {
    InvertRigidTransform_6bde60(inverse_, placed_);
    math::eMulVector3(local_, inverse_, point_);
    const float one = 1.0f;
    unsigned char hit;
    // Quartic cap, with both squared coordinates and both quotients retained
    // in x87 until their sum. FCOM polarity also retains native NaN behavior.
    asm volatile("flds 0(%[local])\n\tfmuls 0(%[local])\n\t"
                 "flds 4(%[local])\n\tfmuls 4(%[local])\n\t"
                 "flds %[depth]\n\tflds %[width]\n\t"
                 "fld %%st(2)\n\tfmul %%st(3),%%st\n\t"
                 "fld %%st(1)\n\tfmul %%st(2),%%st\n\tfdivrp %%st,%%st(1)\n\t"
                 "fld %%st(4)\n\tfmul %%st(5),%%st\n\t"
                 "fld %%st(3)\n\tfmul %%st(4),%%st\n\tfdivrp %%st,%%st(1)\n\tfaddp\n\t"
                 "fstp %%st(4)\n\tfstp %%st(0)\n\tfstp %%st(0)\n\tfstp %%st(0)\n\t"
                 "fcoms %[one]\n\tfnstsw %%ax\n\ttestb $5,%%ah\n\tjp 1f\n\t"
                 "fsubrs %[one]\n\tfsqrt\n\tfsqrt\n\tfmuls %[height]\n\t"
                 "fcoms 8(%[local])\n\tfnstsw %%ax\n\ttestb $0x41,%%ah\n\tjnz 1f\n\t"
                 "fstps 8(%[local])\n\tmovb $1,%[hit]\n\tjmp 2f\n\t"
                 "1: fstp %%st(0)\n\tmovb $0,%[hit]\n\t2:"
        : [hit] "=qm"(hit)
        : [local] "r"(local_), [depth] "m"(depthSquared_),
          [width] "m"(widthSquared_), [height] "m"(height_), [one] "m"(one)
        : "eax", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)");
    return hit;
}
long double CameraClearanceQuery::WorldClearance() {
    math::eMulVector3(world_, placed_, local_);
    long double reply;
    const float zero = 0.0f;
    asm volatile("flds 8(%[world])\n\tfsubs 8(%[point])\n\tfcoms %[reach]\n\t"
                 "fnstsw %%ax\n\ttestb $0x41,%%ah\n\tjnz 1f\n\t"
                 "fstp %%st(0)\n\tflds %[zero]\n\t1:"
        : "=t"(reply)
        : [world] "r"(world_), [point] "r"(point_), [reach] "m"(reach_), [zero] "m"(zero)
        : "eax", "cc", "memory");
    return reply;
}
long double CameraClearanceQuery::Run(CameraClearanceNode* node) {
    do {
        CameraClearanceShape* const shape = node->shape;
        CaptureShape(*shape);
        if (IntersectsBounds() && ProjectSurface()) return WorldClearance();
        node = node->next;
        // Callback mutations may replace the scene or its sentinel.
    } while (node != CameraClearanceScene::Global()->head);
    return 0.0L;
}
long double CameraClearanceScene::Probe(const float* const volatile& actualPoint) {
    CameraClearanceNode* const sentinel = Global()->head;
    CameraClearanceNode* const first = sentinel->next;
    if (first == sentinel) return 0.0L;
    CameraClearanceQuery operation(actualPoint);
    return operation.Run(first);
}
CameraClearanceNode* CreateCameraClearanceScene() {
    return CameraClearanceScene::CreateGlobal();
}
long double NFS_THISCALL ProbeCameraVerticalClearance(void*, const float*, unsigned, unsigned) {
    asm volatile("pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
                 "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
                 "leal 8(%%ebp),%%eax\n\tandl $-16,%%esp\n\tsubl $12,%%esp\n\t"
                 "pushl %%eax\n\tcall %c[body]\n\tmovl %%ebp,%%esp\n\tpopl %%ebp\n\t"
                 ".cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret $12"
        : : [body] "i"(&ProbeIncoming) : "memory");
}

// Copied rdata_008CCA44 still references this native-context cleanup. EBP is
// the original MSVC frame, not a C++ parameter or a GCC unwind-frame claim.
__attribute__((naked,noipa,used)) static void NativeAllocationCleanup() {
    asm volatile(NFS_ASM_ENTRY(8825952)
                 "pushl $12\n\tmovl -16(%%ebp),%%eax\n\tpushl %%eax\n\t"
                 "call %P[release]\n\taddl $8,%%esp\n\tret"
        : : [release] "i"(&memory::FastMem::ReleaseBlock) : "memory");
}
} // namespace nfs::camera
NFS_BIND_CODE(0x00485B00, nfs::camera::CreateCameraClearanceScene);
NFS_DIAGNOSTIC_CODE(0x00485B00, nfs::camera::CreateCameraClearanceScene);
NFS_BIND_CODE(0x0047C250, nfs::camera::ProbeCameraVerticalClearance);
NFS_DIAGNOSTIC_CODE(0x0047C250, nfs::camera::ProbeCameraVerticalClearance);
