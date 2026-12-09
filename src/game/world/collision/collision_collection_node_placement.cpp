#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/attrib/collections/shared_surface_storage.h"
#include "game/world/collision/collisiongeometry_collection.h"
#include "game/math/transforms/identity_transform.h"
#include "game/math/vectors/vector_constants.h"
#include "game/attrib/collections/collection_handle.h"
#include "core/hook.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "game/math/transforms/transform.h"
#include <cstddef>

// Existing immediate providers; their algorithms are outside node placement.
namespace nfs::math { void InvertRigidTransformInPlace(void* matrix); }

namespace nfs::world {
struct __attribute__((may_alias)) CollisionGeometryNode {
    volatile short orientation[4];
    volatile short offset[3];
    union {
        volatile unsigned short flags;
        struct { volatile unsigned char lowFlags; unsigned char highFlags; };
    };
    volatile short dimensions[3];
    unsigned char unknown16[10];
    volatile unsigned radius;
    volatile unsigned surfaceKey;
    volatile unsigned name;
    unsigned char unknown2c[4];
};
static_assert(offsetof(CollisionGeometryNode, offset) == 8);
static_assert(offsetof(CollisionGeometryNode, flags) == 0x0e);
static_assert(offsetof(CollisionGeometryNode, dimensions) == 0x10);
static_assert(offsetof(CollisionGeometryNode, radius) == 0x20);
static_assert(offsetof(CollisionGeometryNode, surfaceKey) == 0x24);
static_assert(offsetof(CollisionGeometryNode, name) == 0x28);
static_assert(sizeof(CollisionGeometryNode) == 0x30);
struct __attribute__((may_alias)) CollisionNodeArguments {
    void* volatile bounds;
    CollisionGeometryNode* volatile node;
    void* volatile fallback;
    union {
        volatile unsigned expandWord;
        struct { volatile unsigned char expand; unsigned char padding[3]; };
    };
};
static_assert(offsetof(CollisionNodeArguments, node) == 4);
static_assert(offsetof(CollisionNodeArguments, fallback) == 8);
static_assert(offsetof(CollisionNodeArguments, expand) == 12);
static_assert(sizeof(CollisionNodeArguments) == 16);

namespace {
using AliasWord = unsigned __attribute__((may_alias));
using LookupFn = void*(const void*);
using SetFn = void NFS_THISCALL(void*, void*);
using TransformFn = void(const void*, const void*, void*);
using PrimitiveFn = bool NFS_THISCALL(void*, unsigned, const void*, unsigned,
                                     const void*, const void*, const void*, unsigned);
using MeshFn = bool NFS_THISCALL(void*, unsigned, const void*, int,
                                const void*, unsigned, unsigned);

template <class T> T Read(const void* base, unsigned offset = 0) {
    static_assert(sizeof(T) == sizeof(unsigned));
    const unsigned bits = *reinterpret_cast<const volatile AliasWord*>(
        static_cast<const unsigned char*>(base) + offset);
    T value;
    __builtin_memcpy(&value, &bits, sizeof(value));
    return value;
}
volatile AliasWord& Bits(float& value) { return *reinterpret_cast<volatile AliasWord*>(&value); }
const volatile float& Scale(unsigned address) { return *reinterpret_cast<const volatile float*>(address); }
inline __attribute__((always_inline)) long double LoadInteger(int value) {
    long double result;
    asm volatile("fildl %1" : "=t"(result) : "m"(value) : "memory");
    return result;
}
inline __attribute__((always_inline)) long double ScaleWide(long double value, const volatile float& scale) {
    asm volatile("fmuls %1" : "+t"(value) : "m"(scale) : "memory");
    return value;
}
inline __attribute__((always_inline)) void PublishFloat(float& output, long double value) {
    asm volatile("fstps %0" : "=m"(output) : "t"(value) : "st", "memory");
}
inline __attribute__((always_inline)) void ScaleAndPublish(float& output, long double value,
                                                         const volatile float& scale) {
    asm volatile("fmuls %2\n\tfstps %0" : "=m"(output)
                 : "t"(value), "m"(scale) : "st", "memory");
}

struct HandleCredit {
    nfs::attrib::CollectionHandle handle;
    volatile bool armed = false;
    void ReleaseIfArmed() {
        if (!armed) return;
        armed = false;
        asm volatile("" ::: "memory");
        handle.Release();
    }
    void ReleaseNormal() { armed = false; handle.Release(); }
};
// Native unwind actions 87A610/87A61B tail to4690B0, whose accepted relay
// delegates to HandleRelease just like normal45A430. Credits remain separate.
__attribute__((force_align_arg_pointer)) bool
PlaceIncoming(Collection* owner, CollisionNodeArguments* original) {
    return owner->AddNode(*original);
}
}  // namespace

struct Collection::NodePlacement {
    Collection* owner;
    CollisionNodeArguments& original;
    CollisionGeometryNode* node;
    HandleCredit instance;
    HandleCredit surface;
    float dimensions[3];
    float offset[3];
    float orientation[4];
    unsigned matrix[16];
    unsigned cloud[64];
    unsigned point[4];
    void* fallback;
    attrib::Collection* fallbackCollection;
    void* bounds;
    bool accepted = false;

    NodePlacement(Collection* heldOwner, CollisionNodeArguments& input)
        : owner(heldOwner), original(input), node(input.node) {}

    volatile AliasWord& PointWord(unsigned index) {
        return *reinterpret_cast<volatile AliasWord*>(&point[index]);
    }
    void CopyIdentity() {
        auto* output = reinterpret_cast<volatile AliasWord*>(matrix);
        const auto* source = reinterpret_cast<const volatile AliasWord*>(::nfs::math::IdentityTransform());
        for (unsigned i = 0; i != 16; ++i) output[i] = source[i];
    }
    void DecodePackedGeometry() {
        const auto& sizeScale = Scale(NFS_AT(earlySharedFloat0p001));
        const auto& turnScale = Scale(NFS_AT(sharedSigned16NormalizationScale));
        const int sizeX = node->dimensions[0];
        const int sizeZ = node->dimensions[2];
        const int offsetX = node->offset[0];
        const long double sizeXWide = LoadInteger(sizeX);
        const int sizeY = node->dimensions[1];
        ScaleAndPublish(dimensions[0], sizeXWide, sizeScale);
        const int offsetY = node->offset[1];
        const long double sizeYWide = LoadInteger(sizeY);
        const int offsetZ = node->offset[2];
        ScaleAndPublish(dimensions[1], sizeYWide, sizeScale);
        const long double sizeZWide = LoadInteger(sizeZ);
        const int rotationX = node->orientation[0];
        ScaleAndPublish(dimensions[2], sizeZWide, sizeScale);
        const long double offsetXWide = LoadInteger(offsetX);
        const int rotationY = node->orientation[1];
        ScaleAndPublish(offset[0], offsetXWide, sizeScale);
        const long double offsetYWide = LoadInteger(offsetY);
        const int rotationZ = node->orientation[2];
        ScaleAndPublish(offset[1], offsetYWide, sizeScale);
        const long double offsetZWide = LoadInteger(offsetZ);
        const int rotationW = node->orientation[3];
        ScaleAndPublish(offset[2], offsetZWide, sizeScale);
        const long double rotationXWide = LoadInteger(rotationX);
        CopyIdentity();
        ScaleAndPublish(orientation[0], rotationXWide, turnScale);
        const long double rotationYWide = ScaleWide(LoadInteger(rotationY), turnScale);
        fallback = original.fallback;
        PublishFloat(orientation[1], rotationYWide);
        const long double rotationZWide = LoadInteger(rotationZ);
        fallbackCollection = Read<attrib::Collection*>(fallback, 4);
        ScaleAndPublish(orientation[2], rotationZWide, turnScale);
        ScaleAndPublish(orientation[3], LoadInteger(rotationW), turnScale);
    }
    void BindSurface() {
        attrib::CollectionHandle::BindSurfaceCollection(&instance.handle, fallbackCollection, 0u, nullptr);
        const unsigned surfaceKey = node->surfaceKey;
        instance.armed = true;
        if (surfaceKey == 0) return;
        void* selected = CodeAt<LookupFn>(0x006e95e0)(const_cast<unsigned*>(&node->surfaceKey));
        auto* built = attrib::CollectionHandle::BindSurfaceOrFallback(
            &surface.handle, static_cast<attrib::Collection*>(selected));
        void* collection = Read<void*>(built, 4);
        surface.armed = true;
        CodeAt<SetFn>(0x0045a760)(&instance.handle, collection);
        surface.ReleaseNormal();
        if (Read<void*>(&instance.handle, 4) == Read<void*>(reinterpret_cast<void*>(::nfs::attrib::SharedSurfaceHandleAddress()), 4)) {
            CodeAt<SetFn>(0x0045a760)(&instance.handle, Read<void*>(fallback, 4));
        }
    }
    void ResetPlacementToIdentity() {
        const unsigned x = ::nfs::math::vectorConstants.ReadZeroVectorBits(0);
        const unsigned y = ::nfs::math::vectorConstants.ReadZeroVectorBits(1);
        const unsigned z = ::nfs::math::vectorConstants.ReadZeroVectorBits(2);
        Bits(offset[0]) = x;
        const unsigned qx = ::nfs::math::vectorConstants.ReadIdentityQuaternionWord(0);
        Bits(offset[1]) = y;
        const unsigned qy = ::nfs::math::vectorConstants.ReadIdentityQuaternionWord(1);
        Bits(offset[2]) = z;
        const unsigned qz = ::nfs::math::vectorConstants.ReadIdentityQuaternionWord(2);
        Bits(orientation[0]) = qx;
        const unsigned qw = ::nfs::math::vectorConstants.ReadIdentityQuaternionWord(3);
        Bits(orientation[1]) = qy;
        Bits(orientation[2]) = qz;
        Bits(orientation[3]) = qw;
    }
    bool PrepareCoordinateFrame() {
        const unsigned char expand = original.expand;
        if (expand == 1) return (node->lowFlags & 0x20u) == 0;
        if (expand != 0) return true;
        ::nfs::math::QuaternionToAffine(orientation, matrix);
        // Native retains Y before X, then publishes Y/X/Z into row3.
        const unsigned y = Bits(offset[1]);
        const unsigned x = Bits(offset[0]);
        const unsigned z = Bits(offset[2]);
        PointWord(1) = y;
        matrix[13] = y;
        PointWord(0) = x;
        matrix[12] = x;
        PointWord(3) = 0x3f800000u;
        const unsigned one = PointWord(3);
        PointWord(2) = z;
        matrix[14] = z;
        matrix[15] = one;
        nfs::math::InvertRigidTransformInPlace(matrix);
        ResetPlacementToIdentity();
        return true;
    }
    void OfferPrimitive() {
        const unsigned flags = node->flags;
        bounds = original.bounds;
        if ((flags & 0x0eu) == 0) return;
        const unsigned radius = node->radius;
        const unsigned name = node->name;
        auto* table = Read<void*>(bounds);
        if (Read<PrimitiveFn*>(table, 8)(bounds, name, dimensions, radius,
                offset, &instance.handle, orientation, flags)) accepted = true;
    }
    void TransformCloud(const unsigned* source, int count) {
        unsigned* output = cloud;
        for (int left = count; left != 0; --left) {
            const unsigned x = Read<unsigned>(source);
            const unsigned y = Read<unsigned>(source, 4);
            PointWord(0) = x;
            const unsigned z = Read<unsigned>(source, 8);
            const unsigned w = Read<unsigned>(source, 12);
            PointWord(1) = y;
            PointWord(2) = z;
            PointWord(3) = w;
            PointWord(3) = 0x3f800000u;
            CodeAt<TransformFn>(0x004fa510)(point, matrix, output);
            source += 4;
            output += 4;
        }
    }
    void OfferPointCloud() {
        if ((node->lowFlags & 0x10u) == 0) return;
        void* points = Collection::FindPointCloudEntry(owner, node);
        if (points == nullptr) return;
        const int count = Read<int>(points);
        if (count <= 0) return;
        const unsigned char expand = original.expand;
        const void* offered;
        unsigned flags;
        unsigned persistent;
        if (expand == 0) {
            TransformCloud(Read<const unsigned*>(points, 12), count);
            flags = node->flags;
            offered = cloud;
            persistent = 0;
        } else {
            flags = node->flags;
            offered = Read<const void*>(points, 12);
            persistent = 1;
        }
        const unsigned name = node->name;
        auto* table = Read<void*>(bounds);
        Read<MeshFn*>(table, 12)(bounds, name, offered, count, &instance.handle, flags, persistent);
        accepted = true; // Native ignores the mesh callback's boolean reply.
    }
    __attribute__((noipa, force_align_arg_pointer))
    static void Run(void* payload) {
        auto& placement = *static_cast<NodePlacement*>(payload);
        placement.DecodePackedGeometry();
        placement.BindSurface();
        if (!placement.PrepareCoordinateFrame()) {
            placement.instance.ReleaseNormal();
            return;
        }
        placement.OfferPrimitive();
        placement.OfferPointCloud();
        placement.instance.ReleaseNormal();
    }
    __attribute__((noipa, force_align_arg_pointer))
    static void ReleaseOne(void* payload) {
        auto& placement = *static_cast<NodePlacement*>(payload);
        if (placement.surface.armed) placement.surface.ReleaseIfArmed();
        else placement.instance.ReleaseIfArmed();
    }
    __attribute__((noipa, force_align_arg_pointer))
    static void Unwind(void* payload) {
        auto& placement = *static_cast<NodePlacement*>(payload);
        // FunctionInfo8DDAE8: state1 surface, then state0 instance.
        // Each release disarms first. The nested cleanup continues with the
        // remaining credit even if the selected release itself unwinds.
        if (placement.surface.armed || placement.instance.armed)
            platform::RunWithRuntimeCleanup(&ReleaseOne, &Unwind, payload);
    }
};

bool Collection::AddNode(CollisionNodeArguments& original) {
    Collection* held = this;
    asm volatile("" : "+r"(held) : : "memory");
    NodePlacement placement(held, original);
    platform::RunWithRuntimeCleanup(&NodePlacement::Run,
                                    &NodePlacement::Unwind, &placement);
    return placement.accepted;
}

__attribute__((naked)) bool NFS_THISCALL
Collection::AddNodeEntry(void*, void*, void*, void*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $16"
                 : : "i"(&PlaceIncoming) : "memory");
}
}  // namespace nfs::world

NFS_BIND_CODE(0x0066A890, nfs::world::Collection::AddNodeEntry);
NFS_DIAGNOSTIC_CODE(0x0066A890, nfs::world::Collection::AddNodeEntry);
