#include "game/memory/runtime_memory.h"
#include "platform/imports.h"
#include "game/runtime/locale/code_page_conversion.h"
#include "game/string/byte_string.h"
#include "game/memory/byte_memory.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>
#include <cstdint>


namespace nfs::runtime {
namespace {
struct CodePageInfo {
    unsigned maxCharacterBytes;
    unsigned char remaining[0x10];
};
static_assert(sizeof(CodePageInfo) == 0x14);

// Relative to native EBP-4C. These locals are visible to native recovery and
// can alias the original six argument cells through caller-provided pointers.
struct __attribute__((may_alias)) ConversionFrame {
    void* stackBuffer;
    CodePageInfo pageInfo;
    unsigned cookie;
    unsigned short* wideBuffer;
    unsigned ownsWideBuffer;
    int wideCount;
    unsigned singleBytePages;
    char* answer;
    int incomingCount;
    void* recoveryStack;
    unsigned unk_38;
    void* previousException;
    void* exceptionHandler;
    void* scopeTable;
    int recoveryState;
    unsigned savedEbp;
    unsigned returnAddress;
    unsigned from;
    unsigned to;
    const char* source;
    int* count;
    char* destination;
    int capacity;
};
static_assert(offsetof(ConversionFrame, cookie) == 0x18);
static_assert(offsetof(ConversionFrame, wideBuffer) == 0x1c);
static_assert(offsetof(ConversionFrame, recoveryStack) == 0x34);
static_assert(offsetof(ConversionFrame, recoveryState) == 0x48);
static_assert(offsetof(ConversionFrame, from) == 0x54);
static_assert(offsetof(ConversionFrame, count) == 0x60);
static_assert(sizeof(ConversionFrame) == 0x6c);

using QueryPage = int NFS_STDCALL(unsigned, CodePageInfo*);
using ToWide = int NFS_STDCALL(unsigned, unsigned, const char*, int,
                               unsigned short*, int);
using ToNarrow = int NFS_STDCALL(unsigned, unsigned, const unsigned short*,
                                 int, char*, int, const char*, int*);
template <class Fn>
__attribute__((always_inline)) inline Fn* Import(unsigned slot) {
    return *reinterpret_cast<Fn* volatile*>(slot);
}
volatile ConversionFrame& Frame(void* frame) {
    return *static_cast<volatile ConversionFrame*>(frame);
}
unsigned long long NeedsBuffer() { return 1ull << 32; }

int Decode(volatile ConversionFrame& f) {
    const int capacity = f.wideCount;
    unsigned short* const buffer = f.wideBuffer;
    const int count = f.incomingCount;
    const char* const source = f.source;
    const unsigned page = f.from;
    return Import<ToWide>(NFS_IMPORT_AT(MultiByteToWideChar))(page, 1, source, count, buffer, capacity);
}
char* ReleaseWide(volatile ConversionFrame& f) {
    if (f.ownsWideBuffer != 0) {
        void* const buffer = f.wideBuffer;
        ::nfs::memory::runtime::Release(buffer);
    }
    return f.answer;
}
} // namespace

unsigned long long CodePageConversion::Prepare(void* frame) {
    auto& f = Frame(frame);
    f.answer = nullptr;
    f.ownsWideBuffer = 0;
    int* const count = f.count;
    f.incomingCount = *reinterpret_cast<volatile int*>(count);
    f.singleBytePages = 0;
    const unsigned from = f.from;
    if (from == f.to) return 0;

    CodePageInfo* const info = const_cast<CodePageInfo*>(&f.pageInfo);
    const unsigned firstPage = f.from;
    if (Import<QueryPage>(NFS_IMPORT_AT(GetCPInfo))(firstPage, info) != 0 &&
        f.pageInfo.maxCharacterBytes == 1) {
        const unsigned secondPage = f.to;
        if (Import<QueryPage>(NFS_IMPORT_AT(GetCPInfo))(secondPage, info) != 0 &&
            f.pageInfo.maxCharacterBytes == 1) f.singleBytePages = 1;
    }
    if (f.singleBytePages != 0) {
        if (f.incomingCount != -1) f.wideCount = f.incomingCount;
        else {
            const char* const source = f.source;
            f.wideCount = static_cast<int>(str::bytes::Length(source) + 1u);
        }
    }
    if (f.singleBytePages == 0) {
        const int count = f.incomingCount;
        const char* const source = f.source;
        const unsigned page = f.from;
        f.wideCount = Import<ToWide>(NFS_IMPORT_AT(MultiByteToWideChar))(page, 1, source, count, nullptr, 0);
        if (f.wideCount == 0) return 0;
    }
    return NeedsBuffer();
}

void CodePageConversion::ZeroWide(void* frame) {
    auto& f = Frame(frame);
    const unsigned bytes = static_cast<unsigned>(f.wideCount) << 1;
    void* const buffer = f.wideBuffer;
    memory::Fill(buffer, 0, bytes);
}

char* CodePageConversion::Finish(void* frame) {
    auto& f = Frame(frame);
    if (f.wideBuffer == nullptr) {
        const unsigned count = static_cast<unsigned>(f.wideCount);
        f.wideBuffer = static_cast<unsigned short*>(::nfs::memory::runtime::AllocateZeroed(2, count));
        if (f.wideBuffer == nullptr) return nullptr;
        f.ownsWideBuffer = f.ownsWideBuffer + 1u;
    }
    if (Decode(f) == 0) return ReleaseWide(f);

    if (f.destination != nullptr) {
        const int capacity = f.capacity;
        char* const destination = f.destination;
        const int count = f.wideCount;
        const unsigned short* const buffer = f.wideBuffer;
        const unsigned page = f.to;
        if (Import<ToNarrow>(NFS_IMPORT_AT(WideCharToMultiByte))(page, 0, buffer, count,
                                         destination, capacity, nullptr, nullptr) != 0)
            f.answer = f.destination;
        return ReleaseWide(f);
    }
    if (f.singleBytePages == 0) {
        const int count = f.wideCount;
        const unsigned short* const buffer = f.wideBuffer;
        const unsigned page = f.to;
        f.wideCount = Import<ToNarrow>(NFS_IMPORT_AT(WideCharToMultiByte))(page, 0, buffer, count,
                                                   nullptr, 0, nullptr, nullptr);
        if (f.wideCount == 0) return ReleaseWide(f);
    }
    const unsigned allocationCount = static_cast<unsigned>(f.wideCount);
    f.answer = static_cast<char*>(::nfs::memory::runtime::AllocateZeroed(1, allocationCount));
    if (f.answer == nullptr) return ReleaseWide(f);

    const int capacity = f.wideCount;
    char* const destination = f.answer;
    const int count = f.wideCount;
    const unsigned short* const buffer = f.wideBuffer;
    const unsigned page = f.to;
    f.wideCount = Import<ToNarrow>(NFS_IMPORT_AT(WideCharToMultiByte))(page, 0, buffer, count,
                                               destination, capacity, nullptr, nullptr);
    if (f.wideCount == 0) {
        void* const answer = f.answer;
        ::nfs::memory::runtime::Release(answer);
        f.answer = nullptr;
    } else if (f.incomingCount != -1) {
        int* const count = f.count;
        *reinterpret_cast<volatile int*>(count) = f.wideCount;
    }
    return ReleaseWide(f);
}
} // namespace nfs::runtime
