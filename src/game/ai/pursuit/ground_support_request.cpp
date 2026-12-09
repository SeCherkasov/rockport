#include "game/array/destroy.h"
#include "game/ai/vehicles/dispatch_tables.h"
#include "game/ai/legacy/groundsupportrequest.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs { unsigned HashString(const char*); }
namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }

namespace nfs::ai {
namespace {
using Plain = void NFS_THISCALL(void*);
using CreateHead = void*();
using Find = void* NFS_THISCALL(void*, unsigned);
using Flag = unsigned char NFS_THISCALL(void*);
using Word = void NFS_THISCALL(void*, unsigned);
using Object = void* NFS_THISCALL(void*);
using Vehicle = void NFS_THISCALL(void*, void*);
using FreeStorage = void NFS_THISCALL(void*, void*, int);

struct __attribute__((may_alias)) RegistryObject { void* table; void* registry; };
struct PilotTable { void* unk_00[33]; Word* dismiss; };
struct VehicleTable { void* unk_00[34]; Flag* active; };
struct OwnerTable { void* unk_00[40]; Object* target; };
struct TargetTable { void* unk_00[57]; Vehicle* release; };
struct StorageTable { void* unk_00[2]; FreeStorage* release; };
static_assert(offsetof(RegistryObject, registry) == 4);
static_assert(offsetof(PilotTable, dismiss) == 0x84);
static_assert(offsetof(VehicleTable, active) == 0x88);
static_assert(offsetof(OwnerTable, target) == 0xa0);
static_assert(offsetof(TargetTable, release) == 0xe4);
static_assert(offsetof(StorageTable, release) == 8);

template <class Table>
const Table& TableOf(void* object) {
    return **reinterpret_cast<Table**>(object);
}
void* RegistryOf(void* object) {
    return static_cast<RegistryObject*>(object)->registry;
}
}  // namespace

struct GroundSupportRequest::Lifetime {
    GroundSupportRequest* object;
    volatile int credit;
};

// Own unwind actions: 868720 (constructor) and 868740/86874B (destructor).
void GroundSupportRequest::ReleasePart(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    const int credit = lifetime.credit;
    lifetime.credit = credit - 1;
    unsigned char* const bytes = reinterpret_cast<unsigned char*>(lifetime.object);
    if (credit == 1) CodeAt<Plain>(0x00430960u)(bytes + 0x68u);
    else ::nfs::array::Destroy<nfs::array::Vtables_42c990>(bytes + 8u);
}

void GroundSupportRequest::UnwindParts(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    if (lifetime.credit >= 0)
        platform::RunWithRuntimeCleanup(ReleasePart, UnwindParts, payload);
}

GroundSupportRequest* GroundSupportRequest::Initialize() {
    Lifetime lifetime{this, -1};
    platform::RunWithRuntimeCleanup(InitializeParts, UnwindParts, &lifetime);
    return this;
}

void GroundSupportRequest::InitializeParts(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    auto* const fields = static_cast<volatile GroundSupportRequest*>(lifetime.object);
    fields->recordBits = 0u;
    fields->unk_04 = nullptr;
    fields->vehicles = nullptr;
    fields->field_10 = 0u;
    fields->vehicleCount = 0;
    fields->vehicleTable = dispatch::CopManagerAndVehicleStorage::At<>();
    lifetime.credit = 0;
    fields->auxiliaryHead = CodeAt<CreateHead>(0x0041b930u)();
    fields->auxiliaryCount = 0u;
    fields->timeLeftBits = 0u;
    fields->state = 0;
    lifetime.credit = -1;
}

bool GroundSupportRequest::ShouldReleaseVehicles() const {
    const auto* const fields = static_cast<const volatile GroundSupportRequest*>(this);
    if (fields->state == 2) {
        const int* const held = fields->record;
        if (held != nullptr && *held == 4) return false;
    }
    return true;
}

void GroundSupportRequest::ReleaseVehicles() {
    auto* const fields = static_cast<volatile GroundSupportRequest*>(this);
    unsigned cursor = reinterpret_cast<unsigned>(fields->vehicles);
    const unsigned initialCount = static_cast<unsigned>(fields->vehicleCount);
    unsigned end = cursor + initialCount * 4u;
    while (cursor != end) {
        void* const vehicle = *reinterpret_cast<void**>(cursor);
        void* const pilot = Named<Find>(&stl::SortedFindValue8)(
            RegistryOf(vehicle), CodeAddress(0x004038e0u));
        if (pilot != nullptr) {
            const unsigned emptyName = Named<unsigned(const char*)>(&::nfs::HashString)(nullptr);
            TableOf<PilotTable>(pilot).dismiss(pilot, emptyName);
            if (TableOf<VehicleTable>(vehicle).active(vehicle) != 0) {
                void* const face = Named<Find>(&stl::SortedFindValue8)(
                    RegistryOf(pilot), CodeAddress(0x00403700u));
                void* const target = TableOf<OwnerTable>(face).target(face);
                if (target != nullptr) TableOf<TargetTable>(target).release(target, vehicle);
            }
        }
        const unsigned freshCount = static_cast<unsigned>(fields->vehicleCount);
        const unsigned freshBase = reinterpret_cast<unsigned>(fields->vehicles);
        cursor += 4u;
        end = freshBase + freshCount * 4u;
    }
}

void GroundSupportRequest::ReleaseVehicleStorage() {
    auto* const fields = static_cast<volatile GroundSupportRequest*>(this);
    if (fields->vehicleCount > 0) fields->vehicleCount = 0;
    void* const block = fields->vehicles;
    if (block != nullptr) {
        void* const storage = reinterpret_cast<unsigned char*>(this) + 8u;
        const int capacity = fields->vehicleCapacity;
        TableOf<StorageTable>(storage).release(storage, block, capacity);
        fields->vehicles = nullptr;
        fields->vehicleCapacity = 0;
        fields->vehicleCount = 0;
    }
}

void GroundSupportRequest::Reset() {
    const bool release = ShouldReleaseVehicles();
    auto* const fields = static_cast<volatile GroundSupportRequest*>(this);
    fields->state = 0;
    fields->record = nullptr;
    fields->unk_04 = nullptr;
    fields->timeLeftBits = 0u;
    if (release) ReleaseVehicles();
    ReleaseVehicleStorage();
}

void GroundSupportRequest::Destroy() {
    Lifetime lifetime{this, 1};
    platform::RunWithRuntimeCleanup(DestroyParts, UnwindParts, &lifetime);
}

void GroundSupportRequest::DestroyParts(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    GroundSupportRequest* const self = lifetime.object;
    self->Reset();
    lifetime.credit = 0;
    void* const list = reinterpret_cast<unsigned char*>(self) + 0x68u;
    CodeAt<Plain>(0x0041c3f0u)(list);
    auto* const fields = static_cast<volatile GroundSupportRequest*>(self);
    void* const head = fields->auxiliaryHead;
    if (head != nullptr) {
        memory::FastMemFree(memory::kFastMem, head, 0xcu, nullptr);
    }
    fields->auxiliaryHead = nullptr;
    lifetime.credit = -1;
    CodeAt<Plain>(0x0042c990u)(reinterpret_cast<unsigned char*>(self) + 8u);
}

// Existing native entry symbols and signatures remain available to old maps.
void* NFS_THISCALL Construct_433080(void* self) {
    return static_cast<GroundSupportRequest*>(self)->Initialize();
}
void NFS_THISCALL Reset_42b410(void* self) {
    static_cast<GroundSupportRequest*>(self)->Reset();
}
void NFS_THISCALL Destroy_4330f0(void* self) {
    static_cast<GroundSupportRequest*>(self)->Destroy();
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x00433080, nfs::ai::Construct_433080);
NFS_DIAGNOSTIC_CODE(0x00433080, nfs::ai::Construct_433080);
NFS_BIND_CODE(0x0042b410, nfs::ai::Reset_42b410);
NFS_DIAGNOSTIC_CODE(0x0042b410, nfs::ai::Reset_42b410);
NFS_BIND_CODE(0x004330f0, nfs::ai::Destroy_4330f0);
NFS_DIAGNOSTIC_CODE(0x004330f0, nfs::ai::Destroy_4330f0);

namespace nfs::ai {

void NFS_THISCALL ClearPursuitGroundSupportRequest(void* pursuit) {
    reinterpret_cast<GroundSupportRequest*>(static_cast<char*>(pursuit) + 0x194)->Reset();
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x0042bcf0, nfs::ai::ClearPursuitGroundSupportRequest);
NFS_DIAGNOSTIC_CODE(0x0042bcf0, nfs::ai::ClearPursuitGroundSupportRequest);
