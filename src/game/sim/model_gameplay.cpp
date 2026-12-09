#include "game/sim/model_gameplay.h"
#include "game/math/legacy/rawmath.h"
#include "platform/runtime_cleanup.h"
#include <bit>
#include <cstring>

namespace nfs::sim {
namespace {
struct TriggerConstruction {
    ModelTriggerState& model;
    ModelTriggerServices& services;
    void* storage;
    const float* matrix;
    const float* offset;
    unsigned mode;
    bool armed = true;
    static void Run(void* payload) {
        auto& work = *static_cast<TriggerConstruction*>(payload);
        work.model.trigger = work.storage != nullptr
                                 ? work.services.ConstructTrigger(work.storage, work.model.owner, work.mode,
                                                                  work.matrix, work.offset)
                                 : nullptr;
        work.armed = false;
    }
    static void Cleanup(void* payload) {
        auto& work = *static_cast<TriggerConstruction*>(payload);
        if (work.armed) {
            work.armed = false;
            work.services.ReleaseTriggerStorage(work.storage);
        }
    }
};
} // namespace
float ModelPlacementOffset(int millimetres) {
    return math::WithPrecision([&]<class Real>() -> float {
        // 0x00890D60 is an actual binary32 operand, including under x87.
        return static_cast<Real>(math::Calculation(millimetres) * 0x1.0624dep-10f);
    });
}
float ModelGroundedHeight(float extentY, float groundHeight) {
    return math::WithPrecision(
        [&]<class Real>() -> float { return static_cast<Real>(extentY) + groundHeight; });
}
void ModelTriggerBounds(const float* matrix, const float* offset, float* centerRadius) {
    math::WithPrecision([&]<class Real>() {
        const volatile math::Calculation initialZ = offset[2];
        // Four MOVs precede the remaining projection loads. Keep overlap order.
        for (unsigned index = 0; index != 4; ++index)
            std::memmove(centerRadius + index, matrix + 12 + index, sizeof(float));
        const Real x = (static_cast<Real>(initialZ) * matrix[8] + static_cast<Real>(offset[1]) * matrix[4]) +
                       static_cast<Real>(offset[0]) * matrix[0];
        const Real z =
            (static_cast<Real>(offset[2]) * matrix[10] + static_cast<Real>(offset[1]) * matrix[6]) +
            static_cast<Real>(offset[0]) * matrix[2];
        const float square = static_cast<float>(z * z + x * x);
        centerRadius[3] = static_cast<float>(math::SquareRootRaw(square));
    });
}
math::Calculation ModelFloatValue(unsigned bits) {
    const volatile math::Calculation value = std::bit_cast<float>(bits);
    return value;
}

void PlaceModelTrigger(ModelTriggerState& model, ModelTriggerServices& services, const float* matrix,
                       unsigned mode) {
    const short* record = services.PlacementOffset();
    void* const heldTrigger = model.trigger;
    float offset[3];
    offset[0] = ModelPlacementOffset(record[0]);
    offset[1] = ModelPlacementOffset(record[1]);
    offset[2] = ModelPlacementOffset(record[2]);
    if (heldTrigger == nullptr) {
        TriggerConstruction work{model, services, services.AllocateTrigger(), matrix, offset, mode};
#if defined(__i386__)
        platform::RunWithRuntimeCleanup(TriggerConstruction::Run, TriggerConstruction::Cleanup, &work);
#else
        struct Cleanup {
            TriggerConstruction& work;
            ~Cleanup() { TriggerConstruction::Cleanup(&work); }
        } cleanup{work};
        TriggerConstruction::Run(&work);
#endif
    } else {
        services.MoveTrigger(heldTrigger, matrix, offset, mode);
        // Move may replace the published trigger; the enable uses the new one.
        services.EnableTrigger(model.trigger, true);
    }
    ModelTriggerBounds(matrix, offset, model.centerRadius);
}
unsigned char PlaceModelTriggerEnabled(ModelTriggerState& model, ModelTriggerServices& services,
                                       const float* matrix, unsigned enabled) {
    PlaceModelTrigger(model, services, matrix, 0u);
    const auto byte = static_cast<unsigned char>(enabled);
    if (byte == 0 && model.trigger != nullptr)
        services.EnableTrigger(model.trigger, false);
    return byte;
}

bool SpawnModelSmackable(ModelSmackableServices& services, const ModelSmackableRequest& request) {
    services.ResetSpawnFace();
    const unsigned char drop = request.drop;
    float placed[16];
    for (unsigned index = 0; index != 16; ++index)
        std::memcpy(placed + index, request.transform + index, sizeof(float));
    if (drop != 0) {
        float height = 0.0f;
        if (!services.GroundHeight(placed + 12, height))
            return false;
        float extents[3];
        services.ReadExtents(extents);
        placed[13] = ModelGroundedHeight(extents[1], height);
    }
    services.ApplyPlacement(placed);
    ModelSmackableParameters parameters;
    std::memcpy(parameters.transform, placed, sizeof(placed));
    parameters.first = 1;
    parameters.owner = services.Owner();
    parameters.gated = 0;
    if (services.DispatchSmackable(parameters))
        return true;
    services.ResetSpawnFace();
    return false;
}
bool AdmitSmackableFactory(RigidBodyBudgetSource& source, const float* matrix, bool gated) {
    return gated ? RigidBodyBudget::ShedUnderLimit(source, 0)
                 : RigidBodyBudget::CanSpawnFrom(source, matrix + 12, 0) != 0;
}
void BindModelOwner(ModelOwnerState& model, ModelOwnerServices& services) {
    BindModelOwner({model.owner, &model.lastOwner, &model.value, &model.scaleBits}, services);
}
void BindModelOwner(ModelOwnerBinding model, ModelOwnerServices& services) {
    void* const owner = model.owner;
    *model.value = services.Value(owner);
    *model.scaleBits = std::bit_cast<unsigned>(services.Scale(owner));
    services.Attach(owner);
    void* link = owner;
    do {
        *model.lastOwner = link;
        link = services.Next(link);
    } while (link != nullptr);
}
void StoreModelOwnerState(ModelOwnerState& model, unsigned value, unsigned scaleBits) {
    model.value = value;
    model.scaleBits = scaleBits;
}
void* ModelOwnerOrInterface(const ModelOwnerState& model, void* modelInterface) {
    return model.lastOwner != nullptr ? model.lastOwner : modelInterface;
}
} // namespace nfs::sim
