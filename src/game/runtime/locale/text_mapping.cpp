#include "game/memory/runtime_memory.h"
#include "platform/imports.h"
#include "game/string/byte_string.h"
#include "game/runtime/locale/text_mapping.h"
#include "game/runtime/locale/wide_text_probe.h"
#include "game/runtime/locale/code_page_conversion.h"
#include "game/runtime/locale/code_page_selection.h"
#include "game/memory/byte_memory.h"
#include "game/runtime/original_data/objects.h"
#include <cstddef>


namespace nfs::runtime {
namespace {
// Relative to native EBP-58. Recovery slots and formals deliberately share the
// caller's physical storage: mapping/conversion callbacks may alias it.
struct __attribute__((may_alias)) MappingFrame {
    void* mappedWideStack;
    void* wideInputStack;
    void* narrowStack;
    unsigned ownsMappedWide;
    int mappedWideCount;
    int wideCount;
    unsigned short* wideInput;
    unsigned ownsWideInput;
    int wideAnswer;
    unsigned short* mappedWide;
    int narrowAnswer;
    unsigned ownsNarrow;
    char* narrowBuffer;
    unsigned ansiPage;
    int narrowCount;
    char* convertedCopy;
    void* recoveryStack;
    unsigned unk_44;
    void* previousException;
    void* exceptionHandler;
    void* scopeTable;
    int recoveryState;
    unsigned savedEbp;
    unsigned returnAddress;
    unsigned locale;
    unsigned flags;
    const char* source;
    int count;
    char* destination;
    int capacity;
    unsigned codePage;
    int strict;
};
static_assert(offsetof(MappingFrame, ownsMappedWide) == 0x0c);
static_assert(offsetof(MappingFrame, wideCount) == 0x14);
static_assert(offsetof(MappingFrame, wideInput) == 0x18);
static_assert(offsetof(MappingFrame, mappedWide) == 0x24);
static_assert(offsetof(MappingFrame, narrowAnswer) == 0x28);
static_assert(offsetof(MappingFrame, narrowBuffer) == 0x30);
static_assert(offsetof(MappingFrame, narrowCount) == 0x38);
static_assert(offsetof(MappingFrame, recoveryStack) == 0x40);
static_assert(offsetof(MappingFrame, recoveryState) == 0x54);
static_assert(offsetof(MappingFrame, locale) == 0x60);
static_assert(offsetof(MappingFrame, count) == 0x6c);
static_assert(offsetof(MappingFrame, strict) == 0x7c);
static_assert(sizeof(MappingFrame) == 0x80);

using MapNarrow = int NFS_STDCALL(unsigned, unsigned, const char*, int, char*, int);
using MapWide = int NFS_STDCALL(unsigned, unsigned, const unsigned short*, int,
                                unsigned short*, int);
using LastError = unsigned NFS_STDCALL();
using ToWide = int NFS_STDCALL(unsigned, unsigned, const char*, int,
                               unsigned short*, int);
using ToNarrow = int NFS_STDCALL(unsigned, unsigned, const unsigned short*, int,
                                 char*, int, const char*, int*);
template <class Fn>
__attribute__((always_inline)) inline Fn* Import(unsigned slot) {
    return *reinterpret_cast<Fn* volatile*>(slot);
}
__attribute__((always_inline)) inline volatile unsigned& Global(unsigned address) {
    return *reinterpret_cast<volatile unsigned*>(address);
}
volatile MappingFrame& Frame(void* frame) {
    return *static_cast<volatile MappingFrame*>(frame);
}
unsigned long long Reply(int value) { return static_cast<unsigned>(value); }
unsigned long long NeedsBuffer(unsigned stage) {
    return static_cast<unsigned long long>(stage) << 32;
}

int ReleaseConverted(volatile MappingFrame& f) {
    if (f.convertedCopy != nullptr) {
        char* const copy = f.convertedCopy;
        ::nfs::memory::runtime::Release(copy);
    }
    return f.narrowAnswer;
}
int ReleaseNarrow(volatile MappingFrame& f) {
    if (f.ownsNarrow != 0) {
        char* const buffer = f.narrowBuffer;
        ::nfs::memory::runtime::Release(buffer);
    }
    return ReleaseConverted(f);
}
int ReleaseWide(volatile MappingFrame& f) {
    if (f.ownsMappedWide != 0) {
        unsigned short* const buffer = f.mappedWide;
        ::nfs::memory::runtime::Release(buffer);
    }
    if (f.ownsWideInput != 0) {
        unsigned short* const buffer = f.wideInput;
        ::nfs::memory::runtime::Release(buffer);
    }
    return f.wideAnswer;
}
} // namespace

unsigned long long LocaleTextMapping::Prepare(void* frame) {
    auto& f = Frame(frame);
    if (Global(NFS_AT(bss_009BAD88)) == 0) {
        const auto* const empty = EmptyWideTextProbe();
        if (Import<MapWide>(NFS_IMPORT_AT(LCMapStringW))(0, 0x100, empty, 1, nullptr, 0) != 0)
            Global(NFS_AT(bss_009BAD88)) = 1;
        else if (Import<LastError>(NFS_IMPORT_AT(GetLastError))() == 0x78)
            Global(NFS_AT(bss_009BAD88)) = 2;
    }
    if (f.count > 0) {
        const unsigned count = static_cast<unsigned>(f.count);
        const char* const source = f.source;
        f.count = static_cast<int>(str::bytes::LengthBounded(source, count));
    }
    if (Global(NFS_AT(bss_009BAD88)) == 2 || Global(NFS_AT(bss_009BAD88)) == 0) {
        f.convertedCopy = nullptr;
        f.narrowBuffer = nullptr;
        f.ownsNarrow = 0;
        // Preserve the accepted initialization of the original uninitialized
        // size-query failure reply; this refactor introduces no new policy.
        f.narrowAnswer = 0;
        if (f.locale == 0) f.locale = Global(NFS_AT(bss_009BADA0));
        if (f.codePage == 0) f.codePage = Global(NFS_AT(bss_009BADB0));
        const unsigned locale = f.locale;
        f.ansiPage = static_cast<unsigned>(CodePageSelection::DefaultForLocale(locale));
        if (f.ansiPage == 0xffffffffu) return Reply(0);
        const unsigned ansiPage = f.ansiPage;
        if (ansiPage == f.codePage) {
            const int capacity = f.capacity;
            char* const destination = f.destination;
            const int count = f.count;
            const char* const source = f.source;
            const unsigned flags = f.flags;
            const unsigned locale = f.locale;
            f.narrowAnswer = Import<MapNarrow>(NFS_IMPORT_AT(LCMapStringA))(
                locale, flags, source, count, destination, capacity);
            return Reply(ReleaseConverted(f));
        }
        int* const count = const_cast<int*>(&f.count);
        const char* const source = f.source;
        const unsigned to = f.ansiPage;
        const unsigned from = f.codePage;
        f.convertedCopy = CodePageConversion::Convert(from, to, source, count, nullptr, 0);
        if (f.convertedCopy == nullptr) return Reply(0);
        const char* const converted = f.convertedCopy;
        f.source = converted;
        const int mappedCount = f.count;
        const char* const mappedSource = f.source;
        const unsigned flags = f.flags;
        const unsigned mappingLocale = f.locale;
        f.narrowCount = Import<MapNarrow>(NFS_IMPORT_AT(LCMapStringA))(
            mappingLocale, flags, mappedSource, mappedCount, nullptr, 0);
        if (f.narrowCount == 0) return Reply(ReleaseNarrow(f));
        return NeedsBuffer(1);
    }
    if (Global(NFS_AT(bss_009BAD88)) != 1) return Reply(0);
    f.wideAnswer = 0;
    f.ownsWideInput = 0;
    f.ownsMappedWide = 0;
    if (f.codePage == 0) f.codePage = Global(NFS_AT(bss_009BADB0));
    const int count = f.count;
    const char* const source = f.source;
    const unsigned decodeFlags = f.strict != 0 ? 9u : 1u;
    const unsigned page = f.codePage;
    f.wideCount = Import<ToWide>(NFS_IMPORT_AT(MultiByteToWideChar))(
        page, decodeFlags, source, count, nullptr, 0);
    if (f.wideCount == 0) return Reply(0);
    return NeedsBuffer(2);
}

void LocaleTextMapping::ZeroNarrow(void* frame) {
    auto& f = Frame(frame);
    const unsigned count = static_cast<unsigned>(f.narrowCount);
    char* const buffer = f.narrowBuffer;
    memory::Fill(buffer, 0, count);
}

int LocaleTextMapping::FinishNarrow(void* frame) {
    auto& f = Frame(frame);
    if (f.narrowBuffer == nullptr) {
        const unsigned bytes = static_cast<unsigned>(f.narrowCount);
        f.narrowBuffer = static_cast<char*>(::nfs::memory::runtime::Allocate(bytes));
        if (f.narrowBuffer == nullptr) {
            f.narrowAnswer = 0;
            return ReleaseNarrow(f);
        }
        ZeroNarrow(frame);
        f.ownsNarrow = f.ownsNarrow + 1u;
    }
    const int capacity = f.narrowCount;
    char* const buffer = f.narrowBuffer;
    const int count = f.count;
    const char* const source = f.source;
    const unsigned flags = f.flags;
    const unsigned locale = f.locale;
    f.narrowCount = Import<MapNarrow>(NFS_IMPORT_AT(LCMapStringA))(
        locale, flags, source, count, buffer, capacity);
    if (f.narrowCount == 0) f.narrowAnswer = 0;
    else {
        const int capacity = f.capacity;
        char* const destination = f.destination;
        int* const count = const_cast<int*>(&f.narrowCount);
        const char* const source = f.narrowBuffer;
        const unsigned to = f.codePage;
        const unsigned from = f.ansiPage;
        f.narrowAnswer = CodePageConversion::Convert(
            from, to, source, count, destination, capacity) != nullptr ? 1 : 0;
    }
    return ReleaseNarrow(f);
}

unsigned long long LocaleTextMapping::PrepareWideMapping(void* frame) {
    auto& f = Frame(frame);
    if (f.wideInput == nullptr) {
        const unsigned bytes = static_cast<unsigned>(f.wideCount) << 1;
        f.wideInput = static_cast<unsigned short*>(::nfs::memory::runtime::Allocate(bytes));
        if (f.wideInput == nullptr) return Reply(0);
        f.ownsWideInput = f.ownsWideInput + 1u;
    }
    const int capacity = f.wideCount;
    unsigned short* const buffer = f.wideInput;
    const int count = f.count;
    const char* const source = f.source;
    const unsigned page = f.codePage;
    if (Import<ToWide>(NFS_IMPORT_AT(MultiByteToWideChar))(page, 1, source, count, buffer, capacity) == 0)
        return Reply(ReleaseWide(f));
    const int wideCount = f.wideCount;
    const unsigned short* const wide = f.wideInput;
    const unsigned flags = f.flags;
    const unsigned locale = f.locale;
    f.wideAnswer = Import<MapWide>(NFS_IMPORT_AT(LCMapStringW))(
        locale, flags, wide, wideCount, nullptr, 0);
    if (f.wideAnswer == 0) return Reply(ReleaseWide(f));
    if ((f.flags & 0x400u) != 0) {
        if (f.capacity != 0) {
            const int answer = f.wideAnswer;
            if (answer <= f.capacity) {
                const int capacity = f.capacity;
                auto* const destination = reinterpret_cast<unsigned short*>(f.destination);
                const int count = f.wideCount;
                const unsigned short* const source = f.wideInput;
                const unsigned flags = f.flags;
                const unsigned locale = f.locale;
                // A sort key is bytes despite the wide API's formal type.
                // Its write reply does not replace the measured answer.
                Import<MapWide>(NFS_IMPORT_AT(LCMapStringW))(
                    locale, flags, source, count, destination, capacity);
            }
        }
        return Reply(ReleaseWide(f));
    }
    f.mappedWideCount = f.wideAnswer;
    return NeedsBuffer(3);
}

int LocaleTextMapping::FinishWideMapping(void* frame) {
    auto& f = Frame(frame);
    if (f.mappedWide == nullptr) {
        const unsigned bytes = static_cast<unsigned>(f.mappedWideCount) << 1;
        f.mappedWide = static_cast<unsigned short*>(::nfs::memory::runtime::Allocate(bytes));
        if (f.mappedWide == nullptr) return ReleaseWide(f);
        f.ownsMappedWide = f.ownsMappedWide + 1u;
    }
    const int capacity = f.mappedWideCount;
    unsigned short* const buffer = f.mappedWide;
    const int count = f.wideCount;
    const unsigned short* const source = f.wideInput;
    const unsigned flags = f.flags;
    const unsigned locale = f.locale;
    if (Import<MapWide>(NFS_IMPORT_AT(LCMapStringW))(locale, flags, source, count, buffer, capacity) == 0)
        return ReleaseWide(f);
    if (f.capacity == 0) {
        const int count = f.mappedWideCount;
        const unsigned short* const source = f.mappedWide;
        const unsigned page = f.codePage;
        f.wideAnswer = Import<ToNarrow>(NFS_IMPORT_AT(WideCharToMultiByte))(
            page, 0, source, count, nullptr, 0, nullptr, nullptr);
    } else {
        const int capacity = f.capacity;
        char* const destination = f.destination;
        const int count = f.mappedWideCount;
        const unsigned short* const source = f.mappedWide;
        const unsigned page = f.codePage;
        f.wideAnswer = Import<ToNarrow>(NFS_IMPORT_AT(WideCharToMultiByte))(
            page, 0, source, count, destination, capacity, nullptr, nullptr);
    }
    return ReleaseWide(f);
}
} // namespace nfs::runtime
