#include "game/memory/runtime_memory.h"
#include "game/runtime/locale/locale_information.h"
#include "core/original.h"
#include "platform/imports.h"
#include "game/runtime/original_data/objects.h"
#include <cstddef>


namespace nfs::runtime {
// This view begins at native EBP-2C. The recovery scope and the original
// five arguments stay in the entry frame; callbacks may alias either.
struct __attribute__((may_alias)) LocaleInformationFrame {
    void* stackBuffer;
    void* buffer;
    unsigned heapOwned;
    int textCount;
    int answer;
    unsigned recoveryStack;
    unsigned unk_18;
    unsigned previousException;
    unsigned exceptionHandler;
    unsigned exceptionScope;
    int exceptionState;
    unsigned savedFrame;
    unsigned returnAddress;
    unsigned locale;
    unsigned type;
    void* output;
    int capacity;
    unsigned codePage;
};
static_assert(offsetof(LocaleInformationFrame, answer) == 0x10);
static_assert(offsetof(LocaleInformationFrame, recoveryStack) == 0x14);
static_assert(offsetof(LocaleInformationFrame, exceptionState) == 0x28);
static_assert(offsetof(LocaleInformationFrame, locale) == 0x34);
static_assert(offsetof(LocaleInformationFrame, codePage) == 0x44);
static_assert(sizeof(LocaleInformationFrame) == 0x48);
namespace {
using WideInfo = int NFS_STDCALL(unsigned, unsigned, unsigned short*, int);
using NarrowInfo = int NFS_STDCALL(unsigned, unsigned, char*, int);
using LastError = unsigned NFS_STDCALL();
using Widen = int NFS_STDCALL(unsigned, unsigned, const char*, int, unsigned short*, int);
using NarrowText = int NFS_STDCALL(unsigned, unsigned, const unsigned short*, int,
                                  char*, int, const char*, int*);
template <class Fn>
__attribute__((always_inline)) inline Fn* Import(unsigned slot) {
    return *reinterpret_cast<Fn* volatile*>(slot);
}
volatile unsigned& WideCapability() {
    return *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009BAF5C));
}
volatile unsigned& NarrowCapability() {
    return *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009BAF60));
}
void Probe(volatile unsigned& capability) {
    if (capability != 0)
        return;
    if (Import<WideInfo>(NFS_IMPORT_AT(GetLocaleInfoW))(0, 1, nullptr, 0) != 0)
        capability = 1;
    else if (Import<LastError>(NFS_IMPORT_AT(GetLastError))() == 0x78u)
        capability = 2;
}
int ReadWide(volatile LocaleInformationFrame& frame) {
    const int capacity = frame.capacity;
    auto* const output = static_cast<unsigned short*>(frame.output);
    const unsigned type = frame.type;
    const unsigned locale = frame.locale;
    return Import<WideInfo>(NFS_IMPORT_AT(GetLocaleInfoW))(locale, type, output, capacity);
}
int ReadNarrow(volatile LocaleInformationFrame& frame) {
    const int capacity = frame.capacity;
    auto* const output = static_cast<char*>(frame.output);
    const unsigned type = frame.type;
    const unsigned locale = frame.locale;
    return Import<NarrowInfo>(NFS_IMPORT_AT(GetLocaleInfoA))(locale, type, output, capacity);
}
void BeginConversion(volatile LocaleInformationFrame& frame) {
    frame.answer = 0;
    frame.heapOwned = 0;
    if (frame.codePage == 0) {
        const unsigned page = *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009BADB0));
        frame.codePage = page;
    }
}
} // namespace

unsigned long long LocaleInformation::PrepareWide(volatile LocaleInformationFrame& frame) {
    Probe(WideCapability());
    if (WideCapability() == 1)
        return static_cast<unsigned>(ReadWide(frame));
    if (WideCapability() != 2 && WideCapability() != 0)
        return 0;
    BeginConversion(frame);
    const unsigned type = frame.type;
    const unsigned locale = frame.locale;
    frame.textCount = Import<NarrowInfo>(NFS_IMPORT_AT(GetLocaleInfoA))(locale, type, nullptr, 0);
    return frame.textCount == 0 ? 0 : (1ull << 32);
}

unsigned long long LocaleInformation::PrepareNarrow(volatile LocaleInformationFrame& frame) {
    Probe(NarrowCapability());
    if (NarrowCapability() == 2 || NarrowCapability() == 0)
        return static_cast<unsigned>(ReadNarrow(frame));
    if (NarrowCapability() != 1)
        return 0;
    BeginConversion(frame);
    const unsigned type = frame.type;
    const unsigned locale = frame.locale;
    frame.textCount = Import<WideInfo>(NFS_IMPORT_AT(GetLocaleInfoW))(locale, type, nullptr, 0);
    return frame.textCount == 0 ? 0 : (1ull << 32);
}

int LocaleInformation::ConvertWide(volatile LocaleInformationFrame& frame) {
    if (frame.buffer == nullptr) {
        const unsigned bytes = static_cast<unsigned>(frame.textCount);
        frame.buffer = ::nfs::memory::runtime::Allocate(bytes);
        if (frame.buffer == nullptr)
            return 0;
        frame.heapOwned = frame.heapOwned + 1u;
    }
    const int count = frame.textCount;
    auto* const buffer = static_cast<char*>(frame.buffer);
    const unsigned type = frame.type;
    const unsigned locale = frame.locale;
    if (Import<NarrowInfo>(NFS_IMPORT_AT(GetLocaleInfoA))(locale, type, buffer, count) != 0) {
        // The measurement and output paths have different formal reads.
        if (frame.capacity == 0) {
            const auto* const source = static_cast<const char*>(frame.buffer);
            const unsigned page = frame.codePage;
            frame.answer = Import<Widen>(NFS_IMPORT_AT(MultiByteToWideChar))(page, 1, source, -1, nullptr, 0);
        } else {
            const int capacity = frame.capacity;
            auto* const output = static_cast<unsigned short*>(frame.output);
            const auto* const source = static_cast<const char*>(frame.buffer);
            const unsigned page = frame.codePage;
            frame.answer = Import<Widen>(NFS_IMPORT_AT(MultiByteToWideChar))(page, 1, source, -1, output, capacity);
        }
    }
    if (frame.heapOwned != 0)
        ::nfs::memory::runtime::Release(frame.buffer);
    return frame.answer;
}

int LocaleInformation::ConvertNarrow(volatile LocaleInformationFrame& frame) {
    if (frame.buffer == nullptr) {
        const unsigned bytes = static_cast<unsigned>(frame.textCount) << 1;
        frame.buffer = ::nfs::memory::runtime::Allocate(bytes);
        if (frame.buffer == nullptr)
            return 0;
        frame.heapOwned = frame.heapOwned + 1u;
    }
    const int count = frame.textCount;
    auto* const buffer = static_cast<unsigned short*>(frame.buffer);
    const unsigned type = frame.type;
    const unsigned locale = frame.locale;
    if (Import<WideInfo>(NFS_IMPORT_AT(GetLocaleInfoW))(locale, type, buffer, count) != 0) {
        if (frame.capacity == 0) {
            const auto* const source = static_cast<const unsigned short*>(frame.buffer);
            const unsigned page = frame.codePage;
            frame.answer = Import<NarrowText>(NFS_IMPORT_AT(WideCharToMultiByte))(page, 0, source, -1,
                                                         nullptr, 0, nullptr, nullptr);
        } else {
            const int capacity = frame.capacity;
            auto* const output = static_cast<char*>(frame.output);
            const auto* const source = static_cast<const unsigned short*>(frame.buffer);
            const unsigned page = frame.codePage;
            frame.answer = Import<NarrowText>(NFS_IMPORT_AT(WideCharToMultiByte))(page, 0, source, -1,
                                                         output, capacity, nullptr, nullptr);
        }
    }
    if (frame.heapOwned != 0)
        ::nfs::memory::runtime::Release(frame.buffer);
    return frame.answer;
}
} // namespace nfs::runtime
