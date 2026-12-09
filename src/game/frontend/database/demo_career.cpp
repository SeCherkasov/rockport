#include "game/frontend/database/frontend_database.h"
#include "game/frontend/career/career_settings.h"
#include "game/string/string.h"
#include "core/hook.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
namespace {
typedef unsigned Word __attribute__((may_alias));
volatile Word& Cell(unsigned address) { return *reinterpret_cast<volatile Word*>(address); }
}
void NFS_THISCALL cFrontendDatabase::ResetDemoCareer(cFrontendDatabase* self) {
    const unsigned car = str::HashUpperUnsigned(
        reinterpret_cast<const char*>(NFS_AT(rdata_0089EB68)));
    const unsigned firstProfile = Cell(reinterpret_cast<unsigned>(self) + 0x10u);
    CareerSettings::ResetMessages(reinterpret_cast<CareerSettings*>(firstProfile + 0xa8u));
    DefaultRaceSettings(self);
    // Reset callbacks may publish a different current profile.
    const unsigned currentProfile = Cell(reinterpret_cast<unsigned>(self) + 0x10u);
    Cell(currentProfile + 0xa8u) = car;
}
}
NFS_BIND_CODE(0x0058ff60, nfs::frontend::cFrontendDatabase::ResetDemoCareer);
NFS_DIAGNOSTIC_CODE(0x0058ff60, nfs::frontend::cFrontendDatabase::ResetDemoCareer);
