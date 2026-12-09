#include "game/runtime/locale/code_page_selection.h"
#include "platform/imports.h"
#include "core/original.h"
#include "game/string/numbers/integer_parser.h"
#include "game/runtime/original_data/objects.h"

namespace nfs::runtime {
namespace {
enum class SystemPage : unsigned {
    Oem = 0xfffffffeu,
    Ansi = 0xfffffffdu,
    Cached = 0xfffffffcu
};
using SystemCodePage = unsigned NFS_STDCALL();
using Word = unsigned __attribute__((may_alias));
volatile Word& FallbackAllowed() {
    return *reinterpret_cast<volatile Word*>(NFS_AT(bss_009BAE84));
}
unsigned ReadSystemPage(unsigned slot) {
    auto* const query = *reinterpret_cast<SystemCodePage* volatile*>(slot);
    return query();
}
}

unsigned CodePageSelection::Resolve(unsigned selection) {
    FallbackAllowed() = 0;
    switch (static_cast<SystemPage>(selection)) {
    case SystemPage::Oem:
        FallbackAllowed() = 1;
        return ReadSystemPage(NFS_IMPORT_AT(GetOEMCP));
    case SystemPage::Ansi:
        FallbackAllowed() = 1;
        return ReadSystemPage(NFS_IMPORT_AT(GetACP));
    case SystemPage::Cached:
        FallbackAllowed() = 1;
        return *reinterpret_cast<volatile Word*>(NFS_AT(bss_009BADB0));
    default:
        return selection;
    }
}

unsigned CodePageSelection::Language(unsigned codePage) {
    switch (codePage) {
    case 932: return 0x411u;
    case 936: return 0x804u;
    case 949: return 0x412u;
    case 950: return 0x404u;
    default: return 0;
    }
}
int CodePageSelection::ReadDefault(char* buffer, unsigned long locale) {
    // Seven bytes live in the native cookie frame; the import receives six.
    buffer[6] = 0;
    using Query = int NFS_STDCALL(unsigned long, unsigned long, char*, int);
    auto* const query = *reinterpret_cast<Query* volatile*>(NFS_IMPORT_AT(GetLocaleInfoA));
    if (query(locale, 0x1004u, buffer, 6) == 0) return -1;
    return str::numbers::IntegerParser::Decimal32(buffer);
}
} // namespace nfs::runtime
