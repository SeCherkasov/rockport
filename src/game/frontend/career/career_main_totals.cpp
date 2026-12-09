#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/language/package_text.h"
#include "game/text/percent_text.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/career/career_main_detail.h"

namespace nfs::frontend {
using namespace career_main_detail;
void CareerMainScreen::ClearPlayerMaster() {
    const char* const package = Package(this);
    const unsigned show = str::HashUpperUnsigned(Text(NFS_AT(showFieldToken)));
    const unsigned master = str::HashUpperUnsigned(Text(NFS_AT(rdata_0089DA38)));
    if (package == nullptr) return;
    void* const owner = LookupName(Engine(), package);
    if (owner == nullptr) return;
    void* const group = FindByMatcher(owner, Pointer(master));
    if (group == nullptr) return;
    void* const entry = static_cast<::nfs::frontend::FEObject*>(group)->FindScript(Pointer(show));
    if (entry != nullptr) {
        static_cast<::nfs::frontend::FEObject*>(group)->MakeScriptCurrent(entry, 0);
        At<unsigned>(entry, 0x10) = 0;
    }
}
void CareerMainScreen::PublishTotals(const char* percentSuffix) {
    // Each displayed package is held across the native count/hash callback pair.
    const char* package = Package(this);
    unsigned char counts[8];
    void* const answer = MeasureCompletion_5a8780(counts);
    const unsigned completion = At<unsigned char>(answer, 1);
    const unsigned careerKey = str::HashUpperUnsigned(Text(NFS_AT(rdata_0089DA2C)));
    FormatPackageText(const_cast<char*>(package), careerKey, ::nfs::text::IntegerWithSuffixFormat(), completion, percentSuffix);

    void* const scores = static_cast<unsigned char*>(Profile()) + 0x414;
    package = Package(this);
    const unsigned bounty = static_cast<unsigned>(::nfs::frontend::FEPlayerCarDB::TotalBounty(reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(scores)));
    const unsigned bountyKey = str::HashUpperUnsigned(Text(NFS_AT(rdata_0089DA20)));
    Publish(package, bountyKey, Text(NFS_AT(rdata_0089C2BC, 0x14)), bounty);

    const unsigned cash = At<unsigned>(Profile(), 0xB4);
    package = Package(this);
    const unsigned cashKey = str::HashUpperUnsigned(Text(NFS_AT(rdata_0089DA14)));
    Publish(package, cashKey, Text(NFS_AT(rdata_0089C2BC, 0x14)), cash);
}
}  // namespace nfs::frontend
