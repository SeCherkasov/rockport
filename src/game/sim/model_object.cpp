#include "core/original_data/shared/camera_support_tables.h"
#include "core/original_data/shared/simulation_dispatch_tables.h"
#include "core/original_data/shared/registered_physics_dispatch.h"
#include "game/sim/model_object.h"
#include "game/sim/model_gameplay.h"
#include "core/hook.h"
#include "game/memory/legacy/memory.h"
#include "game/sim/model_attachment_binding.h"
#include "game/sim/object_lists.h"
#include "game/memory/pools/fast_memory.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"
#include "platform/runtime_cleanup.h"

namespace nfs::sim {
namespace {
struct __attribute__((may_alias)) ModelOwner;
struct __attribute__((may_alias)) ModelOwnerTable {
    void* unknown00[5];
    using Value = unsigned NFS_THISCALL(ModelOwner*);
    Value* volatile value;
    using Scale = float NFS_THISCALL(ModelOwner*);
    Scale* volatile scale;
    void* unknown1c[15];
    using Next = ModelOwner* NFS_THISCALL(ModelOwner*);
    Next* volatile next;
};
struct __attribute__((may_alias)) ModelOwner {
    ModelOwnerTable* volatile table;
};
static_assert(offsetof(ModelOwnerTable, value) == 0x14);
static_assert(offsetof(ModelOwnerTable, scale) == 0x18);
static_assert(offsetof(ModelOwnerTable, next) == 0x58);

void RegisterInterface(RegisteredInterface& entry, InterfaceRegistry* registry,
                       unsigned key) {
    entry.table = NFS_AT(sharedUnitAndBaseInterface, 4u);
    entry.registry = registry;
    registry->Insert(key, &entry);
}
}  // namespace

void ModelLink::Clear() {
    for (ModelLink* node = next; node != this; node = next) {
        ModelLink* const following = node->next;
        ModelLink* const previous = node->previous;
        previous->next = following;
        following->previous = previous;
        const unsigned owner = reinterpret_cast<unsigned>(node) - 0x18u;
        if (owner != 0u) {
            using Delete = void NFS_THISCALL(void*, unsigned);
            auto** const table = *reinterpret_cast<Delete***>(owner);
            table[0](reinterpret_cast<void*>(owner), 1u);
        }
    }
}

struct ModelObject::Lifetime {
    enum class Credit : int {
        None = -1,
        BaseObject,
        AttachmentInterface,
        ModelInterface,
        EnrollmentInterface,
        ModelRegistry,
        ResourceStorage,
        LinkedObjects,
    };

    static_assert(static_cast<int>(Credit::LinkedObjects) == 6);

    ModelObject* model;
    const ModelConstructionArguments* arguments;
    volatile Credit credit = Credit::None;

    void AcquireInterfaces();
    void* PublishState();
    void BindOwner(void* owner);
    void RestoreTables();
    void ReleaseServices();
    void ReleaseLinkedObjects();
    void ReleaseResourceStorage();
    void ReleaseInterfaces();
};
void ModelObject::ReleaseCredit(void* payload) {
    auto& operation = *static_cast<Lifetime*>(payload);
    ModelObject* const model = operation.model;
    const auto credit = operation.credit;
    operation.credit = static_cast<Lifetime::Credit>(static_cast<int>(credit) - 1);
    switch (credit) {
    case Lifetime::Credit::LinkedObjects: model->links.Clear(); break;
    case Lifetime::Credit::ResourceStorage: model->resources.Release(2u, nullptr); break;
    case Lifetime::Credit::ModelRegistry: {
        const unsigned member = reinterpret_cast<unsigned>(model) + 0x48u;
        ModelObjectLists().Remove(member != 0u ? member - 0x48u : 0u);
        break;
    }
    case Lifetime::Credit::EnrollmentInterface: model->enrollmentInterface.Release(); break;
    case Lifetime::Credit::ModelInterface: model->modelInterface.Destroy(); break;
    case Lifetime::Credit::AttachmentInterface: model->attachmentInterface.Release(); break;
    case Lifetime::Credit::BaseObject: model->object.Destroy(); break;
    case Lifetime::Credit::None: break;
    }
}
void ModelObject::ReleaseRemaining(void* payload) {
    if (static_cast<int>(static_cast<Lifetime*>(payload)->credit) >= 0)
        platform::RunWithRuntimeCleanup(ReleaseCredit, ReleaseRemaining, payload);
}

ModelObject* ModelObject::Initialize(void* storage, void* owner, unsigned second,
                                      unsigned third, unsigned source) {
    const ModelConstructionArguments arguments{owner, second, third, source};
    return InitializeArguments(storage, arguments);
}
ModelObject* ModelObject::InitializeArguments(void* storage,
    const ModelConstructionArguments& arguments) {
    Lifetime operation{static_cast<ModelObject*>(storage), &arguments};
    platform::RunWithRuntimeCleanup(ConstructStorage, ReleaseRemaining, &operation);
    return operation.model;
}
void ModelObject::ConstructStorage(void* payload) {
    auto& operation = *static_cast<Lifetime*>(payload);
    operation.AcquireInterfaces();
    void* const owner = operation.PublishState();
    if (owner != nullptr) operation.BindOwner(owner);
    operation.credit = Lifetime::Credit::None;
}

void ModelObject::Lifetime::AcquireInterfaces() {
    auto* const model = this->model;
    const auto& incoming = static_cast<const volatile ModelConstructionArguments&>(*arguments);
    SimObject::Initialize(model, incoming.source + 4u);
    credit = Credit::BaseObject;
    auto* const registry = model != nullptr ? &model->object.interfaceRegistry : nullptr;
    RegisterInterface(model->attachmentInterface, registry, CodeAddress(0x00402820u));
    model->attachmentInterface.table = NFS_AT(registeredInterfaceBaseDispatch);
    credit = Credit::AttachmentInterface;
    car::IModel::Initialize(&model->modelInterface, registry);
    credit = Credit::ModelInterface;
    RegisterInterface(model->enrollmentInterface, registry, CodeAddress(0x00668440u));
    model->enrollmentInterface.table = NFS_AT(cinematicEnrollmentDispatch);
    credit = Credit::EnrollmentInterface;
}

void* ModelObject::Lifetime::PublishState() {
    auto* const model = this->model;
    const auto& incoming = static_cast<const volatile ModelConstructionArguments&>(*arguments);
    model->retirementFlag = 0u;
    ModelObjectLists().Register(reinterpret_cast<unsigned>(model));
    const unsigned third = incoming.third;
    const unsigned second = incoming.second;
    model->enrollmentInterface.table = NFS_AT(rdata_008B0798, 0x114u);
    void* const owner = incoming.owner;
    model->object.table = NFS_AT(simModelObjectDispatch);
    model->object.taskInterface.table = NFS_AT(simModelTaskDispatch);
    model->attachmentInterface.table = NFS_AT(simModelAttachmentDispatch);
    model->modelInterface.field_0 = NFS_AT(simModelDispatch);
    model->owner = owner;
    model->lastOwner = nullptr;
    model->unknown54 = third;
    model->unknown58 = second;
    model->heldSound = nullptr;
    model->attachments = nullptr;
    model->unknown64 = 0u;
    model->unknown68 = 0u;
    model->ownerMissing = owner == nullptr ? 1u : 0u;
    model->heldService = nullptr;
    auto& resources = static_cast<volatile ModelObject*>(model)->resources;
    resources.first = nullptr;
    resources.last = nullptr;
    resources.end = nullptr;
    model->post = nullptr;
    model->ownerValue = 0u;
    model->ownerScaleBits = 0u;
    model->links.next = &model->links;
    model->links.previous = &model->links;
    credit = Credit::LinkedObjects;
    return owner;
}

void ModelObject::Lifetime::BindOwner(void* owner) {
    auto* const model = this->model;
    class OwnerServices final : public ModelOwnerServices {
    public:
        explicit OwnerServices(ModelObject* model) : model_(model) {}
        unsigned Value(void* object) override {
            auto* owner = static_cast<ModelOwner*>(object);
            return owner->table->value(owner);
        }
        float Scale(void* object) override {
            auto* owner = static_cast<ModelOwner*>(object);
            return owner->table->scale(owner);
        }
        void Attach(void* owner) override {
            reinterpret_cast<ModelAttachmentBinding*>(&model_->attachmentInterface)->Attach(owner);
        }
        void* Next(void* object) override {
            auto* owner = static_cast<ModelOwner*>(object);
            return owner->table->next(owner);
        }
    private:
        ModelObject* model_;
    } services(model);
    BindModelOwner({owner, &model->lastOwner, &model->ownerValue,
                   &model->ownerScaleBits}, services);
}

void* NFS_THISCALL ModelObject::OwnerOrModelInterface(car::IModel* model) {
    constexpr auto modelOffset = offsetof(ModelObject, modelInterface);
    constexpr auto ownerOffset = offsetof(ModelObject, lastOwner) - modelOffset;
    const auto address = reinterpret_cast<unsigned>(model);
    auto* const owner = reinterpret_cast<void* const volatile*>(address + ownerOffset);
    if (void* const lastOwner = *owner)
        return lastOwner;
    // The native null-base check occurs after the owner cell has been read.
    return address != modelOffset ? model : nullptr;
}

void ModelObject::DestroyStorage(void* payload) {
    auto& operation = *static_cast<Lifetime*>(payload);
    operation.RestoreTables();
    operation.ReleaseServices();
    operation.ReleaseLinkedObjects();
    operation.ReleaseResourceStorage();
    operation.ReleaseInterfaces();
}

void ModelObject::Lifetime::RestoreTables() {
    auto* const model = this->model;
    model->object.table = NFS_AT(simModelObjectDispatch);
    model->object.taskInterface.table = NFS_AT(simModelTaskDispatch);
    model->attachmentInterface.table = NFS_AT(simModelAttachmentDispatch);
    model->modelInterface.field_0 = NFS_AT(simModelDispatch);
    model->enrollmentInterface.table = NFS_AT(rdata_008B0798, 0x114u);
}

void ModelObject::Lifetime::ReleaseServices() {
    auto* const model = this->model;
    void* const attachments = model->attachments;
    credit = Credit::LinkedObjects;
    if (attachments != nullptr) {
        using Delete = void NFS_THISCALL(void*, unsigned);
        auto** const table = *static_cast<Delete***>(attachments);
        table[0](attachments, 1u);
        model->attachments = nullptr;
    }
    ObjectService* const post = model->post;
    if (post != nullptr) {
        model->object.serviceCount = model->object.serviceCount - 1u;
        if (post->closed != 1u) {
            ObjectServiceTable* const table = post->table;
            post->closed = 1u;
            table->close(post);
        }
        model->post = nullptr;
    }
    auto* const held = static_cast<ObjectService*>(model->heldService);
    if (held != nullptr) {
        held->table->close(held);
        model->heldService = nullptr;
    }
}

void ModelObject::Lifetime::ReleaseLinkedObjects() {
    auto* const model = this->model;
    // Both walks are observable: cleanup credit changes between them.
    model->links.Clear();
    credit = Credit::ResourceStorage;
    model->links.Clear();
}

void ModelObject::Lifetime::ReleaseResourceStorage() {
    auto* const model = this->model;
    auto& resources = static_cast<volatile ModelObject*>(model)->resources;
    void* const resourceBuffer = resources.first;
    credit = Credit::ModelRegistry;
    if (resourceBuffer != nullptr) {
        const unsigned bytes = (reinterpret_cast<unsigned>(resources.end) -
                                reinterpret_cast<unsigned>(resourceBuffer)) & ~3u;
        memory::FastMem::Global().Free(resourceBuffer, bytes, nullptr);
    }
    resources.first = nullptr;
    resources.last = nullptr;
    resources.end = nullptr;
    const unsigned member = reinterpret_cast<unsigned>(model) + 0x48u;
    ModelObjectLists().Remove(member != 0u ? member - 0x48u : 0u);
}

void ModelObject::Lifetime::ReleaseInterfaces() {
    auto* const model = this->model;
    model->enrollmentInterface.table = NFS_AT(sharedUnitAndBaseInterface, 4u);
    auto* const enrollmentRegistry = static_cast<InterfaceRegistry*>(
        model->enrollmentInterface.registry);
    credit = Credit::ModelInterface;
    enrollmentRegistry->Remove(&model->enrollmentInterface);
    credit = Credit::AttachmentInterface;
    model->modelInterface.Destroy();
    model->attachmentInterface.table = NFS_AT(sharedUnitAndBaseInterface, 4u);
    auto* const attachmentRegistry = static_cast<InterfaceRegistry*>(
        model->attachmentInterface.registry);
    credit = Credit::BaseObject;
    attachmentRegistry->Remove(&model->attachmentInterface);
    credit = Credit::None;
    model->object.Destroy();
}

void ModelObject::Destroy() {
    Lifetime operation{this, nullptr};
    platform::RunWithRuntimeCleanup(DestroyStorage, ReleaseRemaining, &operation);
}
bool ModelObject::Retire() {
    retirementFlag = 1u;
    return ModelObjectLists().Retire(reinterpret_cast<unsigned>(this));
}
void NFS_THISCALL ModelObject::ReleaseStorage(void* storage) {
    static_cast<ModelObject*>(storage)->Destroy();
}

// 0x006F97D0: native callers supply four-byte stack alignment.
__attribute__((force_align_arg_pointer))
void* NFS_THISCALL ModelObject::Delete(void* storage, unsigned flags) {
    ModelObject::ReleaseStorage(storage);
    if ((flags & 1) != 0 && storage != nullptr) {
        memory::FastMemFree(memory::kFastMem, storage, 0x94, nullptr);
    }
    return storage;
}

namespace {
const ModelObject& ModelOwnerFromModelFace(const car::IModel* face) {
    return *reinterpret_cast<const ModelObject*>(
        reinterpret_cast<const unsigned char*>(face) - offsetof(ModelObject, modelInterface));
}
}  // namespace

unsigned NFS_THISCALL ModelObject::HasNoPost(const car::IModel* face) {
    static_assert(offsetof(ModelObject, post) - offsetof(ModelObject, modelInterface) == 0x4c);
    return ModelOwnerFromModelFace(face).post == nullptr;
}

template <std::size_t Field>
__attribute__((naked, noipa))
float NFS_THISCALL ReadModelFloat(const car::IModel*) {
    asm volatile("flds %c0(%%ecx)\n\tret"
                 :: "i"(Field - offsetof(ModelObject, modelInterface)) : "memory");
}

template <std::size_t Field>
__attribute__((naked, noipa))
unsigned char NFS_THISCALL ReadModelFlag(const car::IModel*) {
    asm volatile("movb %c0(%%ecx),%%al\n\tret"
                 :: "i"(Field - offsetof(ModelObject, modelInterface))
                 : "eax", "memory");
}

unsigned* NFS_THISCALL ModelObject::StoreConstructionWordEntry(const car::IModel*, unsigned*) {
    static_assert(offsetof(ModelObject, unknown54) - offsetof(ModelObject, modelInterface) == 0x20);
    // Five IModel tables share this caller-buffer reply. ECX also carries the
    // copied word, while EDX and flags stay unchanged.
    asm volatile(
        "movl 0x20(%ecx), %ecx\n\t"
        "movl 4(%esp), %eax\n\t"
        "movl %ecx, (%eax)\n\t"
        "ret $4");
}

unsigned NFS_THISCALL ModelField58Entry(const car::IModel* face) {
    static_assert(offsetof(ModelObject, unknown58) - offsetof(ModelObject, modelInterface) == 0x24);
    return ModelOwnerFromModelFace(face).unknown58;
}

void* NFS_THISCALL ModelHeldServiceEntry(const car::IModel* face) {
    static_assert(offsetof(ModelObject, heldService) - offsetof(ModelObject, modelInterface) == 0x38);
    return ModelOwnerFromModelFace(face).heldService;
}

void* NFS_THISCALL ModelCurrentOwnerEntry(const car::IModel* face) {
    static_assert(offsetof(ModelObject, owner) - offsetof(ModelObject, modelInterface) == 0x18);
    return ModelOwnerFromModelFace(face).owner;
}

void* NFS_THISCALL ModelHeldSoundEntry(const car::IModel* face) {
    static_assert(offsetof(ModelObject, heldSound) - offsetof(ModelObject, modelInterface) == 0x28);
    return ModelOwnerFromModelFace(face).heldSound;
}

unsigned NFS_THISCALL SetModelOwnerState(car::IModel* face, unsigned value,
                                        unsigned scaleBits) {
    constexpr auto faceOffset = offsetof(ModelObject, modelInterface);
    static_assert(offsetof(ModelObject, ownerValue) - faceOffset == 0x50);
    static_assert(offsetof(ModelObject, ownerScaleBits) - faceOffset == 0x54);
    auto& model = *reinterpret_cast<ModelObject*>(
        reinterpret_cast<unsigned char*>(face) - faceOffset);
    // The original captures both stack words before touching the owner.
    asm volatile("" : "+r"(value), "+r"(scaleBits) : : "memory");
    model.ownerValue = value;
    model.ownerScaleBits = scaleBits;
    return value;
}

unsigned NFS_THISCALL ModelOwnerValueEntry(const car::IModel* face) {
    static_assert(offsetof(ModelObject, ownerValue) - offsetof(ModelObject, modelInterface) == 0x50);
    return ModelOwnerFromModelFace(face).ownerValue;
}
}  // namespace nfs::sim

NFS_BIND_CODE(0x006725A0, nfs::sim::ModelObject::OwnerOrModelInterface);
NFS_DIAGNOSTIC_CODE(0x006725A0, nfs::sim::ModelObject::OwnerOrModelInterface);
NFS_BIND_CODE(0x006f97d0, nfs::sim::ModelObject::Delete);
NFS_DIAGNOSTIC_CODE(0x006f97d0, nfs::sim::ModelObject::Delete);

NFS_BIND_CODE(0x00672590, nfs::sim::ModelObject::StoreConstructionWordEntry);
NFS_DIAGNOSTIC_CODE(0x00672590, nfs::sim::ModelObject::StoreConstructionWordEntry);
NFS_BIND_CODE(0x0066ade0, nfs::sim::ModelField58Entry);
NFS_DIAGNOSTIC_CODE(0x0066ade0, nfs::sim::ModelField58Entry);
NFS_BIND_CODE(0x00672560, nfs::sim::ModelHeldServiceEntry);
NFS_DIAGNOSTIC_CODE(0x00672560, nfs::sim::ModelHeldServiceEntry);
NFS_BIND_CODE(0x006725c0, nfs::sim::ModelCurrentOwnerEntry);
NFS_DIAGNOSTIC_CODE(0x006725c0, nfs::sim::ModelCurrentOwnerEntry);
NFS_BIND_CODE(0x006725d0, nfs::sim::ModelHeldSoundEntry);
NFS_DIAGNOSTIC_CODE(0x006725d0, nfs::sim::ModelHeldSoundEntry);
NFS_BIND_CODE(0x006725f0, nfs::sim::SetModelOwnerState);
NFS_DIAGNOSTIC_CODE(0x006725f0, nfs::sim::SetModelOwnerState);
NFS_BIND_CODE(0x00672610, nfs::sim::ModelOwnerValueEntry);
NFS_DIAGNOSTIC_CODE(0x00672610, nfs::sim::ModelOwnerValueEntry);

NFS_BIND_CODE(0x006e9fb0, nfs::sim::ModelObject::HasNoPost);
NFS_DIAGNOSTIC_CODE(0x006e9fb0, nfs::sim::ModelObject::HasNoPost);
NFS_BIND_CODE(0x00672580, nfs::sim::ReadModelFloat<offsetof(nfs::sim::ModelObject, unknown64)>);
NFS_DIAGNOSTIC_CODE(0x00672580, nfs::sim::ReadModelFloat<offsetof(nfs::sim::ModelObject, unknown64)>);
NFS_BIND_CODE(0x00672620, nfs::sim::ReadModelFloat<offsetof(nfs::sim::ModelObject, ownerScale)>);
NFS_DIAGNOSTIC_CODE(0x00672620, nfs::sim::ReadModelFloat<offsetof(nfs::sim::ModelObject, ownerScale)>);
NFS_BIND_CODE(0x00672570, nfs::sim::ReadModelFlag<offsetof(nfs::sim::ModelObject, unknown68)>);
NFS_DIAGNOSTIC_CODE(0x00672570, nfs::sim::ReadModelFlag<offsetof(nfs::sim::ModelObject, unknown68)>);
NFS_BIND_CODE(0x006725e0, nfs::sim::ReadModelFlag<offsetof(nfs::sim::ModelObject, ownerMissing)>);
NFS_DIAGNOSTIC_CODE(0x006725e0, nfs::sim::ReadModelFlag<offsetof(nfs::sim::ModelObject, ownerMissing)>);
