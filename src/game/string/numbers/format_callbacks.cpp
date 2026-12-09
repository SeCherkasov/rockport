#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/string/numbers/float_format_callbacks.h"
#include "game/runtime/locale/characters.h"
#include "game/runtime/locale/conversion_category.h"
#include "game/string/numbers/float_text.h"
#include "game/string/numbers/binary_narrowing.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/runtime/failure_policy.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <type_traits>

namespace nfs::str::numbers {

// The copied callback slots point here until floating-point formatting is installed.
void FailUninitializedFloatingFormat() {
    runtime::FailurePolicy::ReportAndExit(2);
}

namespace {
char* CurrentText(const volatile unsigned* cell) { return reinterpret_cast<char*>(*cell); }

template<class Result, class... Arguments>
Result BeforeFormatterInstall(Arguments...) {
    FailUninitializedFloatingFormat();
    if constexpr (!std::is_void_v<Result>) return {};
}
}  // namespace

constinit FloatFormatCallbacks floatFormatCallbacks{
    &BeforeFormatterInstall<char*, const unsigned*, char*, int, int, int>,
    &BeforeFormatterInstall<void, char*>,
    &BeforeFormatterInstall<void, int, unsigned*, const char*>,
    &BeforeFormatterInstall<void, char*>,
    &BeforeFormatterInstall<int, const double*>,
    &BeforeFormatterInstall<char*, const unsigned*, char*, int, int, int>,
};

// Borrow the original writable formal used as the cursor by the worker.
__attribute__((naked, noipa)) void FloatText::EnsureDecimalPoint(char*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&EnsureDecimalPointIncoming) : "memory");
}

void FloatText::EnsureDecimalPointIncoming(volatile unsigned* text) {
    // The native formal is a cursor, consumed afresh after each locale callback.
    if (::nfs::runtime::LocaleCharacters::ToLower(static_cast<signed char>(*CurrentText(text))) != 'e') {
        do {
            *text = *text + 1u;
        } while (::nfs::runtime::LocaleCharacters::IsDigit(static_cast<signed char>(*CurrentText(text))) != 0);
    }
    char held = *CurrentText(text);
    *CurrentText(text) = ::nfs::runtime::LocaleConversionCategory::DecimalPointByte();
    *text = *text + 1u;
    char stored;
    do {
        const char next = *CurrentText(text);
        *CurrentText(text) = held;
        stored = *CurrentText(text);
        held = next;
        *text = *text + 1u;
    } while (stored != 0);
}
int FloatText::IsNonnegative(const double* value) {
    // The stored zero and unordered-comparison behavior belong to this callback.
    return *value >= *reinterpret_cast<const double*>(NFS_AT(sharedDoubleZero)) ? 1 : 0;
}
void FloatText::InstallCallbacks() {
    auto& callbacks = floatFormatCallbacks;
    callbacks.convert = &Convert;
    callbacks.stripTrailingZeros = &StripTrailingZeros;
    callbacks.assignText = &BinaryNarrowing::AssignText;
    callbacks.ensureDecimalPoint = &EnsureDecimalPoint;
    callbacks.isNonnegative = &IsNonnegative;
    callbacks.convertAlias = &Convert;
}
} // namespace nfs::str::numbers

NFS_BIND_CODE(0x007ded80, nfs::str::numbers::FailUninitializedFloatingFormat);
NFS_DIAGNOSTIC_CODE(0x007ded80, nfs::str::numbers::FailUninitializedFloatingFormat);
NFS_DIAGNOSTIC_CODE(0x007cda60, nfs::str::numbers::FloatText::EnsureDecimalPoint);
NFS_DIAGNOSTIC_CODE(0x007cdbc0, nfs::str::numbers::FloatText::IsNonnegative);
NFS_DIAGNOSTIC_CODE(0x007cdbf0, nfs::str::numbers::BinaryNarrowing::AssignText);
NFS_DIAGNOSTIC_CODE(0x007c43a0, nfs::str::numbers::FloatText::InstallCallbacks);
