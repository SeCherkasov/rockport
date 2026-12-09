#pragma once
#include <cstddef>

#include "core/original.h"

namespace nfs::runtime {
// The original type_info prefix and the first byte of its inline decorated name.
struct __attribute__((may_alias)) ExceptionTypeDescriptor {
    unsigned vtable;
    char* cachedName;
    signed char name[1];

    static void NFS_THISCALL Destroy(ExceptionTypeDescriptor* descriptor);
    static ExceptionTypeDescriptor* NFS_THISCALL Delete(
        ExceptionTypeDescriptor* descriptor, unsigned flags);

private:
    static ExceptionTypeDescriptor* DeleteIncoming(
        ExceptionTypeDescriptor* descriptor, const volatile unsigned* flags)
        __attribute__((noipa, force_align_arg_pointer));
};

// The native type_info record has an inline NUL-terminated name. The name
// and its padding are part of the record; the cached display name is mutable.
template <std::size_t NameBytes>
struct NativeExceptionTypeRecord {
    const void* vtable;
    char* cachedName;
    char name[NameBytes];
};

struct NativeExceptionTypeCatalog {
    NativeExceptionTypeRecord<16> exception;
    NativeExceptionTypeRecord<24> logicError;
    NativeExceptionTypeRecord<24> lengthError;
    NativeExceptionTypeRecord<24> outOfRange;
    NativeExceptionTypeRecord<16> badCast;
    NativeExceptionTypeRecord<20> badTypeId;
    NativeExceptionTypeRecord<24> nonRttiObject;
    NativeExceptionTypeRecord<16> typeInfo;
};

static_assert(offsetof(NativeExceptionTypeRecord<16>, name) == 8);
static_assert(offsetof(NativeExceptionTypeRecord<20>, name) == 8);
static_assert(offsetof(NativeExceptionTypeRecord<24>, name) == 8);
static_assert(offsetof(NativeExceptionTypeCatalog, logicError) == 0x18);
static_assert(offsetof(NativeExceptionTypeCatalog, lengthError) == 0x38);
static_assert(offsetof(NativeExceptionTypeCatalog, outOfRange) == 0x58);
static_assert(offsetof(NativeExceptionTypeCatalog, badCast) == 0x78);
static_assert(offsetof(NativeExceptionTypeCatalog, badTypeId) == 0x90);
static_assert(offsetof(NativeExceptionTypeCatalog, nonRttiObject) == 0xac);
static_assert(offsetof(NativeExceptionTypeCatalog, typeInfo) == 0xcc);
static_assert(sizeof(NativeExceptionTypeCatalog) == 0xe4);
extern NativeExceptionTypeCatalog nativeExceptionTypeCatalog;

// Non-owning views of the exception metadata read by catch selection/copying.
struct __attribute__((may_alias)) CatchableTypeIdentity {
    unsigned properties;
    const ExceptionTypeDescriptor* descriptor;
};
struct __attribute__((may_alias)) ExceptionThrowQualifiers {
    unsigned qualifiers;
};
struct __attribute__((may_alias)) CatchTypeClause {
    unsigned qualifiers;
    const ExceptionTypeDescriptor* descriptor;

    static int __attribute__((noipa, force_align_arg_pointer)) Matches(
        const CatchTypeClause* clause, const CatchableTypeIdentity* candidate,
        const ExceptionThrowQualifiers* thrown);
};
struct __attribute__((may_alias)) ExceptionMemberDisplacement {
    int memberOffset;
    int virtualBasePointerOffset;
    int virtualBaseTableOffset;

    static char* __attribute__((noipa, force_align_arg_pointer)) Adjust(
        char* object, const ExceptionMemberDisplacement* displacement);
};
static_assert(offsetof(ExceptionTypeDescriptor, cachedName) == 4);
static_assert(offsetof(ExceptionTypeDescriptor, name) == 8);
static_assert(sizeof(CatchableTypeIdentity) == 8);
static_assert(offsetof(CatchableTypeIdentity, descriptor) == 4);
static_assert(sizeof(ExceptionThrowQualifiers) == 4);
static_assert(sizeof(CatchTypeClause) == 8);
static_assert(offsetof(CatchTypeClause, descriptor) == 4);
static_assert(sizeof(ExceptionMemberDisplacement) == 12);
static_assert(offsetof(ExceptionMemberDisplacement, virtualBasePointerOffset) == 4);
static_assert(offsetof(ExceptionMemberDisplacement, virtualBaseTableOffset) == 8);
}  // namespace nfs::runtime
