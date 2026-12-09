#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::sim { struct InterfaceRegistry; }

namespace nfs::car {

// The registration at +0x0c has no fields: it only registers this object's
// address in the global model list. The following interface is not a member.
struct __attribute__((may_alias)) IModel {
    union { unsigned volatile table; unsigned volatile field_0; };
    union { sim::InterfaceRegistry* volatile registry; void* volatile field_4; };
    unsigned volatile modelId;

    static IModel* Initialize(void* storage, sim::InterfaceRegistry* registry);
    static void UpdateAllEncoded(unsigned stepBits);
    using Visitor = void(IModel*);
    static Visitor* VisitSnapshot(Visitor* visitor);
    void Destroy();
    static void NFS_THISCALL ReleaseStorage(void* storage);

private:
    friend struct IModelEntries;
    struct Lifetime;
    void RegisterIdentity();
    void RemoveIdentity();
    void RegisterModel();
    void RemoveModel();
    void* DestroyResult();
    static Visitor* VisitSnapshotArgument(Visitor* const& visitor);
    static void ConstructStorage(void* payload);
    static void DestroyStorage(void* payload);
    static void ReleaseCredit(void* payload);
    static void ReleaseRemaining(void* payload);
};

static_assert(sizeof(IModel) == 0x0c);
static_assert(offsetof(IModel, field_0) == 0x0);
static_assert(offsetof(IModel, field_4) == 0x4);
static_assert(offsetof(IModel, modelId) == 0x8);

}  // namespace nfs::car
