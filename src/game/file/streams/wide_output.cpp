#include "game/runtime/diagnostics/diagnostic_report.h"
#include "game/file/streams/static_streams.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/file/streams/wide_output.h"
#include "game/file/streams/buffers.h"
#include "game/file/streams/registry.h"
#include "game/file/descriptors/registry.h"
#include "game/runtime/locale/character_conversion.h"
#include "game/runtime/thread_errors.h"
#include "platform/runtime_cleanup.h"
#include "core/original.h"
#include "game/anim/original_data/objects.h"
#include "game/input/original_data/objects.h"
#include "game/lua/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <bit>

namespace nfs::file {
struct __attribute__((may_alias)) StreamWideOutputArguments {
    union { unsigned character; unsigned short characterLow; };
    Stream* stream;
};
static_assert(sizeof(StreamWideOutputArguments) == 8);
static_assert(offsetof(StreamWideOutputArguments, characterLow) == 0);
static_assert(offsetof(StreamWideOutputArguments, stream) == 4);
namespace {
struct __attribute__((may_alias)) WideOutputRecord {
    char* cursor;
    int remaining;
    char* base;
    int flags;
    int descriptor;
    unsigned inlineWord;
    int capacity;
    char* temporaryName;
};
static_assert(sizeof(WideOutputRecord) == sizeof(Stream));
static_assert(offsetof(WideOutputRecord, cursor) == offsetof(Stream, ptr));
static_assert(offsetof(WideOutputRecord, remaining) == offsetof(Stream, count));
static_assert(offsetof(WideOutputRecord, base) == offsetof(Stream, base));
static_assert(offsetof(WideOutputRecord, flags) == offsetof(Stream, flag));
static_assert(offsetof(WideOutputRecord, descriptor) == offsetof(Stream, file));
static_assert(offsetof(WideOutputRecord, capacity) == offsetof(Stream, bufsiz));
typedef unsigned short AliasWord __attribute__((may_alias));
volatile WideOutputRecord& Output(Stream* stream) {
    return *reinterpret_cast<volatile WideOutputRecord*>(stream);
}
char* AddBytes(char* cursor, unsigned amount) {
    return reinterpret_cast<char*>(reinterpret_cast<unsigned>(cursor) + amount);
}
int Subtract(int value, unsigned amount) {
    return std::bit_cast<int>(static_cast<unsigned>(value) - amount);
}
void Report(unsigned source, int line, unsigned message) {
    if (::nfs::runtime::DiagnosticReport::Report(2, reinterpret_cast<const char*>(source), line,
            nullptr, reinterpret_cast<const char*>(message)) == 1)
        __asm__ volatile("int3");
}
unsigned char DescriptorFlags(int descriptor) {
    if (descriptor == -1)
        return *reinterpret_cast<const volatile unsigned char*>(NFS_AT(data_00906804, 8));
    return DescriptorRegistry::Record(descriptor).flags;
}
unsigned short Finish(unsigned cookie, unsigned short result) {
    return static_cast<unsigned short>(runtime::StackCookie::PreserveReply(cookie, result));
}
int Pending(Stream* stream) {
    char* const cursor = Output(stream).cursor;
    char* const base = Output(stream).base;
    return std::bit_cast<int>(reinterpret_cast<unsigned>(cursor) -
                              reinterpret_cast<unsigned>(base));
}
bool PrepareBuffer(Stream* stream) {
    if ((Output(stream).flags & 0x82) == 0 || (Output(stream).flags & 0x40) != 0) {
        Output(stream).flags = Output(stream).flags | 0x20;
        return false;
    }
    if ((Output(stream).flags & 1) != 0) {
        Output(stream).remaining = 0;
        if ((Output(stream).flags & 0x10) == 0) {
            Output(stream).flags = Output(stream).flags | 0x20;
            return false;
        }
        Output(stream).cursor = Output(stream).base;
        Output(stream).flags = Output(stream).flags & ~1;
    }
    Output(stream).flags = Output(stream).flags | 2;
    Output(stream).flags = Output(stream).flags & ~0x10;
    Output(stream).remaining = 0;
    return true;
}
struct LockedWideOutput {
    const volatile StreamWideOutputArguments& input;
    Stream* held;
    volatile unsigned short result = 0xffff;
    volatile bool armed = false;
};
void WriteUnderLock(void* payload) {
    auto& write = *static_cast<LockedWideOutput*>(payload);
    StreamRegistry::Lock(write.held);
    write.armed = true;
    const unsigned short character = write.input.characterLow;
    write.result = StreamWideOutput::PutUnlocked(character, write.held);
}
void UnlockWideOutput(void* payload) {
    auto& write = *static_cast<LockedWideOutput*>(payload);
    if (write.armed) {
        write.armed = false;
        StreamRegistry::Unlock(write.held);
    }
}
}  // namespace

__attribute__((noipa)) unsigned short StreamWideOutput::PutIncoming(
        const volatile StreamWideOutputArguments& input) {
    if (input.stream == nullptr)
        Report(NFS_AT(rdata_008C8130), 0x35, NFS_AT(rdata_008B8AD0));
    LockedWideOutput write{input, input.stream};
    platform::RunWithRuntimeCleanup(WriteUnderLock, UnlockWideOutput, &write);
    return write.result;
}

__attribute__((noipa)) unsigned short StreamWideOutput::WriteIncoming(
        const volatile StreamWideOutputArguments& input) {
    const unsigned cookie = runtime::StackCookie::Capture();
    if ((Output(input.stream).flags & 0x40) == 0 &&
            (DescriptorFlags(Output(input.stream).descriptor) & 0x80) != 0) {
        char narrowed[8];
        const int count = runtime::CharacterConversion::ToNarrow(
            narrowed, input.characterLow);
        if (count == -1) {
            runtime::ThreadErrors::Number() = 0x2a;
            return Finish(cookie, 0xffff);
        }
        for (unsigned index = 0; std::bit_cast<int>(index) < count; ++index) {
            const int remaining = Subtract(Output(input.stream).remaining, 1);
            Output(input.stream).remaining = remaining;
            int result;
            if (Output(input.stream).remaining >= 0) {
                char* const destination = Output(input.stream).cursor;
                *reinterpret_cast<volatile char*>(destination) = narrowed[index];
                char* const cursor = Output(input.stream).cursor;
                result = *reinterpret_cast<const volatile unsigned char*>(cursor);
                char* const next = AddBytes(Output(input.stream).cursor, 1);
                Output(input.stream).cursor = next;
            } else {
                result = StreamBuffers::WriteByte(static_cast<signed char>(narrowed[index]), input.stream);
            }
            if (result == -1) return Finish(cookie, 0xffff);
        }
        return Finish(cookie, input.characterLow);
    }
    const int remaining = Subtract(Output(input.stream).remaining, 2);
    Output(input.stream).remaining = remaining;
    if (Output(input.stream).remaining >= 0) {
        char* const destination = Output(input.stream).cursor;
        const unsigned short value = input.characterLow;
        *reinterpret_cast<volatile AliasWord*>(destination) = value;
        const unsigned short result = input.characterLow;
        char* const next = AddBytes(Output(input.stream).cursor, 2);
        Output(input.stream).cursor = next;
        return Finish(cookie, result);
    }
    Stream* const stream = input.stream;
    const unsigned character = input.characterLow;
    return Finish(cookie, static_cast<unsigned short>(DrainAndPut(character, stream)));
}

__attribute__((noipa)) unsigned StreamWideOutput::DrainIncoming(
        const volatile StreamWideOutputArguments& input) {
    if (input.stream == nullptr)
        Report(NFS_AT(rdata_008C814C), 0x66, NFS_AT(rdata_008B8AD0));
    Stream* const held = input.stream;
    const int descriptor = Output(held).descriptor;
    if (!PrepareBuffer(held)) return 0xffffu;
    int wanted = 0;
    int written = 0;
    if ((Output(held).flags & 0x10c) == 0) {
        const bool standard = held == StandardOutputStream() ||
                              held == StandardErrorStream();
        if (!standard || !DescriptorRegistry::IsDevice(descriptor))
            StreamBuffers::Allocate(held);
    }
    if ((Output(held).flags & 0x108) != 0) {
        if (Pending(held) < 0)
            Report(NFS_AT(rdata_008C814C), 0x9d, NFS_AT(rdata_008BD14C));
        wanted = Pending(held);
        Output(held).cursor = AddBytes(Output(held).base, 2);
        Output(held).remaining = Subtract(Output(held).capacity, 2);
        if (wanted > 0) {
            char* const base = Output(held).base;
            written = DescriptorRegistry::Write(descriptor, base, static_cast<unsigned>(wanted));
        } else if ((DescriptorFlags(descriptor) & 0x20) != 0) {
            DescriptorRegistry::Seek(descriptor, 0, 2);
        }
        const unsigned short character = static_cast<unsigned short>(input.character);
        char* const base = Output(held).base;
        *reinterpret_cast<volatile AliasWord*>(base) = character;
    } else {
        wanted = 2;
        const unsigned short character = static_cast<unsigned short>(input.character);
        written = DescriptorRegistry::Write(descriptor,
            reinterpret_cast<const char*>(&character), 2);
    }
    if (written != wanted) {
        Output(held).flags = Output(held).flags | 0x20;
        return 0xffffu;
    }
    return input.character & 0xffffu;
}
}  // namespace nfs::file
