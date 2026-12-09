#include "game/frontend/language/package_text.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/career/profile_statistics_screen.h"
#include "game/frontend/career/profile_statistics_publication.h"
#include "core/hook.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
unsigned FindOrFallback(unsigned);
}
namespace nfs::attrib {
unsigned NFS_THISCALL CareerPursuitScores_GetValue(void*, unsigned);
}
namespace nfs::frontend {
namespace {
template<class T> volatile T& Field(void* address, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(address) + offset);
}
void* Interior(void* address, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(address) + offset);
}
struct ProfileStatistics {
    void* profile;
    void* cars;
    static ProfileStatistics Current() {
        void* const settings = *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CF90));
        void* const profile = Field<void*>(settings, 0x10);
        return {profile, Interior(profile, 0x414)};
    }
    unsigned Name() const { return reinterpret_cast<unsigned>(profile); }
    unsigned PursuitScore() const {
        return attrib::CareerPursuitScores_GetValue(Interior(profile, 0x9c24), 7);
    }
};
void PublishNamed(const char* heldPackage, unsigned field, unsigned textKey, unsigned value) {
    const unsigned text = FindOrFallback(textKey);
    FormatPackageText(const_cast<char*>(heldPackage), field,
                  reinterpret_cast<const char*>(text), value);
}
}
void ProfileStatisticsScreen::PublishProfileName() {
    const auto profile = ProfileStatistics::Current();
    const char* const package = static_cast<volatile ProfileStatisticsScreen*>(this)->base.packageName;
    const unsigned name = profile.Name();
    FormatPackageText(const_cast<char*>(package), 0x03cc94d6u,
                  reinterpret_cast<const char*>(NFS_AT(rdata_0089D398)), name);
}
// The two callers' package cells have different C++ pointer spellings. This
// aliasing pointer type reads their same native pointer word without a fake owner.
typedef const char* PackagePointer __attribute__((may_alias));
const char* ProfileStatisticsPublication::ReadPackage() const {
    return *static_cast<const volatile PackagePointer*>(packageCell_);
}
void ProfileStatisticsPublication::PublishCareer(bool includeSecondName) const {
    const auto profile = ProfileStatistics::Current();
    const char* package = ReadPackage();
    PublishNamed(package, 0x1232703au, 0xe21d083cu,
                 reinterpret_cast<unsigned>(Interior(profile.profile, 0x314)));
    package = ReadPackage();
    unsigned value = profile.Name();
    PublishNamed(package, 0xe3da78e7u, 0x6031106eu, value);
    if (includeSecondName) {
        package = ReadPackage();
        value = profile.Name();
        PublishNamed(package, 0x22f33e0au, 0x6031106eu, value);
    }
    package = ReadPackage();
    value = static_cast<unsigned>(::nfs::frontend::FEPlayerCarDB::TotalBounty(reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(profile.cars)));
    PublishNamed(package, 0xe3da78e8u, 0x364e4525u, value);
    package = ReadPackage();
    value = profile.PursuitScore();
    PublishNamed(package, 0xe3da78e9u, 0xa355feddu, value);
    package = ReadPackage();
    value = static_cast<unsigned>(::nfs::frontend::FEPlayerCarDB::SumCareerRecords(reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(profile.cars)));
    PublishNamed(package, 0xe3da78eau, 0xb1e58db1u, value);
    package = ReadPackage();
    value = static_cast<unsigned>(::nfs::frontend::FEPlayerCarDB::SumCareerRecordsByKind(reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(profile.cars), static_cast<unsigned char>(1)));
    PublishNamed(package, 0xe3da78ebu, 0x79fb7d16u, value);
    package = ReadPackage();
    value = static_cast<unsigned>(::nfs::frontend::FEPlayerCarDB::SumCareerCounter8CA4(reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(profile.cars)));
    PublishNamed(package, 0xe3da78ecu, 0x463b461bu, value);
    package = ReadPackage();
    value = static_cast<unsigned>(::nfs::frontend::FEPlayerCarDB::SumCareerCounter8CA6(reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(profile.cars)));
    PublishNamed(package, 0xe3da78edu, 0xc5094459u, value);
    package = ReadPackage();
    value = static_cast<unsigned>(::nfs::frontend::FEPlayerCarDB::SumCareerRecords8A0750(reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(profile.cars)));
    PublishNamed(package, 0xe3da78eeu, 0x6dee0c7au, value);
}
} // namespace nfs::frontend
