#pragma once

#include "core/original.h"
#include "game/car/render/drawvehicle.h"

namespace nfs::car {

struct DrawVehicleEffectNode;

// The IModel receiver at DrawVehicle+0x54. This is an interface view, not
// a complete allocation layout; the related node receiver is at +0x4c.
struct DrawVehicle::ModelInterface final {
    static void* NFS_THISCALL SpawnPart(ModelInterface* model, unsigned key,
                                       unsigned entryKey, unsigned collectionKey);
    static void NFS_THISCALL RemovePart(ModelInterface* model, int key);
    static ModelInterface* NFS_THISCALL FromNode(void* node);
    static ModelInterface* NFS_THISCALL FromAlternateNode(void* node);
    static void NFS_THISCALL ReadLinearVelocity(ModelInterface* model, void* output);
    static void NFS_THISCALL ReadAngularVelocity(ModelInterface* model, void* output);
    static void NFS_THISCALL ReadTransform(ModelInterface* model, void* output);
    static void* NFS_THISCALL WritePartName(ModelInterface* model, void* output);
    static unsigned NFS_THISCALL WorldId(ModelInterface* model);
    static void* NFS_THISCALL Attributes(ModelInterface* model);
    static void* NFS_THISCALL GetSimable(const ModelInterface* model);
    static unsigned NFS_THISCALL SetCausality(ModelInterface* model, unsigned source,
                                             unsigned timeBits);
    static ModelInterface* NFS_THISCALL RootModel(ModelInterface* model);
    static void* NFS_THISCALL EventSequencer(ModelInterface* model);
    static void NFS_THISCALL ResetRelatedModels(ModelInterface*) __attribute__((naked, noipa));
    static int NFS_THISCALL IsLinkedModelHidden(ModelInterface*);
    static void NFS_THISCALL HideLinkedModel(ModelInterface*) __attribute__((naked, noipa));

private:
    DrawVehicleEffectNode* FindPart(int key, void*& object);
    void DeletePartNode(DrawVehicleEffectNode* node, void* object);
};

}  // namespace nfs::car
