#include "game/memory/runtime_memory.h"
#include "game/frontend/widgets/festring.h"
#include "core/hook.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
namespace {
using Free = void(void*);

struct StringLifetime {
    FEString* string;
    const FEString* source = nullptr;
    unsigned fieldwise = 0;
    volatile int stage = -1;
};

void UnwindMembers(void* payload);

void ReleaseMember(void* payload) {
    auto& lifetime = *static_cast<StringLifetime*>(payload);
    const int stage = lifetime.stage;
    lifetime.stage = stage - 1;
    if (stage == 1) {
        lifetime.string->text.Destroy();
    } else if (stage == 0) {
        lifetime.string->object.Destroy();
    }
}

void UnwindMembers(void* payload) {
    auto& lifetime = *static_cast<StringLifetime*>(payload);
    if (lifetime.stage >= 0) {
        platform::RunWithRuntimeCleanup(ReleaseMember, UnwindMembers, payload);
    }
}

void InitializeString(void* payload) {
    auto& lifetime = *static_cast<StringLifetime*>(payload);
    FEString* const string = lifetime.string;
    auto* const fields = static_cast<volatile FEString*>(string);
    string->object.Initialize();
    lifetime.stage = 0;
    fields->object.table = NFS_AT(rdata_0089B05C);
    fields->label = nullptr;
    fields->labelHash = 0xffffffffu;
    string->text.Initialize();
    fields->field_6c = 0;
    fields->field_70 = 0;
    fields->field_74 = 0;
    fields->object.kind = 2;
    lifetime.stage = -1;
}

void CopyString(void* payload) {
    auto& lifetime = *static_cast<StringLifetime*>(payload);
    FEString* const string = lifetime.string;
    auto* const fields = static_cast<volatile FEString*>(string);
    const FEString* const source = lifetime.source;
    auto* const incoming = static_cast<const volatile FEString*>(source);
    string->object.CopyInitialize(source, lifetime.fieldwise);
    lifetime.stage = 0;
    fields->object.table = NFS_AT(rdata_0089B05C);
    fields->label = nullptr;
    string->text.CopyInitialize(&source->text);
    fields->field_6c = incoming->field_6c;
    fields->field_70 = incoming->field_70;
    fields->field_74 = incoming->field_74;
    const char* const label = incoming->label;
    lifetime.stage = 1;
    string->SetLabel(label);
    const unsigned length = incoming->text.field_4;
    string->text.SetLength(length);
    lifetime.stage = -1;
}

void DestroyString(void* payload) {
    auto& lifetime = *static_cast<StringLifetime*>(payload);
    FEString* const string = lifetime.string;
    auto* const fields = static_cast<volatile FEString*>(string);
    fields->object.table = NFS_AT(rdata_0089B05C);
    char* const label = fields->label;
    lifetime.stage = 0;
    ::nfs::memory::runtime::Release(label);
    string->text.Destroy();
    lifetime.stage = -1;
    string->object.Destroy();
}

struct CloneAllocation {
    FEString* source;
    const volatile unsigned* fieldwise;
    FEString* block = nullptr;
    volatile bool armed = false;
};

void ReleaseFailedClone(void* payload) {
    auto& allocation = *static_cast<CloneAllocation*>(payload);
    if (allocation.armed) {
        allocation.armed = false;
        CodeAt<Free>(0x00652b00u)(allocation.block);
    }
}

void CloneString(void* payload) {
    auto& allocation = *static_cast<CloneAllocation*>(payload);
    auto* const string = static_cast<FEString*>(
        ::nfs::memory::runtime::Allocate(sizeof(FEString)));
    allocation.block = string;
    allocation.armed = true;
    if (string != nullptr) {
        string->CopyInitialize(allocation.source, *allocation.fieldwise);
    }
    allocation.armed = false;
}
}  // namespace

void FEString::Initialize() {
    StringLifetime lifetime{this};
    platform::RunWithRuntimeCleanup(InitializeString, UnwindMembers, &lifetime);
}

void FEString::CopyInitialize(const FEString* source, unsigned fieldwise) {
    StringLifetime lifetime{this, source, fieldwise};
    platform::RunWithRuntimeCleanup(CopyString, UnwindMembers, &lifetime);
}

FEString* FEString::Clone(unsigned fieldwise) {
    return CloneBorrowed(&fieldwise);
}

FEString* FEString::CloneBorrowed(const volatile unsigned* fieldwise) {
    CloneAllocation allocation{this, fieldwise};
    platform::RunWithRuntimeCleanup(CloneString, ReleaseFailedClone, &allocation);
    return allocation.block;
}

void FEString::Destroy() {
    StringLifetime lifetime{this};
    platform::RunWithRuntimeCleanup(DestroyString, UnwindMembers, &lifetime);
}

FEString* FEString::Delete(unsigned flags) {
    return DeleteBorrowed(reinterpret_cast<const volatile unsigned char*>(&flags));
}

FEString* FEString::DeleteBorrowed(const volatile unsigned char* flags) {
    Destroy();
    if ((*flags & 1u) != 0) {
        CodeAt<Free>(0x00652b00u)(this);
    }
    return this;
}

FEString* NFS_THISCALL FEString::InitializeStorage(FEString* string) {
    string->Initialize();
    return string;
}

void NFS_THISCALL FEString::DestroyStorage(FEString* string) {
    string->Destroy();
}

FEString* NFS_THISCALL FEString::CopyInitializeStorage(
    FEString* string, const FEString* source, unsigned fieldwise) {
    const unsigned volatile heldFieldwise =
        *static_cast<const volatile unsigned*>(&fieldwise);
    const FEString* const volatile heldSource =
        *static_cast<const FEString* const volatile*>(&source);
    string->CopyInitialize(heldSource, heldFieldwise);
    return string;
}

FEString* NFS_THISCALL FEString::CloneStorage(FEString* string, unsigned fieldwise) {
    return string->CloneBorrowed(&fieldwise);
}

FEString* NFS_THISCALL FEString::DeleteStorage(FEString* string, unsigned flags) {
    return string->DeleteBorrowed(reinterpret_cast<const volatile unsigned char*>(&flags));
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0050d780, nfs::frontend::FEString::InitializeStorage);
NFS_DIAGNOSTIC_CODE(0x0050d780, nfs::frontend::FEString::InitializeStorage);
NFS_BIND_CODE(0x0050d7f0, nfs::frontend::FEString::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x0050d7f0, nfs::frontend::FEString::DestroyStorage);
NFS_BIND_CODE(0x005c3c10, nfs::frontend::FEString::CopyInitializeStorage);
NFS_DIAGNOSTIC_CODE(0x005c3c10, nfs::frontend::FEString::CopyInitializeStorage);
NFS_BIND_CODE(0x0050d8f0, nfs::frontend::FEString::CloneStorage);
NFS_DIAGNOSTIC_CODE(0x0050d8f0, nfs::frontend::FEString::CloneStorage);
NFS_BIND_CODE(0x0050d960, nfs::frontend::FEString::DeleteStorage);
NFS_DIAGNOSTIC_CODE(0x0050d960, nfs::frontend::FEString::DeleteStorage);
