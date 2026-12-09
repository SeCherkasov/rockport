#include "game/sim/model_object.h"
#include "core/hook.h"

namespace nfs::sim {
struct ModelObjectEntries {
    static void* Initialize(void* storage, const ModelConstructionArguments& arguments) {
        return ModelObject::InitializeArguments(storage, arguments);
    }
};

// The constructor reads owner and the middle words only after registration
// callbacks. Borrow the physical argument cells until those reads occur.
__attribute__((naked)) void* NFS_THISCALL ConstructModelObject(
    void*, void*, unsigned, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $16"
                 :: "i"(&ModelObjectEntries::Initialize));
}
void NFS_THISCALL DestroyModelObject(void* storage) {
    static_cast<ModelObject*>(storage)->Destroy();
}
void NFS_THISCALL ForgetModelReference(void* member, void* object) {
    void* const captured = *static_cast<void* const volatile*>(&object);
    auto* const model = reinterpret_cast<ModelObject*>(
        reinterpret_cast<unsigned>(member) - 0x2cu);
    model->ForgetReference(captured);
}
bool NFS_THISCALL ReleaseModel(void* member) {
    auto* const model = reinterpret_cast<ModelObject*>(
        reinterpret_cast<unsigned>(member) - 0x34u);
    return model->ReleaseModel();
}

template <unsigned Offset>
void* NFS_THISCALL DeleteModelObjectFromInterface(void* face, unsigned flags) {
    return ModelObject::Delete(static_cast<char*>(face) - Offset, flags);
}
}  // namespace nfs::sim
NFS_BIND_CODE(0x006fc5f0, nfs::sim::ConstructModelObject);
NFS_DIAGNOSTIC_CODE(0x006fc5f0, nfs::sim::ConstructModelObject);
NFS_BIND_CODE(0x006f85c0, nfs::sim::DestroyModelObject);
NFS_DIAGNOSTIC_CODE(0x006f85c0, nfs::sim::DestroyModelObject);
NFS_BIND_CODE(0x006f6fa0, nfs::sim::ForgetModelReference);
NFS_DIAGNOSTIC_CODE(0x006f6fa0, nfs::sim::ForgetModelReference);
NFS_BIND_CODE(0x006f7070, nfs::sim::ReleaseModel);
NFS_DIAGNOSTIC_CODE(0x006f7070, nfs::sim::ReleaseModel);

NFS_BIND_CODE(0x006f8750, nfs::sim::DeleteModelObjectFromInterface<0x08u>);
NFS_DIAGNOSTIC_CODE(0x006f8750, nfs::sim::DeleteModelObjectFromInterface<0x08u>);
NFS_BIND_CODE(0x006f8760, nfs::sim::DeleteModelObjectFromInterface<0x2cu>);
NFS_DIAGNOSTIC_CODE(0x006f8760, nfs::sim::DeleteModelObjectFromInterface<0x2cu>);
NFS_BIND_CODE(0x006f8770, nfs::sim::DeleteModelObjectFromInterface<0x34u>);
NFS_DIAGNOSTIC_CODE(0x006f8770, nfs::sim::DeleteModelObjectFromInterface<0x34u>);
NFS_BIND_CODE(0x006f8780, nfs::sim::DeleteModelObjectFromInterface<0x40u>);
NFS_DIAGNOSTIC_CODE(0x006f8780, nfs::sim::DeleteModelObjectFromInterface<0x40u>);

namespace nfs::sim {

bool NFS_THISCALL ReleaseEmbeddedModelFromInterface(void* face) {
    return ReleaseModel(static_cast<char*>(face) - 0xb0);
}

}  // namespace nfs::sim

NFS_BIND_CODE(0x0067bb90, nfs::sim::ReleaseEmbeddedModelFromInterface);
NFS_DIAGNOSTIC_CODE(0x0067bb90, nfs::sim::ReleaseEmbeddedModelFromInterface);
