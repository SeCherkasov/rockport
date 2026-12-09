#include "game/runtime/exceptions/exception_frame_dispatch.h"

#include "game/runtime/exceptions/exception_handler_search.h"
#include "game/runtime/thread_exception_handlers.h"
#include "platform/native_frame_unwind.h"

#include <cstddef>

namespace nfs::runtime {
namespace {
constexpr unsigned kCppException = 0xe06d7363u;
constexpr unsigned kCppFormat = 0x19930520u;
constexpr unsigned kFrameFormatMask = 0x1fffffffu;
constexpr unsigned kUnwindFlags = 0x66u;
constexpr int kContinueSearch = 1;
constexpr int kOutsideFrame = -1;

using ForeignFrameHandler = int(void* exception, void* registration,
                                void* context, void* dispatcher,
                                void* info, int depth, void* marker,
                                unsigned recursive);

struct __attribute__((may_alias)) FrameDispatchMetadata {
    unsigned format;
    int unwindStateCount;
    const void* unwindMap;
    int tryBlockCount;
};

struct __attribute__((may_alias)) DispatchExceptionRecord {
    unsigned code;
    unsigned flags;
    void* nestedRecord;
    void* address;
    unsigned argumentCount;
    unsigned cppFormat;
    void* thrownObject;
    void* throwInfo;
};

struct __attribute__((may_alias)) ThrowDispatchMetadata {
    unsigned unk_00[2];
    ForeignFrameHandler* forward;
};

static_assert(offsetof(FrameDispatchMetadata, unwindStateCount) == 0x4);
static_assert(offsetof(FrameDispatchMetadata, tryBlockCount) == 0xc);
static_assert(offsetof(DispatchExceptionRecord, flags) == 0x4);
static_assert(offsetof(DispatchExceptionRecord, cppFormat) == 0x14);
static_assert(offsetof(DispatchExceptionRecord, throwInfo) == 0x1c);
static_assert(offsetof(ThrowDispatchMetadata, forward) == 0x8);
}  // namespace

// 0x007CF6F0. Only read throw metadata on the newer C++ exception path.
__attribute__((noipa, force_align_arg_pointer))
int DispatchCxxFrame(void* exception, void* registration, void* context,
                     void* dispatcher, void* info, int depth, void* marker,
                     unsigned char recursive) {
    const auto& metadata = *static_cast<const volatile FrameDispatchMetadata*>(info);
    const auto& record = *static_cast<const volatile DispatchExceptionRecord*>(exception);
    if ((metadata.format & kFrameFormatMask) != kCppFormat) {
        ThreadExceptionHandlers::Inconsistency();
    }
    if ((record.flags & kUnwindFlags) != 0) {
        if (metadata.unwindStateCount != 0 && depth == 0) {
            platform::UnwindCxxFrameToState(registration, dispatcher, info,
                                            kOutsideFrame);
        }
        return kContinueSearch;
    }
    if (metadata.tryBlockCount == 0) {
        return kContinueSearch;
    }
    if (record.code == kCppException && record.cppFormat > kCppFormat) {
        const auto& throwInfo =
            *static_cast<const volatile ThrowDispatchMetadata*>(record.throwInfo);
        if (ForeignFrameHandler* const forward = throwInfo.forward) {
            return forward(exception, registration, context, dispatcher,
                           info, depth, marker, recursive);
        }
    }
    ExceptionHandlerSearch::Search(exception, registration, context, dispatcher,
                                   info, recursive, depth, marker);
    return kContinueSearch;
}

}  // namespace nfs::runtime
