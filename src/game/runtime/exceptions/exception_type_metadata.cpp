#include "game/runtime/exceptions/exception_type_metadata.h"
#include "game/memory/runtime_memory.h"
#include "game/string/byte_string.h"
#include "game/thread/runtime_locks.h"
#include "platform/runtime_cleanup.h"
#include "game/runtime/original_data/objects.h"
#include "core/hook.h"
#include "core/original.h"
#include <cstdint>

namespace nfs::runtime {
namespace {
struct __attribute__((may_alias)) DisplacementTablePointer {
    unsigned address;
};
struct __attribute__((may_alias)) DisplacementValue { int value; };
static_assert(sizeof(std::uintptr_t) == 4);

constexpr int kTypeNameCacheLock = 0x0e;
constexpr const void* kNativeTypeInfoTable =
    copy::raw::rdata_008B80D8 + offsetof(copy::Rdata_008B80D8, field_3C);

void ReleaseTypeNameCache(void* payload) {
    const auto& descriptor = *static_cast<const volatile ExceptionTypeDescriptor*>(payload);
    if (descriptor.cachedName != nullptr) {
        memory::runtime::Release(descriptor.cachedName);
    }
}

const char* TypeName(const ExceptionTypeDescriptor* descriptor) {
    return reinterpret_cast<const char*>(descriptor->name);
}

// 0x007C5B56, used by both normal destruction and native unwind.
void UnlockTypeNameCacheOnExit(void*) {
    thread::ThreadRuntimeLocks::Unlock(kTypeNameCacheLock);
}
}  // namespace

constinit NativeExceptionTypeCatalog nativeExceptionTypeCatalog = {
    {kNativeTypeInfoTable, nullptr, ".?AVexception@@"},
    {kNativeTypeInfoTable, nullptr, ".?AVlogic_error@std@@"},
    {kNativeTypeInfoTable, nullptr, ".?AVlength_error@std@@"},
    {kNativeTypeInfoTable, nullptr, ".?AVout_of_range@std@@"},
    {kNativeTypeInfoTable, nullptr, ".?AVbad_cast@@"},
    {kNativeTypeInfoTable, nullptr, ".?AVbad_typeid@@"},
    {kNativeTypeInfoTable, nullptr, ".?AV__non_rtti_object@@"},
    {kNativeTypeInfoTable, nullptr, ".?AVtype_info@@"},
};

void NFS_THISCALL ExceptionTypeDescriptor::Destroy(ExceptionTypeDescriptor* descriptor) {
    volatile unsigned& vtable = descriptor->vtable;
    vtable = NFS_AT(rdata_008B80D8, offsetof(copy::Rdata_008B80D8, field_3C));
    thread::ThreadRuntimeLocks::Lock(kTypeNameCacheLock);
    // 0x007C5AF0 arms its finally after the lock is acquired. The pointer
    // field keeps its old value after the cached name is freed.
    platform::RunWithRuntimeCleanup(ReleaseTypeNameCache, UnlockTypeNameCacheOnExit, descriptor);
}

// 0x007C5B80 keeps the original flags word live across descriptor cleanup.
__attribute__((naked, noipa))
ExceptionTypeDescriptor* NFS_THISCALL ExceptionTypeDescriptor::Delete(
    ExceptionTypeDescriptor*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : [body] "i"(&DeleteIncoming) : "memory");
}

ExceptionTypeDescriptor* ExceptionTypeDescriptor::DeleteIncoming(
    ExceptionTypeDescriptor* descriptor, const volatile unsigned* flags) {
    Destroy(descriptor);
    if ((*flags & 1u) != 0u) {
        memory::runtime::Release(descriptor);
    }
    return descriptor;
}

int CatchTypeClause::Matches(
    const CatchTypeClause* clause, const CatchableTypeIdentity* candidate,
    const ExceptionThrowQualifiers* thrown) {
    const volatile CatchTypeClause& handler = *clause;
    if (handler.descriptor == nullptr) return 1;
    const volatile ExceptionTypeDescriptor& catchType = *handler.descriptor;
    if (catchType.name[0] == 0) return 1;

    const ExceptionTypeDescriptor* const type = handler.descriptor;
    const ExceptionTypeDescriptor* const other =
        static_cast<const volatile CatchableTypeIdentity*>(candidate)->descriptor;
    if (type != other) {
        // The comparison's two names are freshly obtained, candidate first.
        const char* const otherName = TypeName(
            static_cast<const volatile CatchableTypeIdentity*>(candidate)->descriptor);
        const char* const catchName = TypeName(handler.descriptor);
        if (str::bytes::Compare(catchName, otherName) != 0) return 0;
    }

    // Test each requirement before reading the corresponding clause bits.
    // In particular, the comparison may have changed borrowed metadata.
    const volatile CatchableTypeIdentity& identity = *candidate;
    if ((identity.properties & 2u) != 0 && (handler.qualifiers & 8u) == 0)
        return 0;
    const volatile ExceptionThrowQualifiers& qualifiers = *thrown;
    if ((qualifiers.qualifiers & 1u) != 0 && (handler.qualifiers & 1u) == 0)
        return 0;
    if ((qualifiers.qualifiers & 2u) != 0 && (handler.qualifiers & 2u) == 0)
        return 0;
    return 1;
}

char* ExceptionMemberDisplacement::Adjust(
    char* object, const ExceptionMemberDisplacement* displacement) {
    const volatile ExceptionMemberDisplacement& mapping = *displacement;
    const unsigned base = reinterpret_cast<std::uintptr_t>(object);
    unsigned adjusted = base + static_cast<unsigned>(mapping.memberOffset);
    if (mapping.virtualBasePointerOffset < 0)
        return reinterpret_cast<char*>(adjusted);

    const unsigned tableCell =
        base + static_cast<unsigned>(mapping.virtualBasePointerOffset);
    const unsigned table =
        reinterpret_cast<const volatile DisplacementTablePointer*>(tableCell)->address;
    const unsigned entry =
        table + static_cast<unsigned>(mapping.virtualBaseTableOffset);
    adjusted += static_cast<unsigned>(
        reinterpret_cast<const volatile DisplacementValue*>(entry)->value);
    // This final displacement read follows the virtual-base table read.
    adjusted += static_cast<unsigned>(mapping.virtualBasePointerOffset);
    return reinterpret_cast<char*>(adjusted);
}
}  // namespace nfs::runtime

NFS_DIAGNOSTIC_CODE(0x007c5af0, nfs::runtime::ExceptionTypeDescriptor::Destroy);
NFS_DIAGNOSTIC_CODE(0x007c5b56, nfs::runtime::UnlockTypeNameCacheOnExit);
NFS_DIAGNOSTIC_CODE(0x007c5b80, nfs::runtime::ExceptionTypeDescriptor::Delete);
NFS_DIAGNOSTIC_CODE(0x007cfbb0, nfs::runtime::CatchTypeClause::Matches);
NFS_DIAGNOSTIC_CODE(0x007d0460, nfs::runtime::ExceptionMemberDisplacement::Adjust);
