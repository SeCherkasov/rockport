#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/language/package_text.h"
#include "game/attrib/profiles/user_profile.h"
#include "game/frontend/career/pursuit_record_details.h"
#include "game/frontend/career/rap_sheet_pursuit_records.h"
#include "core/hook.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
unsigned FindOrFallback(unsigned key);
void* NFS_THISCALL FormatElapsedTime_6547a0(void* self, void* sink, unsigned flags);
namespace {
// Only the detail screen's additional numeric columns are described here.
// Their meanings remain the localized labels' contract, not guessed names.
struct __attribute__((may_alias)) DetailStatistics {
    unsigned char recordPrefix[0x18];
    unsigned columns[8];
};
static_assert(sizeof(DetailStatistics) == sizeof(PursuitHistoryRecord));
const char* Package(const volatile PursuitRecordDetailsScreen* screen) {
    return screen->base.packageName;
}
const char* Localized(unsigned key) {
    return reinterpret_cast<const char*>(FindOrFallback(key));
}
void Publish(const char* package, unsigned key, const char* format, const void* value) {
    FormatPackageText(const_cast<char*>(package), key, format, value);
}
void Publish(const char* package, unsigned key, const char* format, unsigned value) {
    FormatPackageText(const_cast<char*>(package), key, format, value);
}
}
void PursuitRecordDetailsScreen::PublishDetails() {
    void* const configuration = *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CF90));
    auto* const profile = *reinterpret_cast<unsigned char* volatile*>(
        static_cast<unsigned char*>(configuration) + 0x10);
    const auto index = *reinterpret_cast<const volatile unsigned short*>(&recordIndex);
    auto* const record = reinterpret_cast<volatile PursuitHistoryRecord*>(
        profile + 0x9b0c + index * sizeof(PursuitHistoryRecord));

    const char* package = Package(this);
    const char* format = Localized(0xe21d083c);
    Publish(package, 0x1232703a, format, profile + 0x314);

    package = Package(this);
    const char* const profileName = attrib::UserProfile::Name(
        reinterpret_cast<const attrib::UserProfile*>(profile));
    format = Localized(0x6031106e);
    Publish(package, 0xeb406fec, format, profileName);

    package = Package(this);
    format = Localized(0xa656cd29);
    Publish(package, 0xd91934e7, format, const_cast<PursuitHistoryRecord*>(record));

    struct DurationText { unsigned ticks; char text[16]; } duration;
    static_assert(sizeof(DurationText) == 0x14);
    duration.ticks = static_cast<unsigned>(record->elapsedTime);
    FormatElapsedTime_6547a0(&duration.ticks, duration.text, 0);
    package = Package(this);
    Publish(package, 0x9068c46d,
        reinterpret_cast<const char*>(NFS_AT(singleStringFormat)), duration.text);

    auto* const statistics = reinterpret_cast<volatile DetailStatistics*>(record);
    for (unsigned i = 0; i != 8; ++i) {
        // Each field is read before its fresh package, after the previous call.
        const unsigned value = statistics->columns[i];
        package = Package(this);
        Publish(package, 0x9068c46e + i,
            reinterpret_cast<const char*>(NFS_AT(rdata_0089C2BC, 0x14)), value);
    }
    const unsigned bounty = record->bounty;
    package = Package(this);
    Publish(package, 0x9d81523d,
        reinterpret_cast<const char*>(NFS_AT(rdata_0089C2BC, 0x14)), bounty);
}
} // namespace nfs::frontend
