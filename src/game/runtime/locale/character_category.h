#pragma once
#include <cstddef>

namespace nfs::runtime {
struct __attribute__((may_alias)) CharacterClassTable {
    unsigned short negative[127];
    unsigned short endOfFile;
    unsigned short byte[256];
};
static_assert(sizeof(CharacterClassTable) == 0x300);
static_assert(offsetof(CharacterClassTable, endOfFile) == 0xfe);
static_assert(offsetof(CharacterClassTable, byte) == 0x100);
struct CodePageInformation;

// Owns the reference counter and signed-byte classification table of LC_CTYPE.
class LocaleCharacterCategory final {
public:
    static int Install();
private:
    static int Build(CodePageInformation* information);
};
} // namespace nfs::runtime
