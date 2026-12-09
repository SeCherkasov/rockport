#include "game/world/original_data/world_object_slots.h"
#include "game/frontend/garage/garage_car_preview.h"
#include "game/frontend/legacy/rideinfo.h"
#include "game/world/streaming/carloader.h"
#include "core/fill.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Existing immediate providers; their bodies and contracts are unchanged.
namespace nfs::frontend {
}
namespace nfs::world {
int NFS_THISCALL IsCarLoaded_7488b0(void*, int);
}
namespace nfs::sweep41 { void NFS_THISCALL SetCompositeNameHash(void*, int); }
namespace nfs::sweep19 { void NFS_THISCALL BeginStep_75c760(void*, void*, void*); }

namespace nfs::frontend {
namespace {
volatile GarageCarPreviewSession& Fields(GarageCarPreviewSession* session) {
    return *session;
}
void* Loader() { return reinterpret_cast<void*>(NFS_AT(carLoaderStorage)); }
void UnloadHandle(unsigned handle) {
    world::CarLoader::ReleaseRideByKey(static_cast<world::CarLoader*>(Loader()), __builtin_bit_cast(int, handle));
}
}

GarageCarPreviewSession* GarageCarPreviewSession::Initialize() {
    RideInfo::Initialize(&pendingRide, ~0u, 0, 0, 0);
    RideInfo::Initialize(&displayedRide, ~0u, 0, 0, 0);
    auto& fields = Fields(this);
    fields.pendingPresent = 0;
    fields.displayedPresent = 0;
    fields.pendingHandle = 0;
    fields.displayedHandle = 0;
    fields.selectionChanged = 0;
    fields.firstCompositeSlot = 1;
    return this;
}

void GarageCarPreviewSession::ClearHandles() {
    auto& fields = Fields(this);
    fields.pendingHandle = 0;
    fields.displayedHandle = 0;
    fields.pendingPresent = 0;
    fields.displayedPresent = 0;
}

void GarageCarPreviewSession::UnloadCars() {
    auto& fields = Fields(this);
    if (fields.pendingPresent != 0) {
        const unsigned handle = fields.pendingHandle;
        if (handle != 0) UnloadHandle(handle);
    }
    // The first unload may replace the displayed state.
    if (fields.displayedPresent != 0) {
        const unsigned handle = fields.displayedHandle;
        if (handle != 0) UnloadHandle(handle);
    }
    ClearHandles();
}

void GarageCarPreviewSession::UnloadPending() {
    auto& fields = Fields(this);
    if (fields.pendingPresent != 0) UnloadHandle(fields.pendingHandle);
}

void GarageCarPreviewSession::Capture(const volatile unsigned* sourceArgument) {
    auto& fields = Fields(this);
    if (fields.pendingPresent != 0) UnloadHandle(fields.pendingHandle);
    const int slot = fields.firstCompositeSlot != 0 ? 1 : 2;
    // 7a27c4 reads the real formal only after the previous unload.
    auto* const source = reinterpret_cast<RideInfo*>(*sourceArgument);
    sweep41::SetCompositeNameHash(source, slot);
    fields.pendingHandle = world::CarLoader::QueueRide(static_cast<world::CarLoader*>(Loader()), source);
    sweep19::BeginStep_75c760(Loader(), nullptr, nullptr);
    fields.pendingPresent = 1;
    CopyWords(&pendingRide, source, 0xc4);
    fields.selectionChanged = 0;
}

RideInfo* GarageCarPreviewSession::PendingRide() {
    return Fields(this).pendingPresent != 0 ? &pendingRide : nullptr;
}

RideInfo* GarageCarPreviewSession::DisplayedRide() {
    return Fields(this).displayedPresent != 0 ? &displayedRide : nullptr;
}

void GarageCarPreviewSession::AcknowledgeSelection() {
    Fields(this).selectionChanged = 0;
}

void GarageCarPreviewSession::CommitIfReady() {
    auto& fields = Fields(this);
    if (fields.pendingPresent == 0) return;
    const int handle = __builtin_bit_cast(int, fields.pendingHandle);
    if (world::IsCarLoaded_7488b0(Loader(), handle) == 0) return;
    if (fields.displayedPresent != 0) UnloadHandle(fields.displayedHandle);
    // Read again after the loader callbacks, then hold through the copy.
    const unsigned completedHandle = fields.pendingHandle;
    CopyWords(&displayedRide, &pendingRide, 0xc4);
    const unsigned char nextSlot = fields.firstCompositeSlot ^ 1u;
    fields.displayedHandle = completedHandle;
    fields.displayedPresent = 1;
    fields.selectionChanged = 1;
    fields.pendingHandle = 0;
    fields.pendingPresent = 0;
    fields.firstCompositeSlot = nextSlot;
}
} // namespace nfs::frontend
