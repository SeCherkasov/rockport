#include "game/audio/vehicle/wheel_sound_controller.h"
#include "game/audio/vehicle/wheel_surface_handle.h"
#include "game/audio/vehicle/vehicle_sound_state.h"

#include "core/original.h"
#include "game/attrib/instances/default_value.h"
#include "platform/runtime_cleanup.h"

namespace nfs::audio {
namespace {
using attrib::CollectionHandle;
constexpr unsigned kSurfaceClassKey = 0xfb111fefu;
constexpr unsigned kSurfaceRecordSize = 0xfcu;
constexpr unsigned kBlockedSurfaceKey = 0x8ee645b3u;

struct SurfaceConstruction {
    CollectionHandle* target;
    const void* source;
    unsigned recordSize;
    unsigned operation;
    volatile bool completed;
};

void ConstructSurface(void* payload) {
    auto& operation = *static_cast<SurfaceConstruction*>(payload);
    if (operation.operation == 1) {
        operation.target->CopyFrom(*static_cast<const CollectionHandle*>(operation.source));
    } else if (operation.operation == 2) {
        operation.target->InitializeFromRef(static_cast<attrib::CollectionRef*>(const_cast<void*>(operation.source)), 0, nullptr);
    } else {
        operation.target->Initialize(static_cast<attrib::Collection*>(const_cast<void*>(operation.source)), 0, nullptr);
    }
    const unsigned base = static_cast<const volatile CollectionHandle*>(operation.target)->base;
    operation.completed = true;
    if (base == 0) {
        static_cast<volatile CollectionHandle*>(operation.target)->base = reinterpret_cast<unsigned>(attrib::DefaultValuePtr(operation.recordSize));
    }
    operation.completed = false;
}

void ReleaseFailedSurface(void* payload) {
    auto& operation = *static_cast<SurfaceConstruction*>(payload);
    if (operation.completed) {
        operation.completed = false;
        operation.target->Release();
    }
}

struct SurfaceAssignment {
    CollectionHandle temporary;
    CollectionHandle* target;
};

void AssignSurface(void* payload) {
    auto& operation = *static_cast<SurfaceAssignment*>(payload);
    operation.target->AssignFrom(operation.temporary);
}

void ReleaseAssignedSurface(void* payload) {
    static_cast<SurfaceAssignment*>(payload)->temporary.Release();
}

void AssignBlockedSurface(CollectionHandle& target) {
    SurfaceAssignment operation;
    operation.target = &target;
    operation.temporary.BindByKey(kSurfaceClassKey, kBlockedSurfaceKey, kSurfaceRecordSize);
    platform::RunWithRuntimeCleanup(AssignSurface, ReleaseAssignedSurface, &operation);
}

struct SurfaceSelection {
    WheelSoundController* controller;
    CollectionHandle choices[6];
    volatile unsigned activeMask;
};

void ReleaseSelectionSurface(void* payload) {
    auto& selection = *static_cast<SurfaceSelection*>(payload);
    unsigned index = 5;
    while ((selection.activeMask & (1u << index)) == 0) --index;
    selection.activeMask = selection.activeMask & ~(1u << index);
    selection.choices[index].Release();
}

void UnwindSelection(void* payload) {
    auto& selection = *static_cast<SurfaceSelection*>(payload);
    if (selection.activeMask != 0) {
        platform::RunWithRuntimeCleanup(ReleaseSelectionSurface, UnwindSelection, payload);
    }
}

struct RecordSurface {
    CollectionHandle bound;
    const CollectionHandle* source;
    SurfaceSelection* selection;
    unsigned index;
};

void CopyRecordSurface(void* payload) {
    auto& operation = *static_cast<RecordSurface*>(payload);
    wheel::CopySurface(operation.selection->choices[operation.index], *operation.source);
    // This local already exists if releasing the bound scratch handle throws.
    operation.selection->activeMask = operation.selection->activeMask | (1u << operation.index);
}

void ReleaseRecordSurface(void* payload) {
    static_cast<RecordSurface*>(payload)->bound.Release();
}

void ReadRecordSurface(SurfaceSelection& selection, unsigned index) {
    RecordSurface operation;
    operation.selection = &selection;
    operation.index = index;
    operation.source = selection.controller->Records()->BindWheelTerrain(&operation.bound, index);
    platform::RunWithRuntimeCleanup(CopyRecordSurface, ReleaseRecordSurface, &operation);
}

bool HasBlockedSurface(void* records, unsigned first, unsigned second) {
    const auto* bytes = static_cast<const unsigned char*>(records);
    return bytes[first] == 2 || bytes[second] == 2;
}

void SelectSurfaces(void* payload) {
    auto& selection = *static_cast<SurfaceSelection*>(payload);
    auto& controller = *selection.controller;
    for (unsigned index = 0; index != 4; ++index) ReadRecordSurface(selection, index);

    const unsigned thirdKey = selection.choices[2].Key();
    const unsigned secondKey = selection.choices[1].Key();
    wheel::CopySurface(selection.choices[4], secondKey == thirdKey ? selection.choices[1] : controller.surfaces[1]);
    selection.activeMask = selection.activeMask | (1u << 4);

    const unsigned fourthKey = selection.choices[3].Key();
    const unsigned firstKey = selection.choices[0].Key();
    wheel::CopySurface(selection.choices[5], firstKey == fourthKey ? selection.choices[0] : controller.surfaces[0]);
    selection.activeMask = selection.activeMask | (1u << 5);

    controller.surfaces[3].AssignFrom(controller.surfaces[1]);
    controller.surfaces[2].AssignFrom(controller.surfaces[0]);

    if (HasBlockedSurface(controller.Records(), 0x140, 0x184)) AssignBlockedSurface(controller.surfaces[1]);
    else controller.surfaces[1].AssignFrom(selection.choices[4]);

    if (HasBlockedSurface(controller.Records(), 0xfc, 0x1c8)) AssignBlockedSurface(controller.surfaces[0]);
    else controller.surfaces[0].AssignFrom(selection.choices[5]);
}
}  // namespace

namespace handles {
void InitializeWithFallback(CollectionHandle& handle, attrib::Collection* source, unsigned recordSize) {
    SurfaceConstruction operation{&handle, source, recordSize, 0, false};
    platform::RunWithRuntimeCleanup(ConstructSurface, ReleaseFailedSurface, &operation);
}

void CopyWithFallback(CollectionHandle& handle, const CollectionHandle& source, unsigned recordSize) {
    SurfaceConstruction operation{&handle, &source, recordSize, 1, false};
    platform::RunWithRuntimeCleanup(ConstructSurface, ReleaseFailedSurface, &operation);
}

void InitializeReferenceWithFallback(CollectionHandle& handle, attrib::CollectionRef* source, unsigned recordSize) {
    SurfaceConstruction operation{&handle, source, recordSize, 2, false};
    platform::RunWithRuntimeCleanup(ConstructSurface, ReleaseFailedSurface, &operation);
}
}  // namespace handles

namespace wheel {
void InitializeSurface(CollectionHandle& handle) {
    handles::InitializeWithFallback(handle, nullptr, kSurfaceRecordSize);
}

void CopySurface(CollectionHandle& handle, const CollectionHandle& source) {
    handles::CopyWithFallback(handle, source, kSurfaceRecordSize);
}
}  // namespace wheel

// 0x004bb480: every assignment owns a fresh empty handle until it is released.
void WheelSoundController::InitializeEffects() {
    for (auto& surface : surfaces) {
        SurfaceAssignment operation;
        operation.target = &surface;
        wheel::InitializeSurface(operation.temporary);
        platform::RunWithRuntimeCleanup(AssignSurface, ReleaseAssignedSurface, &operation);
    }
}

// 0x004bb6b0: pair records 1/2 and 0/3, preserving the previous surface pair.
void WheelSoundController::UpdateSurfaceCollections() {
    SurfaceSelection selection;
    selection.controller = this;
    selection.activeMask = 0;
    platform::RunWithRuntimeCleanup(SelectSurfaces, UnwindSelection, &selection);
}
}  // namespace nfs::audio
