#include "game/runtime/locale/category_value.h"
#include "game/runtime/locale/conversion_category.h"
#include "game/runtime/locale/locale_category_identity.h"
#include "game/runtime/locale/resources.h"
#include "game/runtime/locale/state.h"
#include "game/runtime/locale/time_category.h"
#include "game/memory/runtime_memory.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"

namespace nfs::runtime {

namespace conversion_storage {
// These defaults are shared with other locale/runtime objects.
extern char emptyStringBlock[8] __asm__("bss_009BAEEC");
constexpr char* kDecimalPoint = builtinTimeLocale.decimalPoint;
constexpr char* kEmptyString = emptyStringBlock + 4;
} // namespace conversion_storage

constinit LocaleConversion builtinLocaleConversion{
    .decimalPoint = conversion_storage::kDecimalPoint,
    .thousandsSeparator = conversion_storage::kEmptyString,
    .numericGrouping = conversion_storage::kEmptyString,
    .internationalCurrency = conversion_storage::kEmptyString,
    .currencySymbol = conversion_storage::kEmptyString,
    .monetaryDecimal = conversion_storage::kEmptyString,
    .monetaryThousands = conversion_storage::kEmptyString,
    .monetaryGrouping = conversion_storage::kEmptyString,
    .positiveSign = conversion_storage::kEmptyString,
    .negativeSign = conversion_storage::kEmptyString,
    .monetaryParameters = {0x7f, 0x7f, 0x7f, 0x7f, 0x7f, 0x7f, 0x7f, 0x7f},
};

struct __attribute__((may_alias)) GroupingArguments { char* text; };
static_assert(sizeof(GroupingArguments) == 4);
namespace {
using AliasWord = unsigned __attribute__((may_alias));
struct __attribute__((may_alias)) CurrentConversionOwner {
    unsigned char unk_00[0x2c];
    int* conversionReferences;
};
static_assert(offsetof(CurrentConversionOwner, conversionReferences) == 0x2c);
template<class T> volatile T& Cell(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
LocaleConversion* volatile& Current() {
    static constinit LocaleConversion* current = &builtinLocaleConversion;
    return current;
}
LocaleConversion* volatile& Allocated() {
    return Cell<LocaleConversion*>(NFS_AT_INT(bss_009BAEF8));
}
int* volatile& References() { return Cell<int*>(NFS_AT_INT(bss_009C5098)); }
int* volatile& NumericReferences() { return Cell<int*>(NFS_AT_INT(bss_009C509C)); }
int* volatile& MonetaryReferences() { return Cell<int*>(NFS_AT_INT(bss_009C5094)); }
bool NumericRequested() { return Cell<int>(NFS_AT_INT(bss_009BADA8)) != 0; }
bool MonetaryRequested() { return Cell<int>(NFS_AT_INT(bss_009BADA4)) != 0; }
volatile LocaleConversion& Table(LocaleConversion* table) { return *table; }
template<class T> T* Advance(T* address, unsigned distance) {
    return reinterpret_cast<T*>(reinterpret_cast<unsigned>(address) + distance);
}
signed char ReadByte(char* address) {
    return *reinterpret_cast<volatile signed char*>(address);
}
volatile char& Byte(char* address) { return *reinterpret_cast<volatile char*>(address); }
void CopyTable(LocaleConversion* destination, LocaleConversion* source) {
    // REP MOVSD reads and publishes one DWORD at a time, including overlap.
    for (unsigned offset = 0; offset != sizeof(LocaleConversion); offset += 4) {
        const unsigned word = Cell<AliasWord>(reinterpret_cast<unsigned>(source) + offset);
        Cell<AliasWord>(reinterpret_cast<unsigned>(destination) + offset) = word;
    }
}
void ReleasePreviousNumeric() {
    if (References() != nullptr && Cell<int>(reinterpret_cast<unsigned>(References())) == 0) {
        auto* const owner = reinterpret_cast<CurrentConversionOwner*>(LocaleState::Published());
        if (References() != static_cast<volatile CurrentConversionOwner*>(owner)->conversionReferences) {
            memory::runtime::Release(References());
            // A release callback may change the allocated table slot.
            memory::runtime::Release(Allocated());
        }
    }
}
void ReleasePartial(LocaleConversion* table, int* references, bool monetary) {
    auto* const shared = reinterpret_cast<LocaleSharedData*>(table);
    if (monetary) LocaleSharedData::ReleaseMonetaryStrings(shared);
    else LocaleSharedData::ReleaseNumericStrings(shared);
    memory::runtime::Release(table);
    memory::runtime::Release(references);
}
int ReadNumeric(LocaleConversion* table) {
    const unsigned long locale = LocaleIdentityFor(LocaleIdentityCategory::Numeric).country;
    int failed = LocaleCategoryValue::Read(1, locale, 0x0e, &table->decimalPoint);
    failed |= LocaleCategoryValue::Read(1, locale, 0x0f, &table->thousandsSeparator);
    failed |= LocaleCategoryValue::Read(1, locale, 0x10, &table->numericGrouping);
    return failed;
}
int ReadMonetary(LocaleConversion* table) {
    const unsigned long locale = LocaleIdentityFor(LocaleIdentityCategory::Monetary).country;
    int failed = 0;
    // The seven text destinations and eight adjacent numeric destinations are
    // queried in native order. No failure short-circuits the remaining queries.
    constexpr unsigned textQueries[] = {0x15, 0x14, 0x16, 0x17, 0x18, 0x50, 0x51};
    for (unsigned index = 0; index != 7; ++index) {
        void* const destination = reinterpret_cast<void*>(reinterpret_cast<unsigned>(table) +
            offsetof(LocaleConversion, internationalCurrency) + index * 4u);
        failed |= LocaleCategoryValue::Read(1, locale, textQueries[index], destination);
    }
    constexpr unsigned parameterQueries[] = {0x1a, 0x19, 0x54, 0x55, 0x56, 0x57, 0x52, 0x53};
    for (unsigned index = 0; index != 8; ++index)
        failed |= LocaleCategoryValue::Read(0, locale, parameterQueries[index],
                                              table->monetaryParameters + index);
    return failed;
}
void CopyNumericDefaults(LocaleConversion* table) {
    auto& defaults = Table(LocaleConversionCategory::BuiltinTable());
    Table(table).decimalPoint = defaults.decimalPoint;
    Table(table).thousandsSeparator = defaults.thousandsSeparator;
    Table(table).numericGrouping = defaults.numericGrouping;
}
void CarryNumeric(LocaleConversion* table) {
    Table(table).decimalPoint = Table(Current()).decimalPoint;
    Table(table).thousandsSeparator = Table(Current()).thousandsSeparator;
    Table(table).numericGrouping = Table(Current()).numericGrouping;
}
struct NumericLocalePunctuation {
    char decimalPoint;
    unsigned char reserved[3];
    int companionWord;
};
static_assert(offsetof(NumericLocalePunctuation, companionWord) == 4);
static_assert(sizeof(NumericLocalePunctuation) == 8);

volatile NumericLocalePunctuation& Punctuation() {
    static constinit NumericLocalePunctuation current{'.', {}, 1};
    return current;
}

void PublishDecimalPoint() {
    LocaleConversion* const conversion = Current();
    char* const decimal = Table(conversion).decimalPoint;
    const signed char first = ReadByte(decimal);
    auto& punctuation = Punctuation();
    punctuation.decimalPoint = static_cast<char>(first);
    // Native publishes this separate word after the single-byte store.
    punctuation.companionWord = 1;
}
} // namespace

LocaleConversion* LocaleConversionCategory::BuiltinTable() {
    return &builtinLocaleConversion;
}

LocaleConversion* LocaleConversionCategory::CurrentTable() { return Current(); }

char LocaleConversionCategory::DecimalPointByte() { return Punctuation().decimalPoint; }

int LocaleConversionCategory::InstallNumeric() {
    if (NumericRequested() || MonetaryRequested()) {
        auto* const table = static_cast<LocaleConversion*>(memory::runtime::AllocateZeroed(1, sizeof(LocaleConversion)));
        if (table == nullptr) return 1;
        CopyTable(table, Current());
        auto* const references = static_cast<int*>(memory::runtime::Allocate(4));
        if (references == nullptr) { memory::runtime::Release(table); return 1; }
        Cell<int>(reinterpret_cast<unsigned>(references)) = 0;
        if (NumericRequested()) {
            NumericReferences() = static_cast<int*>(memory::runtime::Allocate(4));
            if (NumericReferences() == nullptr) {
                memory::runtime::Release(table);
                memory::runtime::Release(references);
                return 1;
            }
            Cell<int>(reinterpret_cast<unsigned>(NumericReferences())) = 0;
            if (ReadNumeric(table) != 0) {
                ReleasePartial(table, references, false);
                return -1;
            }
            NormalizeGrouping(Table(table).numericGrouping);
        } else {
            NumericReferences() = nullptr;
            CopyNumericDefaults(table);
        }
        ReleasePreviousNumeric();
        References() = references;
        Allocated() = table;
        Current() = Allocated();
    } else {
        ReleasePreviousNumeric();
        NumericReferences() = nullptr;
        References() = nullptr;
        Current() = BuiltinTable();
        Allocated() = nullptr;
    }
    PublishDecimalPoint();
    return 0;
}

int LocaleConversionCategory::InstallMonetary() {
    if (!MonetaryRequested() && !NumericRequested()) {
        MonetaryReferences() = nullptr;
        References() = nullptr;
        Current() = BuiltinTable();
        Allocated() = nullptr;
        return 0;
    }
    auto* const table = static_cast<LocaleConversion*>(memory::runtime::AllocateZeroed(1, sizeof(LocaleConversion)));
    if (table == nullptr) return 1;
    auto* const references = static_cast<int*>(memory::runtime::Allocate(4));
    if (references == nullptr) { memory::runtime::Release(table); return 1; }
    Cell<int>(reinterpret_cast<unsigned>(references)) = 0;
    if (MonetaryRequested()) {
        MonetaryReferences() = static_cast<int*>(memory::runtime::Allocate(4));
        if (MonetaryReferences() == nullptr) {
            memory::runtime::Release(table);
            memory::runtime::Release(references);
            return 1;
        }
        Cell<int>(reinterpret_cast<unsigned>(MonetaryReferences())) = 0;
        if (ReadMonetary(table) != 0) {
            ReleasePartial(table, references, true);
            return 1;
        }
        NormalizeGrouping(Table(table).monetaryGrouping);
    } else {
        CopyTable(table, BuiltinTable());
        MonetaryReferences() = nullptr;
    }
    CarryNumeric(table);
    Current() = table;
    References() = references;
    Allocated() = table;
    return 0;
}

__attribute__((noipa)) void LocaleConversionCategory::NormalizeIncoming(
    volatile GroupingArguments& input) {
    while (ReadByte(input.text) != 0) {
        if (ReadByte(input.text) >= '0' && ReadByte(input.text) <= '9') {
            const int digit = ReadByte(input.text) - '0';
            Byte(input.text) = static_cast<char>(digit);
            input.text = Advance(input.text, 1);
        } else if (ReadByte(input.text) == ';') {
            char* squeeze = input.text;
            do {
                char* const destination = squeeze;
                const signed char next = ReadByte(Advance(squeeze, 1));
                Byte(destination) = static_cast<char>(next);
                squeeze = Advance(squeeze, 1);
            } while (ReadByte(squeeze) != 0);
        } else {
            input.text = Advance(input.text, 1);
        }
    }
}
} // namespace nfs::runtime
