#include "game/memory/runtime_memory.h"
#include "game/memory/release_transport.h"
#include "game/memory/scalar_deleting_entry.h"
#include "game/frontend/storage/owning_list.h"
#include "game/frontend/storage/multi_pool.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/scripts/fescript.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void NFS_THISCALL SetCount_5bb370(void* node, unsigned count);

namespace {
template <class T>
struct __attribute__((may_alias)) Cell {
    T value;
};

template <class T>
volatile T& At(void* base, unsigned offset) {
    return reinterpret_cast<volatile Cell<T>*>(
        reinterpret_cast<unsigned>(base) + offset)->value;
}

template <class T>
const volatile T& At(const void* base, unsigned offset) {
    return reinterpret_cast<const volatile Cell<T>*>(
        reinterpret_cast<unsigned>(base) + offset)->value;
}

void RestoreBaseTable(FEObject* object) {
    static_cast<volatile FEObject*>(object)->table = NFS_AT(rdata_008A2C14);
}


__attribute__((naked, noipa))
FEObject* NFS_THISCALL DeleteFrontendObjectBase(FEObject*, unsigned) {
    NFS_DELETE_AFTER_BASE_DISPATCH(NFS_AT(rdata_008A2C14), &memory::runtime::ReleaseUnspecified);
}

struct Lifetime {
    FEObject* object;
    const void* volatile* source = nullptr;
    const volatile unsigned* fieldwise = nullptr;
    volatile int stage = -1;
};

void UnwindMembers(void* payload);

void ReleaseMember(void* payload) {
    auto& scope = *static_cast<Lifetime*>(payload);
    const int stage = scope.stage;
    scope.stage = stage - 1;
    switch (stage) {
    case 3: {
        // The pending script is a cdecl argument to the native pool release.
        using Release = unsigned(void*);
        CodeAt<Release>(0x005bcb50u)(const_cast<void*>(*scope.source));
        break;
    }
    case 2:
    case 1: {
        void* const list = reinterpret_cast<unsigned char*>(scope.object) +
                           (stage == 2 ? 0x44 : 0x34);
        FEOwningList::DestroyElement(list);
        break;
    }
    case 0:
        RestoreBaseTable(scope.object);
        break;
    }
}

void UnwindMembers(void* payload) {
    auto& scope = *static_cast<Lifetime*>(payload);
    if (scope.stage >= 0) {
        platform::RunWithRuntimeCleanup(ReleaseMember, UnwindMembers, payload);
    }
}

void DestroyObject(void* payload) {
    auto& scope = *static_cast<Lifetime*>(payload);
    FEObject* const object = scope.object;
    auto* const fields = static_cast<volatile FEObject*>(object);
    fields->table = NFS_AT(rdata_008A2DEC, 4);
    void* const listener =
        *reinterpret_cast<void* const volatile*>(NFS_AT(bss_0091DD04));
    scope.stage = 2;
    if (listener != nullptr) {
        using Listen = void NFS_THISCALL(void*, void*);
        auto* const table = *static_cast<Listen***>(listener);
        table[0](listener, object);
    }
    FEMultiPool::Release(
        reinterpret_cast<FEMultiPool*>(NFS_AT(bss_0091DD1C)),
        reinterpret_cast<void*>(fields->trackData));
    const unsigned name = fields->name;
    if (name != 0) {
        using Free = void(void*);
        ::nfs::memory::runtime::Release(reinterpret_cast<void*>(name));
    }

    scope.stage = 1;
    fields->field_44 = NFS_AT(rdata_008A2C14, 4);
    FEOwningList::Clear(reinterpret_cast<FEOwningList*>(&object->field_44));
    scope.stage = 0;
    fields->field_34 = NFS_AT(rdata_008A2C14, 4);
    FEOwningList::Clear(reinterpret_cast<FEOwningList*>(&object->field_34));
    RestoreBaseTable(object);
    scope.stage = -1;
}

void SpliceAtTail(volatile unsigned& head, volatile unsigned& tail,
                  volatile unsigned& count, void* node, void* previousTail) {
    if (previousTail != nullptr) {
        void* const after = At<void*>(previousTail, 4);
        At<void*>(node, 4) = after;
        if (after != nullptr) {
            At<void*>(after, 8) = node;
        }
        At<void*>(node, 8) = previousTail;
        At<void*>(previousTail, 4) = node;
    } else {
        void* const first = reinterpret_cast<void*>(head);
        At<void*>(node, 4) = first;
        if (first != nullptr) {
            At<void*>(first, 8) = node;
        }
        At<void*>(node, 8) = nullptr;
        head = reinterpret_cast<unsigned>(node);
    }
    if (tail == reinterpret_cast<unsigned>(previousTail)) {
        tail = reinterpret_cast<unsigned>(node);
    }
    count = count + 1u;
}

void SpliceScript(FEObject* object, void* node, void* previousTail) {
    auto* const fields = static_cast<volatile FEObject*>(object);
    // This header's head has a pointer compatibility view in FEObject.
    if (previousTail != nullptr) {
        void* const after = At<void*>(previousTail, 4);
        At<void*>(node, 4) = after;
        if (after != nullptr) {
            At<void*>(after, 8) = node;
        }
        At<void*>(node, 8) = previousTail;
        At<void*>(previousTail, 4) = node;
    } else {
        void* const first = fields->scripts;
        At<void*>(node, 4) = first;
        if (first != nullptr) {
            At<void*>(first, 8) = node;
        }
        At<void*>(node, 8) = nullptr;
        fields->scripts = node;
    }
    if (fields->scriptTail == reinterpret_cast<unsigned>(previousTail)) {
        fields->scriptTail = reinterpret_cast<unsigned>(node);
    }
    fields->scriptCount = fields->scriptCount + 1u;
}

void* FindByKey(void* script, unsigned key) {
    while (script != nullptr) {
        if (At<unsigned>(script, 0x30) == key) {
            break;
        }
        script = At<void*>(script, 4);
    }
    return script;
}

void CopyObject(void* payload) {
    auto& scope = *static_cast<Lifetime*>(payload);
    FEObject* const object = scope.object;
    auto* const fields = static_cast<volatile FEObject*>(object);
    fields->field_4 = 0xabadcafeu;
    fields->field_8 = 0xabadcafeu;
    fields->table = NFS_AT(rdata_008A2DEC, 4);
    fields->field_10 = 0;
    fields->name = 0;
    fields->flags = 0;
    fields->field_24 = 0;
    fields->field_28 = 0;
    fields->trackData = 0;
    scope.stage = 0;
    fields->field_34 = NFS_AT(rdata_008A2C14, 4);
    fields->responseHead = 0;
    fields->responseTail = 0;
    fields->responseCount = 0;
    fields->field_44 = NFS_AT(rdata_008A2C14, 4);
    fields->scripts = nullptr;
    fields->scriptTail = 0;
    fields->scriptCount = 0;

    auto* const serial = reinterpret_cast<volatile unsigned*>(
        NFS_AT(data_008F56C4));
    const unsigned nextSerial = *serial;
    const void* source = *scope.source;
    *serial = nextSerial + 1u;
    void* const previousBuffer = reinterpret_cast<void*>(fields->trackData);
    fields->serial = nextSerial;
    const unsigned size = At<unsigned>(source, 0x30);
    scope.stage = 2;
    FEMultiPool::Release(reinterpret_cast<FEMultiPool*>(NFS_AT(bss_0091DD1C)), previousBuffer);
    fields->trackData = 0;
    void* const buffer =
        FEMultiPool::Allocate(reinterpret_cast<FEMultiPool*>(NFS_AT(bss_0091DD1C)), size);
    fields->trackBytes = size;
    fields->trackData = reinterpret_cast<unsigned>(buffer);
    FillBlock(buffer, 0u, size);

    fields->kind = At<unsigned>(source, 0x18);
    fields->flags = At<unsigned>(source, 0x1c);
    fields->field_20 = At<unsigned short>(source, 0x20);
    fields->field_22 = At<unsigned short>(source, 0x22);
    fields->field_24 = At<unsigned>(source, 0x24);
    using SetName = void NFS_THISCALL(void*, const char*);
    CodeAt<SetName>(0x005b12f0u)(object, At<const char*>(source, 0x14));

    using AcquireNode = void* NFS_THISCALL(void*);
    void* entry = At<void*>(source, 0x3c);
    const bool copiedResponses = entry != nullptr;
    while (entry != nullptr) {
        void* const node = CodeAt<AcquireNode>(0x005c1d00u)(
            reinterpret_cast<void*>(NFS_AT(bss_0091DD3C)));
        At<unsigned>(node, 4) = 0xabadcafeu;
        At<unsigned>(node, 8) = 0xabadcafeu;
        At<unsigned>(node, 0) = NFS_AT(rdata_008A2C14, 0x14);
        At<unsigned>(node, 0xc) = 0;
        At<unsigned>(node, 0x10) = 0;
        At<unsigned>(node, 0x14) = 0;
        const unsigned cells = At<unsigned>(entry, 0x10);
        SetCount_5bb370(node, cells);
        At<unsigned>(node, 0xc) = At<unsigned>(entry, 0xc);
        if (cells != 0) {
            unsigned offset = 0;
            unsigned remaining = cells;
            do {
                using CopyCell = void NFS_THISCALL(void*, const void*);
                const unsigned sourceBuffer = At<unsigned>(entry, 0x14);
                const unsigned destinationBuffer = At<unsigned>(node, 0x14);
                CodeAt<CopyCell>(0x005bb260u)(
                    reinterpret_cast<void*>(destinationBuffer + offset),
                    reinterpret_cast<const void*>(sourceBuffer + offset));
                offset += 0xcu;
                --remaining;
            } while (remaining != 0);
        }
        void* const tail = reinterpret_cast<void*>(fields->responseTail);
        SpliceAtTail(fields->responseHead, fields->responseTail,
                     fields->responseCount, node, tail);
        entry = At<void*>(entry, 4);
    }

    if (copiedResponses) {
        source = *scope.source;
    }
    void* incoming = At<void*>(source, 0x4c);
    while (incoming != nullptr) {
        void* const node = CodeAt<AcquireNode>(0x005c1c40u)(
            reinterpret_cast<void*>(NFS_AT(bss_0091DD0C)));
        At<unsigned>(node, 0x2c) = 0;
        At<unsigned>(node, 0x30) = 0;
        At<unsigned>(node, 0xc) = 0;
        At<unsigned>(node, 0x14) = 0;
        At<unsigned>(node, 0x18) = 0;
        At<unsigned>(node, 0x1c) = 0;
        At<unsigned>(node, 0x20) = 0;
        *scope.source = node;
        const unsigned fieldwise = *scope.fieldwise;
        scope.stage = 3;
        void* const built = FEScript::CopyConstruct(
            static_cast<FEScript*>(node), static_cast<FEScript*>(incoming),
            fieldwise);
        void* const tail = reinterpret_cast<void*>(fields->scriptTail);
        scope.stage = 2;
        if (built != nullptr) {
            SpliceScript(object, built, tail);
        }
        incoming = At<void*>(incoming, 4);
    }

    void* settled = fields->scripts;
    if (settled != nullptr) {
        settled = FindByKey(settled,
                           At<unsigned>(At<void*>(source, 0x54), 0x30));
    }
    fields->currentScript = settled;
    if (settled != nullptr) {
        object->ApplyCurrentTrackOffsets();
    }
    void* old = At<void*>(source, 0x4c);
    void* fresh = fields->scripts;
    while (old != nullptr) {
        void* const referenced = At<void*>(old, 0x18);
        if (referenced != nullptr) {
            void* const head = fields->scripts;
            void* found = nullptr;
            if (head != nullptr) {
                found = FindByKey(head, At<unsigned>(referenced, 0x30));
            }
            At<void*>(fresh, 0x18) = found;
        }
        old = At<void*>(old, 4);
        fresh = At<void*>(fresh, 4);
    }
    scope.stage = -1;
}

struct CloneAllocation {
    FEObject* source;
    const volatile unsigned* fieldwise;
    FEObject* block = nullptr;
    volatile bool armed = false;
};

void ReleaseFailedClone(void* payload) {
    auto& allocation = *static_cast<CloneAllocation*>(payload);
    if (allocation.armed) {
        allocation.armed = false;
        using Free = void(void*);
        CodeAt<Free>(0x00652b00u)(allocation.block);
    }
}

void CloneObject(void* payload) {
    auto& allocation = *static_cast<CloneAllocation*>(payload);
    auto* const object = static_cast<FEObject*>(
        ::nfs::memory::runtime::Allocate(sizeof(FEObject)));
    allocation.block = object;
    allocation.armed = true;
    if (object != nullptr) {
        object->CopyInitialize(allocation.source, *allocation.fieldwise);
    }
    allocation.armed = false;
}
}  // namespace

FEObject* FEObject::Initialize() {
    auto* const fields = static_cast<volatile FEObject*>(this);
    fields->table = NFS_AT(rdata_008A2DEC, 4);
    fields->field_4 = 0xabadcafeu;
    fields->field_8 = 0xabadcafeu;
    fields->field_10 = 0;
    fields->name = 0;
    fields->flags = 0;
    fields->field_20 = 0;
    fields->field_24 = 0;
    fields->field_28 = 0;
    fields->trackData = 0;
    fields->trackBytes = 0;
    fields->responseHead = 0;
    fields->responseTail = 0;
    fields->responseCount = 0;
    fields->field_34 = NFS_AT(rdata_008A2C14, 4);
    fields->field_44 = NFS_AT(rdata_008A2C14, 4);
    fields->scripts = nullptr;
    fields->scriptTail = 0;
    fields->scriptCount = 0;
    fields->field_58 = 0;
    auto* const serial = reinterpret_cast<volatile unsigned*>(
        NFS_AT(data_008F56C4));
    const unsigned nextSerial = *serial;
    *serial = nextSerial + 1u;
    fields->serial = nextSerial;
    return this;
}

void FEObject::CopyInitialize(const void* source, unsigned fieldwise) {
    CopyInitializeBorrowed(&source, &fieldwise);
}

void FEObject::CopyInitializeBorrowed(
    const void* volatile* source, const volatile unsigned* fieldwise) {
    Lifetime scope{this, source, fieldwise};
    platform::RunWithRuntimeCleanup(CopyObject, UnwindMembers, &scope);
}

void FEObject::Destroy() {
    Lifetime scope{this};
    platform::RunWithRuntimeCleanup(DestroyObject, UnwindMembers, &scope);
}

FEObject* FEObject::Clone(unsigned fieldwise) {
    return CloneBorrowed(&fieldwise);
}

FEObject* FEObject::CloneBorrowed(const volatile unsigned* fieldwise) {
    CloneAllocation allocation{this, fieldwise};
    platform::RunWithRuntimeCleanup(CloneObject, ReleaseFailedClone, &allocation);
    return allocation.block;
}

FEObject* FEObject::Delete(unsigned flags) {
    return DeleteBorrowed(reinterpret_cast<const volatile unsigned char*>(&flags));
}

FEObject* FEObject::DeleteBorrowed(const volatile unsigned char* flags) {
    Destroy();
    if ((*flags & 1u) != 0) {
        using Free = void(void*);
        CodeAt<Free>(0x00652b00u)(this);
    }
    return this;
}

FEObject* NFS_THISCALL FEObject::InitializeStorage(FEObject* object) {
    return object->Initialize();
}

void NFS_THISCALL FEObject::DestroyStorage(FEObject* object) {
    object->Destroy();
}

FEObject* NFS_THISCALL FEObject::CopyInitializeStorage(
    FEObject* object, const void* source, unsigned fieldwise) {
    object->CopyInitializeBorrowed(&source, &fieldwise);
    return object;
}

FEObject* NFS_THISCALL FEObject::CloneStorage(FEObject* object, unsigned fieldwise) {
    return object->CloneBorrowed(&fieldwise);
}

FEObject* NFS_THISCALL FEObject::DeleteStorage(FEObject* object, unsigned flags) {
    return object->DeleteBorrowed(reinterpret_cast<const volatile unsigned char*>(&flags));
}

namespace {

__attribute__((naked, noipa, no_icf))
void NFS_THISCALL DestroyWidgetWithTable2DF8(FEObject*) {
    asm volatile("movl %[table], (%%ecx)\n\tjmp %P[base]"
        : : [table] "i"(NFS_AT(rdata_008A2DEC, 0xc)),
            [base] "i"(&FEObject::DestroyStorage) : "memory");
}

__attribute__((naked, noipa, no_icf))
FEObject* NFS_THISCALL DeleteWidgetWithTable2DF8(FEObject*, unsigned) {
    NFS_DELETE_AFTER_OWNED_DESTRUCTION(&DestroyWidgetWithTable2DF8, &memory::runtime::Release);
}

__attribute__((naked, noipa, no_icf))
void NFS_THISCALL DestroyWidgetWithTable2E04(FEObject*) {
    asm volatile("movl %[table], (%%ecx)\n\tjmp %P[base]"
        : : [table] "i"(NFS_AT(rdata_008A2DEC, 0x18)),
            [base] "i"(&FEObject::DestroyStorage) : "memory");
}

__attribute__((naked, noipa, no_icf))
FEObject* NFS_THISCALL DeleteWidgetWithTable2E04(FEObject*, unsigned) {
    NFS_DELETE_AFTER_OWNED_DESTRUCTION(&DestroyWidgetWithTable2E04, &memory::runtime::Release);
}

__attribute__((naked, noipa, no_icf))
void NFS_THISCALL DestroyWidgetWithTable2E0C(FEObject*) {
    asm volatile("movl %[table], (%%ecx)\n\tjmp %P[base]"
        : : [table] "i"(NFS_AT(rdata_008A2DEC, 0x20)),
            [base] "i"(&FEObject::DestroyStorage) : "memory");
}

__attribute__((naked, noipa, no_icf))
FEObject* NFS_THISCALL DeleteWidgetWithTable2E0C(FEObject*, unsigned) {
    NFS_DELETE_AFTER_OWNED_DESTRUCTION(&DestroyWidgetWithTable2E0C, &memory::runtime::Release);
}

}  // namespace
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005bc050, nfs::frontend::FEObject::InitializeStorage);
NFS_DIAGNOSTIC_CODE(0x005bc050, nfs::frontend::FEObject::InitializeStorage);
NFS_BIND_CODE(0x005bc0c0, nfs::frontend::FEObject::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x005bc0c0, nfs::frontend::FEObject::DestroyStorage);
NFS_BIND_CODE(0x005c31a0, nfs::frontend::FEObject::CopyInitializeStorage);
NFS_DIAGNOSTIC_CODE(0x005c31a0, nfs::frontend::FEObject::CopyInitializeStorage);
NFS_BIND_CODE(0x005c3470, nfs::frontend::FEObject::CloneStorage);
NFS_DIAGNOSTIC_CODE(0x005c3470, nfs::frontend::FEObject::CloneStorage);
NFS_BIND_CODE(0x005bec10, nfs::frontend::FEObject::DeleteStorage);
NFS_DIAGNOSTIC_CODE(0x005bec10, nfs::frontend::FEObject::DeleteStorage);
NFS_BIND_CODE(0x005ad360, nfs::frontend::DeleteFrontendObjectBase);
NFS_DIAGNOSTIC_CODE(0x005ad360, nfs::frontend::DeleteFrontendObjectBase);

NFS_BIND_CODE(0x005bc230, nfs::frontend::DestroyWidgetWithTable2DF8);
NFS_DIAGNOSTIC_CODE(0x005bc230, nfs::frontend::DestroyWidgetWithTable2DF8);
NFS_BIND_CODE(0x005bc210, nfs::frontend::DeleteWidgetWithTable2DF8);
NFS_DIAGNOSTIC_CODE(0x005bc210, nfs::frontend::DeleteWidgetWithTable2DF8);
NFS_BIND_CODE(0x005bc700, nfs::frontend::DestroyWidgetWithTable2E04);
NFS_DIAGNOSTIC_CODE(0x005bc700, nfs::frontend::DestroyWidgetWithTable2E04);
NFS_BIND_CODE(0x005bc6e0, nfs::frontend::DeleteWidgetWithTable2E04);
NFS_DIAGNOSTIC_CODE(0x005bc6e0, nfs::frontend::DeleteWidgetWithTable2E04);
NFS_BIND_CODE(0x005bcc90, nfs::frontend::DestroyWidgetWithTable2E0C);
NFS_DIAGNOSTIC_CODE(0x005bcc90, nfs::frontend::DestroyWidgetWithTable2E0C);
NFS_BIND_CODE(0x005bcc70, nfs::frontend::DeleteWidgetWithTable2E0C);
NFS_DIAGNOSTIC_CODE(0x005bcc70, nfs::frontend::DeleteWidgetWithTable2E0C);
