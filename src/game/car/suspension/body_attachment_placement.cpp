#include "game/car/suspension/body_attachment_placement.h"
#include "core/hook.h"

namespace nfs::math {
void TransformVector_401670(const void*, const void*, void*);
}  // namespace nfs::math

namespace nfs::car {
struct BodyAttachmentPlacementContext {
    void* body;
    float block[3];
    float matrix[16];
    volatile float local[3];
    float turned[3];
    volatile float placed[3];
};
namespace {
using GatherFn = void NFS_THISCALL(void*, float*);
using PositionFn = const volatile float* NFS_THISCALL(void*);
using PlaceFn = bool NFS_THISCALL(void*, const float*, const float*);
struct BodyTable {
    unsigned char unk_00[0x20];
    PositionFn* position;
    unsigned char unk_24[0x10];
    GatherFn* block;
    unsigned char unk_38[8];
    GatherFn* matrix;
};
struct TargetTable { unsigned char unk_00[0x68]; PlaceFn* place; };
static_assert(offsetof(BodyTable, block) == 0x34);
static_assert(offsetof(BodyTable, matrix) == 0x40);
static_assert(offsetof(TargetTable, place) == 0x68);
template<class T> T* TableOf(void* object) {
    return *reinterpret_cast<T* volatile*>(object);
}
typedef unsigned RawWord __attribute__((may_alias));
}  // namespace

void BodyAttachmentPlacement::GatherBodyPose(
    BodyAttachmentPlacementContext& context, void* heldTable) {
    static_cast<BodyTable*>(heldTable)->block(context.body, context.block);
    TableOf<BodyTable>(context.body)->matrix(context.body, context.matrix);
}

void BodyAttachmentPlacement::RotateLocalOffset(BodyAttachmentPlacementContext& context) {
    // Native loads X/Y before their differences and transports Z as a raw DWORD.
    long double x = localOffset[0];
    asm volatile("" : "+t"(x) :: "memory");
    long double y = localOffset[1];
    asm volatile("" : "+t"(y) :: "memory");
    const unsigned z = *reinterpret_cast<const volatile RawWord*>(&localOffset[2]);
    asm volatile("" :: "r"(z) : "memory");
    context.local[0] = static_cast<float>(x - pivot[0]);
    context.local[1] = static_cast<float>(y - pivot[1]);
    *reinterpret_cast<volatile RawWord*>(&context.local[2]) = z;
    context.local[2] = static_cast<float>(
        static_cast<long double>(context.local[2]) - pivot[2]);
    ::nfs::math::TransformVector_401670(
        const_cast<const float*>(context.local), context.matrix, context.turned);
}

bool BodyAttachmentPlacement::PublishWorldPosition(BodyAttachmentPlacementContext& context) {
    // Hold the transformed words before the body callback can reuse its output.
    unsigned x = *reinterpret_cast<volatile RawWord*>(&context.turned[0]);
    unsigned z = *reinterpret_cast<volatile RawWord*>(&context.turned[2]);
    unsigned y = *reinterpret_cast<volatile RawWord*>(&context.turned[1]);
    asm volatile("" : "+r"(x), "+r"(z), "+r"(y) :: "memory");
    *reinterpret_cast<volatile RawWord*>(&context.placed[0]) = x;
    *reinterpret_cast<volatile RawWord*>(&context.placed[2]) = z;
    *reinterpret_cast<volatile RawWord*>(&context.placed[1]) = y;
    const volatile float* const origin = TableOf<BodyTable>(context.body)->position(context.body);
    long double first = static_cast<long double>(context.placed[0]) + origin[0];
    asm volatile("" : "+t"(first) :: "memory");
    // Native holds the late target after the first FADD, before its F32 store.
    void* object = target;
    asm volatile("" : "+r"(object), "+t"(first) :: "memory");
    context.placed[0] = static_cast<float>(first);
    context.placed[1] = static_cast<float>(
        static_cast<long double>(context.placed[1]) + origin[1]);
    context.placed[2] = static_cast<float>(
        static_cast<long double>(context.placed[2]) + origin[2]);
    return TableOf<TargetTable>(object)->place(
        object, const_cast<const float*>(context.placed), context.block);
}

bool BodyAttachmentPlacement::Place() {
    if (target == nullptr || enabled == 0) return false;
    BodyAttachmentPlacementContext context;
    context.body = reinterpret_cast<void*>(reinterpret_cast<unsigned>(this) - 0x14cu);
    void* heldTable = TableOf<BodyTable>(context.body);
    asm volatile("" : "+r"(heldTable) :: "memory");
    placementState = 0;
    GatherBodyPose(context, heldTable);
    RotateLocalOffset(context);
    return PublishWorldPosition(context);
}

bool NFS_THISCALL BodyAttachmentPlacement::PlaceEntry(void* self) {
    return static_cast<BodyAttachmentPlacement*>(self)->Place();
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0068c080, nfs::car::BodyAttachmentPlacement::PlaceEntry);
NFS_DIAGNOSTIC_CODE(0x0068c080, nfs::car::BodyAttachmentPlacement::PlaceEntry);
