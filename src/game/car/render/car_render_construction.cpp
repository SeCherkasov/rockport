#include "core/original_data/shared/audio_frontend_mixed_scalars.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/simulation_dispatch_tables.h"
#include "core/original_data/shared/unit_conversion_data.h"
#include "core/original_data/shared/pure_virtual_dispatch.h"
#include "game/car/original_data/car_resource_slots.h"
#include "game/attrib/vehicle/junkman_slot_operations.h"
#include "game/math/vectors/vector_constants.h"
#include "core/original_data/location.h"
#include "game/car/render/car_render_record_catalog.h"
#include "game/car/legacy/tirestate.h"
#include "game/world/vehicles/vehiclerenderconn.h"
#include "game/car/render/car_render_conn.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/memory/pools/fast_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
struct Bind_7327e0; struct Bind_4ab1c0; struct Bind_736da0;
struct Bind_407510;
template<class T> CollectionHandle* NFS_THISCALL HandleBind(CollectionHandle*, void*, unsigned, void*);
}
namespace nfs::stl { void NFS_THISCALL ClearDestroying_754510(void*); }
namespace nfs::math {
template <unsigned, unsigned, unsigned, unsigned, auto, auto, auto>
float CombineTableEntries(void*, unsigned char);
}

namespace nfs::car {
struct __attribute__((may_alias)) CarCreationDescription {
    unsigned unk_00;
    volatile unsigned nameHash;
    void* volatile target;
    volatile unsigned kind;
    void* volatile record;
    volatile unsigned collectionKey;
    volatile unsigned char flags;
};
struct __attribute__((may_alias)) CarCreationArguments {
    void* volatile request;
    volatile unsigned index;
    CarCreationDescription* volatile description;
};
static_assert(sizeof(CarCreationArguments) == 12);
static_assert(offsetof(CarCreationDescription, collectionKey) == 0x14);

namespace {
using CreationWord = unsigned __attribute__((may_alias));
struct __attribute__((may_alias)) CreationPose {
    unsigned char unk_00[0x70];
    volatile unsigned secondaryTable;
    void* volatile wheelServices[4];
    unsigned char unk_84[0xc];
    volatile unsigned wheelProfiles[4][4];
    volatile float wheelBounds[4];
    volatile float wheelHalfWidths[4];
    attrib::CollectionHandle baseAttributes;
    attrib::CollectionHandle renderAttributes;
    attrib::CollectionHandle wheelAttributes;
    unsigned char unk_12c[0x204];
    volatile unsigned identity[16];
    volatile unsigned rollChannels[2];
    volatile unsigned orientationChannels[3][3];
    volatile unsigned springChannels[6];
};
static_assert(offsetof(CreationPose, baseAttributes) == 0xf0);
static_assert(offsetof(CreationPose, wheelAttributes) == 0x118);
static_assert(offsetof(CreationPose, identity) == 0x330);
static_assert(offsetof(CreationPose, springChannels) == 0x39c);
CreationPose& Pose(CarRenderConn* owner) { return *reinterpret_cast<CreationPose*>(owner); }
unsigned Raw(const void* p) { return *static_cast<const volatile CreationWord*>(p); }
void Clear(void* p, unsigned offset) {
    *reinterpret_cast<volatile CreationWord*>(static_cast<unsigned char*>(p) + offset) = 0;
}
template<class T> T* Held(T* p) { asm volatile("" : "+r"(p) : : "memory"); return p; }

// Preserve the unrounded ST0 reply through FMUL and the sole destination FST32.
// The existing provider is intentionally reused; its public float return must
// not introduce a caller-side store/reload before native 75D643.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void PublishWheelHalfWidth(attrib::CollectionHandle* handle, unsigned flag, volatile float* output) {
    const float* half = reinterpret_cast<const float*>(NFS_AT(sharedGeneralHalf));
    asm volatile("mov %[handle],%%ecx; push %[flag]; push %%ecx; call %P[combine]; addl $8,%%esp;"
                 "mov %[half],%%edx; fmuls (%%edx); mov %[output],%%edx; fstps (%%edx)"
      : : [flag] "m"(flag), [handle] "m"(handle), [half] "m"(half), [output] "m"(output),
          [combine] "i"(&math::CombineTableEntries<8,0x28,0x40,0x30,NFS_COPY_LOCATION(earlySharedFloat0p01),
                                 NFS_COPY_LOCATION(sharedNumeric0p002), NFS_COPY_LOCATION(sharedInchesToMetres)>)
      : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
        "st(4)", "st(5)", "st(6)", "st(7)");
}
// Native FCOM/TEST41 chooses the floor for equal, less and unordered values.
void PublishWheelBound(const volatile unsigned& source, volatile float& output, volatile int* credit) {
    const float* floor = reinterpret_cast<const float*>(NFS_AT(earlySharedFloat0p1));
    asm volatile("mov %[floor],%%edx; flds %[source]; mov %[credit],%%eax; movl $5,(%%eax); fcoms (%%edx); fnstsw %%ax;"
                 "testb $0x41,%%ah; je 1f; fstp %%st(0); flds (%%edx); 1: fstps %[output]"
      : [output] "=m"(output) : [source] "m"(source), [floor] "m"(floor), [credit] "m"(credit)
      : "eax", "edx", "cc", "st", "memory");
}
}

struct CarRenderConstruction {
    CarRenderConn* owner;
    volatile CarCreationArguments* incoming;
    CarCreationDescription* description;
    attrib::CollectionHandle temporary;
    void* pendingWheel;
    volatile int credit;
};

void CarRenderConn::InitializeCreationDefaults(CarRenderConstruction& construction) {
    auto& pose = Pose(this);
    auto source = [](unsigned address) { return Raw(reinterpret_cast<const void*>(address)); };
    pose.rollChannels[0] = source(NFS_AT(rdata_008A2FAC));
    pose.rollChannels[1] = source(NFS_AT(rdata_008A2FB0));
    for (unsigned group = 0; group != 3; ++group) {
        pose.orientationChannels[group][0] = ::nfs::math::vectorConstants.ReadZeroVectorBits(0);
        pose.orientationChannels[group][1] = ::nfs::math::vectorConstants.ReadZeroVectorBits(1);
        pose.orientationChannels[group][2] = ::nfs::math::vectorConstants.ReadZeroVectorBits(2);
    }
    for (auto& channel : pose.springChannels) channel = 0;
    for (auto& flag : partFlags) flag = 0;
    for (unsigned offset = 0x3c8; offset != 0x3dc; offset += 4) Clear(this, offset);
    primaryAttachments.next = reinterpret_cast<CarAttachmentNode*>(&primaryAttachments);
    primaryAttachments.previous = reinterpret_cast<CarAttachmentNode*>(&primaryAttachments);
    secondaryAttachments.next = reinterpret_cast<CarAttachmentNode*>(&secondaryAttachments);
    secondaryAttachments.previous = reinterpret_cast<CarAttachmentNode*>(&secondaryAttachments);
    // The original description cell is first read after all three binds.
    construction.description = Held(construction.incoming->description);
    *reinterpret_cast<volatile CreationWord*>(reinterpret_cast<unsigned char*>(this) + 0x3f4) =
        construction.description->kind;
    weatherFlags = 0;
    for (unsigned cell = 0; cell != 16; ++cell)
        pose.identity[cell] = cell % 5 == 0 ? 0x3f800000u : 0;
}

void CarRenderConn::BindCreationCollections(CarRenderConstruction& construction) {
    auto& pose = Pose(this);
    construction.credit = 5;
    ::nfs::attrib::CollectionHandle::BindPhysicsVehicle(
        &construction.temporary, construction.description->collectionKey);
    construction.credit = 6;
    pose.renderAttributes.AssignFrom(construction.temporary);
    construction.credit = 5;
    construction.temporary.Release();
    void* reference = attrib::GetValuePtr(&pose.renderAttributes, 0xbd38d1cau, 0);
    if (!reference) reference = attrib::DefaultValuePtr(12);
    attrib::HandleBind<attrib::Bind_407510>(&construction.temporary, reference, 0, nullptr);
    construction.credit = 7;
    pose.wheelAttributes.AssignFrom(construction.temporary);
    construction.credit = 5;
    construction.temporary.Release();
}

void CarRenderConn::BuildWheelServices(CarRenderConstruction& construction) {
    auto& pose = Pose(this);
    Clear(this, 0x3e0);
    Clear(this, 0x3dc);
    for (unsigned wheel = 0; wheel != 4; ++wheel) {
        void* const block = memory::FastMem::Global().Allocate(0xf0, nullptr);
        construction.pendingWheel = block;
        construction.credit = 8;
        void* part = block ? TireState::Initialize(block) : nullptr;
        part = Held(part);
        pose.wheelServices[wheel] = part;
        const auto* profile = reinterpret_cast<const volatile CreationWord*>(
            attachmentProfile + 0x10 + wheel * 0x10);
        for (unsigned word = 0; word != 4; ++word)
            pose.wheelProfiles[wheel][word] = profile[word];
        PublishWheelBound(pose.wheelProfiles[wheel][3], pose.wheelBounds[wheel], &construction.credit);
        pose.wheelProfiles[wheel][3] = 0;
        // Original null allocation also reaches these stores; do not invent a
        // skip policy for the malformed path.
        Clear(part, 0x10); Clear(part, 0x14); Clear(part, 0x18); Clear(part, 0x1c);
        PublishWheelHalfWidth(&pose.wheelAttributes, wheel < 2, &pose.wheelHalfWidths[wheel]);
    }
}

void CarRenderConn::FinishCreation(volatile CarCreationArguments& incoming) {
    // Native reloads the actual description once here, then retains that
    // pointer across VehicleRenderConn::Load for the following flag update.
    auto* description = Held(incoming.description);
    *reinterpret_cast<volatile CreationWord*>(&attachmentSectorAngle) = 0x3e97e932u;
    void* record = description->record;
    const unsigned kind = description->kind;
    const unsigned setup = description->flags == 0;
    void* target = description->target;
    reinterpret_cast<world::VehicleRenderConn*>(this)->Load(
        target, static_cast<int>(kind), setup, record);
    if (description->kind == 0) weatherFlags |= 4u;
    else weatherFlags &= ~4u;
    const unsigned currentKind = Raw(reinterpret_cast<unsigned char*>(this) + 0x3f4);
    if (currentKind == 0 || currentKind == 2) {
        const unsigned named = attrib::JunkmanSlotOperations::ReadLevel(&Pose(this).renderAttributes, 4);
        const int other = attrib::JunkmanSlotOperations::ReadMaxLevel(&Pose(this).renderAttributes, 4);
        if (named != 0 || other == 0) weatherFlags |= 0x10u;
    }
}

void CarRenderConn::ConstructBody(void* payload) {
    auto& construction = *static_cast<CarRenderConstruction*>(payload);
    auto* const owner = Held(construction.owner);
    auto& pose = Pose(owner);
    const unsigned index = construction.incoming->index;
    void* request = construction.incoming->request;
    world::VehicleRenderConn::Initialize(owner, request, static_cast<int>(index));
    pose.secondaryTable = NFS_AT(sharedPureVirtualDispatch);
    construction.credit = 0;
    *reinterpret_cast<volatile CreationWord*>(owner) = NFS_AT(carRenderPrimaryDispatch);
    pose.secondaryTable = NFS_AT(carRenderSecondaryDispatch);
    attrib::HandleBind<attrib::Bind_7327e0>(&pose.baseAttributes, nullptr, 0, nullptr);
    construction.credit = 1;
    attrib::HandleBind<attrib::Bind_4ab1c0>(&pose.renderAttributes, nullptr, 0, nullptr);
    construction.credit = 2;
    attrib::HandleBind<attrib::Bind_736da0>(&pose.wheelAttributes, nullptr, 0, nullptr);
    owner->InitializeCreationDefaults(construction);
    owner->BindCreationCollections(construction);
    owner->BuildWheelServices(construction);
    owner->FinishCreation(*construction.incoming);
    // RuntimeCleanup also invokes the cleanup on normal completion.
    construction.credit = -1;
}

void CarRenderConn::ReleaseConstructionStage(void* payload) {
    auto& construction = *static_cast<CarRenderConstruction*>(payload);
    auto& pose = Pose(construction.owner);
    const int credit = construction.credit;
    construction.credit = credit >= 6 ? 5 : credit - 1;
    switch (credit) {
    case 8: memory::FastMem::ReleaseBlock(construction.pendingWheel, 0xf0); break;
    case 7: case 6: construction.temporary.Release(); break;
    case 5: stl::ClearDestroying_754510(&construction.owner->secondaryAttachments); break;
    case 4: stl::ClearDestroying_754510(&construction.owner->primaryAttachments); break;
    case 3: pose.wheelAttributes.Release(); break;
    case 2: pose.renderAttributes.Release(); break;
    case 1: pose.baseAttributes.Release(); break;
    case 0: reinterpret_cast<world::VehicleRenderConn*>(construction.owner)->Destroy(); break;
    }
}
void CarRenderConn::UnwindConstruction(void* payload) {
    auto& construction = *static_cast<CarRenderConstruction*>(payload);
    if (construction.credit < 0) return;
    // Map8E4F90: 8/7/6 -> 5, then rings -> handles -> base. Decrement
    // before each release and retain the remainder if a cleanup itself throws.
    platform::RunWithRuntimeCleanup(ReleaseConstructionStage, UnwindConstruction, payload);
}
CarRenderConn* CarRenderConn::InitializeIncoming(volatile CarCreationArguments& incoming) {
    CarRenderConstruction construction;
    construction.owner = Held(this);
    construction.incoming = &incoming;
    construction.credit = -1;
    platform::RunWithRuntimeCleanup(ConstructBody, UnwindConstruction, &construction);
    return this;
}
namespace {
__attribute__((noipa)) CarRenderConn* ConstructIncoming(
    CarRenderConn* owner, volatile CarCreationArguments* incoming) {
    return owner->InitializeIncoming(*incoming);
}
struct FactoryAllocation {
    void* block;
    void* request;
    CarCreationDescription* description;
    unsigned index;
    CarRenderConn* result;
    volatile bool owned;
};
void ConstructAllocated(void* payload) {
    auto& allocation = *static_cast<FactoryAllocation*>(payload);
    allocation.result = ConstructCarRenderConnection(static_cast<CarRenderConn*>(allocation.block),
        allocation.request, allocation.index, allocation.description);
    allocation.owned = false;
}
void ReleaseFailedAllocation(void* payload) {
    auto& allocation = *static_cast<FactoryAllocation*>(payload);
    if (!allocation.owned) return;
    allocation.owned = false;
    memory::FastMem::ReleaseBlock(allocation.block, 0x400);
}
}
__attribute__((naked, noipa)) CarRenderConn* NFS_THISCALL ConstructCarRenderConnection(
    CarRenderConn*, void*, unsigned, void*) {
    asm volatile("pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "leal 8(%%ebp),%%eax; pushl %%eax; pushl %%ecx;"
        "call %P[construct]; addl $8,%%esp; leave;"
        ".cfi_restore %%ebp; .cfi_def_cfa %%esp,4; ret $12"
        : : [construct] "i"(&ConstructIncoming) : "memory");
}
CarRenderConn* CreateCarRenderConnection(void* request) {
    auto* heldRequest = Held(request);
    auto* description = Held(*reinterpret_cast<CarCreationDescription* const volatile*>(
        static_cast<unsigned char*>(heldRequest) + 4));
    const unsigned index = CarRenderRecordCatalog::FindIndex(
        reinterpret_cast<void*>(NFS_AT(carPartTableCatalog)), description->nameHash);
    if (index == 0xffffffffu || static_cast<int>(index) >= 0x54) return nullptr;
    void* const block = memory::FastMem::Global().Allocate(0x400, nullptr);
    if (!block) return nullptr;
    FactoryAllocation allocation {block, heldRequest, description, index, nullptr, true};
    platform::RunWithRuntimeCleanup(ConstructAllocated, ReleaseFailedAllocation, &allocation);
    return allocation.result;
}
}  // namespace nfs::car
NFS_BIND_CODE(0x0075d320, nfs::car::ConstructCarRenderConnection);
NFS_DIAGNOSTIC_CODE(0x0075d320, nfs::car::ConstructCarRenderConnection);
NFS_BIND_CODE(0x0075e6c0, nfs::car::CreateCarRenderConnection);
NFS_DIAGNOSTIC_CODE(0x0075e6c0, nfs::car::CreateCarRenderConnection);
