#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/world/collision/wcollisionmgr.h"
#include "game/runtime/exit_registry.h"

#include "core/hook.h"
#include "game/math/legacy/rawmath.h"
#include "game/memory/pools/fast_memory.h"
#include "game/world/legacy/wworldpos.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::world {
namespace {
using Word = unsigned __attribute__((may_alias));
using Reserve = void NFS_THISCALL(void*, unsigned);
using Collect = void NFS_THISCALL(void*, void*, const float*);
using TestBarriers = unsigned char NFS_THISCALL(void*, void*, const float*, void*);
using ReadNormal = void NFS_THISCALL(void*, void*);
using IntersectFace = unsigned char(const void*, const void*, const void*,
                                   const void*, void*, void*);
using SquaredDistance = long double(const void*, const void*);
using Release = void NFS_THISCALL(void*);
using QuickHeight = unsigned char NFS_STDCALL(const float*, float*, float*);

volatile Word& Cell(void* base, unsigned offset = 0) {
    return *reinterpret_cast<volatile Word*>(static_cast<unsigned char*>(base) + offset);
}
const volatile Word& Cell(const void* base, unsigned offset = 0) {
    return *reinterpret_cast<const volatile Word*>(static_cast<const unsigned char*>(base) + offset);
}
volatile unsigned char& Byte(void* base, unsigned offset) {
    return *(static_cast<volatile unsigned char*>(base) + offset);
}
const volatile float& Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
float AsFloat(const unsigned& bits) {
    float value;
    __builtin_memcpy(&value, &bits, 4);
    return value;
}
struct __attribute__((may_alias)) QueryArguments {
    const float* volatile segment;
    void* volatile info;
    volatile unsigned flags;
};
static_assert(sizeof(QueryArguments) == 12);
static_assert(offsetof(QueryArguments, flags) == 8);
struct Segment { unsigned start[4]; unsigned end[4]; };
struct CollisionInfo { unsigned words[22]; };
struct BarrierArray {
    unsigned unknown00;
    volatile unsigned begin;
    volatile unsigned end;
    volatile unsigned capacity;
};
static_assert(sizeof(Segment) == 0x20);
static_assert(offsetof(Segment, end) == 0x10);
static_assert(sizeof(CollisionInfo) == 0x58);
static_assert(sizeof(BarrierArray) == 0x10);
static_assert(offsetof(BarrierArray, begin) == 4);

// The complete native copy interleaves raw MOVs with FLDS/FSUB. It also
// fixes the sum order to (z*z + x*x) + y*y before the first FST32.
void CopySegmentAndSquare(const float* source, Segment& segment, unsigned& squared) {
    asm volatile(
        "movl 0(%%esi), %%eax\n\tmovl %%eax, 0(%%edi)\n\tflds 0(%%edi)\n\t"
        "movl 4(%%esi), %%eax\n\tmovl %%eax, 4(%%edi)\n\t"
        "movl 8(%%esi), %%eax\n\tmovl 12(%%esi), %%edx\n\t"
        "movl %%eax, 8(%%edi)\n\tmovl 16(%%esi), %%eax\n\t"
        "movl %%edx, 12(%%edi)\n\tmovl 20(%%esi), %%edx\n\t"
        "movl %%eax, 16(%%edi)\n\tfsubs 16(%%edi)\n\t"
        "movl 24(%%esi), %%eax\n\tflds 4(%%edi)\n\t"
        "movl %%edx, 20(%%edi)\n\tfsubs 20(%%edi)\n\tflds 8(%%edi)\n\t"
        "movl %%eax, 24(%%edi)\n\tfsubs 24(%%edi)\n\t"
        "movl 28(%%esi), %%eax\n\tmovl %%eax, 28(%%edi)\n\t"
        "fld %%st(0)\n\tfmul %%st(1), %%st\n\tfld %%st(3)\n\t"
        "fmul %%st(4), %%st\n\tfaddp %%st, %%st(1)\n\tfld %%st(2)\n\t"
        "fmul %%st(3), %%st\n\tfaddp %%st, %%st(1)\n\tfstps %[squared]\n\t"
        "fstp %%st(0)\n\tfstp %%st(0)\n\tfstp %%st(0)"
        : [squared] "=m"(squared)
        : "S"(source), "D"(&segment)
        : "eax", "edx", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)");
}

bool IsNonzeroLength(const unsigned& length) {
    unsigned char proceed;
    asm volatile(
        "flds %[zero]\n\tflds %[length]\n\tfucompp\n\tfnstsw %%ax\n\t"
        "testb $0x44, %%ah\n\tsetp %[proceed]"
        : [proceed] "=qm"(proceed)
        : [zero] "m"(Constant(NFS_AT(sharedFloatZero))), [length] "m"(length)
        : "eax", "cc", "memory", "st", "st(1)");
    return proceed != 0;
}
bool NeedsExtension(const unsigned& length) {
    unsigned char extend;
    asm volatile(
        "flds %[length]\n\tfcomps %[minimum]\n\tfnstsw %%ax\n\t"
        "testb $5, %%ah\n\tsetnp %[extend]"
        : [extend] "=qm"(extend)
        : [length] "m"(length), [minimum] "m"(Constant(NFS_AT(earlySharedFloat0p01)))
        : "eax", "cc", "memory", "st");
    return extend != 0;
}

// Preserve native's asymmetric rounding: dz, scale and scaled dx round;
// scaled dy and dz stay wide until their endpoint additions. The dz scratch
// shares the first array word in the native frame, before Reserve initializes it.
void ExtendShortSegment(Segment& segment, unsigned& length, unsigned& dzScratch) {
    unsigned dxScratch;
    asm volatile(
        "flds 16(%%edi)\n\tfsubs 0(%%edi)\n\tflds 20(%%edi)\n\t"
        "fsubs 4(%%edi)\n\tflds 24(%%edi)\n\tfsubs 8(%%edi)\n\tfstps %[dz]\n\t"
        "flds %[minimum]\n\tfdivs %[length]\n\tfstps %[length]\n\t"
        "fxch %%st(1)\n\tfmuls %[length]\n\tfstps %[dx]\n\t"
        "fmuls %[length]\n\tflds %[dz]\n\tfmuls %[length]\n\t"
        "flds %[dx]\n\tfadds 0(%%edi)\n\tfstps 16(%%edi)\n\t"
        "fxch %%st(1)\n\tfadds 4(%%edi)\n\tfstps 20(%%edi)\n\t"
        "fadds 8(%%edi)\n\tfstps 24(%%edi)"
        : [dz] "=m"(dzScratch), [dx] "=m"(dxScratch), [length] "+m"(length)
        : "D"(&segment), [minimum] "m"(Constant(NFS_AT(earlySharedFloat0p01)))
        : "memory", "st", "st(1)", "st(2)");
}

struct SharedWorldPositionStorage {
    WWorldPos position;
    unsigned initializationFlags;
    unsigned reserved;
};
static_assert(sizeof(WWorldPos) == 0x3c);
static_assert(offsetof(SharedWorldPositionStorage, initializationFlags) == 0x3c);
static_assert(offsetof(SharedWorldPositionStorage, reserved) == 0x40);
static_assert(sizeof(SharedWorldPositionStorage) == 0x44);

constinit SharedWorldPositionStorage sharedWorldPosition{};

SharedWorldPositionStorage& WorldPositionStorage() {
    return sharedWorldPosition;
}

WWorldPos* SharedWorldPosition() { return &WorldPositionStorage().position; }
void InitializeWorldPosition() {
    auto* const guard = &WorldPositionStorage().initializationFlags;
    if ((Byte(guard, 0) & 1u) == 0) {
        const unsigned next = Cell(guard) | 1u;
        Cell(guard) = next; // Native publishes the guard before construction.
        Construct_449320(SharedWorldPosition(), 0x3ccccccdu);
        ::nfs::runtime::ExitRegistry::RegisterAtExit(CodeAt<void()>(0x0088eeb0u));
    }
}
bool HasWorldFace() {
    return (Byte(&SharedWorldPosition()->field_30_bits, 0) & 1u) != 0;
}

// Compare the wide (dy*ny + dz*nz) + dx*nx, then flip via FLDS/FCHS/FSTPS.
// This is deliberately not a sign-bit XOR: signaling NaNs traverse x87.
void FaceNormalTowardStart(const Segment& segment, CollisionInfo& face) {
    unsigned char flip;
    asm volatile(
        "flds 0(%%esi)\n\tfsubs 0(%%edi)\n\tflds 4(%%esi)\n\t"
        "fsubs 4(%%edi)\n\tflds 8(%%esi)\n\tfsubs 8(%%edi)\n\t"
        "fxch %%st(1)\n\tfmuls 20(%%edi)\n\tfxch %%st(1)\n\t"
        "fmuls 24(%%edi)\n\tfaddp %%st, %%st(1)\n\tfxch %%st(1)\n\t"
        "fmuls 16(%%edi)\n\tfaddp %%st, %%st(1)\n\tfcomps %[zero]\n\t"
        "fnstsw %%ax\n\ttestb $5, %%ah\n\tsetnp %[flip]"
        : [flip] "=qm"(flip)
        : "S"(&segment), "D"(&face), [zero] "m"(Constant(NFS_AT(sharedFloatZero)))
        : "eax", "cc", "memory", "st", "st(1)", "st(2)");
    if (flip != 0) {
        asm volatile(
            "flds 16(%0)\n\tfchs\n\tfstps 16(%0)\n\t"
            "flds 20(%0)\n\tfchs\n\tfstps 20(%0)\n\t"
            "flds 24(%0)\n\tfchs\n\tfstps 24(%0)"
            : : "r"(&face) : "memory", "st");
    }
}

// REP MOVSD copies each word forward; memcpy would incorrectly promise
// non-overlap if a callback arranged an overlapping result view.
void PublishFace(void* destination, const CollisionInfo& source) {
    auto* out = static_cast<volatile Word*>(destination);
    auto* in = reinterpret_cast<const volatile Word*>(&source);
    for (unsigned index = 0; index != 22; ++index) out[index] = in[index];
}
}  // namespace

struct WCollisionMgr::SegmentQuery {
    void* owner;
    QueryArguments& original;
    const float* input;
    void* output;
    Segment segment;
    BarrierArray barriers; // unknown00 remains native scratch, not a vtable.
    CollisionInfo face;
    unsigned intersection = 0;
    unsigned flags;
    bool barrierHit = false;
    volatile bool armed = false;
    int reply = 0;

    SegmentQuery(void* manager, QueryArguments& arguments)
        : owner(manager), original(arguments) {}

    bool PrepareSegment() {
        input = original.segment;
        output = original.info;
        asm volatile("" : "+r"(input), "+r"(output) : : "memory");
        Byte(output, 0x51) = 0;
        unsigned squared;
        CopySegmentAndSquare(input, segment, squared);
        unsigned length;
        // The provider's ST0 reply rounds once, before both status gates.
        asm volatile("fstps %0" : "=m"(length)
                     : "t"(math::SquareRootRaw(AsFloat(squared))) : "memory", "st");
        if (!IsNonzeroLength(length)) return false;
        if (NeedsExtension(length)) ExtendShortSegment(segment, length, barriers.unknown00);
        return true;
    }
    void CollectBarriers() {
        barriers.begin = 0;
        barriers.end = 0;
        barriers.capacity = 0;
        armed = true;
        CodeAt<Reserve>(0x0077fdf0u)(&barriers, 0x40u);
        flags = original.flags; // Genuine S+12 is first sampled after Reserve.
        Cell(owner, 4) = flags;
        CodeAt<Collect>(0x007840e0u)(owner, &barriers, reinterpret_cast<const float*>(&segment));
        Cell(owner, 4) = 3;
        if ((flags & 2u) != 0 && CodeAt<TestBarriers>(0x007732b0u)(
                owner, &barriers, reinterpret_cast<const float*>(&segment), output) != 0) {
            const unsigned x = Cell(output, 0);
            const unsigned y = Cell(output, 4);
            Cell(&segment.end, 0) = x;
            const unsigned z = Cell(output, 8);
            Cell(&segment.end, 4) = y;
            const unsigned w = Cell(output, 12);
            Cell(&segment.end, 8) = z;
            Cell(&segment.end, 12) = w;
            barrierHit = true;
        }
    }
    bool WorldFaceIsNearer() {
        if (!barrierHit) return true;
        unsigned barrierDistance;
        asm volatile("fstps %0" : "=m"(barrierDistance)
            : "t"(CodeAt<SquaredDistance>(0x00401930u)(&segment, output)) : "memory", "st");
        unsigned char nearer;
        const long double faceDistance = CodeAt<SquaredDistance>(0x00401930u)(&segment, &face);
        asm volatile(
            "fcomps %[barrier]\n\tfnstsw %%ax\n\ttestb $5, %%ah\n\tsetnp %[nearer]"
            : [nearer] "=qm"(nearer)
            : "t"(faceDistance), [barrier] "m"(barrierDistance)
            : "eax", "cc", "memory", "st");
        return nearer != 0;
    }
    void TestWorldFace() {
        if ((flags & 1u) == 0) return;
        InitializeWorldPosition();
        FindClosestFace_779310(SharedWorldPosition(), &barriers, segment.start, segment.end);
        if (!HasWorldFace()) return;
        Construct_4048c0(&face);
        const bool hasNormal = HasWorldFace(); // Reload after constructor callback.
        Byte(&face, 0x51) = 1;
        if (hasNormal) CodeAt<ReadNormal>(0x00402690u)(SharedWorldPosition(), &face.words[4]);
        else {
            Cell(&face, 0x18) = 0;
            Cell(&face, 0x10) = 0;
            Cell(&face, 0x14) = 0x3f800000u;
        }
        Cell(&face, 0x1c) = 0x3f800000u;
        if (CodeAt<IntersectFace>(0x007677d0u)(
                segment.start, segment.end, SharedWorldPosition(), &face.words[4],
                &face, &intersection) == 0) return;
        Cell(&face, 0x54) = 0;
        Byte(&face, 0x50) = 0;
        FaceNormalTowardStart(segment, face);
        if (WorldFaceIsNearer()) PublishFace(output, face);
    }
    void ReleaseBarriers() {
        const unsigned begin = barriers.begin;
        bool allocated = begin != 0;
        asm volatile("" : "+q"(allocated) : : "memory");
        armed = false;
        asm volatile("" : : : "memory");
        if (allocated) {
            const unsigned bytes = (barriers.capacity - begin) & ~3u;
            memory::FastMem::Global().Free(reinterpret_cast<void*>(begin), bytes, nullptr);
        }
    }
    __attribute__((noipa, force_align_arg_pointer)) static void Run(void* payload) {
        auto& query = *static_cast<SegmentQuery*>(payload);
        if (!query.PrepareSegment()) return;
        query.CollectBarriers();
        query.TestWorldFace();
        query.ReleaseBarriers();
        query.reply = Byte(query.output, 0x51) != 0 ? 1 : 0; // Full EAX, not just AL.
    }
    __attribute__((noipa, force_align_arg_pointer)) static void Unwind(void* payload) {
        auto& query = *static_cast<SegmentQuery*>(payload);
        if (query.armed) {
            query.armed = false;
            asm volatile("" : : : "memory");
            CodeAt<Release>(0x0077d3c0u)(&query.barriers);
        }
    }
};

__attribute__((noipa, force_align_arg_pointer))
int WCollisionMgr::QueryBorrowed(void* owner, void* original) {
    asm volatile("" : "+r"(owner) : : "memory");
    SegmentQuery query(owner, *static_cast<QueryArguments*>(original));
    platform::RunWithRuntimeCleanup(&SegmentQuery::Run, &SegmentQuery::Unwind, &query);
    return query.reply;
}
__attribute__((naked)) int NFS_THISCALL
WCollisionMgr::CheckSegment(void*, const float*, void*, unsigned) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "leal 8(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12"
        : : "i"(&QueryBorrowed) : "memory");
}

__attribute__((force_align_arg_pointer)) unsigned char NFS_STDCALL
WCollisionMgr::HeightAtPoint(const float* point, float* height, float* normal) {
    // All three pointers are held before the quick callback; ECX is not an input.
    asm volatile("" : "+r"(height), "+r"(point), "+r"(normal) : : "memory");
    if (CodeAt<QuickHeight>(0x007897c0u)(point, height, normal) != 0) return 1;
    Segment segment;
    unsigned originalY;
    asm volatile(
        "movl 4(%%esi), %%ecx\n\tmovl 0(%%esi), %%eax\n\tmovl 8(%%esi), %%edx\n\t"
        "movl %%ecx, 4(%%edi)\n\tflds 4(%%edi)\n\tfsubs %[lower]\n\t"
        "movl %%ecx, 20(%%edi)\n\tmovl %%ecx, %[y]\n\t"
        "fstps 4(%%edi)\n\tflds 20(%%edi)\n\tfadds %[upper]\n\t"
        "movl %%eax, 16(%%edi)\n\tfstps 20(%%edi)\n\t"
        "movl %%edx, 24(%%edi)\n\tmovl $0x3f800000, 28(%%edi)\n\t"
        "movl %%eax, 0(%%edi)\n\tmovl %%edx, 8(%%edi)\n\tmovl $0x3f800000, 12(%%edi)"
        : [y] "=m"(originalY)
        : "S"(point), "D"(&segment), [lower] "m"(Constant(NFS_AT(earlySharedFloatTwo))),
          [upper] "m"(Constant(NFS_AT(sharedMillisecondsPerSecond)))
        : "eax", "ecx", "edx", "memory", "st");
    CollisionInfo collision;
    Construct_4048c0(&collision);
    unsigned manager[2];
    Cell(manager, 0) = 0;
    Cell(manager, 4) = 3;
    CheckSegment(manager, reinterpret_cast<const float*>(&segment), &collision, 1);
    if (Byte(&collision, 0x51) != 1) return 0;
    Cell(height) = Cell(&collision, 4);
    if (normal != nullptr) {
        // Native samples all three raw normal words before the first store.
        const unsigned x = Cell(&collision, 0x10);
        const unsigned y = Cell(&collision, 0x14);
        const unsigned z = Cell(&collision, 0x18);
        asm volatile("" : : "r"(x), "r"(y), "r"(z) : "memory");
        Cell(normal, 0) = x;
        Cell(normal, 4) = y;
        Cell(normal, 8) = z;
    }
    return 1;
}
}  // namespace nfs::world

NFS_BIND_CODE(0x007854B0, nfs::world::WCollisionMgr::CheckSegment);
NFS_DIAGNOSTIC_CODE(0x007854B0, nfs::world::WCollisionMgr::CheckSegment);
NFS_BIND_CODE(0x00789870, nfs::world::WCollisionMgr::HeightAtPoint);
NFS_DIAGNOSTIC_CODE(0x00789870, nfs::world::WCollisionMgr::HeightAtPoint);

#else
#include "game/world/collision/wcollisionmgr.h"
namespace nfs::world {
int WCollisionMgr::CheckSegment(void* self,const float* segment,void* info,unsigned flags) {
    auto& owner=*static_cast<WCollisionMgr*>(self);owner.field_4=flags;owner.field_4=3;
    const bool hit=CheckWorldSegment(owner.scene,owner.filter,segment,*static_cast<CollisionContact*>(info),flags);
    owner.field_4=3;return hit?1:0;
}
unsigned char WCollisionMgr::HeightAtPoint(const WorldQueryScene& scene,const float* point,float* height,float* normal) {return WorldHeightAtPoint(scene,point,height,normal);}
}
#endif
