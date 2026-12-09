#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/language/package_text.h"
#include "game/attrib/profiles/user_profile.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/career/rap_sheet_pursuit_levels.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
int NFS_THISCALL PursuitLevelOfStat_5a3c30(void*, int, unsigned char);
}
namespace nfs::frontend {
unsigned FindOrFallback(unsigned);
unsigned char ButtonByte_571e80(const char*);
namespace {
template<class T> volatile T& At(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
const char* Package(const volatile RapSheetPursuitLevelsScreen* screen) {
    return screen->base.packageName;
}
void* Profile() {
    void* const settings = *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CF90));
    return At<void*>(settings, 0x10);
}
unsigned char Lifetime() {
    return *reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_0091CA34));
}
void PublishNamed(const char* package, unsigned field, unsigned name, const void* value) {
    const char* const format = reinterpret_cast<const char*>(FindOrFallback(name));
    FormatPackageText(const_cast<char*>(package), field, format, value);
}
}
void RapSheetPursuitLevelsScreen::PublishProfile() {
    void* const profile = Profile();
    const char* package = Package(this);
    PublishNamed(package, 0x1232703au, 0xe21d083cu,
                 static_cast<unsigned char*>(profile) + 0x314);
    package = Package(this);
    const char* const name = attrib::UserProfile::Name(
        reinterpret_cast<const attrib::UserProfile*>(profile));
    PublishNamed(package, 0xeb406fecu, 0x6031106eu, name);

    // Each mode BYTE precedes a fresh package read, after the previous callback.
    unsigned hash = Lifetime() != 0 ? 0x96ddf504u : 0x56e940f4u;
    package = Package(this);
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(package), 0x001e4fdau, hash);
    hash = Lifetime() != 0 ? 0x554bbdb5u : 0xa88b3fc5u;
    package = Package(this);
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(package), 0x0dd2f4fbu, hash);
    hash = Lifetime() != 0 ? 0x554bbdb5u : 0xa88b3fc5u;
    package = Package(this);
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(package), 0x9ae9b5cdu, hash);
}
void RapSheetPursuitLevelsScreen::PublishRowIncoming(
    RapSheetPursuitLevelsScreen* screen, const volatile RowArguments& arguments) {
    void* const profile = Profile();
    unsigned heldStatistic = arguments.statistic;
    // Native EBX keeps this key; the field/value words remain actual late cells.
    asm volatile("" : "+r"(heldStatistic) : : "memory");
    const unsigned char mode = Lifetime();
    const int level = attrib::PursuitLevelOfStat_5a3c30(
        static_cast<unsigned char*>(profile) + 0x90e0,
        static_cast<int>(heldStatistic), mode);
    if (level != 0x10) {
        const unsigned field = arguments.field;
        const char* const package = Package(screen);
        FormatPackageText(const_cast<char*>(package), field,
            reinterpret_cast<const char*>(NFS_AT(rdata_0089C2BC, 0x14)), level);
    } else {
        const char* const package = Package(screen);
        const unsigned unavailable = FindOrFallback(0xf3799455u);
        const unsigned field = arguments.field;
        FormatPackageText(const_cast<char*>(package), field,
            reinterpret_cast<const char*>(NFS_AT(singleStringFormat)), unavailable);
    }
    const unsigned char shown = ButtonByte_571e80(Package(screen));
    if (static_cast<unsigned char>(heldStatistic) == shown)
        static_cast<volatile RapSheetPursuitLevelsScreen*>(screen)->currentButtonKey =
            reinterpret_cast<unsigned>(arguments.button);
}
void RapSheetPursuitLevelsScreen::PublishRow(unsigned field, void* button,
                                            unsigned statistic) {
    RowArguments arguments{field, button, statistic};
    PublishRowIncoming(this, arguments);
}
void RapSheetPursuitLevelsScreen::PublishRows() {
    struct Row { unsigned field; unsigned button; unsigned statistic; };
    static constexpr Row rows[] = {
        {0x7711109bu, 0xcda0a66bu, 0}, {0x7711109cu, 0xcda0a66cu, 1},
        {0x7711109du, 0xcda0a66du, 2}, {0x7711109eu, 0xcda0a66eu, 3},
        {0x7711109fu, 0xcda0a66fu, 5}, {0x771110a0u, 0xcda0a670u, 4},
        {0x771110a1u, 0xcda0a671u, 7}, {0x771110a2u, 0xcda0a672u, 8},
        {0x771110a3u, 0xcda0a673u, 6}, {0x5933242bu, 0x81b573fbu, 9},
    };
    for (const Row& row : rows)
        PublishRow(row.field, reinterpret_cast<void*>(row.button), row.statistic);
    PublishProfile();
}
}
