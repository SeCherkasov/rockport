#include "game/memory/runtime_memory.h"
#include "platform/imports.h"
#include "game/runtime/locale/text_classification.h"
#include "game/runtime/locale/wide_text_probe.h"
#include "game/runtime/locale/code_page_conversion.h"
#include "game/runtime/locale/code_page_selection.h"
#include "game/memory/byte_memory.h"
#include "game/runtime/original_data/objects.h"
#include <cstddef>

namespace nfs::runtime {
namespace {
// Relative to native EBP-40. Native recovery and caller aliases can observe
// both these temporary records and all seven writable incoming cells.
struct __attribute__((may_alias)) ClassificationFrame {
    void* stackBuffer;
    unsigned short* wideBuffer;
    unsigned ownsWideBuffer;
    int wideCount;
    int convertedCount;
    int wideAnswer;
    int narrowAnswer;
    unsigned ansiPage;
    char* convertedCopy;
    unsigned probeClasses;
    void* recoveryStack;
    unsigned unk_2c;
    void* previousException;
    void* exceptionHandler;
    void* scopeTable;
    int recoveryState;
    unsigned savedEbp;
    unsigned returnAddress;
    unsigned type;
    const char* source;
    int count;
    unsigned short* classes;
    unsigned page;
    unsigned locale;
    int strict;
};
static_assert(offsetof(ClassificationFrame, wideCount) == 0x0c);
static_assert(offsetof(ClassificationFrame, probeClasses) == 0x24);
static_assert(offsetof(ClassificationFrame, recoveryStack) == 0x28);
static_assert(offsetof(ClassificationFrame, recoveryState) == 0x3c);
static_assert(offsetof(ClassificationFrame, type) == 0x48);
static_assert(offsetof(ClassificationFrame, count) == 0x50);
static_assert(offsetof(ClassificationFrame, strict) == 0x60);
static_assert(sizeof(ClassificationFrame) == 0x64);
using WideType = int NFS_STDCALL(unsigned, const unsigned short*, int, unsigned short*);
using NarrowType = int NFS_STDCALL(unsigned, unsigned, const char*, int, unsigned short*);
using LastError = unsigned NFS_STDCALL();
using Widen = int NFS_STDCALL(unsigned, unsigned, const char*, int, unsigned short*, int);
template <class Fn>
__attribute__((always_inline)) inline Fn* Import(unsigned slot) {
    return *reinterpret_cast<Fn* volatile*>(slot);
}
volatile ClassificationFrame& Frame(void* frame) {
    return *static_cast<volatile ClassificationFrame*>(frame);
}
volatile unsigned& Capability() {
    return localeTextClassificationCapability;
}
unsigned long long Reply(int answer) { return static_cast<unsigned>(answer); }
void Probe(volatile ClassificationFrame& f) {
    if (Capability() != 0) return;
    auto* const classes = const_cast<unsigned*>(&f.probeClasses);
    if (Import<WideType>(NFS_IMPORT_AT(GetStringTypeW))(1,
            EmptyWideTextProbe(),
            1, reinterpret_cast<unsigned short*>(classes)) != 0)
        Capability() = 1;
    else if (Import<LastError>(NFS_IMPORT_AT(GetLastError))() == 0x78u)
        Capability() = 2;
}
int ClassifyNarrow(volatile ClassificationFrame& f) {
    f.convertedCopy = nullptr;
    if (f.locale == 0)
        f.locale = *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009BADA0));
    if (f.page == 0)
        f.page = *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009BADB0));
    const unsigned locale = f.locale;
    f.ansiPage = static_cast<unsigned>(CodePageSelection::DefaultForLocale(locale));
    if (f.ansiPage == ~0u) return 0;
    const unsigned targetPage = f.ansiPage;
    if (targetPage != f.page) {
        int* const count = const_cast<int*>(&f.count);
        const char* const source = f.source;
        const unsigned target = f.ansiPage;
        const unsigned origin = f.page;
        f.convertedCopy = CodePageConversion::Convert(origin, target, source,
                                                     count, nullptr, 0);
        if (f.convertedCopy == nullptr) return 0;
        f.source = f.convertedCopy;
    }
    unsigned short* const classes = f.classes;
    const int count = f.count;
    const char* const source = f.source;
    const unsigned type = f.type;
    const unsigned currentLocale = f.locale;
    f.narrowAnswer = Import<NarrowType>(NFS_IMPORT_AT(GetStringTypeA))(
        currentLocale, type, source, count, classes);
    if (f.convertedCopy != nullptr) {
        void* const copy = f.convertedCopy;
        ::nfs::memory::runtime::Release(copy);
    }
    return f.narrowAnswer;
}
} // namespace

unsigned long long LocaleTextClassification::Prepare(void* frame) {
    auto& f = Frame(frame);
    Probe(f);
    if (Capability() == 2 || Capability() == 0) return Reply(ClassifyNarrow(f));
    if (Capability() != 1) return 0;
    f.wideAnswer = 0;
    f.ownsWideBuffer = 0;
    if (f.page == 0)
        f.page = *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009BADB0));
    const int count = f.count;
    const char* const source = f.source;
    const unsigned flags = f.strict != 0 ? 9u : 1u;
    const unsigned page = f.page;
    f.wideCount = Import<Widen>(NFS_IMPORT_AT(MultiByteToWideChar))(page, flags, source, count, nullptr, 0);
    if (f.wideCount == 0) return 0;
    return 1ull << 32;
}
void LocaleTextClassification::ZeroWide(void* frame) {
    auto& f = Frame(frame);
    const unsigned bytes = static_cast<unsigned>(f.wideCount) << 1;
    void* const buffer = f.wideBuffer;
    memory::Fill(buffer, 0, bytes);
}
int LocaleTextClassification::FinishWide(void* frame) {
    auto& f = Frame(frame);
    if (f.wideBuffer == nullptr) {
        const unsigned count = static_cast<unsigned>(f.wideCount);
        f.wideBuffer = static_cast<unsigned short*>(::nfs::memory::runtime::AllocateZeroed(2, count));
        if (f.wideBuffer == nullptr) return 0;
        f.ownsWideBuffer = f.ownsWideBuffer + 1u;
    }
    const int capacity = f.wideCount;
    unsigned short* const buffer = f.wideBuffer;
    const int count = f.count;
    const char* const source = f.source;
    const unsigned page = f.page;
    f.convertedCount = Import<Widen>(NFS_IMPORT_AT(MultiByteToWideChar))(page, 1, source, count, buffer, capacity);
    if (f.convertedCount != 0) {
        unsigned short* const classes = f.classes;
        const int converted = f.convertedCount;
        const unsigned short* const wide = f.wideBuffer;
        const unsigned type = f.type;
        f.wideAnswer = Import<WideType>(NFS_IMPORT_AT(GetStringTypeW))(type, wide, converted, classes);
    }
    if (f.ownsWideBuffer != 0) {
        void* const wide = f.wideBuffer;
        ::nfs::memory::runtime::Release(wide);
    }
    return f.wideAnswer;
}
} // namespace nfs::runtime
