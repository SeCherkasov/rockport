#include "game/frontend/career/profile_statistics_screen.h"
#include "game/frontend/career/profile_statistics_publication.h"
#include "core/hook.h"

namespace nfs::frontend::profile_statistics_entries {
ProfileStatisticsScreen* NFS_THISCALL Initialize(void* self, void* setup) {
    return static_cast<ProfileStatisticsScreen*>(self)->Initialize(setup);
}
void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer)) PublishTotals(void* self) {
    // This entry proves only a package-pointer cell at +0x10, not a derived screen.
    const volatile void* const packageCell = static_cast<unsigned char*>(self) + 0x10;
    ProfileStatisticsPublication{packageCell}.PublishCareer(false);
}
__attribute__((naked, noipa)) ProfileStatisticsScreen* Create(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&ProfileStatisticsScreen::Create) : "memory");
}
}
NFS_BIND_CODE(0x00532b90, nfs::frontend::profile_statistics_entries::Initialize);
NFS_DIAGNOSTIC_CODE(0x00532b90, nfs::frontend::profile_statistics_entries::Initialize);
NFS_BIND_CODE(0x0052ca00, nfs::frontend::profile_statistics_entries::PublishTotals);
NFS_DIAGNOSTIC_CODE(0x0052ca00, nfs::frontend::profile_statistics_entries::PublishTotals);
NFS_BIND_CODE(0x005715c0, nfs::frontend::profile_statistics_entries::Create);
NFS_DIAGNOSTIC_CODE(0x005715c0, nfs::frontend::profile_statistics_entries::Create);
