#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/sim/world_update_name.h"
#include "core/hash.h"
#include "game/car/physics/model_lifetime.h"
#include "game/memory/pools/fast_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/sim/object.h"
#include "game/sim/legacy/sim_model.h"
#include "game/world/collision/wcollisionmgr.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/car/legacy/class_008a98d0.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"
#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::car {
void NFS_THISCALL Destruct_6b7720(void* self);
}  // namespace nfs::car
namespace nfs::sim {
}  // namespace nfs::sim
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::world {
}  // namespace nfs::world



// Build, Construct, Destroy, Ratio and others, zPhysics.obj.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

namespace {

// 0x005D59F0 UTL::COM::Object::_IList::Find -- thiscall, `ret 0x4`.
using Find66fe00Fn = void* NFS_THISCALL(void* list, unsigned key);

}  // namespace

namespace {

// Slot 0x4 of the 0x668390 interface -- thiscall, one word: answers
// st(0) and stores a second value through the pointer.
using Pair6702d0Fn = float NFS_THISCALL(void* self, float* other);
// Slot 0x4 of the object at +0xF4 -- thiscall, nothing: answers st(0).
using Value6702d0Fn = float NFS_THISCALL(void* self);

}  // namespace

// 0x006702D0, 212 bytes. Refresh the ratio at +0x164: nothing while +0x160
// is above zero; otherwise it is cleared, and with the 0x668390 interface
// of the object at +0xF4 answering a positive limit (through the pointer)
// and a positive base, the object's value less the base (rounded) must be
// strictly below the limit and itself positive; then the ratio is half of
// one plus that difference over the limit. thiscall, `ret 0x4`; the stack
// word is not read.
void NFS_THISCALL Ratio_6702d0(void* self, unsigned) {
    if (At<float>(self, 0x160) > NFS_OBJ(sharedFloatZero)) {
        return;
    }
    void* const object = At<void*>(self, 0xF4);
    At<float>(self, 0x164) = 0.0f;
    if (object == nullptr) {
        return;
    }
    void* const found = ::nfs::Named<Find66fe00Fn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(object, 0x4), CodeAddress(0x00668390u));
    if (found == nullptr) {
        return;
    }
    float limit = 0.0f;
    volatile float base = Slot<Pair6702d0Fn>(found, 0x4)(found, &limit);
    if (!(limit > NFS_OBJ(sharedFloatZero))) {
        return;
    }
    if (!(base > NFS_OBJ(sharedFloatZero))) {
        return;
    }
    void* const again = At<void*>(self, 0xF4);
    const long double left =
        static_cast<long double>(Slot<Value6702d0Fn>(again, 0x4)(again)) -
        base;
    base = static_cast<float>(left);
    if (!(left < limit)) {
        return;
    }
    const float rounded = base;
    if (!(rounded > NFS_OBJ(sharedFloatZero))) {
        return;
    }
    At<float>(self, 0x164) = static_cast<float>(
        (static_cast<long double>(rounded) / limit +
         NFS_OBJ(sharedUnitAndBaseInterface, .unity)) *
        NFS_OBJ(sharedGeneralHalf));
}

}  // namespace nfs::car

namespace nfs::car {
namespace {
}

void WorldUpdateActivity::InstallTables() {
    base.object.table = NFS_AT(rdata_008A9504, 0x210);
    base.object.taskInterface.table = NFS_AT(rdata_008A9504, 0x208);
    base.activityInterface.link.table = NFS_AT(rdata_008A9504, 0x1f4);
    base.listener.table = NFS_AT(rdata_008A9504, 0x1d8);
}

// 0x0066EDC0: used by both native unwind entries for the current activity.
void WorldUpdateActivity::ClearCurrent() { NFS_OBJ(currentWorldUpdateActivity) = 0u; }

void WorldUpdateActivity::ClearAndDestroyBase(void* payload) {
    ClearCurrent();
    static_cast<WorldUpdateActivity*>(payload)->base.Destroy();
}

// 670B90: publish the constructed base before creating its WorldUpdate task.
WorldUpdateActivity* NFS_THISCALL WorldUpdateActivity::Construct(
        WorldUpdateActivity* self, unsigned taskWord) {
    sim::SimActivity::Initialize(&self->base, 0u);
    const unsigned storage = reinterpret_cast<unsigned>(self);
    NFS_OBJ(currentWorldUpdateActivity) = storage + 0x48u != 0u ? storage : 0u;
    struct Start {
        WorldUpdateActivity* activity;
        unsigned taskWord;
        bool rollback = true;
    } start{self, taskWord};
    platform::RunWithRuntimeCleanup(
        [](void* payload) {
            auto& request = *static_cast<Start*>(payload);
            auto& activity = *request.activity;
            activity.InstallTables();
            const unsigned key = ::nfs::HashString_5cc240(
                reinterpret_cast<const char*>(NFS_AT(worldUpdateName)));
            activity.task = activity.base.object.AddTaskEncoded(&key, request.taskWord, 0u, 0u);
            request.rollback = false;
        },
        [](void* payload) {
            const auto& request = *static_cast<Start*>(payload);
            if (request.rollback) ClearAndDestroyBase(request.activity);
        },
        &start);
    return self;
}

// 670C70: task removal can unwind the published activity and its base.
void NFS_THISCALL WorldUpdateActivity::DestroyEntry(WorldUpdateActivity* self) {
    self->InstallTables();
    platform::RunWithRuntimeCleanup(
        [](void* payload) {
            auto& activity = *static_cast<WorldUpdateActivity*>(payload);
            activity.base.object.RemoveTask(activity.task);
        },
        ClearAndDestroyBase, self);
}

// The flags byte belongs to the native caller and is read after destruction.
WorldUpdateActivity* WorldUpdateActivity::DeleteIncoming(
        WorldUpdateActivity* self, const volatile unsigned char* flags) {
    DestroyEntry(self);
    if ((*flags & 1u) != 0 && Opaque(self) != nullptr)
        memory::FastMem::Global().Free(self, sizeof(*self), nullptr);
    return self;
}

WorldUpdateActivity* NFS_THISCALL WorldUpdateActivity::DeleteEntry(WorldUpdateActivity*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : "i"(&DeleteIncoming) : "memory");
}

template <unsigned Offset>
__attribute__((naked, noipa))
static WorldUpdateActivity* NFS_THISCALL DeleteWorldUpdateActivityInterface(void*, unsigned) {
    asm volatile("sub %0,%%ecx\n\tjmp %P1"
                 : : "i"(Offset), "i"(&WorldUpdateActivity::DeleteEntry));
}

}  // namespace nfs::car

namespace nfs::car {
namespace {// 0x0045A430 Attrib::Instance::~Instance -- thiscall, bare `ret`.

}  // namespace

// 0x00670CF0, 145 bytes. Destructor: reinstall the eight tables, drop
// the live count at 0x92616C, release the attribute instance at +0x130
// and run the base destructor 0x6B7720. thiscall, bare `ret`; the EH
// frame only guards the instance.
void NFS_THISCALL Destroy_670cf0(void* self) {
    auto* const obj = static_cast<::nfs::car::Class_008A98D0*>(self);
    obj->field_0 = NFS_AT(rdata_008A98D0);
    obj->field_8 = NFS_AT(rdata_008A9770, 0x154);
    obj->field_48 = NFS_AT(rdata_008A9770, 0xa8);
    obj->field_50 = NFS_AT(rdata_008A9770);
    obj->field_58 = NFS_AT(rdata_008A9504, 0x264);
    obj->field_60 = NFS_AT(rdata_008A9504, 0x22c);
    obj->field_64 = NFS_AT(rdata_008A9504, 0x228);
    obj->field_68 = NFS_AT(rdata_008A9504, 0x218);
    Global<int>(::nfs::car::kSmackableInstanceCount.Address()) = Global<int>(::nfs::car::kSmackableInstanceCount.Address()) - 1;
    ::nfs::attrib::HandleRelease(
        reinterpret_cast<::nfs::attrib::CollectionHandle*>(static_cast<unsigned char*>(self) + 0x130));
    ::nfs::car::Destruct_6b7720(self);
}

}  // namespace nfs::car



NFS_BIND_CODE(0x006702d0, nfs::car::Ratio_6702d0);
NFS_DIAGNOSTIC_CODE(0x006702d0, nfs::car::Ratio_6702d0);
NFS_BIND_CODE(0x00670b90, nfs::car::WorldUpdateActivity::Construct);
NFS_DIAGNOSTIC_CODE(0x00670b90, nfs::car::WorldUpdateActivity::Construct);
NFS_BIND_CODE(0x00670c70, nfs::car::WorldUpdateActivity::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x00670c70, nfs::car::WorldUpdateActivity::DestroyEntry);
NFS_BIND_CODE(0x00670cf0, nfs::car::Destroy_670cf0);
NFS_DIAGNOSTIC_CODE(0x00670cf0, nfs::car::Destroy_670cf0);

NFS_BIND_CODE(0x00677420, nfs::car::WorldUpdateActivity::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x00677420, nfs::car::WorldUpdateActivity::DeleteEntry);
NFS_BIND_CODE(0x00670c40, nfs::car::DeleteWorldUpdateActivityInterface<0x08>);
NFS_DIAGNOSTIC_CODE(0x00670c40, nfs::car::DeleteWorldUpdateActivityInterface<0x08>);
NFS_BIND_CODE(0x00670c50, nfs::car::DeleteWorldUpdateActivityInterface<0x2c>);
NFS_DIAGNOSTIC_CODE(0x00670c50, nfs::car::DeleteWorldUpdateActivityInterface<0x2c>);
NFS_BIND_CODE(0x00670c60, nfs::car::DeleteWorldUpdateActivityInterface<0x38>);
NFS_DIAGNOSTIC_CODE(0x00670c60, nfs::car::DeleteWorldUpdateActivityInterface<0x38>);

NFS_BIND_CODE(0x0066edc0, nfs::car::WorldUpdateActivity::ClearCurrent);
NFS_DIAGNOSTIC_CODE(0x0066edc0, nfs::car::WorldUpdateActivity::ClearCurrent);
