#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/ai/original_data/objects.h"
#include "game/ai/pursuit/box_in_formation_internal.h"
#include "game/attrib/formations/pursuitformation.h"
#include "game/containers/record_sequence32.h"
#include "platform/runtime_cleanup.h"
#include "game/attrib/original_data/objects.h"

namespace nfs { unsigned HashString(const char*); }
namespace nfs::attrib {
void* NFS_THISCALL Construct_43f120(void*);
void* NFS_THISCALL GetValuePtr(void*, unsigned, int);
void* DefaultValuePtr(unsigned);
}
namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::ai {
using namespace box_formation_detail;

namespace {
unsigned ReadAttribute(void* owner, unsigned key) {
    void* value = attrib::GetValuePtr(owner, key, 0);
    if (value == nullptr) value = attrib::DefaultValuePtr(4);
    return *static_cast<const volatile Word*>(value);
}
void SetOffset(BoxFormationPoint& point, unsigned x, unsigned y, unsigned z) {
    StoreWord(point.offset[0], x);
    StoreWord(point.offset[1], y);
    StoreWord(point.offset[2], z);
}
void FinishPoint(BoxFormationPoints& points, BoxFormationPoint& point, unsigned mode) {
    const unsigned goal = ::nfs::HashString(
        reinterpret_cast<const char*>(NFS_AT(rdata_00892F00)));
    point.mode = mode;
    point.goal = goal;
    points.Append(point);
}
}

void BoxFormationPoints::Append(const BoxFormationPoint& point) {
    // Existing vector specialization, thiscall/RET4, one borrowed 32-byte record.
    reinterpret_cast<containers::RecordSequence32*>(this)->Append(&point);
}

void BoxInFormation::ReadTuning(void* provider) {
    auto* const record = static_cast<ProviderRecord*>(
        TableOf<ProviderTable>(provider).record(provider));
    auto* const holder = static_cast<AttributeHolder*>(record->holder);
    void* owner = nullptr;
    if (holder != nullptr) {
        void* const entry = stl::SortedFindValue8(holder->entries, CodeAddress(0x004037e0u));
        if (entry != nullptr) owner = TableOf<EntryTable>(entry).attributes(entry);
    }
    if (owner != nullptr) {
        StoreWord(shapeBlend, ReadAttribute(owner, 0x67a15750u));
        StoreWord(finisherTime, ReadAttribute(owner, 0x858b1097u));
    } else {
        StoreWord(shapeBlend, 0x3f000000u);
        StoreWord(finisherTime, 0x40000000u);
    }
}

void BoxInFormation::BuildPoints(volatile unsigned& providerOrZero) {
    volatile unsigned scaleWord;
    const long double initialShape = shapeBlend;
    const long double scaledShape = initialShape * Constant(NFS_AT(earlySharedFloatHalf));
    Round(scaleWord, Constant(NFS_AT(sharedFloat0p7)) - scaledShape);
    const long double scale = Float(scaleWord);
    Round(providerOrZero, scale * Constant(NFS_AT(sharedFloatZero)));
    BoxFormationPoint point;

    SetOffset(point, 0u, 0u, 0x41600000u);
    StoreWord(point.reach[0], providerOrZero);
    StoreWord(point.reach[1], providerOrZero);
    const long double currentShape = shapeBlend;
    const long double depth = currentShape * Constant(NFS_AT(earlySharedFloatFive));
    Round(point.reach[2], Constant(NFS_AT(earlySharedFloatTwo)) - depth);
    FinishPoint(points, point, 1);

    // Later records reread the actual reused formal after each Append callback.
    const unsigned secondZero = providerOrZero;
    SetOffset(point, 0xc0600000u, 0u, 0u);
    Round(point.reach[0], scale * Constant(NFS_AT(boxInLeftReachScale)));
    StoreWord(point.reach[1], secondZero);
    StoreWord(point.reach[2], secondZero);
    FinishPoint(points, point, 2);

    const unsigned thirdZero = providerOrZero;
    SetOffset(point, 0x40600000u, 0u, 0u);
    Round(point.reach[0], scale * Constant(NFS_AT(pursuitFormationReachScale)));
    StoreWord(point.reach[1], thirdZero);
    StoreWord(point.reach[2], thirdZero);
    FinishPoint(points, point, 2);

    const unsigned fourthZero = providerOrZero;
    SetOffset(point, 0u, 0u, 0xc0f00000u);
    StoreWord(point.reach[0], fourthZero);
    StoreWord(point.reach[1], fourthZero);
    Round(point.reach[2], scale * Constant(NFS_AT(boxInRearReachScale)));
    FinishPoint(points, point, 4);
}

struct BoxInFormation::Construction {
    BoxInFormation* owner;
    volatile unsigned* arguments;
    volatile bool baseCredit;
};
void BoxInFormation::RunConstruction(void* payload) {
    auto& construction = *static_cast<Construction*>(payload);
    BoxInFormation& owner = *construction.owner;
    attrib::Construct_43f120(&owner);
    owner.table = reinterpret_cast<const void*>(NFS_AT(rdata_00892F0C));
    construction.baseCredit = true;
    owner.ReadTuning(reinterpret_cast<void*>(construction.arguments[1]));
    owner.BuildPoints(construction.arguments[1]);
    owner.selectionLimit = 4;
    owner.count = 2;
    owner.tighteningEnabled = 1;
    construction.baseCredit = false;
}
void BoxInFormation::ReleaseConstruction(void* payload) {
    auto& construction = *static_cast<Construction*>(payload);
    if (construction.baseCredit) {
        construction.baseCredit = false;
        reinterpret_cast<attrib::PursuitFormation*>(construction.owner)->Destroy();
    }
}
BoxInFormation* BoxInFormation::ExecuteConstruction(BoxInFormation* owner,
                                                   volatile unsigned* arguments) {
    Construction construction{owner, arguments, false};
    platform::RunWithRuntimeCleanup(RunConstruction, ReleaseConstruction, &construction);
    return owner;
}
}  // namespace nfs::ai
