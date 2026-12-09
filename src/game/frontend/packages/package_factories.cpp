#include "game/frontend/loading/package_names.h"
#include "game/frontend/packages/package_factories.h"

#include "core/hook.h"
#include "core/original_data/copy.h"
#include "core/preserve.h"
#include "game/string/string.h"

#include "game/frontend/screens/in_game_movie_screens.h"
#include "game/frontend/screens/pursuit_summary_screen.h"
#include "game/frontend/screens/dday_time_lapse_screen.h"
#include "game/frontend/screens/career_event_result_screen.h"
#include "game/frontend/screens/main_menu_screen.h"
#include "game/frontend/screens/language_select_screen.h"
#include "game/frontend/screens/postraceresultsscreen.h"
#include "game/frontend/screens/credits_screen.h"
#include "game/frontend/screens/controller_unplugged_screen.h"
#include "game/frontend/screens/press_start_screen.h"
#include "game/frontend/legacy/uirepsheetrival.h"
#include "game/frontend/screens/trax_chyron_screen.h"
#include "game/frontend/screens/rap_sheet_login_screen.h"
#include "game/frontend/screens/rap_sheet_main_menu_screen.h"
#include "game/frontend/screens/online_track_view_screen.h"
#include "game/frontend/screens/disc_error_pc.h"
#include "game/frontend/screens/safehouse_region_unlock_screen.h"
#include "game/frontend/screens/uieatraxscreen.h"
#include "game/frontend/screens/rap_sheet_summary_screen.h"
#include "game/frontend/text/fekeyboard.h"
#include "game/frontend/screens/photofinishscreen.h"
#include "game/frontend/screens/engage_event_dialog.h"
#include "game/frontend/screens/country_selection_screen.h"
#include "game/frontend/screens/edit_game_details.h"
#include "game/frontend/screens/messenger_recipient_screen.h"
#include "game/frontend/online/lobby_chat_dialog.h"

namespace nfs::frontend {
namespace {

constexpr unsigned kFactoryCount = 178;

extern const char rdata_00893AB8_ref[] __asm__("rdata_00893AB8");
extern const char rdata_008948F8_ref[] __asm__("rdata_008948F8");
extern const char pausePcDisplayOptionsPackageNameRef[] __asm__("pausePcDisplayOptionsPackageName");
extern const char rdata_008971A8_ref[] __asm__("rdata_008971A8");
extern const char rdata_008971C0_ref[] __asm__("rdata_008971C0");
extern const char rdata_008971D4_ref[] __asm__("rdata_008971D4");
extern const char rdata_008971E8_ref[] __asm__("rdata_008971E8");
extern const char rdata_00897210_ref[] __asm__("rdata_00897210");
extern const char rdata_00897228_ref[] __asm__("rdata_00897228");
extern const char rdata_00897248_ref[] __asm__("rdata_00897248");
extern const char rdata_00897260_ref[] __asm__("rdata_00897260");
extern const char rdata_00897274_ref[] __asm__("rdata_00897274");
extern const char rdata_00897284_ref[] __asm__("rdata_00897284");
extern const char rdata_00897298_ref[] __asm__("rdata_00897298");
extern const char rdata_008972AC_ref[] __asm__("rdata_008972AC");
extern const char rdata_008972C4_ref[] __asm__("rdata_008972C4");
extern const char rdata_008972D8_ref[] __asm__("rdata_008972D8");
extern const char rdata_008972E4_ref[] __asm__("rdata_008972E4");
extern const char rdata_008972F4_ref[] __asm__("rdata_008972F4");
extern const char rdata_00897304_ref[] __asm__("rdata_00897304");
extern const char rdata_00897318_ref[] __asm__("rdata_00897318");
extern const char rdata_0089732C_ref[] __asm__("rdata_0089732C");
extern const char rdata_0089733C_ref[] __asm__("rdata_0089733C");
extern const char rdata_00897354_ref[] __asm__("rdata_00897354");
extern const char rdata_0089736C_ref[] __asm__("rdata_0089736C");
extern const char rdata_00897380_ref[] __asm__("rdata_00897380");
extern const char rdata_00897394_ref[] __asm__("rdata_00897394");
extern const char rdata_008973B4_ref[] __asm__("rdata_008973B4");
extern const char rdata_008973C8_ref[] __asm__("rdata_008973C8");
extern const char rdata_008973E0_ref[] __asm__("rdata_008973E0");
extern const char rdata_008973F4_ref[] __asm__("rdata_008973F4");
extern const char rdata_00897404_ref[] __asm__("rdata_00897404");
extern const char rdata_00897414_ref[] __asm__("rdata_00897414");
extern const char rdata_00897420_ref[] __asm__("rdata_00897420");
extern const char rdata_00897450_ref[] __asm__("rdata_00897450");
extern const char rdata_00897464_ref[] __asm__("rdata_00897464");
extern const char rdata_0089AE0C_ref[] __asm__("rdata_0089AE0C");
extern const char rdata_0089AE20_ref[] __asm__("rdata_0089AE20");
extern const char rdata_0089AE38_ref[] __asm__("rdata_0089AE38");
extern const char rdata_0089AE54_ref[] __asm__("rdata_0089AE54");
extern const char rdata_0089AE64_ref[] __asm__("rdata_0089AE64");
extern const char rdata_0089AE78_ref[] __asm__("rdata_0089AE78");
extern const char rdata_0089AE8C_ref[] __asm__("rdata_0089AE8C");
extern const char rdata_0089AEA4_ref[] __asm__("rdata_0089AEA4");
extern const char rdata_0089AEC4_ref[] __asm__("rdata_0089AEC4");
extern const char rdata_0089AEDC_ref[] __asm__("rdata_0089AEDC");
extern const char rdata_0089AEF4_ref[] __asm__("rdata_0089AEF4");
extern const char rdata_0089AF0C_ref[] __asm__("rdata_0089AF0C");
extern const char rdata_0089AF20_ref[] __asm__("rdata_0089AF20");
extern const char rdata_0089AF44_ref[] __asm__("rdata_0089AF44");
extern const char rdata_0089AFBC_ref[] __asm__("rdata_0089AFBC");
extern const char rdata_0089B044_ref[] __asm__("rdata_0089B044");
extern const char rdata_0089B2C8_ref[] __asm__("rdata_0089B2C8");
extern const char rdata_0089B2E4_ref[] __asm__("rdata_0089B2E4");
extern const char rdata_0089B5C4_ref[] __asm__("rdata_0089B5C4");
extern const char rdata_0089B810_ref[] __asm__("rdata_0089B810");
extern const char rdata_0089CBF0_ref[] __asm__("rdata_0089CBF0");
extern const char rdata_0089CE1C_ref[] __asm__("rdata_0089CE1C");
extern const char rdata_0089D1F0_ref[] __asm__("rdata_0089D1F0");
extern const char rdata_0089D370_ref[] __asm__("rdata_0089D370");
extern const char rdata_0089D384_ref[] __asm__("rdata_0089D384");
extern const char rdata_0089D3A0_ref[] __asm__("rdata_0089D3A0");
extern const char rdata_0089D3B8_ref[] __asm__("rdata_0089D3B8");
extern const char rdata_0089D3C8_ref[] __asm__("rdata_0089D3C8");
extern const char rdata_0089D3D8_ref[] __asm__("rdata_0089D3D8");
extern const char rdata_0089D3E8_ref[] __asm__("rdata_0089D3E8");
extern const char rdata_0089D3F8_ref[] __asm__("rdata_0089D3F8");
extern const char rdata_0089D510_ref[] __asm__("rdata_0089D510");
extern const char rdata_0089D998_ref[] __asm__("rdata_0089D998");
extern const char rdata_0089D9A8_ref[] __asm__("rdata_0089D9A8");
extern const char rdata_0089D9BC_ref[] __asm__("rdata_0089D9BC");
extern const char rdata_0089DA8C_ref[] __asm__("rdata_0089DA8C");
extern const char rdata_0089DAA8_ref[] __asm__("rdata_0089DAA8");
extern const char rdata_0089DAC4_ref[] __asm__("rdata_0089DAC4");
extern const char rdata_0089DAE0_ref[] __asm__("rdata_0089DAE0");
extern const char rdata_0089DC18_ref[] __asm__("rdata_0089DC18");
extern const char rdata_0089DC44_ref[] __asm__("rdata_0089DC44");
extern const char rdata_0089DC98_ref[] __asm__("rdata_0089DC98");
extern const char gameRoomPlayerDetailsPackageNameRef[] __asm__("gameRoomPlayerDetailsPackageName");
extern const char rdata_0089DDF4_ref[] __asm__("rdata_0089DDF4");
extern const char rdata_0089DED4_ref[] __asm__("rdata_0089DED4");
extern const char rdata_0089DEEC_ref[] __asm__("rdata_0089DEEC");
extern const char rdata_0089DFF8_ref[] __asm__("rdata_0089DFF8");
extern const char rdata_0089E008_ref[] __asm__("rdata_0089E008");
extern const char rdata_0089E024_ref[] __asm__("rdata_0089E024");
extern const char rdata_0089E158_ref[] __asm__("rdata_0089E158");
extern const char friendDialoguePackageNameRef[] __asm__("friendDialoguePackageName");
extern const char rdata_0089E234_ref[] __asm__("rdata_0089E234");
extern const char rdata_0089E244_ref[] __asm__("rdata_0089E244");
extern const char rdata_0089E418_ref[] __asm__("rdata_0089E418");
extern const char rdata_0089E540_ref[] __asm__("rdata_0089E540");
extern const char rdata_0089E55C_ref[] __asm__("rdata_0089E55C");
extern const char rdata_0089E568_ref[] __asm__("rdata_0089E568");
extern const char rdata_0089E580_ref[] __asm__("rdata_0089E580");
extern const char rdata_0089E778_ref[] __asm__("rdata_0089E778");
extern const char rdata_0089E808_ref[] __asm__("rdata_0089E808");
extern const char rdata_0089E8E4_ref[] __asm__("rdata_0089E8E4");
extern const char rdata_0089EB04_ref[] __asm__("rdata_0089EB04");
extern const char rdata_0089EB30_ref[] __asm__("rdata_0089EB30");
extern const char rdata_0089EB50_ref[] __asm__("rdata_0089EB50");
extern const char rdata_0089EC54_ref[] __asm__("rdata_0089EC54");
extern const char rdata_0089ECE8_ref[] __asm__("rdata_0089ECE8");
extern const char rdata_0089EDEC_ref[] __asm__("rdata_0089EDEC");
extern const char rdata_0089EE38_ref[] __asm__("rdata_0089EE38");
extern const char rdata_0089EE90_ref[] __asm__("rdata_0089EE90");
extern const char rdata_0089EF34_ref[] __asm__("rdata_0089EF34");
extern const char rdata_0089EF48_ref[] __asm__("rdata_0089EF48");
extern const char rdata_0089EF64_ref[] __asm__("rdata_0089EF64");
extern const char rdata_0089F054_ref[] __asm__("rdata_0089F054");
extern const char rdata_0089F170_ref[] __asm__("rdata_0089F170");
extern const char rdata_0089F1C0_ref[] __asm__("rdata_0089F1C0");
extern const char rdata_0089F71C_ref[] __asm__("rdata_0089F71C");
extern const char rdata_0089F730_ref[] __asm__("rdata_0089F730");
extern const char rdata_0089F744_ref[] __asm__("rdata_0089F744");
extern const char rdata_0089F75C_ref[] __asm__("rdata_0089F75C");
extern const char rdata_0089F774_ref[] __asm__("rdata_0089F774");
extern const char rdata_0089F794_ref[] __asm__("rdata_0089F794");
extern const char rdata_0089F7B4_ref[] __asm__("rdata_0089F7B4");
extern const char rdata_0089F7C4_ref[] __asm__("rdata_0089F7C4");
extern const char rdata_0089F7DC_ref[] __asm__("rdata_0089F7DC");
extern const char rdata_0089F7EC_ref[] __asm__("rdata_0089F7EC");
extern const char rdata_0089F814_ref[] __asm__("rdata_0089F814");
extern const char rdata_0089F828_ref[] __asm__("rdata_0089F828");
extern const char rdata_0089F83C_ref[] __asm__("rdata_0089F83C");
extern const char rdata_0089F84C_ref[] __asm__("rdata_0089F84C");
extern const char rdata_0089F85C_ref[] __asm__("rdata_0089F85C");
extern const char rdata_0089F86C_ref[] __asm__("rdata_0089F86C");
extern const char rdata_0089F87C_ref[] __asm__("rdata_0089F87C");
extern const char rdata_0089F89C_ref[] __asm__("rdata_0089F89C");
extern const char rdata_0089F8AC_ref[] __asm__("rdata_0089F8AC");
extern const char rdata_0089F8D0_ref[] __asm__("rdata_0089F8D0");
extern const char rdata_0089F8EC_ref[] __asm__("rdata_0089F8EC");
extern const char rdata_0089F904_ref[] __asm__("rdata_0089F904");
extern const char rdata_0089F914_ref[] __asm__("rdata_0089F914");
extern const char rdata_0089F928_ref[] __asm__("rdata_0089F928");
extern const char rdata_0089F934_ref[] __asm__("rdata_0089F934");
extern const char rdata_0089F948_ref[] __asm__("rdata_0089F948");
extern const char rdata_0089F954_ref[] __asm__("rdata_0089F954");
extern const char rdata_0089F960_ref[] __asm__("rdata_0089F960");
extern const char rdata_0089F974_ref[] __asm__("rdata_0089F974");
extern const char rdata_0089F980_ref[] __asm__("rdata_0089F980");
extern const char rdata_0089F99C_ref[] __asm__("rdata_0089F99C");
extern const char rdata_0089F9B0_ref[] __asm__("rdata_0089F9B0");
extern const char rdata_0089F9C8_ref[] __asm__("rdata_0089F9C8");
extern const char rdata_0089F9D8_ref[] __asm__("rdata_0089F9D8");
extern const char rdata_0089F9F4_ref[] __asm__("rdata_0089F9F4");
extern const char rdata_0089FA08_ref[] __asm__("rdata_0089FA08");
extern const char rdata_0089FA24_ref[] __asm__("rdata_0089FA24");
extern const char rdata_0089FA38_ref[] __asm__("rdata_0089FA38");
extern const char rdata_0089FA4C_ref[] __asm__("rdata_0089FA4C");
extern const char rdata_0089FA70_ref[] __asm__("rdata_0089FA70");
extern const char rdata_0089FA88_ref[] __asm__("rdata_0089FA88");
extern const char rdata_0089FAA8_ref[] __asm__("rdata_0089FAA8");
extern const char rdata_0089FAC0_ref[] __asm__("rdata_0089FAC0");
extern const char rdata_0089FAD4_ref[] __asm__("rdata_0089FAD4");
extern const char rdata_0089FAF0_ref[] __asm__("rdata_0089FAF0");
extern const char rdata_0089FAFC_ref[] __asm__("rdata_0089FAFC");
extern const char rdata_0089FB14_ref[] __asm__("rdata_0089FB14");
extern const char rdata_0089FB28_ref[] __asm__("rdata_0089FB28");
extern const char rdata_0089FB44_ref[] __asm__("rdata_0089FB44");
extern const char rdata_0089FB5C_ref[] __asm__("rdata_0089FB5C");
extern const char rdata_0089FB74_ref[] __asm__("rdata_0089FB74");
extern const char rdata_0089FB90_ref[] __asm__("rdata_0089FB90");
extern const char rdata_0089FBAC_ref[] __asm__("rdata_0089FBAC");
extern const char rdata_0089FBC4_ref[] __asm__("rdata_0089FBC4");
extern const char rdata_0089FBDC_ref[] __asm__("rdata_0089FBDC");
extern const char rdata_0089FBEC_ref[] __asm__("rdata_0089FBEC");
extern const char rdata_0089FC00_ref[] __asm__("rdata_0089FC00");
extern const char rdata_0089FC14_ref[] __asm__("rdata_0089FC14");
extern const char rdata_0089FC24_ref[] __asm__("rdata_0089FC24");
extern const char rdata_0089FC38_ref[] __asm__("rdata_0089FC38");
extern const char rdata_0089FC4C_ref[] __asm__("rdata_0089FC4C");
extern const char rdata_008A0104_ref[] __asm__("rdata_008A0104");
extern const char rdata_008A0114_ref[] __asm__("rdata_008A0114");
extern const char rdata_008A0138_ref[] __asm__("rdata_008A0138");
extern const char rdata_008A0148_ref[] __asm__("rdata_008A0148");

NFS_COPY_CODE(5374432);
NFS_COPY_CODE(5374928);
NFS_COPY_CODE(5461632);
NFS_COPY_CODE(5461728);
NFS_COPY_CODE(5524016);
NFS_COPY_CODE(5544416);
NFS_COPY_CODE(5547952);
NFS_COPY_CODE(5548112);
NFS_COPY_CODE(5552912);
NFS_COPY_CODE(5566224);
NFS_COPY_CODE(5567120);
NFS_COPY_CODE(5587152);
NFS_COPY_CODE(5587248);
NFS_COPY_CODE(5589616);
NFS_COPY_CODE(5595728);
NFS_COPY_CODE(5601104);
NFS_COPY_CODE(5603984);
NFS_COPY_CODE(5607472);
NFS_COPY_CODE(5609920);
NFS_COPY_CODE(5610528);
NFS_COPY_CODE(5619472);
NFS_COPY_CODE(5630688);
NFS_COPY_CODE(5636336);
NFS_COPY_CODE(5638368);
NFS_COPY_CODE(5640336);
NFS_COPY_CODE(5643248);
NFS_COPY_CODE(5643584);
NFS_COPY_CODE(5645056);
NFS_COPY_CODE(5646896);
NFS_COPY_CODE(5651232);
NFS_COPY_CODE(5651344);
NFS_COPY_CODE(5651440);
NFS_COPY_CODE(5651536);
NFS_COPY_CODE(5703264);
NFS_COPY_CODE(5703776);
NFS_COPY_CODE(5703952);
NFS_COPY_CODE(5704176);
NFS_COPY_CODE(5704288);
NFS_COPY_CODE(5704320);
NFS_COPY_CODE(5704416);
NFS_COPY_CODE(5704512);
NFS_COPY_CODE(5704608);
NFS_COPY_CODE(5704704);
NFS_COPY_CODE(5704896);
NFS_COPY_CODE(5704992);
NFS_COPY_CODE(5705088);
NFS_COPY_CODE(5705184);
NFS_COPY_CODE(5705280);
NFS_COPY_CODE(5705472);
NFS_COPY_CODE(5705856);
NFS_COPY_CODE(5705952);
NFS_COPY_CODE(5706048);
NFS_COPY_CODE(5706144);
NFS_COPY_CODE(5706240);
NFS_COPY_CODE(5706336);
NFS_COPY_CODE(5706432);
NFS_COPY_CODE(5706528);
NFS_COPY_CODE(5706720);
NFS_COPY_CODE(5706816);
NFS_COPY_CODE(5707008);
NFS_COPY_CODE(5707104);
NFS_COPY_CODE(5707200);
NFS_COPY_CODE(5707296);
NFS_COPY_CODE(5707392);
NFS_COPY_CODE(5707488);
NFS_COPY_CODE(5707584);
NFS_COPY_CODE(5707680);
NFS_COPY_CODE(5707776);
NFS_COPY_CODE(5707872);
NFS_COPY_CODE(5707968);
NFS_COPY_CODE(5708064);
NFS_COPY_CODE(5708160);
NFS_COPY_CODE(5708256);
NFS_COPY_CODE(5708352);
NFS_COPY_CODE(5708448);
NFS_COPY_CODE(5708736);
NFS_COPY_CODE(5709056);
NFS_COPY_CODE(5804112);
NFS_COPY_CODE(5830160);
NFS_COPY_CODE(5839696);
NFS_COPY_CODE(5856800);
NFS_COPY_CODE(5916432);
NFS_COPY_CODE(5916528);
NFS_COPY_CODE(5936640);
NFS_COPY_CODE(5936736);
NFS_COPY_CODE(8122752);

FEPackageFactory packageFactories[kFactoryCount] = {
    {rdata_0089AE54_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::MainMenuScreen::Create)},
    {rdata_0089D1F0_ref, &nfs_code_5703264},
    {rdata_0089E55C_ref, &nfs_code_5704320},
    {rdata_0089E568_ref, &nfs_code_5704320},
    {rdata_0089FC4C_ref, &nfs_code_5704416},
    {rdata_0089FC38_ref, &nfs_code_5704512},
    {rdata_0089FC24_ref, &nfs_code_5704608},
    {rdata_0089D998_ref, &nfs_code_5704704},
    {rdata_0089FC14_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::PressStartScreen::Create)},
    {rdata_0089CE1C_ref, &nfs_code_5704896},
    {rdata_0089EB50_ref, &nfs_code_5704992},
    {rdata_00897464_ref, &nfs_code_5703776},
    {rdata_00897394_ref, &nfs_code_5936640},
    {rdata_00897404_ref, &nfs_code_5839696},
    {rdata_0089FC00_ref, &nfs_code_5705088},
    {rdata_00897450_ref, &nfs_code_5704320},
    {rdata_0089FBEC_ref, nullptr},
    {rdata_0089FBDC_ref, nullptr},
    {rdata_008973B4_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::InGameAnyMovieScreen::Create)},
    {rdata_00897354_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::InGameAnyMovieScreen::Create)},
    {rdata_0089733C_ref, &nfs_code_5830160},
    {pausePcDisplayOptionsPackageNameRef, &nfs_code_5704320},
    {rdata_008971A8_ref, &nfs_code_5709056},
    {rdata_0089FBC4_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::EngageEventDialog::Create)},
    {rdata_0089FBAC_ref, &nfs_code_5705472},
    {rdata_0089FB90_ref, &nfs_code_5705472},
    {rdata_0089D9BC_ref, &nfs_code_5706528},
    {rdata_0089D9A8_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::RapSheetLoginScreen::Create)},
    {rdata_0089D384_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::RapSheetLoginScreen::Create)},
    {rdata_0089D370_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::RapSheetMainMenuScreen::Create)},
    {rdata_0089D3F8_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::RapSheetSummaryScreen::Create)},
    {rdata_0089D3D8_ref, &nfs_code_5705856},
    {rdata_0089D3E8_ref, &nfs_code_5705952},
    {rdata_0089D3C8_ref, &nfs_code_5706048},
    {rdata_0089D3B8_ref, &nfs_code_5706144},
    {rdata_0089D510_ref, &nfs_code_5706240},
    {rdata_0089D3A0_ref, &nfs_code_5706336},
    {rdata_0089EB04_ref, &nfs_code_5706432},
    {rdata_0089FB74_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::uiRepSheetRival::Create)},
    {rdata_0089FB5C_ref, &nfs_code_5706720},
    {rdata_0089FB44_ref, &nfs_code_5706816},
    {rdata_0089FB28_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::SafehouseRegionUnlockScreen::Create)},
    {rdata_0089FB14_ref, &nfs_code_5707008},
    {rdata_0089FAFC_ref, &nfs_code_5707104},
    {rdata_008973E0_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::DdayTimeLapseScreen::Create)},
    {rdata_008971C0_ref, &nfs_code_5705472},
    {rdata_0089EB30_ref, &nfs_code_5706528},
    {rdata_008971E8_ref, &nfs_code_5706816},
    {rdata_0089EE90_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::uiRepSheetRival::Create)},
    {rdata_0089EE38_ref, &nfs_code_5706720},
    {rdata_008971D4_ref, &nfs_code_5707008},
    {rdata_0089F1C0_ref, &nfs_code_5705184},
    {rdata_008973F4_ref, &nfs_code_5705280},
    {rdata_0089FAF0_ref, &nfs_code_5707200},
    {rdata_0089DAC4_ref, &nfs_code_5707200},
    {rdata_0089DAA8_ref, &nfs_code_5707200},
    {rdata_0089DA8C_ref, &nfs_code_5707200},
    {rdata_0089CBF0_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::ControllerUnpluggedScreen::Create)},
    {rdata_0089FAD4_ref, &nfs_code_5707296},
    {rdata_0089EDEC_ref, &nfs_code_5707392},
    {rdata_0089FAC0_ref, &nfs_code_5707488},
    {rdata_0089FAA8_ref, &nfs_code_5707584},
    {rdata_0089FA88_ref, &nfs_code_5707584},
    {rdata_0089FA70_ref, &nfs_code_5707584},
    {rdata_0089FA4C_ref, &nfs_code_5707584},
    {rdata_0089FA38_ref, &nfs_code_5707680},
    {rdata_0089FA24_ref, &nfs_code_5707680},
    {rdata_0089FA08_ref, &nfs_code_5707680},
    {rdata_0089F9F4_ref, &nfs_code_5707776},
    {rdata_0089F9D8_ref, &nfs_code_5707776},
    {rdata_0089F9C8_ref, &nfs_code_5707776},
    {rdata_0089F9B0_ref, &nfs_code_5707776},
    {rdata_0089F99C_ref, &nfs_code_5707872},
    {rdata_0089F980_ref, &nfs_code_5707872},
    {rdata_0089F974_ref, &nfs_code_5707968},
    {rdata_0089F960_ref, &nfs_code_5707968},
    {rdata_0089F954_ref, &nfs_code_5708064},
    {rdata_0089F948_ref, &nfs_code_5708160},
    {rdata_0089F934_ref, &nfs_code_5708160},
    {rdata_0089F928_ref, &nfs_code_5708256},
    {rdata_0089F914_ref, &nfs_code_5708256},
    {rdata_0089F904_ref, &nfs_code_5708352},
    {rdata_0089F8EC_ref, &nfs_code_5708352},
    {rdata_0089F8D0_ref, &nfs_code_5708448},
    {rdata_0089F8AC_ref, &nfs_code_5708448},
    {rdata_0089B2C8_ref, &nfs_code_8122752},
    {rdata_0089F89C_ref, nullptr},
    {rdata_0089E580_ref, nullptr},
    {rdata_0089F87C_ref, nullptr},
    {rdata_0089F86C_ref, nullptr},
    {rdata_0089B5C4_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::UIEATraxScreen::Create)},
    {rdata_00897414_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::TraxChyronScreen::ConstructCurrent)},
    {rdata_0089F85C_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::TraxChyronScreen::ConstructCurrent)},
    {rdata_0089736C_ref, nullptr},
    {rdata_008A0148_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::FEKeyboard::Create)},
    {rdata_0089F84C_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::FEKeyboard::Create)},
    {rdata_0089B2E4_ref, nullptr},
    {rdata_0089DAE0_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::CreditsScreen::Create)},
    {rdata_0089732C_ref, &nfs_code_5566224},
    {rdata_00897318_ref, &nfs_code_5566224},
    {rdata_00897304_ref, &nfs_code_5567120},
    {rdata_008972F4_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::MovieScreen::Create)},
    {rdata_008972E4_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::MovieScreen::Create)},
    {rdata_008972D8_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::MovieScreen::Create)},
    {rdata_0089F83C_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::MovieScreen::Create)},
    {rdata_008972C4_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::MovieScreen::Create)},
    {rdata_008972AC_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::MovieScreen::Create)},
    {rdata_008A0114_ref, &nfs_code_5916432},
    {rdata_00897298_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::MovieScreen::Create)},
    {rdata_00897284_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::MovieScreen::Create)},
    {rdata_00897274_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::MovieScreen::Create)},
    {rdata_00897260_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::MovieScreen::Create)},
    {rdata_00897248_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::MovieScreen::Create)},
    {rdata_0089F828_ref, &nfs_code_5916432},
    {rdata_0089F814_ref, &nfs_code_5916528},
    {::nfs::frontend::loadingBootPackageText, nullptr},
    {rdata_0089F7EC_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::LanguageSelectScreen::Create)},
    {rdata_0089E540_ref, &nfs_code_5709056},
    {rdata_0089E778_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::PostRaceResultsScreen::Create)},
    {rdata_008948F8_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::PursuitSummaryScreen::Create)},
    {rdata_0089F7DC_ref, &nfs_code_5936736},
    {rdata_00893AB8_ref, &nfs_code_5856800},
    {rdata_00897420_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::PhotoFinishScreen::Create)},
    {rdata_00897210_ref, &nfs_code_5936736},
    {rdata_00897228_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::CareerEventResultScreen::Create)},
    {rdata_0089F7C4_ref, &nfs_code_5374432},
    {rdata_0089AF0C_ref, &nfs_code_5374928},
    {rdata_0089E808_ref, &nfs_code_5704288},
    {rdata_0089AE0C_ref, &nfs_code_5651232},
    {rdata_0089AE20_ref, &nfs_code_5643248},
    {gameRoomPlayerDetailsPackageNameRef, &nfs_code_5595728},
    {rdata_0089EF48_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::EditGameDetails::Create)},
    {rdata_0089EF64_ref, &nfs_code_5651344},
    {rdata_0089EF34_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::OnlineTrackViewScreen::Create)},
    {rdata_0089B044_ref, &nfs_code_5708736},
    {rdata_0089DED4_ref, &nfs_code_5589616},
    {rdata_0089DC44_ref, &nfs_code_5804112},
    {rdata_0089F7B4_ref, nullptr},
    {rdata_0089F794_ref, nullptr},
    {rdata_0089AF44_ref, &nfs_code_5703952},
    {rdata_0089DC98_ref, &nfs_code_5704176},
    {rdata_0089EC54_ref, &nfs_code_5552912},
    {rdata_0089AE38_ref, &nfs_code_5646896},
    {rdata_0089F054_ref, &nfs_code_5607472},
    {rdata_0089AE8C_ref, &nfs_code_5461728},
    {rdata_0089F774_ref, &nfs_code_5651232},
    {rdata_0089DEEC_ref, &nfs_code_5552912},
    {rdata_0089F75C_ref, &nfs_code_5703952},
    {rdata_0089DFF8_ref, &nfs_code_5643584},
    {rdata_0089E008_ref, &nfs_code_5630688},
    {rdata_0089E8E4_ref, &nfs_code_5630688},
    {rdata_0089E024_ref, &nfs_code_5651536},
    {rdata_0089DDF4_ref, &nfs_code_5651440},
    {rdata_0089F170_ref, &nfs_code_5601104},
    {friendDialoguePackageNameRef, &nfs_code_5645056},
    {rdata_0089E234_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::LobbyChatDialog::Create)},
    {rdata_0089E158_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::MessengerRecipientScreen::Create)},
    {rdata_0089ECE8_ref, &nfs_code_5603984},
    {rdata_0089E244_ref, &nfs_code_5636336},
    {rdata_0089AF44_ref, &nfs_code_5703952},
    {rdata_0089AEF4_ref, &nfs_code_5587152},
    {rdata_0089AEDC_ref, &nfs_code_5461632},
    {rdata_0089AEC4_ref, &nfs_code_5548112},
    {rdata_0089AEA4_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::CountrySelectionScreen::Create)},
    {rdata_0089AE78_ref, &nfs_code_5587248},
    {rdata_0089AE64_ref, &nfs_code_5547952},
    {rdata_0089DC18_ref, &nfs_code_5544416},
    {rdata_0089AF20_ref, &nfs_code_5619472},
    {rdata_008A0104_ref, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::DiscErrorPC::Create)},
    {rdata_0089E418_ref, &nfs_code_5609920},
    {rdata_0089F744_ref, &nfs_code_5638368},
    {rdata_008A0138_ref, &nfs_code_5610528},
    {rdata_0089F730_ref, &nfs_code_5610528},
    {rdata_0089B810_ref, &nfs_code_5524016},
    {rdata_00897380_ref, &nfs_code_5640336},
    {rdata_008973C8_ref, &nfs_code_5640336},
    {rdata_0089AFBC_ref, &nfs_code_5640336},
    {rdata_0089F71C_ref + 0x4, &nfs_code_5640336},
};

FEPackageFactory* FactoryRows() {
    return packageFactories;
}

struct PageBuildRequest {
    const char* name;
    void* page;
    void* extra;
};
static_assert(sizeof(PageBuildRequest) == 0xc);
using BuildPage = void*(PageBuildRequest* request);

}  // namespace

FEPackageFactory* FEPackageFactory::FindByHash(unsigned hash) {
    auto* const rows = FactoryRows();
    for (unsigned index = 0; index < kFactoryCount; ++index) {
        if (str::HashUpperUnsigned(static_cast<volatile FEPackageFactory&>(rows[index]).name) == hash)
            return &rows[index];
    }
    return nullptr;
}

namespace {

void* FindBody(unsigned hash) {
    return FEPackageFactory::FindByHash(hash);
}

void* BuildPageBody(unsigned hash, void* page, void* extra) {
    auto* const rows = FactoryRows();
    for (unsigned index = 0; index < kFactoryCount; ++index) {
        auto& row = static_cast<volatile FEPackageFactory&>(rows[index]);
        if (str::HashUpperUnsigned(row.name) != hash || row.handler == nullptr)
            continue;

        PageBuildRequest request{row.name, page, extra};
        return reinterpret_cast<BuildPage*>(row.handler)(&request);
    }
    return nullptr;
}

}  // namespace

NFS_TAKE_EDI_CDECL_R(0, void*, Find_571dd0,
                     ([[maybe_unused]] unsigned hash), FindBody)

NFS_TAKE_EDI_CDECL_R(2, void*, BuildPage_571d60,
                     ([[maybe_unused]] void* page,
                      [[maybe_unused]] void* extra),
                     BuildPageBody)

void SetNamedValue_571f30(const char* name, unsigned value) {
    auto* const rows = FactoryRows();
    for (unsigned index = 0; index < kFactoryCount; ++index) {
        auto& row = static_cast<volatile FEPackageFactory&>(rows[index]);
        if (str::CompareNoCase(name, row.name) == 0)
            row.handler = reinterpret_cast<void(*)()>(value);
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00571d60, nfs::frontend::BuildPage_571d60);
NFS_DIAGNOSTIC_CODE(0x00571d60, nfs::frontend::BuildPage_571d60);
NFS_BIND_CODE(0x00571dd0, nfs::frontend::Find_571dd0);
NFS_DIAGNOSTIC_CODE(0x00571dd0, nfs::frontend::Find_571dd0);
NFS_BIND_CODE(0x00571f30, nfs::frontend::SetNamedValue_571f30);
NFS_DIAGNOSTIC_CODE(0x00571f30, nfs::frontend::SetNamedValue_571f30);
