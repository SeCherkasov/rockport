#include "game/runtime/diagnostics/diagnostic_report.h"
#include "platform/imports.h"
#include "game/memory/runtime_memory.h"
#include "game/runtime/locale/collation.h"
#include "game/runtime/locale/wide_text_probe.h"
#include "game/runtime/locale/code_page_conversion.h"
#include "game/runtime/locale/code_page_selection.h"
#include "game/runtime/locale/state.h"
#include "game/runtime/thread_errors.h"
#include "game/string/byte_string.h"
#include "game/runtime/original_data/objects.h"
#include <bit>
#include <cstddef>

namespace nfs::runtime {
namespace {
struct __attribute__((may_alias)) CodePageInfo {
    unsigned maxCharSize;
    unsigned char defaultCharacter[2];
    unsigned char leadByte[12];
    unsigned char padding[2];
};
static_assert(sizeof(CodePageInfo) == 0x14);

// Native EBP-68 through the seven original argument cells. These fields stay
// borrowed: count conversion, CPINFO and allocation callbacks can alias them.
struct __attribute__((may_alias)) CollationFrame {
    void* rightStack;
    void* leftStack;
    CodePageInfo info;
    unsigned cookie;
    const volatile unsigned char* leadCursor;
    int rightWideCount;
    unsigned short* leftWide;
    unsigned ownsRight;
    unsigned ownsLeft;
    int wideAnswer;
    int leftWideCount;
    unsigned short* rightWide;
    char* convertedRight;
    int narrowAnswer;
    char* convertedLeft;
    int ansiPage;
    void* recoveryStack;
    unsigned unk_54;
    void* previousException;
    void* exceptionHandler;
    void* scopeTable;
    int recoveryState;
    unsigned savedEbp;
    unsigned returnAddress;
    unsigned locale;
    unsigned flags;
    const char* left;
    int leftCount;
    const char* right;
    int rightCount;
    unsigned codePage;
};
static_assert(offsetof(CollationFrame, info) == 0x08);
static_assert(offsetof(CollationFrame, cookie) == 0x1c);
static_assert(offsetof(CollationFrame, leadCursor) == 0x20);
static_assert(offsetof(CollationFrame, leftWide) == 0x28);
static_assert(offsetof(CollationFrame, ownsLeft) == 0x30);
static_assert(offsetof(CollationFrame, wideAnswer) == 0x34);
static_assert(offsetof(CollationFrame, leftWideCount) == 0x38);
static_assert(offsetof(CollationFrame, rightWide) == 0x3c);
static_assert(offsetof(CollationFrame, recoveryStack) == 0x50);
static_assert(offsetof(CollationFrame, recoveryState) == 0x64);
static_assert(offsetof(CollationFrame, locale) == 0x70);
static_assert(offsetof(CollationFrame, leftCount) == 0x7c);
static_assert(offsetof(CollationFrame, rightCount) == 0x84);
static_assert(sizeof(CollationFrame) == 0x8c);

// Only the two collation fields of the shared locale prefix are inferred here.
struct __attribute__((may_alias)) CollationLocale {
    unsigned unk_00[2];
    unsigned codePage;
    unsigned unk_0c;
    unsigned handle;
};
static_assert(offsetof(CollationLocale, codePage) == 8);
static_assert(offsetof(CollationLocale, handle) == 0x10);

using CompareNarrow = int NFS_STDCALL(unsigned, unsigned, const char*, int,
                                     const char*, int);
using CompareWide = int NFS_STDCALL(unsigned, unsigned, const unsigned short*,
                                   int, const unsigned short*, int);
using LastError = unsigned NFS_STDCALL();
using QueryCodePage = int NFS_STDCALL(unsigned, CodePageInfo*);
using ToWide = int NFS_STDCALL(unsigned, unsigned, const char*, int,
                               unsigned short*, int);
template <class Fn>
__attribute__((always_inline)) inline Fn* Import(unsigned slot) {
    return *reinterpret_cast<Fn* volatile*>(slot);
}
__attribute__((always_inline)) inline volatile unsigned& Global(unsigned address) {
    return *reinterpret_cast<volatile unsigned*>(address);
}
volatile CollationFrame& Frame(void* frame) {
    return *static_cast<volatile CollationFrame*>(frame);
}
const char* AllocationFile() {
    return reinterpret_cast<const char*>(NFS_AT(rdata_008BD38C));
}
unsigned long long Reply(int value) { return static_cast<unsigned>(value); }
unsigned long long NeedsBuffer() { return 1ull << 32; }

int ReleaseLeft(volatile CollationFrame& f) {
    if (f.ownsLeft != 0) ::nfs::memory::runtime::Release(f.leftWide);
    return f.wideAnswer;
}

int CompareNarrowText(volatile CollationFrame& f) {
    f.convertedLeft = nullptr;
    f.convertedRight = nullptr;
    if (f.locale == 0) f.locale = Global(NFS_AT(bss_009BADA0));
    if (f.codePage == 0) f.codePage = Global(NFS_AT(bss_009BADB0));
    f.ansiPage = CodePageSelection::DefaultForLocale(f.locale);
    if (f.ansiPage == -1) return 0;
    if (static_cast<unsigned>(f.ansiPage) != f.codePage) {
        // The count pointers are the writable original formals, not copies.
        int* const leftCount = const_cast<int*>(&f.leftCount);
        const char* const left = f.left;
        const unsigned target = static_cast<unsigned>(f.ansiPage);
        const unsigned source = f.codePage;
        f.convertedLeft = CodePageConversion::Convert(
            source, target, left, leftCount, nullptr, 0);
        if (f.convertedLeft == nullptr) return 0;
        int* const rightCount = const_cast<int*>(&f.rightCount);
        const char* const right = f.right;
        const unsigned rightTarget = static_cast<unsigned>(f.ansiPage);
        const unsigned rightSource = f.codePage;
        f.convertedRight = CodePageConversion::Convert(
            rightSource, rightTarget, right, rightCount, nullptr, 0);
        if (f.convertedRight == nullptr) {
            ::nfs::memory::runtime::Release(f.convertedLeft);
            return 0;
        }
        f.left = f.convertedLeft;
        f.right = f.convertedRight;
    }
    const int rightCount = f.rightCount;
    const char* const right = f.right;
    const int leftCount = f.leftCount;
    const char* const left = f.left;
    const unsigned flags = f.flags;
    const unsigned locale = f.locale;
    f.narrowAnswer = Import<CompareNarrow>(NFS_IMPORT_AT(CompareStringA))(
        locale, flags, left, leftCount, right, rightCount);
    if (f.convertedLeft != nullptr) {
        ::nfs::memory::runtime::Release(f.convertedLeft);
        ::nfs::memory::runtime::Release(f.convertedRight);
    }
    return f.narrowAnswer;
}

bool MatchesLeadByte(volatile CollationFrame& f, bool left) {
    f.leadCursor = &f.info.leadByte[0];
    while (*f.leadCursor != 0 && f.leadCursor[1] != 0) {
        const unsigned value = *reinterpret_cast<const volatile unsigned char*>(
            left ? f.left : f.right);
        const unsigned lower = *f.leadCursor;
        if (value >= lower) {
            const unsigned fresh = *reinterpret_cast<const volatile unsigned char*>(
                left ? f.left : f.right);
            const unsigned upper = f.leadCursor[1];
            if (fresh <= upper) return true;
        }
        // Keep the native unchecked 32-bit cursor arithmetic.
        f.leadCursor = reinterpret_cast<const volatile unsigned char*>(
            reinterpret_cast<unsigned>(f.leadCursor) + 2u);
    }
    return false;
}
} // namespace

int LocaleCollation::CollateIncoming(const volatile unsigned* incoming) {
    auto* locale = LocaleState::ThreadSnapshot().locale;
    auto* const shared = LocaleState::Published();
    if (locale != shared) locale = LocaleState::Refresh();
    const auto& collation = *reinterpret_cast<volatile CollationLocale*>(locale);
    if (collation.handle == 0 && Global(NFS_AT(bss_009BAD9C)) == 0) {
        const char* const right = reinterpret_cast<const char*>(incoming[1]);
        const char* const left = reinterpret_cast<const char*>(incoming[0]);
        return str::bytes::Compare(left, right);
    }
    const unsigned page = collation.codePage;
    const char* const right = reinterpret_cast<const char*>(incoming[1]);
    const char* const left = reinterpret_cast<const char*>(incoming[0]);
    const unsigned handle = collation.handle;
    const int answer = Compare(handle, 0x1000u, left, -1, right, -1, page);
    if (answer == 0) {
        ThreadErrors::Number() = 0x16;
        return 0x7fffffff;
    }
    return std::bit_cast<int>(static_cast<unsigned>(answer) - 2u);
}

unsigned long long LocaleCollation::Prepare(void* frame) {
    auto& f = Frame(frame);
    if (Global(NFS_AT(bss_009BAD94)) == 0) {
        const auto* const probe = EmptyWideTextProbe();
        if (Import<CompareWide>(NFS_IMPORT_AT(CompareStringW))(0, 0, probe, 1, probe, 1) != 0)
            Global(NFS_AT(bss_009BAD94)) = 1;
        else if (Import<LastError>(NFS_IMPORT_AT(GetLastError))() == 120)
            Global(NFS_AT(bss_009BAD94)) = 2;
    }
    if (f.leftCount > 0) {
        const unsigned count = static_cast<unsigned>(f.leftCount);
        const char* const text = f.left;
        f.leftCount = std::bit_cast<int>(str::bytes::LengthBounded(text, count));
    }
    if (f.rightCount > 0) {
        const unsigned count = static_cast<unsigned>(f.rightCount);
        const char* const text = f.right;
        f.rightCount = std::bit_cast<int>(str::bytes::LengthBounded(text, count));
    }
    if (Global(NFS_AT(bss_009BAD94)) == 2 || Global(NFS_AT(bss_009BAD94)) == 0)
        return Reply(CompareNarrowText(f));
    if (Global(NFS_AT(bss_009BAD94)) != 1) return Reply(0);

    f.ownsLeft = 0;
    f.ownsRight = 0;
    f.wideAnswer = 0;
    if (f.codePage == 0) f.codePage = Global(NFS_AT(bss_009BADB0));
    if (f.leftCount == 0 || f.rightCount == 0) {
        const int leftCount = f.leftCount;
        if (leftCount == f.rightCount) return Reply(2);
        if (f.rightCount > 1) return Reply(1);
        if (f.leftCount > 1) return Reply(3);
        if (Import<QueryCodePage>(NFS_IMPORT_AT(GetCPInfo))(
                f.codePage, const_cast<CodePageInfo*>(&f.info)) == 0)
            return Reply(0);
        if (!((f.leftCount == 0 && f.rightCount == 1) ||
              (f.leftCount == 1 && f.rightCount == 0))) {
            const int action = ::nfs::runtime::DiagnosticReport::Report(
                2, AllocationFile(), 0xe6, nullptr,
                reinterpret_cast<const char*>(NFS_AT(rdata_008BD394)));
            if (action == 1) asm volatile("int3" : : : "memory");
        }
        if (f.leftCount > 0) {
            if (f.info.maxCharSize < 2) return Reply(3);
            return Reply(MatchesLeadByte(f, true) ? 2 : 3);
        }
        if (f.rightCount > 0) {
            if (f.info.maxCharSize < 2) return Reply(1);
            return Reply(MatchesLeadByte(f, false) ? 2 : 1);
        }
    }
    const int count = f.leftCount;
    const char* const text = f.left;
    const unsigned page = f.codePage;
    f.leftWideCount = Import<ToWide>(NFS_IMPORT_AT(MultiByteToWideChar))(
        page, 9, text, count, nullptr, 0);
    return f.leftWideCount == 0 ? Reply(0) : NeedsBuffer();
}

unsigned long long LocaleCollation::AfterLeft(void* frame) {
    auto& f = Frame(frame);
    if (f.leftWide == nullptr) {
        const unsigned bytes = static_cast<unsigned>(f.leftWideCount) * 2u;
        f.leftWide = static_cast<unsigned short*>(
            ::nfs::memory::runtime::Allocate(bytes));
        if (f.leftWide == nullptr) return Reply(0);
        f.ownsLeft = f.ownsLeft + 1u;
    }
    const int capacity = f.leftWideCount;
    unsigned short* const destination = f.leftWide;
    const int count = f.leftCount;
    const char* const text = f.left;
    const unsigned page = f.codePage;
    if (Import<ToWide>(NFS_IMPORT_AT(MultiByteToWideChar))(
            page, 1, text, count, destination, capacity) == 0)
        return Reply(ReleaseLeft(f));
    const int rightCount = f.rightCount;
    const char* const right = f.right;
    const unsigned freshPage = f.codePage;
    f.rightWideCount = Import<ToWide>(NFS_IMPORT_AT(MultiByteToWideChar))(
        freshPage, 9, right, rightCount, nullptr, 0);
    return f.rightWideCount == 0 ? Reply(ReleaseLeft(f)) : NeedsBuffer();
}

int LocaleCollation::AfterRight(void* frame) {
    auto& f = Frame(frame);
    if (f.rightWide == nullptr) {
        const unsigned bytes = static_cast<unsigned>(f.rightWideCount) * 2u;
        f.rightWide = static_cast<unsigned short*>(
            ::nfs::memory::runtime::Allocate(bytes));
        if (f.rightWide == nullptr) return ReleaseLeft(f);
        f.ownsRight = f.ownsRight + 1u;
    }
    const int capacity = f.rightWideCount;
    unsigned short* const destination = f.rightWide;
    const int count = f.rightCount;
    const char* const text = f.right;
    const unsigned page = f.codePage;
    if (Import<ToWide>(NFS_IMPORT_AT(MultiByteToWideChar))(
            page, 1, text, count, destination, capacity) != 0) {
        const int rightCount = f.rightWideCount;
        const unsigned short* const right = f.rightWide;
        const int leftCount = f.leftWideCount;
        const unsigned short* const left = f.leftWide;
        const unsigned flags = f.flags;
        const unsigned locale = f.locale;
        f.wideAnswer = Import<CompareWide>(NFS_IMPORT_AT(CompareStringW))(
            locale, flags, left, leftCount, right, rightCount);
    }
    if (f.ownsRight != 0) ::nfs::memory::runtime::Release(f.rightWide);
    return ReleaseLeft(f);
}
} // namespace nfs::runtime
