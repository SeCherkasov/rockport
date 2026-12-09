#pragma once

#include "game/sim/object.h"
#include "game/car/render/imodel.h"
#include "game/containers/vector_storage.h"
#include "game/sim/cinematic_interfaces.h"

namespace nfs::sim {
struct SimAttachments;
struct ModelObjectEntries;
struct __attribute__((may_alias)) ModelConstructionArguments {
    void* owner;
    unsigned second;
    unsigned third;
    unsigned source;
};

struct __attribute__((may_alias)) ModelLink {
    ModelLink* volatile next;
    ModelLink* volatile previous;

    void Clear();
};

// The common model base ends at +0x94. Derived vehicle and attribute objects
// retain their own layouts after this base; unknown words are not initialized
// beyond the writes established by the original constructor at 0x006fc5f0.
struct __attribute__((may_alias)) ModelObject {
    SimObject object;
    RegisteredInterface attachmentInterface;
    car::IModel modelInterface;
    SequencerContextInterface enrollmentInterface;
    unsigned char volatile retirementFlag;
    unsigned char unknown49[3];
    void* volatile owner;
    void* volatile lastOwner;
    unsigned volatile unknown54;
    unsigned volatile unknown58;
    void* volatile heldSound;
    SimAttachments* volatile attachments;
    unsigned volatile unknown64;
    unsigned char volatile unknown68;
    unsigned char volatile ownerMissing;
    unsigned char unknown6a[2];
    void* volatile heldService;
    unsigned unknown70;
    containers::VectorStorage resources;
    ObjectService* volatile post;
    unsigned volatile ownerValue;
    union {
        float volatile ownerScale;
        unsigned volatile ownerScaleBits;
    };
    ModelLink links;

    static ModelObject* Initialize(void* storage, void* owner, unsigned second,
                                   unsigned third, unsigned source);
    void Destroy();
    // Native scalar deletion: by-value flags, full storage pointer result.
    static void* NFS_THISCALL Delete(void* storage, unsigned flags);
    bool Retire();
    void ForgetReference(void* object);
    bool ReleaseModel();
    void ClearResourceOwners();
    // Native IModel query: the last bound owner, or this interface if unbound.
    static void* NFS_THISCALL OwnerOrModelInterface(car::IModel* model);
    static unsigned NFS_THISCALL HasNoPost(const car::IModel* face);
    static unsigned* NFS_THISCALL StoreConstructionWordEntry(const car::IModel*, unsigned*)
        __attribute__((naked, noipa));
    // Bind the shared model service once, retaining the provider's full pointer.
    static void NFS_THISCALL EnsureServiceHandle(ModelObject* model, void* word)
        __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL ReleaseHeldSound(ModelObject* model)
        __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL ReleaseStorage(void* storage);

private:
    friend struct ModelObjectEntries;
    struct Lifetime;
    static void ConstructStorage(void* operation);
    static void DestroyStorage(void* operation);
    static void ReleaseCredit(void* operation);
    static void ReleaseRemaining(void* operation);
    static ModelObject* InitializeArguments(void* storage,
        const ModelConstructionArguments& arguments);
};
static_assert(sizeof(ModelConstructionArguments) == 16);
static_assert(sizeof(ModelObject) == 0x94);
static_assert(offsetof(ModelObject, attachmentInterface) == 0x2c);
static_assert(offsetof(ModelObject, modelInterface) == 0x34);
static_assert(offsetof(ModelObject, enrollmentInterface) == 0x40);
static_assert(offsetof(ModelObject, retirementFlag) == 0x48);
static_assert(offsetof(ModelObject, owner) == 0x4c);
static_assert(offsetof(ModelObject, lastOwner) == 0x50);
static_assert(offsetof(ModelObject, unknown54) == 0x54);
static_assert(offsetof(ModelObject, unknown58) == 0x58);
static_assert(offsetof(ModelObject, heldSound) == 0x5c);
static_assert(offsetof(ModelObject, attachments) == 0x60);
static_assert(offsetof(ModelObject, ownerMissing) == 0x69);
static_assert(offsetof(ModelObject, unknown70) == 0x70);
static_assert(offsetof(ModelObject, heldService) == 0x6c);
static_assert(offsetof(ModelObject, resources) == 0x74);
static_assert(offsetof(ModelObject, post) == 0x80);
static_assert(offsetof(ModelObject, ownerValue) == 0x84);
static_assert(offsetof(ModelObject, ownerScale) == 0x88);
static_assert(offsetof(ModelObject, links) == 0x8c);
}  // namespace nfs::sim
