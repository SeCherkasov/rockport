#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/world/original_data/world_object_slots.h"
#include "game/array/element_lifetime.h"
#include "core/original_data/location.h"
#include "game/car/render/car_render_conn.h"
#include "game/world/render/vehicle_fragment_connection.h"
#include "game/world/render/world_model.h"
#include "game/math/transforms/transform.h"
#include "game/memory/runtime_memory.h"
#include "game/memory/pools/slotpool.h"
#include "core/fill.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void CopyMatrix4x4_444fe0(void*, const void*);
void InvertRigidTransformInPlace(void*);
void PermuteMatrixAxes(float*, const float*);
void* MakePoint_4011c0(void*, const void*, unsigned);
}
namespace nfs::sweep06 {
void* NFS_THISCALL UCrc32_UCrc32(void*, const char*);
}
namespace nfs::sweep23 { void* NFS_THISCALL FindEntry_66a780(void*, void*); }
namespace nfs::dead {
template<unsigned Offset, auto Scale>
void NFS_THISCALL ExpandThreeShorts(void*, float*);
}
namespace nfs::world {
void* FindByField30_744d40(void*);
void* Lookup_6813b0(unsigned);
void* eMulMatrix(void*, const void*, const void*);
namespace {
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
void* Bytes(void* base, unsigned offset) { return static_cast<unsigned char*>(base) + offset; }
float Constant(unsigned address) { return *reinterpret_cast<const float*>(address); }
void NFS_THISCALL InitializeReplacement(void* storage) {
    auto* entry = static_cast<unsigned volatile*>(storage);
    entry[0] = 0;
    entry[1] = 0;
    entry[2] = 0xffffffffu;
}
constexpr auto kNameTable = NFS_DATA_LOCATION(bss_009B09D8);
constexpr auto kScale = NFS_DATA_LOCATION(sharedSigned16NormalizationScale);
}
struct VehicleFragmentConnection::ModelFrame {
    VehicleFragmentConnection* owner;
    void* allocated;
    volatile int stage = -1;
};
void VehicleFragmentConnection::ReleaseModelFrame(void* payload) {
    auto& frame = *static_cast<ModelFrame*>(payload);
    const int stage = frame.stage;
    if (stage < 0) return;
    frame.stage = -1;
    void* const held = frame.allocated;
    if (stage == 0) memory::runtime::Release(held);
    else memory::ObjPool::ReleaseObjectTo(reinterpret_cast<memory::ObjPool*>(WorldModelPool()), held);
}
void VehicleFragmentConnection::RunModelFrame(void* payload) {
    UpdateModelFrame(payload);
    static_cast<ModelFrame*>(payload)->stage = -1;
}
void VehicleFragmentConnection::UpdateModel() {
    ModelFrame frame;
    frame.owner = this;
    platform::RunWithRuntimeCleanup(RunModelFrame, ReleaseModelFrame, &frame);
}
void VehicleFragmentConnection::UpdateModelFrame(void* payload) {
    auto& frame = *static_cast<ModelFrame*>(payload);
    auto* const owner = frame.owner;
    if (owner->partColumn == -1) {
        return;
    }
    if (owner->reference.record == nullptr) {
        return;
    }
    void* const sourceOwner = owner->ownerSource;
    if (sourceOwner == nullptr) {
        return;
    }

    if (owner->resolvedPart == 0u) {
        void* const conn = FindByField30_744d40(sourceOwner);
        if (conn == nullptr) {
            return;
        }
        if (At<int>(conn, 0x28u) < 2) {
            return;
        }
        void* const source = At<void*>(conn, 0x44u);

        if (owner->replacementTable == nullptr) {
            void* const block = memory::runtime::Allocate(0x36cu);
            frame.allocated = block;
            frame.stage = 0;
            if (block != nullptr) {
                ::nfs::array::ForEachStridedElement(block, 0xcu, 0x49, InitializeReplacement);
            }
            owner->replacementTable = block;
            // 0xDB words, which is the 0x36C the block was taken for.
            ::nfs::CopyBlock(block, Bytes(source, 0x23cu), 0x36cu);
            frame.stage = -1;
        }
        if (owner->extraData == nullptr) {
            owner->extraData = At<void*>(source, 0xd8u);
        }

        owner->resolvedPart = car::FindVehicleRenderPart(
            static_cast<car::CarRenderConn*>(conn), owner->partColumn);

        unsigned key = 0u;
        sweep06::UCrc32_UCrc32(
            &key, reinterpret_cast<const char*>(
                      Global<unsigned char*>(NFS_LOCATION_ADDRESS(kNameTable)) +
                      At<unsigned>(conn, 0x2cu) * 0xd0u));
        void* const table = Lookup_6813b0(key);
        if (table != nullptr) {
            void* const entry = sweep23::FindEntry_66a780(
                table, owner->partKey);
            if (entry != nullptr) {
                float quaternion[4];
                for (unsigned index = 0; index < 4u; ++index) {
                    quaternion[index] =
                        static_cast<float>(At<short>(entry, index * 2u)) *
                        Constant(NFS_LOCATION_ADDRESS(kScale));
                }

                float pivot[3];
                dead::ExpandThreeShorts<0x18u, NFS_COPY_LOCATION(earlySharedFloat0p001)>(entry, pivot);

                alignas(4) unsigned char affine[0x40];
                math::QuaternionToAffine(quaternion, affine);

                alignas(4) unsigned char point[0x10];
                void* const made = math::MakePoint_4011c0(
                    point, pivot, 0x3f800000u);
                // Four words, not four floats: the original moves them with
                // `mov`, and a signalling pattern through the coprocessor
                // would not come out the same.
                for (unsigned index = 0; index < 4u; ++index) {
                    __builtin_memcpy(affine + 0x30u + index * 4u,
                                     static_cast<unsigned char*>(made) +
                                         index * 4u,
                                     4u);
                }

                math::InvertRigidTransformInPlace(affine);
                math::PermuteMatrixAxes(
                    owner->localTransform,
                    reinterpret_cast<const float*>(affine));
            }
        }

        if (owner->resolvedPart == 0u) {
            owner->partColumn = -1;
            return;
        }
    }

    math::CopyMatrix4x4_444fe0(owner->worldTransform, owner->reference.record);
    alignas(4) unsigned char product[0x40];
    eMulMatrix(product, owner->localTransform, owner->worldTransform);

    WorldModel* const standing = owner->model;
    if (standing != nullptr) {
        standing->hasTransform = 1u;
        WorldModel* const current = owner->model;
        current->SetMatrix(product);
        return;
    }

    void* model = static_cast<memory::SlotPool*>(
        Global<void* volatile>(NFS_AT(worldModelPool)))->Allocate();
    frame.allocated = model;
    frame.stage = 1;
    if (model != nullptr) {
        const unsigned part = owner->resolvedPart;
        const void* matrix = product;
        const unsigned flags = 1;
        model = WorldModel::InitializeFromName(model, part, matrix, flags);
    }
    void* const replacement = owner->replacementTable;
    frame.stage = -1;
    owner->model = static_cast<WorldModel*>(model);
    if (replacement != nullptr) {
        const unsigned replacementCount = 0x49u;
        static_cast<WorldModel*>(model)->AttachReplacementTextureTable(
            replacement, replacementCount);
    }

    void* const extra = owner->extraData;
    if (extra == nullptr) {
        return;
    }
    WorldModel* const built = owner->model;
    *reinterpret_cast<volatile unsigned*>(&built->unknown80) =
        reinterpret_cast<unsigned>(extra);
    *reinterpret_cast<volatile unsigned*>(&built->unknown84) = 0xd6d6080au;
}

}  // namespace nfs::world
