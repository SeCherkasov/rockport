#pragma once
#include <cstddef>
namespace nfs::runtime {
// The twelve native DWORDs shared by LC_NUMERIC and LC_MONETARY. The eight
// trailing bytes are passed to numeric locale queries without reinterpretation.
struct __attribute__((may_alias)) LocaleConversion {
    char* decimalPoint;
    char* thousandsSeparator;
    char* numericGrouping;
    char* internationalCurrency;
    char* currencySymbol;
    char* monetaryDecimal;
    char* monetaryThousands;
    char* monetaryGrouping;
    char* positiveSign;
    char* negativeSign;
    unsigned char monetaryParameters[8];
};
static_assert(sizeof(LocaleConversion) == 0x30);
static_assert(offsetof(LocaleConversion, internationalCurrency) == 0x0c);
static_assert(offsetof(LocaleConversion, monetaryGrouping) == 0x1c);
static_assert(offsetof(LocaleConversion, monetaryParameters) == 0x28);
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern LocaleConversion builtinLocaleConversion;
#endif

struct GroupingArguments;
class LocaleConversionCategory final {
public:
    static LocaleConversion* BuiltinTable();
    static LocaleConversion* CurrentTable();
    static char DecimalPointByte();
    static int InstallNumeric();
    static int InstallMonetary();
    static void NormalizeGrouping(char* text);
private:
    static void NormalizeIncoming(volatile GroupingArguments& arguments);
};
} // namespace nfs::runtime
