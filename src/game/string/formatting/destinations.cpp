#include "game/file/streams/buffers.h"
#include "game/string/formatting/formatter.h"
#include "game/file/streams/registry.h"
#include "platform/runtime_cleanup.h"

namespace nfs::str::format {
namespace {
struct StreamOutput {
    file::Stream* stream;
    const char* format;
    char* arguments;
    int standardSlot;
    int result = 0;
};
void WriteOutput(void* payload) {
    auto& output = *static_cast<StreamOutput*>(payload);
    const int buffered = file::StreamBuffers::BeginConsole(output.stream);
    output.result = PrintfFormatter::Write(output.stream, output.format, output.arguments);
    file::StreamBuffers::EndConsole(buffered, output.stream);
}
void UnlockOutput(void* payload) {
    auto& output = *static_cast<StreamOutput*>(payload);
    if (output.standardSlot < 0) file::StreamRegistry::Unlock(output.stream);
    else file::StreamRegistry::UnlockAt(output.standardSlot, output.stream);
}
}

int PrintfFormatter::ToStream(file::Stream* stream, const char* format, char* arguments,
                             int standardSlot) {
    StreamOutput output{stream, format, arguments, standardSlot};
    if (standardSlot < 0) file::StreamRegistry::Lock(stream);
    else file::StreamRegistry::LockAt(standardSlot, stream);
    // 7cb313 / 7c5ebc arm after lock acquisition. The finally only unlocks;
    // ending the temporary console buffer belongs to the ordinary path.
    platform::RunWithRuntimeCleanup(WriteOutput, UnlockOutput, &output);
    return output.result;
}
int PrintfFormatter::ToBuffer(char* buffer, int capacity, const char* format, char* arguments) {
    file::Stream output;
    output.count = capacity;
    output.flag = 0x42;
    output.base = buffer;
    output.ptr = buffer;
    const int written = Write(&output, format, arguments);
    if (buffer != nullptr) {
        output.count = static_cast<int>(static_cast<unsigned>(output.count) - 1u);
        if (output.count >= 0) {
            *output.ptr = '\0';
            output.ptr += 1;
        } else {
            file::StreamBuffers::WriteByte(0, &output);
        }
    }
    return written;
}
}  // namespace nfs::str::format
