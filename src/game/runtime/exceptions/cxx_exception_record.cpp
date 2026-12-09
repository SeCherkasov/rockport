#include "game/runtime/exceptions/cxx_exception_record.h"

#include "core/hook.h"
#include "platform/native_exception.h"

#include <cstddef>

namespace nfs::runtime {
namespace {
constexpr unsigned kCxxException = 0xe06d7363u;
constexpr unsigned kNoncontinuable = 1u;
constexpr unsigned kParameterCount = 3u;
constexpr unsigned kOriginalCxxFormat = 0x19930520u;
constexpr unsigned kCompatibleCxxFormat = 0x19930521u;

struct CxxThrowParameters {
    unsigned format;
    void* object;
    const void* throwInfo;
};

struct __attribute__((may_alias)) CxxExceptionRecord {
    unsigned code;
    unsigned flags;
    const void* nestedRecord;
    const void* address;
    unsigned parameterCount;
    CxxThrowParameters parameters;
};

struct __attribute__((may_alias)) NativeExceptionPointers {
    const volatile CxxExceptionRecord* record;
    const void* context;
};

static_assert(sizeof(CxxThrowParameters) == 4 * kParameterCount);
static_assert(sizeof(NativeExceptionPointers) == 8);
static_assert(offsetof(CxxThrowParameters, object) == 4);
static_assert(offsetof(CxxThrowParameters, throwInfo) == 8);
static_assert(sizeof(CxxExceptionRecord) == 0x20);
static_assert(offsetof(CxxExceptionRecord, parameterCount) == 0x10);
static_assert(offsetof(CxxExceptionRecord, parameters) == 0x14);
}  // namespace

// 0x007C56B0 copies a constant record at 0x008B80AC, then passes only
// code, flags, count and these three parameter words to RaiseException.
__attribute__((noipa, force_align_arg_pointer))
unsigned NFS_STDCALL RaiseCxxException(void* object, const void* throwInfo) {
    CxxThrowParameters arguments{kOriginalCxxFormat, object, throwInfo};
    return platform::RaiseNativeException(kCxxException, kNoncontinuable,
                                          kParameterCount, &arguments);
}

// 0x007D00E0 takes EXCEPTION_POINTERS and accepts either known C++ format
// only when the record describes a rethrow (no new throw metadata).
__attribute__((noipa, force_align_arg_pointer))
int FilterCxxRethrow(const void* exceptionPointers) {
    const auto& pointers =
        *static_cast<const volatile NativeExceptionPointers*>(exceptionPointers);
    const auto& record = *pointers.record;
    if (record.code != kCxxException || record.parameterCount != kParameterCount) {
        return 0;
    }
    if (record.parameters.format != kOriginalCxxFormat &&
        record.parameters.format != kCompatibleCxxFormat) {
        return 0;
    }
    return record.parameters.throwInfo == nullptr ? 1 : 0;
}

}  // namespace nfs::runtime

NFS_BIND_CODE(0x007c56b0, nfs::runtime::RaiseCxxException);
NFS_DIAGNOSTIC_CODE(0x007c56b0, nfs::runtime::RaiseCxxException);
NFS_BIND_CODE(0x007d00e0, nfs::runtime::FilterCxxRethrow);
NFS_DIAGNOSTIC_CODE(0x007d00e0, nfs::runtime::FilterCxxRethrow);
