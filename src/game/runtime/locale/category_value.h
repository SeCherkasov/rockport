#pragma once
#include "core/original.h"

namespace nfs::runtime {
struct LocaleValueArguments;
struct LocaleValueScratch;

// Text results transfer an allocated string to the caller's pointer cell.
// Numeric results replace one byte; both modes return zero or full-width -1.
class LocaleCategoryValue final {
public:
    static int Read(int mode, unsigned long locale, unsigned long query, void* result);
private:
    static int ReadIncoming(volatile LocaleValueScratch&,
                            const volatile LocaleValueArguments&);
    static int ReadText(volatile LocaleValueScratch&,
                        const volatile LocaleValueArguments&);
    static int ReadNumericByte(volatile LocaleValueScratch&,
                               const volatile LocaleValueArguments&);
};
} // namespace nfs::runtime
