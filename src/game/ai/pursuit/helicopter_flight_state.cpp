#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/sim/interface_index_storage.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/ai/pursuit/aivehiclehelicopter.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }

namespace nfs::ai {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
template<class T> T& At(void* object, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(object) + offset);
}
using ObjectSlot = void* NFS_THISCALL(void*);
using FindComponent = void* NFS_THISCALL(void*, unsigned);
ObjectSlot* Slot(void* object, unsigned offset) {
    return *reinterpret_cast<ObjectSlot**>(static_cast<unsigned char*>(
        *static_cast<void**>(object)) + offset);
}
float Constant(unsigned address) { return *reinterpret_cast<const volatile float*>(address); }
using Word = unsigned __attribute__((may_alias));
}

// Native4098E0: raw forward copy, all scale stores, then all blend stores.
float* NFS_THISCALL AIVehicleHelicopter::FlightInterface::SetDestinationVelocity(
        FlightInterface* self, const float* source) {
    self->CopyDestinationVelocity(source);
    self->ScaleDestinationVelocity();
    self->BlendDestinationVelocity(source);
    return const_cast<float*>(self->destinationVelocity);
}

void AIVehicleHelicopter::FlightInterface::CopyDestinationVelocity(const float* source) {
    auto* const destination = reinterpret_cast<volatile Word*>(destinationVelocity);
    auto* const input = reinterpret_cast<const volatile Word*>(source);
    // A forward overlapping copy is observable; memcpy/memmove would change it.
    for (unsigned i = 0; i != 3; ++i) destination[i] = input[i];
}

void AIVehicleHelicopter::FlightInterface::ScaleDestinationVelocity() {
    for (unsigned i = 0; i != 3; ++i) {
        destinationVelocity[i] = static_cast<long double>(destinationVelocity[i]) *
            Constant(NFS_AT_INT(earlySharedFloatNine));
    }
}

void AIVehicleHelicopter::FlightInterface::BlendDestinationVelocity(const float* source) {
    auto* const input = static_cast<const volatile float*>(source);
    for (unsigned i = 0; i != 3; ++i) {
        destinationVelocity[i] = (static_cast<long double>(destinationVelocity[i]) + input[i]) *
            Constant(NFS_AT_INT(earlySharedFloat0p1));
    }
}

void AIVehicleHelicopter::SetActiveVehicle(AIVehicleHelicopter* vehicle) {
    Global<AIVehicleHelicopter* volatile>(NFS_AT(data_0090D61C)) = vehicle;
}

void AIVehicleHelicopter::ClearActiveVehicle() {
    SetActiveVehicle(nullptr);
}

unsigned AIVehicleHelicopter::HasActiveVehicle() {
    return Global<AIVehicleHelicopter* volatile>(NFS_AT(data_0090D61C)) != nullptr;
}

void* AIVehicleHelicopter::FlightInterface::FindFuelTuning() {
    void* session;
    if (Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) != 0u) {
        session = *Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
    } else {
        session = ::nfs::Opaque(static_cast<void*>(nullptr));
    }
    // Native42AD73 dereferences even the zero-session branch.
    void* const owner = Slot(session, 0x4)(session);
    if (owner == nullptr) return nullptr;
    void* const part = ::nfs::Named<FindComponent>(&::nfs::stl::SortedFindValue8)(
        At<void*>(owner, 0x4), CodeAddress(0x004037e0u));
    if (part == nullptr) return nullptr;
    return Slot(part, 0x10)(part);
}

void NFS_THISCALL AIVehicleHelicopter::FlightInterface::RefillFuel(FlightInterface* self) {
    // Native42AD59 publishes the complete vehicle before consulting the tuning.
    SetActiveVehicle(reinterpret_cast<AIVehicleHelicopter*>(
        reinterpret_cast<unsigned char*>(self) - offsetof(AIVehicleHelicopter, field_7a4)));
    void* const tuning = self->FindFuelTuning();
    if (tuning == nullptr) return;
    void* const record = At<void*>(tuning, 0x8);
    self->fuelWord = At<Word>(record, 0x6c);
}

float NFS_THISCALL AIVehicleHelicopter::FlightInterface::GetDesiredHeight(FlightInterface* self) {
    return self->desiredHeight;
}
void NFS_THISCALL AIVehicleHelicopter::FlightInterface::SetDesiredHeight(FlightInterface* self, unsigned word) {
    self->desiredHeightWord = word;
}
unsigned char NFS_THISCALL AIVehicleHelicopter::FlightInterface::IsStrafing(FlightInterface* self) {
    return self->strafeEnabled;
}
void* NFS_THISCALL AIVehicleHelicopter::GetHeliSheetCoord(AIVehicleHelicopter* self) {
    return &self->field_7f0;
}
float NFS_THISCALL AIVehicleHelicopter::FlightInterface::GetFuelRemaining(FlightInterface* self) {
    return self->fuelRemaining;
}
void NFS_THISCALL AIVehicleHelicopter::FlightInterface::SetShadowScale(FlightInterface* self, unsigned word) {
    self->shadowScaleWord = word;
}
float NFS_THISCALL AIVehicleHelicopter::FlightInterface::GetShadowScale(FlightInterface* self) {
    return self->shadowScale;
}
void NFS_THISCALL AIVehicleHelicopter::FlightInterface::SetDustIntensity(FlightInterface* self, unsigned word) {
    self->dustIntensityWord = word;
}
float NFS_THISCALL AIVehicleHelicopter::FlightInterface::GetDustIntensity(FlightInterface* self) {
    return self->dustIntensity;
}
}

NFS_BIND_CODE(0x004098D0, nfs::ai::AIVehicleHelicopter::HasActiveVehicle);
NFS_DIAGNOSTIC_CODE(0x004098D0, nfs::ai::AIVehicleHelicopter::HasActiveVehicle);
NFS_BIND_CODE(0x004098E0, nfs::ai::AIVehicleHelicopter::FlightInterface::SetDestinationVelocity);
NFS_DIAGNOSTIC_CODE(0x004098E0, nfs::ai::AIVehicleHelicopter::FlightInterface::SetDestinationVelocity);
NFS_BIND_CODE(0x0042AD50, nfs::ai::AIVehicleHelicopter::FlightInterface::RefillFuel);
NFS_DIAGNOSTIC_CODE(0x0042AD50, nfs::ai::AIVehicleHelicopter::FlightInterface::RefillFuel);
NFS_BIND_CODE(0x00432530, nfs::ai::AIVehicleHelicopter::FlightInterface::GetDesiredHeight);
NFS_DIAGNOSTIC_CODE(0x00432530, nfs::ai::AIVehicleHelicopter::FlightInterface::GetDesiredHeight);
NFS_BIND_CODE(0x00432540, nfs::ai::AIVehicleHelicopter::FlightInterface::SetDesiredHeight);
NFS_DIAGNOSTIC_CODE(0x00432540, nfs::ai::AIVehicleHelicopter::FlightInterface::SetDesiredHeight);
NFS_BIND_CODE(0x00432590, nfs::ai::AIVehicleHelicopter::FlightInterface::IsStrafing);
NFS_DIAGNOSTIC_CODE(0x00432590, nfs::ai::AIVehicleHelicopter::FlightInterface::IsStrafing);
NFS_BIND_CODE(0x004325B0, nfs::ai::AIVehicleHelicopter::GetHeliSheetCoord);
NFS_DIAGNOSTIC_CODE(0x004325B0, nfs::ai::AIVehicleHelicopter::GetHeliSheetCoord);
NFS_BIND_CODE(0x004325C0, nfs::ai::AIVehicleHelicopter::FlightInterface::GetFuelRemaining);
NFS_DIAGNOSTIC_CODE(0x004325C0, nfs::ai::AIVehicleHelicopter::FlightInterface::GetFuelRemaining);
NFS_BIND_CODE(0x004325D0, nfs::ai::AIVehicleHelicopter::FlightInterface::SetShadowScale);
NFS_DIAGNOSTIC_CODE(0x004325D0, nfs::ai::AIVehicleHelicopter::FlightInterface::SetShadowScale);
NFS_BIND_CODE(0x004325E0, nfs::ai::AIVehicleHelicopter::FlightInterface::GetShadowScale);
NFS_DIAGNOSTIC_CODE(0x004325E0, nfs::ai::AIVehicleHelicopter::FlightInterface::GetShadowScale);
NFS_BIND_CODE(0x004325F0, nfs::ai::AIVehicleHelicopter::FlightInterface::SetDustIntensity);
NFS_DIAGNOSTIC_CODE(0x004325F0, nfs::ai::AIVehicleHelicopter::FlightInterface::SetDustIntensity);
NFS_BIND_CODE(0x00432600, nfs::ai::AIVehicleHelicopter::FlightInterface::GetDustIntensity);
NFS_DIAGNOSTIC_CODE(0x00432600, nfs::ai::AIVehicleHelicopter::FlightInterface::GetDustIntensity);
