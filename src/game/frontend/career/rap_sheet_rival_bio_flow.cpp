#include "game/frontend/garage/car_viewer.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/career/rival_career_flow.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/career/rap_sheet_rival_bio_detail.h"
#include "game/frontend/legacy/rideinfo.h"
#include "game/frontend/screens/movie_screen.h"

namespace nfs::frontend {
using namespace rival_bio_detail;
namespace {
constexpr unsigned kLeave = 0x911ab364u;
constexpr unsigned kAdvanceCareerFlow = 0x406415e3u;
constexpr unsigned kShowcaseRival = 0xc519bfbfu;
constexpr unsigned kPlayRivalMovie = 0xc519bfc3u;
void Open(const char* name, void* argument) {
    void* const engine = Engine();
    ::nfs::frontend::ScreenPackageStack::Switch(engine, reinterpret_cast<unsigned char*>(const_cast<char*>(name)),
                     argument, nullptr, 0);
}
}
void* RapSheetRivalBioScreen::FindWidget(unsigned key) {
    const char* const package = Fields(this).menu.packageName;
    if (package == nullptr) return nullptr;
    void* const node = LookupName(Engine(), package);
    if (node == nullptr) return nullptr;
    void* const widget = FindByMatcher(node, reinterpret_cast<const void*>(key));
    if (widget == nullptr || At<unsigned>(widget, 0x18) != 1u) return nullptr;
    return widget;
}
void RapSheetRivalBioScreen::BindRivalWidgets() {
    auto& fields = Fields(this);
    fields.portraitWidget = FindWidget(0xc1f62308u);
    fields.descriptionWidget = FindWidget(0xf5a2a087u);
    void* const extra = FindWidget(0x2cbe1dd0u);
    void* const portrait = fields.portraitWidget;
    void* const description = fields.descriptionWidget;
    fields.extraWidget = extra;
    const unsigned index = RivalIndex();
    rival.SetRival(index, portrait, description, extra);
    sweep26::Register_52fa50(this);
}
void RapSheetRivalBioScreen::Leave() {
    if (CareerFlowActive()) return;
    if (Fields(this).inRace != 0) {
        Open(Text(NFS_AT(rdata_0089EB30)), reinterpret_cast<void*>(1u));
        return;
    }
    void* const garage = CodeAt<void*()>(0x007a1fa0u)();
    CodeAt<void NFS_THISCALL(void*)>(0x007a1fb0u)(garage);
    Open(Text(NFS_AT(rdata_0089AF84)), nullptr);
}
void RapSheetRivalBioScreen::AdvanceCareerFlow() {
    if (!CareerFlowActive()) return;
    auto* const flow = RivalCareerFlow::Current();
    if (static_cast<volatile RivalCareerFlow*>(flow)->currentStep == -1)
        static_cast<volatile RivalCareerFlow*>(flow)->currentStep = 4;
    RivalCareerFlow::Advance(flow);
}
void RapSheetRivalBioScreen::ShowcaseRival() {
    if (CareerFlowActive()) return;
    char name[0x40];
    alignas(4) unsigned char ride[0x310];
    const int rank = static_cast<int>(RivalIndex());
    if (rank == 1)
        str::FormatIgnoringSize(name, 0x40, Text(NFS_AT(rdata_0089EB68)));
    else
        str::FormatIgnoringSize(name, 0x40, Text(NFS_AT(rdata_0089EB60)), rank);
    void* const profile = At<void*>(World(), 0x10);
    void* const table = static_cast<unsigned char*>(profile) + 0x414;
    void* const found = FEPlayerCarDB::CreatePresetCar(static_cast<FEPlayerCarDB*>(table), name);
    if (found == nullptr) return;
    RideInfo::Initialize(reinterpret_cast<RideInfo*>(ride), 0xffffffffu, 0, 0, 0);
    const unsigned handle = At<unsigned>(found, 0);
    ::nfs::frontend::FEPlayerCarDB::BuildRideForPlayer(
        reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(table), handle,
        0, ride);
    ::nfs::frontend::CarViewer::SetRideInfo(ride, 1, 0);
    const unsigned currentRival = RivalIndex();
    Global<unsigned>(NFS_AT(bss_009B9E80)) = 0;
    const char* const package = Fields(this).menu.packageName;
    Global<const char*>(NFS_AT(data_00905E34)) = package;
    void* const engine = Engine();
    Global<unsigned>(NFS_AT(bss_009B9E88)) = currentRival;
    ::nfs::frontend::ScreenPackageStack::Switch(engine, reinterpret_cast<unsigned char*>(NFS_AT(rdata_0089EB50)),
                     found, nullptr, 0);
}
void RapSheetRivalBioScreen::PlayRivalMovie() {
    if (CareerFlowActive()) return;
    char name[0x40];
    str::FormatIgnoringSize(name, 0x40, Text(NFS_AT(rdata_0089D8C0)),
                           static_cast<int>(RivalIndex()));
    const char* const package = Fields(this).menu.packageName;
    FEAnyMovieScreen::LaunchMovie(package, name);
}
void RapSheetRivalBioScreen::HandleMessage(unsigned message) {
    switch (message) {
        case kLeave: Leave(); break;
        case kAdvanceCareerFlow: AdvanceCareerFlow(); break;
        case kShowcaseRival: ShowcaseRival(); break;
        case kPlayRivalMovie: PlayRivalMovie(); break;
        default: break;
    }
}
}  // namespace nfs::frontend
