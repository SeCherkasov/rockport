#include "game/ai/ai_asset_names.h"
#include "game/sim/interface_index_storage.h"
#include "game/car/vehicles/helicopter_vehicle_kind.h"
#include "game/ai/pursuit/aicopmanager.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/vehicle/pursuit_car_selection.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
unsigned char IsValidPursuitCarName(const char* name);
}
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}
namespace nfs::ai {
void* NFS_THISCALL CopVehicle_41ecd0(void* self, const char* name);
namespace {
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
void** VtableOf(void* self) { return *reinterpret_cast<void***>(self); }
using ReadyFn = unsigned char NFS_THISCALL(void* self, int zero);
using QueryFn = void* NFS_THISCALL(void* self);
using TestFn = unsigned char NFS_THISCALL(void* self);
using NameFn = const char* NFS_THISCALL(void* self);
using FindValueFn = void* NFS_THISCALL(void* self, unsigned key);
using NamePresentFn = unsigned char(const char* name);
using SpawnFn = void* NFS_THISCALL(void* self, const char* name);
const char* const kHeliName = reinterpret_cast<const char*>(NFS_AT(copHelicopterName));
const char* const kMidsizeName = reinterpret_cast<const char*>(NFS_AT(copMidsizeName));
inline constexpr unsigned kTypeIdentity = 0x004037e0u;
} // namespace

// Invocation state only; the manager retains its existing vehicle cache.
struct AICopManager::VehicleAcquisition {
    unsigned wanted;
    unsigned char filtered;
    void* target;
    void* vehicle;
};

bool AICopManager::CanAcquireVehicle() {
    void* const gate = &At<unsigned char>(this, 0x54);
    return reinterpret_cast<ReadyFn*>(VtableOf(gate)[1])(gate, 0) != 0;
}

void AICopManager::ReadAcquisitionFilter(VehicleAcquisition& request) {
    void* owner = nullptr;
    if (Global<void*>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) != nullptr) {
        owner = At<void*>(Global<void*>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset)), 0);
    }
    // The source's null-this branch must still reach the virtual query.
    owner = ::nfs::Opaque(owner);
    request.target = nullptr;
    void* const holder = reinterpret_cast<QueryFn*>(VtableOf(owner)[1])(owner);
    if (holder != nullptr) {
        request.target = ::nfs::Named<FindValueFn>(&::nfs::stl::SortedFindValue8)(At<void*>(holder, 0x4),
            CodeAddress(kTypeIdentity));
    }
}

bool AICopManager::FindCachedAcquisition(VehicleAcquisition& request) {
    void** cursor = field_c8;
    while (cursor != field_c8 + field_d0) {
        void* const item = *cursor;
        void* const described =
            reinterpret_cast<QueryFn*>(VtableOf(item)[0x44 / 4])(item);
        if (At<unsigned>(described, 0) == request.wanted &&
            !reinterpret_cast<TestFn*>(VtableOf(item)[0x88 / 4])(item)) {
            const char* const name =
                reinterpret_cast<NameFn*>(VtableOf(item)[0x4c / 4])(item);
            const bool taken =
                request.filtered == 0 || request.target == nullptr ||
                ::nfs::Named<NamePresentFn>(&::nfs::attrib::IsValidPursuitCarName)(name) != 0;
            if (taken) {
                // A taken but busy entry terminates with null, without spawning.
                if (reinterpret_cast<TestFn*>(VtableOf(item)[0x5c / 4])(item)) {
                    request.vehicle = nullptr;
                    return true;
                }
                request.vehicle = item;
                return true;
            }
        }
        ++cursor;
    }
    return false;
}

void* AICopManager::SpawnAcquisitionFallback(const VehicleAcquisition& request) {
    if (request.wanted == ::nfs::car::HelicopterVehicleKind()) {
        return ::nfs::Named<SpawnFn>(&::nfs::ai::CopVehicle_41ecd0)(this, kHeliName);
    }
    const char* chosen = nullptr;
    if (request.target != nullptr) {
        chosen = attrib::PursuitCarSelection::ChooseFromCurrentPursuit();
    }
    if (chosen == nullptr) {
        chosen = kMidsizeName;
    }
    return ::nfs::Named<SpawnFn>(&::nfs::ai::CopVehicle_41ecd0)(this, chosen);
}

// 0x00426610: native thiscall2, full pointer reply, callee removes eight bytes.
void* NFS_THISCALL AICopManager::AcquireVehicle(AICopManager* self,
                                               unsigned wanted,
                                               unsigned char filtered) {
    if (!self->CanAcquireVehicle()) return nullptr;
    VehicleAcquisition request{wanted, filtered, nullptr, nullptr};
    self->ReadAcquisitionFilter(request);
    if (self->FindCachedAcquisition(request)) return request.vehicle;
    return self->SpawnAcquisitionFallback(request);
}
} // namespace nfs::ai

NFS_BIND_CODE(0x00426610, nfs::ai::AICopManager::AcquireVehicle);
NFS_DIAGNOSTIC_CODE(0x00426610, nfs::ai::AICopManager::AcquireVehicle);
