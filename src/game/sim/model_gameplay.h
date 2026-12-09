#pragma once
#include "game/math/calculation.h"
#include "game/sim/rigid_body_budget.h"

namespace nfs::sim {
// Numerical operations shared by the retained i686 entries and native models.
float ModelPlacementOffset(int millimetres);
float ModelGroundedHeight(float extentY, float groundHeight);
void ModelTriggerBounds(const float* matrix, const float* offset, float* centerRadius);
math::Calculation ModelFloatValue(unsigned bits);

struct ModelTriggerState {
    void* trigger{};
    void* owner{};
    float centerRadius[4]{};
};
class ModelTriggerServices {
  public:
    virtual const short* PlacementOffset() = 0;
    virtual void* AllocateTrigger() = 0;
    virtual void ReleaseTriggerStorage(void* storage) = 0;
    virtual void* ConstructTrigger(void* storage, void* owner, unsigned mode, const float* matrix,
                                   const float* offset) = 0;
    virtual void MoveTrigger(void* trigger, const float* matrix, const float* offset, unsigned mode) = 0;
    virtual void EnableTrigger(void* trigger, bool enabled) = 0;
    virtual ~ModelTriggerServices() = default;
};
void PlaceModelTrigger(ModelTriggerState& model, ModelTriggerServices& services, const float* matrix,
                       unsigned mode);
unsigned char PlaceModelTriggerEnabled(ModelTriggerState& model, ModelTriggerServices& services,
                                       const float* matrix, unsigned enabled);

struct ModelSmackableParameters {
    float transform[16];
    unsigned char first;
    void* owner;
    unsigned char gated;
};
struct ModelSmackableRequest {
    const float* transform;
    unsigned char drop;
};
class ModelSmackableServices {
  public:
    virtual void ResetSpawnFace() = 0;
    virtual bool GroundHeight(const float* position, float& height) = 0;
    virtual void ReadExtents(float* extents) = 0;
    virtual void ApplyPlacement(const float* transform) = 0;
    virtual void* Owner() = 0;
    virtual bool DispatchSmackable(const ModelSmackableParameters& parameters) = 0;
    virtual ~ModelSmackableServices() = default;
};
bool SpawnModelSmackable(ModelSmackableServices& services, const ModelSmackableRequest& request);
// Factory admission at 0x006895A0, after owner/mass validation and before
// world-update creation and product allocation. The position is matrix + 12.
bool AdmitSmackableFactory(RigidBodyBudgetSource& source, const float* matrix, bool gated);

struct ModelOwnerState {
    void* owner{};
    void* lastOwner{};
    unsigned value{};
    unsigned scaleBits{};
};
struct ModelOwnerBinding {
    void* owner;
    void* volatile* lastOwner;
    unsigned volatile* value;
    unsigned volatile* scaleBits;
};
class ModelOwnerServices {
  public:
    virtual unsigned Value(void* owner) = 0;
    virtual float Scale(void* owner) = 0;
    virtual void Attach(void* owner) = 0;
    virtual void* Next(void* owner) = 0;
    virtual ~ModelOwnerServices() = default;
};
void BindModelOwner(ModelOwnerState& model, ModelOwnerServices& services);
void BindModelOwner(ModelOwnerBinding model, ModelOwnerServices& services);
void StoreModelOwnerState(ModelOwnerState& model, unsigned value, unsigned scaleBits);
void* ModelOwnerOrInterface(const ModelOwnerState& model, void* modelInterface);
} // namespace nfs::sim
