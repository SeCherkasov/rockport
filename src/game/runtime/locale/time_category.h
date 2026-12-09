#pragma once
#include "game/runtime/locale/time_formatting.h"

namespace nfs::runtime {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
struct BuiltinTimeLocale {
    TimeLocale table;
    char decimalPoint[4];
};
static_assert(offsetof(BuiltinTimeLocale, decimalPoint) == sizeof(TimeLocale));
extern BuiltinTimeLocale builtinTimeLocale;
#endif

struct TimeCategoryArguments;
// Owns creation and publication of the LC_TIME table. Text allocations are
// released by the accepted shared-table resource owner on partial failure.
class TimeLocaleCategory final {
public:
    static TimeLocale* CurrentTable();
    static TimeLocale* AllocatedTable();
    static int Install();
    static int Populate(TimeLocale* target);
private:
    static int PopulateIncoming(const volatile TimeCategoryArguments& arguments);
};
} // namespace nfs::runtime
