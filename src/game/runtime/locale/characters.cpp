#include "game/runtime/locale/character_encoding.h"
#include "game/runtime/diagnostics/diagnostic_report.h"
#include "core/hook.h"
#include "game/runtime/original_data/objects.h"
#include "game/runtime/locale/characters.h"
#include "game/runtime/thread_record.h"
#include "core/original.h"
#include "game/world/original_data/objects.h"

namespace nfs::runtime {
namespace {
struct __attribute__((may_alias)) CharacterLocalePrefix {
    unsigned char unk_00[0x28];
    int maximumCharacterBytes;
};
static_assert(offsetof(CharacterLocalePrefix, maximumCharacterBytes) == 0x28);
}
void* LocaleCharacters::CurrentLocale() {
    // The snapshot is borrowed; refresh only when its locale differs from the
    // process locale. Refresh owns the lock/refcount protocol, unchanged here.
    auto* const record = static_cast<volatile ThreadRecord*>(ThreadRecord::Current());
    LocaleRecord* locale = record->localeSnapshot.locale;
    if (locale != LocaleState::Published())
        locale = LocaleState::Refresh();
    return locale;
}
int LocaleCharacters::ClassifyIncoming(const volatile int* character, int mask) {
    void* const locale = CurrentLocale();
    const int width = static_cast<const volatile CharacterLocalePrefix*>(locale)->maximumCharacterBytes;
    // Native classification reads the original character formal after refresh.
    if (width > 1) return ::nfs::runtime::LocaleCharacterEncoding::ClassifyMultibyte(locale, *character, mask);
    return ::nfs::runtime::LocaleCharacterEncoding::ClassifySingleByte(locale, *character, mask);
}
int LocaleCharacters::LowerIncoming(const volatile int* character) {
    void* const locale = CurrentLocale();
    return ::nfs::runtime::LocaleCharacterEncoding::ToLower(locale, *character);
}
int LocaleCharacters::UpperIncoming(const volatile int* character) {
    void* const locale = CurrentLocale();
    return ::nfs::runtime::LocaleCharacterEncoding::ToUpper(locale, *character);
}
int LocaleCharacters::ClassifyProcessIncoming(const volatile int* character,
                                              const volatile int* mask) {
    // The check wraps in 32 bits and admits EOF (-1) together with 0..255.
    const unsigned checked = static_cast<unsigned>(*character) + 1u;
    if (checked > 0x100u) {
        if (DiagnosticReport::Report(2,
                reinterpret_cast<const char*>(NFS_AT(rdata_008BD124)), 0x38,
                nullptr, reinterpret_cast<const char*>(NFS_AT(rdata_008BD130))) == 1)
            asm volatile("int3");
    }
    // A report hook can change either original formal and the process table.
    // Reload the character, then the table, then its WORD, and only then mask.
    const int index = *character;
    const auto* const table =
        *reinterpret_cast<const unsigned short* const volatile*>(NFS_AT(data_00907294));
    const unsigned address = reinterpret_cast<unsigned>(table) +
        static_cast<unsigned>(index) * sizeof(unsigned short);
    const unsigned classes = *reinterpret_cast<const volatile unsigned short*>(address);
    return static_cast<int>(classes & static_cast<unsigned>(*mask));
}
int LocaleCharacters::ClassifyProcessCharacter(int character, int mask) {
    // Ordinary C++ callers own these value arguments; native ingress borrows
    // its actual incoming cells separately below.
    return ClassifyProcessIncoming(&character, &mask);
}
int LocaleCharacters::ClassifyProcessStorage(int character, int mask) {
    return ClassifyProcessIncoming(&character, &mask);
}
} // namespace nfs::runtime

NFS_BIND_CODE(0x007d4650, nfs::runtime::LocaleCharacters::ClassifyProcessStorage);
NFS_DIAGNOSTIC_CODE(0x007d4650, nfs::runtime::LocaleCharacters::ClassifyProcessStorage);
