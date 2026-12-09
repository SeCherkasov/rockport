#include "game/sim/schedule_list_growth.h"
#include "game/runtime/exceptions/cxx_exception_record.h"

#include "core/original.h"
#include "game/runtime/exceptions/exception_object.h"
#include "platform/runtime_cleanup.h"
#include "game/attrib/original_data/objects.h"


namespace nfs::sim::detail {
namespace {

struct LengthFailure {
    str::GameString* message;
    alignas(4) unsigned char exception[0x28];
};

void ThrowLengthFailure(void* payload) {
    auto& failure = *static_cast<LengthFailure*>(payload);
    auto* const exception = runtime::MessageException::Construct(
        failure.exception, failure.message, runtime::MessageExceptionKind::LengthError);
    runtime::RaiseCxxException(exception,
        runtime::MessageException::LengthErrorThrowInfo());
    __builtin_unreachable();
}

void ReleaseLengthMessage(void* payload) {
    const auto& failure = *static_cast<LengthFailure*>(payload);
    failure.message->Clear();
}

[[noreturn]] void ListTooLong() {
    str::GameString message;
    auto* const fields = static_cast<volatile str::GameString*>(&message);
    fields->capacity = 0xf;
    fields->size = 0;
    fields->storage.inlineText[0] = 0;
    message.Assign(reinterpret_cast<const char*>(NFS_AT_INT(rdata_008928F8)),
                   0x10);

    LengthFailure failure;
    failure.message = &message;
    // Both native maps own the completed temporary only after Assign. Its
    // message-copy and throw calls unwind through the same cleanup credit.
    platform::RunWithRuntimeCleanup(
        ThrowLengthFailure, ReleaseLengthMessage, &failure);
    __builtin_unreachable();
}

}  // namespace

unsigned GrowTaskList(volatile unsigned* size, unsigned count, unsigned limit) {
    const unsigned previous = *size;
    if (limit - previous < count) {
        ListTooLong();
    }
    const unsigned result = previous + count;
    *size = result;
    return result;
}

}  // namespace nfs::sim::detail
