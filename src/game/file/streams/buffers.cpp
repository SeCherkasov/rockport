#include "game/runtime/diagnostics/diagnostic_report.h"
#include "game/file/streams/static_streams.h"
#include "game/file/streams/synchronization.h"
#include "game/file/streams/buffers.h"
#include "game/file/descriptors/registry.h"
#include "game/memory/runtime_memory.h"
#include "core/original.h"
#include "game/anim/original_data/objects.h"
#include "game/lua/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <bit>

namespace nfs::file {
struct __attribute__((may_alias)) StreamBufferArgument { Stream* stream; };
struct __attribute__((may_alias)) StreamBufferPair { int value; Stream* stream; };
static_assert(sizeof(StreamBufferArgument) == 4);
static_assert(sizeof(StreamBufferPair) == 8);
static_assert(offsetof(StreamBufferArgument, stream) == 0);
static_assert(offsetof(StreamBufferPair, value) == 0);
static_assert(offsetof(StreamBufferPair, stream) == 4);

namespace {
struct __attribute__((may_alias)) BufferRecord {
    char* cursor;
    int remaining;
    char* base;
    int flags;
    int descriptor;
    unsigned inlineWord;
    int capacity;
    char* temporaryName;
};
static_assert(sizeof(BufferRecord) == sizeof(Stream));
static_assert(offsetof(BufferRecord, cursor) == offsetof(Stream, ptr));
static_assert(offsetof(BufferRecord, remaining) == offsetof(Stream, count));
static_assert(offsetof(BufferRecord, base) == offsetof(Stream, base));
static_assert(offsetof(BufferRecord, flags) == offsetof(Stream, flag));
static_assert(offsetof(BufferRecord, descriptor) == offsetof(Stream, file));
static_assert(offsetof(BufferRecord, inlineWord) == offsetof(Stream, charbuf));
static_assert(offsetof(BufferRecord, capacity) == offsetof(Stream, bufsiz));
static_assert(offsetof(BufferRecord, temporaryName) == offsetof(Stream, tmpname));

volatile BufferRecord& Record(Stream* stream) {
    return *reinterpret_cast<volatile BufferRecord*>(stream);
}
char* AddBytes(char* pointer, unsigned amount) {
    return reinterpret_cast<char*>(reinterpret_cast<unsigned>(pointer) + amount);
}
char* InlineStorage(Stream* stream) {
    return reinterpret_cast<char*>(reinterpret_cast<unsigned>(stream) + 0x14u);
}
void Report(unsigned file, int line, unsigned text) {
    if (::nfs::runtime::DiagnosticReport::Report(2, reinterpret_cast<const char*>(file), line,
            nullptr, reinterpret_cast<const char*>(text)) == 1)
        __asm__ volatile("int3");
}
struct StreamBufferState {
    volatile unsigned requests;
    char* volatile console[2];
};
constinit StreamBufferState bufferState{};

volatile unsigned& RequestCount() {
    return bufferState.requests;
}

char* volatile& ConsoleBuffer(unsigned index) {
    return bufferState.console[index];
}
int Pending(Stream* stream) {
    char* const cursor = Record(stream).cursor;
    char* const base = Record(stream).base;
    return std::bit_cast<int>(reinterpret_cast<unsigned>(cursor) -
                              reinterpret_cast<unsigned>(base));
}
signed char DescriptorFlags(int descriptor) {
    if (descriptor == -1)
        return *reinterpret_cast<const volatile signed char*>(NFS_AT(data_00906804, 8));
    return static_cast<signed char>(DescriptorRegistry::Record(descriptor).flags);
}
int ReadIntoBuffer(Stream* held) {
    const unsigned capacity = static_cast<unsigned>(Record(held).capacity);
    char* const base = Record(held).base;
    const int descriptor = Record(held).descriptor;
    return DescriptorRegistry::Read(descriptor, base, std::bit_cast<int>(capacity));
}
int CompleteFill(Stream* held) {
    if (Record(held).remaining == 0 || Record(held).remaining == -1) {
        const int marker = Record(held).remaining == 0 ? 0x10 : 0x20;
        Record(held).flags = Record(held).flags | marker;
        Record(held).remaining = 0;
        return -1;
    }
    if ((Record(held).flags & 0x82) == 0) {
        const int descriptor = Record(held).descriptor;
        if ((DescriptorFlags(descriptor) & 0x82) == 0x82)
            Record(held).flags = Record(held).flags | 0x2000;
    }
    if (Record(held).capacity == 0x200 && (Record(held).flags & 8) != 0 &&
            (Record(held).flags & 0x400) == 0)
        Record(held).capacity = 0x1000;
    Record(held).remaining = std::bit_cast<int>(
        static_cast<unsigned>(Record(held).remaining) - 1u);
    char* const cursor = Record(held).cursor;
    const int result = *reinterpret_cast<const volatile unsigned char*>(cursor);
    Record(held).cursor = AddBytes(Record(held).cursor, 1u);
    return result;
}
bool PrepareWrite(Stream* held) {
    if ((Record(held).flags & 0x82) == 0 || (Record(held).flags & 0x40) != 0) {
        Record(held).flags = Record(held).flags | 0x20;
        return false;
    }
    if ((Record(held).flags & 1) != 0) {
        Record(held).remaining = 0;
        if ((Record(held).flags & 0x10) != 0) {
            Record(held).cursor = Record(held).base;
            Record(held).flags = Record(held).flags & ~1;
        } else {
            Record(held).flags = Record(held).flags | 0x20;
            return false;
        }
    }
    Record(held).flags = Record(held).flags | 2;
    Record(held).flags = Record(held).flags & ~0x10;
    Record(held).remaining = 0;
    return true;
}
}  // namespace

void StreamBuffers::RecordRequest() {
    auto& count = RequestCount();
    count = count + 1u;
}

__attribute__((noipa)) void StreamBuffers::AllocateIncoming(
        const volatile StreamBufferArgument& input) {
    if (input.stream == nullptr)
        Report(NFS_AT(rdata_008BD744), 0x2e, NFS_AT(rdata_008B8AD0));
    RecordRequest();
    Stream* const held = input.stream;
    Record(held).base = static_cast<char*>(memory::runtime::Allocate(0x1000));
    if (Record(held).base != nullptr) {
        Record(held).flags = Record(held).flags | 8;
        Record(held).capacity = 0x1000;
    } else {
        Record(held).flags = Record(held).flags | 4;
        Record(held).base = InlineStorage(held);
        Record(held).capacity = 2;
    }
    Record(held).cursor = Record(held).base;
    Record(held).remaining = 0;
}

__attribute__((noipa)) void StreamBuffers::ReleaseIncoming(
        const volatile StreamBufferArgument& input) {
    if (input.stream == nullptr)
        Report(NFS_AT(rdata_008BD22C), 0x30, NFS_AT(rdata_008B8B00));
    if ((Record(input.stream).flags & 0x83) != 0 &&
            (Record(input.stream).flags & 8) != 0) {
        memory::runtime::Release(Record(input.stream).base);
        const int flags = Record(input.stream).flags & static_cast<int>(0xfffffbf7u);
        Record(input.stream).flags = flags;
        Record(input.stream).cursor = nullptr;
        Record(input.stream).base = nullptr;
        Record(input.stream).remaining = 0;
    }
}

__attribute__((noipa)) int StreamBuffers::FillIncoming(
        const volatile StreamBufferArgument& input) {
    if (input.stream == nullptr)
        Report(NFS_AT(rdata_008BD3F0), 0x66, NFS_AT(rdata_008B8AD0));
    Stream* const held = input.stream;
    if ((Record(held).flags & 0x83) == 0 || (Record(held).flags & 0x40) != 0)
        return -1;
    if ((Record(held).flags & 2) != 0) {
        Record(held).flags = Record(held).flags | 0x20;
        return -1;
    }
    Record(held).flags = Record(held).flags | 1;
    if ((Record(held).flags & 0x10c) == 0) Allocate(held);
    else Record(held).cursor = Record(held).base;
    Record(held).remaining = ReadIntoBuffer(held);
    return CompleteFill(held);
}

__attribute__((noipa)) int StreamBuffers::BeginIncoming(
        const volatile StreamBufferArgument& input) {
    if (input.stream == nullptr)
        Report(NFS_AT(rdata_008BCC2C), 0x41, NFS_AT(rdata_008B8AD0));
    Stream* const held = input.stream;
    if (!DescriptorRegistry::IsDevice(Record(held).descriptor))
        return 0;
    int index;
    if (held == StandardOutputStream()) index = 0;
    else if (held == StandardErrorStream()) index = 1;
    else return 0;
    RecordRequest();
    if ((Record(held).flags & 0x10c) != 0) return 0;
    if (ConsoleBuffer(index) == nullptr) {
        ConsoleBuffer(index) = static_cast<char*>(memory::runtime::Allocate(0x1000));
        if (ConsoleBuffer(index) == nullptr) {
            Record(held).base = InlineStorage(held);
            Record(held).cursor = Record(held).base;
            Record(held).capacity = 2;
            Record(held).remaining = 2;
            Record(held).flags = Record(held).flags | 0x1102;
            return 1;
        }
    }
    Record(held).base = ConsoleBuffer(index);
    Record(held).cursor = Record(held).base;
    Record(held).capacity = 0x1000;
    Record(held).remaining = 0x1000;
    Record(held).flags = Record(held).flags | 0x1102;
    return 1;
}

__attribute__((noipa)) void StreamBuffers::EndIncoming(
        const volatile StreamBufferPair& input) {
    if (input.value != 0 && input.value != 1)
        Report(NFS_AT(rdata_008BCC2C), 0x8f, NFS_AT(rdata_008BCC38));
    Stream* const held = input.stream;
    if (input.value != 0 && (Record(held).flags & 0x1000) != 0) {
        StreamSynchronization::DrainBuffer(held);
        Record(held).flags = Record(held).flags & static_cast<int>(0xffffeeffu);
        Record(held).capacity = 0;
        Record(held).cursor = nullptr;
        Record(held).base = nullptr;
    }
}

__attribute__((noipa)) int StreamBuffers::WriteIncoming(
        const volatile StreamBufferPair& input) {
    if (input.stream == nullptr)
        Report(NFS_AT(rdata_008BD18C), 0x66, NFS_AT(rdata_008B8AD0));
    Stream* const held = input.stream;
    const int descriptor = Record(held).descriptor;
    if (!PrepareWrite(held)) return -1;
    int count = 0;
    int written = 0;
    if ((Record(held).flags & 0x10c) == 0) {
        bool console = false;
        if (held == StandardOutputStream() ||
                held == StandardErrorStream())
            console = DescriptorRegistry::IsDevice(descriptor);
        if (!console) Allocate(held);
    }
    if ((Record(held).flags & 0x108) != 0) {
        if (Pending(held) < 0)
            Report(NFS_AT(rdata_008BD18C), 0x9d, NFS_AT(rdata_008BD14C));
        count = Pending(held);
        Record(held).cursor = AddBytes(Record(held).base, 1u);
        Record(held).remaining = std::bit_cast<int>(
            static_cast<unsigned>(Record(held).capacity) - 1u);
        if (count > 0) {
            char* const base = Record(held).base;
            written = DescriptorRegistry::Write(descriptor, base, static_cast<unsigned>(count));
        } else if ((DescriptorFlags(descriptor) & 0x20) != 0) {
            DescriptorRegistry::Seek(descriptor, 0, 2);
        }
        char* const base = Record(held).base;
        const auto* value = reinterpret_cast<const volatile signed char*>(&input.value);
        *reinterpret_cast<volatile signed char*>(base) = *value;
    } else {
        count = 1;
        // The native descriptor sees the original character formal, not a copy.
        written = DescriptorRegistry::Write(descriptor,
            reinterpret_cast<const char*>(const_cast<const int*>(&input.value)), 1);
    }
    if (written != count) {
        Record(held).flags = Record(held).flags | 0x20;
        return -1;
    }
    return input.value & 0xff;
}
}  // namespace nfs::file
