#define NFS_COPY_DEFINITIONS
#include "game/runtime/original_data/split_scalar_operands.h"
#include "core/original_data/shared/objects.h"
#include "game/frontend/screens/online_track_view_screen.h"
#include "game/runtime/exceptions/exception_type_metadata.h"
#include "game/runtime/exceptions/exception_rtti_graph.h"
#include "game/runtime/render_startup_switches.h"
// .rdata: msvc.
//
// The original's .rdata, one definition per object of the `make
// globals` map, at the place the linker gives it: every object is in its
// own subsection `.ordata$0x<address>`, which cmake/win32_layout.ld
// concatenates sorted by name, that is by the original's address, each
// aligned to four as the original laid them out. The symbol is the
// object's label: `nfs_data_N` resolves to it (tools/nfsre/datanames.py),
// and `make datasrc` compares the built executable with the original image
// object by object, a pointer by what it points at. `field_XX` has a type
// the original's own reads prove (tools/nfsre/datatypes.py); `unk_XX` is a
// word or byte nothing proves a type for. Only the self-boot executable
// builds this file: the ASI module reads the same bytes inside speed.exe.

#include "game/runtime/original_data/objects.h"
#include <bit>

#include "game/message/names/event_names.h"
#include "game/string/formatting/printf_parse_table.h"

namespace nfs::runtime {



}  // namespace nfs::runtime

namespace nfs::game {

NFS_COPY_RDATA(0x008AF5C4)
const RenderStartupSwitches NFS_COPY_NAME(renderStartupSwitches) = {"/n", "/s"};
NFS_COPY_ALIAS(rdata_008AF5C4, renderStartupSwitches, 0);

}  // namespace nfs::game

namespace nfs::str::format {

NFS_COPY_RDATA(0x008BCC50)
const PrintfParseTable NFS_COPY_NAME(printfParseTable) = {
    {
        0x06, 0x00, 0x00, 0x06, 0x00, 0x01, 0x00, 0x00, 0x10, 0x00, 0x03, 0x06,
        0x00, 0x06, 0x02, 0x10, 0x04, 0x45, 0x45, 0x45, 0x05, 0x05, 0x05, 0x05,
        0x05, 0x35, 0x30, 0x00, 0x50, 0x00, 0x00, 0x00, 0x00, 0x20, 0x28, 0x38,
        0x50, 0x58, 0x07, 0x08, 0x00, 0x37, 0x30, 0x30, 0x57, 0x50, 0x07, 0x00,
        0x00, 0x20, 0x20, 0x08, 0x00, 0x00, 0x00, 0x00, 0x08, 0x60, 0x68, 0x60,
        0x60, 0x60, 0x60, 0x00, 0x00, 0x70, 0x70, 0x78, 0x78, 0x78, 0x78, 0x08,
        0x07, 0x08, 0x00, 0x00, 0x07, 0x00, 0x08, 0x08, 0x08, 0x00, 0x00, 0x08,
        0x00, 0x08, 0x00, 0x07, 0x08,
    },
    {0x00, 0x00, 0x00},
};

}  // namespace nfs::str::format

namespace nfs::copy {

// Physical remnants belong to the removed run, not to the live EH object.
template <typename T, unsigned N>
struct __attribute__((packed)) RdataWithRemovedTail {
    T payload;
    uint8_t removed_tail[N];
};


NFS_COPY_CODE(4241840);
NFS_COPY_CODE(4344064);
NFS_COPY_CODE(4344080);
NFS_COPY_CODE(4344096);
NFS_COPY_CODE(4344112);
NFS_COPY_CODE(4378384);
NFS_COPY_CODE(4637632);
NFS_COPY_CODE(4685504);
NFS_COPY_CODE(4942176);
NFS_COPY_CODE(4942224);
NFS_COPY_CODE(4942480);
NFS_COPY_CODE(4942720);
NFS_COPY_CODE(4942912);
NFS_COPY_CODE(5007040);
NFS_COPY_CODE(5007056);
NFS_COPY_CODE(5007072);
NFS_COPY_CODE(5007088);
NFS_COPY_CODE(5007216);
NFS_COPY_CODE(5007232);
NFS_COPY_CODE(5007248);
NFS_COPY_CODE(5007264);
NFS_COPY_CODE(5007808);
NFS_COPY_CODE(5007824);
NFS_COPY_CODE(5007840);
NFS_COPY_CODE(5007856);
NFS_COPY_CODE(5007984);
NFS_COPY_CODE(5008000);
NFS_COPY_CODE(5008016);
NFS_COPY_CODE(5008032);
NFS_COPY_CODE(5008256);
NFS_COPY_CODE(5008272);
NFS_COPY_CODE(5008288);
NFS_COPY_CODE(5008304);
NFS_COPY_CODE(5028208);
NFS_COPY_CODE(5028240);
NFS_COPY_CODE(5028272);
NFS_COPY_CODE(5028304);
NFS_COPY_CODE(5028336);
NFS_COPY_CODE(5299824);
NFS_COPY_CODE(5333888);
NFS_COPY_CODE(5333904);
NFS_COPY_CODE(5333952);
NFS_COPY_CODE(5333968);
NFS_COPY_CODE(5333984);
NFS_COPY_CODE(5334000);
NFS_COPY_CODE(5334016);
NFS_COPY_CODE(5334032);
NFS_COPY_CODE(5334048);
NFS_COPY_CODE(5334064);
NFS_COPY_CODE(5345200);
NFS_COPY_CODE(5345248);
NFS_COPY_CODE(5345296);
NFS_COPY_CODE(5345328);
NFS_COPY_CODE(5345360);
NFS_COPY_CODE(5345536);
NFS_COPY_CODE(5345568);
NFS_COPY_CODE(5345616);
NFS_COPY_CODE(5345760);
NFS_COPY_CODE(5346032);
NFS_COPY_CODE(5401280);
NFS_COPY_CODE(5401744);
NFS_COPY_CODE(5402464);
NFS_COPY_CODE(5403104);
NFS_COPY_CODE(5447328);
NFS_COPY_CODE(5448224);
NFS_COPY_CODE(5449072);
NFS_COPY_CODE(5449872);
NFS_COPY_CODE(5458896);
NFS_COPY_CODE(5459424);
NFS_COPY_CODE(5497056);
NFS_COPY_CODE(5542608);
NFS_COPY_CODE(5542736);
NFS_COPY_CODE(5547904);
NFS_COPY_CODE(5568016);
NFS_COPY_CODE(5568208);
NFS_COPY_CODE(5610176);
NFS_COPY_CODE(5638528);
NFS_COPY_CODE(5639120);
NFS_COPY_CODE(5639392);
NFS_COPY_CODE(5715984);
NFS_COPY_CODE(5716080);
NFS_COPY_CODE(5717088);
NFS_COPY_CODE(6449664);
NFS_COPY_CODE(6449680);
NFS_COPY_CODE(6449872);
NFS_COPY_CODE(6449888);
NFS_COPY_CODE(6449920);
NFS_COPY_CODE(6449936);
NFS_COPY_CODE(6449952);
NFS_COPY_CODE(6449984);
NFS_COPY_CODE(6450000);
NFS_COPY_CODE(6450032);
NFS_COPY_CODE(6450080);
NFS_COPY_CODE(6450096);
NFS_COPY_CODE(6450112);
NFS_COPY_CODE(6450144);
NFS_COPY_CODE(6450160);
NFS_COPY_CODE(6450176);
NFS_COPY_CODE(6450208);
NFS_COPY_CODE(6450224);
NFS_COPY_CODE(6450240);
NFS_COPY_CODE(6459088);
NFS_COPY_CODE(6459136);
NFS_COPY_CODE(6465552);
NFS_COPY_CODE(6475376);
NFS_COPY_CODE(6494080);
NFS_COPY_CODE(6502720);
NFS_COPY_CODE(6502816);
NFS_COPY_CODE(6503008);
NFS_COPY_CODE(6503104);
NFS_COPY_CODE(6503216);
NFS_COPY_CODE(6552624);
NFS_COPY_CODE(6552640);
NFS_COPY_CODE(6552656);
NFS_COPY_CODE(6552672);
NFS_COPY_CODE(6552800);
NFS_COPY_CODE(6552816);
NFS_COPY_CODE(6552832);
NFS_COPY_CODE(6552848);
NFS_COPY_CODE(6567584);
NFS_COPY_CODE(6567648);
NFS_COPY_CODE(7253024);
NFS_COPY_CODE(7253168);
NFS_COPY_CODE(7253280);
NFS_COPY_CODE(7288848);
NFS_COPY_CODE(7288864);
NFS_COPY_CODE(7288880);
NFS_COPY_CODE(7288896);
NFS_COPY_CODE(7289120);
NFS_COPY_CODE(7289136);
NFS_COPY_CODE(7289152);
NFS_COPY_CODE(7289168);
NFS_COPY_CODE(7289424);
NFS_COPY_CODE(7289440);
NFS_COPY_CODE(7289456);
NFS_COPY_CODE(7289472);
NFS_COPY_CODE(7299712);
NFS_COPY_CODE(7299776);
NFS_COPY_CODE(7299840);
NFS_COPY_CODE(7348896);
NFS_COPY_CODE(7349216);
NFS_COPY_CODE(7374176);
NFS_COPY_CODE(7374192);
NFS_COPY_CODE(7374208);
NFS_COPY_CODE(7374224);
NFS_COPY_CODE(7374416);
NFS_COPY_CODE(7374432);
NFS_COPY_CODE(7374448);
NFS_COPY_CODE(7374464);
NFS_COPY_CODE(7386240);
NFS_COPY_CODE(7386304);
NFS_COPY_CODE(7597568);
NFS_COPY_CODE(7597584);
NFS_COPY_CODE(7599488);
NFS_COPY_CODE(7653040);
NFS_COPY_CODE(7686112);
NFS_COPY_CODE(7686128);
NFS_COPY_CODE(7686144);
NFS_COPY_CODE(7686160);
NFS_COPY_CODE(7702992);
NFS_COPY_CODE(7772064);
NFS_COPY_CODE(7772080);
NFS_COPY_CODE(7773184);
NFS_COPY_CODE(7802976);
NFS_COPY_CODE(7839072);
NFS_COPY_CODE(7839088);
NFS_COPY_CODE(7839104);
NFS_COPY_CODE(7839120);
NFS_COPY_CODE(7849536);
NFS_COPY_CODE(8147456);
NFS_COPY_CODE(8149168);
NFS_COPY_CODE(8149264);
NFS_COPY_CODE(8149440);
NFS_COPY_CODE(8149616);
NFS_COPY_REF(rdata_008BE698);
NFS_COPY_REF(rdata_008BE6A0);
NFS_COPY_REF(rdata_008BE788);
NFS_COPY_REF(rdata_008BE798);
NFS_COPY_REF(rdata_008BE7A8);
NFS_COPY_REF(rdata_008BE7BC);
NFS_COPY_REF(rdata_008BE7C8);
NFS_COPY_REF(rdata_008BE7D8);
NFS_COPY_REF(rdata_008BE7E4);
NFS_COPY_REF(rdata_008BE7F4);
NFS_COPY_REF(rdata_008BE7FC);
NFS_COPY_REF(rdata_008BE808);
NFS_COPY_REF(rdata_008BE814);
NFS_COPY_REF(rdata_008BE824);
NFS_COPY_REF(rdata_008BE830);
NFS_COPY_REF(rdata_008BE83C);
NFS_COPY_REF(rdata_008BE844);
NFS_COPY_REF(rdata_008BE854);
NFS_COPY_REF(rdata_008BE85C);
NFS_COPY_REF(rdata_008BE864);
NFS_COPY_REF(rdata_008BE86C);
NFS_COPY_REF(rdata_008BE874);
NFS_COPY_REF(rdata_008BE880);
NFS_COPY_REF(rdata_008BEA94);
NFS_COPY_REF(rdata_008BEA9C);
NFS_COPY_REF(rdata_008BEAAC);
NFS_COPY_REF(rdata_008BEAC0);
NFS_COPY_REF(rdata_008BEAD0);
NFS_COPY_REF(rdata_008BEAE4);
NFS_COPY_REF(rdata_008BEAF4);
NFS_COPY_REF(rdata_008BEB08);
NFS_COPY_REF(rdata_008BEB18);
NFS_COPY_REF(rdata_008BEB2C);
NFS_COPY_REF(rdata_008BEB3C);
NFS_COPY_REF(rdata_008BEB4C);
NFS_COPY_REF(rdata_008BEB60);
NFS_COPY_REF(rdata_008BEB74);
NFS_COPY_REF(rdata_008BEB88);
NFS_COPY_REF(rdata_008BEB98);
NFS_COPY_REF(rdata_008BEBB4);
NFS_COPY_REF(rdata_008BEBC8);
NFS_COPY_REF(rdata_008BEBDC);
NFS_COPY_REF(rdata_008BEBEC);
NFS_COPY_REF(rdata_008BEBFC);
NFS_COPY_REF(rdata_008BEC10);
NFS_COPY_REF(rdata_008BEC28);
NFS_COPY_REF(rdata_008BEC3C);
NFS_COPY_REF(rdata_008BEC50);
NFS_COPY_REF(rdata_008BEC5C);
NFS_COPY_REF(rdata_008BEC6C);
NFS_COPY_REF(rdata_008BEC7C);
NFS_COPY_REF(rdata_008BEC8C);
NFS_COPY_REF(rdata_008BECA0);
NFS_COPY_REF(rdata_008BECB4);
NFS_COPY_REF(rdata_008BECC4);
NFS_COPY_REF(rdata_008BECD4);
NFS_COPY_REF(rdata_008BECE8);
NFS_COPY_REF(rdata_008BECF8);
NFS_COPY_REF(rdata_008BED08);
NFS_COPY_REF(rdata_008BED14);
NFS_COPY_REF(rdata_008BED20);
NFS_COPY_REF(rdata_008BED2C);
NFS_COPY_REF(rdata_008BED48);
NFS_COPY_REF(rdata_008BED60);
NFS_COPY_REF(rdata_008BED6C);
NFS_COPY_REF(rdata_008BED7C);
NFS_COPY_REF(rdata_008BED88);
NFS_COPY_REF(rdata_008BED9C);
NFS_COPY_REF(rdata_008BEDA8);
NFS_COPY_REF(rdata_008BEDB8);
NFS_COPY_REF(rdata_008BEDC4);
NFS_COPY_REF(rdata_008BEDD8);
NFS_COPY_REF(rdata_008BEDE8);
NFS_COPY_REF(rdata_008BEDFC);
NFS_COPY_REF(rdata_008BEE10);
NFS_COPY_REF(rdata_008BEE24);
NFS_COPY_REF(rdata_008BEE38);
NFS_COPY_REF(rdata_008BEE48);
NFS_COPY_REF(rdata_008BEE54);
NFS_COPY_REF(rdata_008BEE5C);
NFS_COPY_REF(rdata_008BEE68);
NFS_COPY_REF(rdata_008BEE7C);
NFS_COPY_REF(rdata_008BEE90);

NFS_COPY_RDATA(0x008915B8)
const Rdata_008915B8 NFS_COPY_NAME(rdata_008915B8) = {
    &nfs_code_4378384, &nfs_code_4344096, &nfs_code_4344112, &nfs_code_4344064,
    &nfs_code_4344080, &nfs_code_4241840
};

NFS_COPY_RDATA(0x00891658)
const float NFS_COPY_NAME(rdata_00891658) = -1.5707964f;

NFS_COPY_RDATA(0x008918D4)
const float NFS_COPY_NAME(rdata_008918D4) = -2.5f;

NFS_COPY_RDATA(0x00892FF8)
const Rdata_00892FF8 NFS_COPY_NAME(rdata_00892FF8) = {"AIActionSpline", {}};

NFS_COPY_RDATA(0x00893008)
const Rdata_00893008 NFS_COPY_NAME(rdata_00893008) = {"AIActionStrafe", {}};

NFS_COPY_RDATA(0x00893018)
const Rdata_00893018 NFS_COPY_NAME(rdata_00893018) = {"AIActionJackKnife", {}};

NFS_COPY_RDATA(0x00893B64)
const Rdata_00893B64 NFS_COPY_NAME(rdata_00893B64) = {"WAM_START_TRIGGER", {}};

NFS_COPY_RDATA(0x00893B78)
const Rdata_00893B78 NFS_COPY_NAME(rdata_00893B78) = {"WAM_STOP_TRIGGER", {}};

NFS_COPY_RDATA(0x00893B8C)
const Rdata_00893B8C NFS_COPY_NAME(rdata_00893B8C) = "WAM_FIRST_FRAME";

NFS_COPY_RDATA(0x00893B9C)
const Rdata_00893B9C NFS_COPY_NAME(rdata_00893B9C) = {"WAM_LAST_FRAME", {}};

NFS_COPY_RDATA(0x00893BAC)
const Rdata_00893BAC NFS_COPY_NAME(rdata_00893BAC) = "WAM_SOUND_TRIGGER_START";

NFS_COPY_RDATA(0x00893BC4)
const Rdata_00893BC4 NFS_COPY_NAME(rdata_00893BC4) = {
    "WAM_SOUND_TRIGGER_STOP", {}
};

NFS_COPY_RDATA(0x00893BDC)
const Rdata_00893BDC NFS_COPY_NAME(rdata_00893BDC) =
    "WAM_NIS_GENERIC_CONTROL_MSG";

NFS_COPY_RDATA(0x00893BF8)
const Rdata_00893BF8 NFS_COPY_NAME(rdata_00893BF8) = {
    "WAM_FWD_REV_TRACK_CONTROL_MSG", {},
    {0x40490fdbu, 0x40c90fdbu, 0x3e22f983u, 0x358637bdu, 0x40490fdbu}
};

NFS_COPY_RDATA(0x00894B48)
const Rdata_00894B48 NFS_COPY_NAME(rdata_00894B48) = {
    0.93333334f, {&nfs_code_4685504, &nfs_code_4637632}
};

NFS_COPY_RDATA(0x0089657C)
const Rdata_0089657C NFS_COPY_NAME(rdata_0089657C) = {"SFXCTL_3DHeliPos", {}};

NFS_COPY_RDATA(0x00896590)
const Rdata_00896590 NFS_COPY_NAME(rdata_00896590) = {"SFXCTL_Pathfinder", {}};

NFS_COPY_RDATA(0x008965A4)
const Rdata_008965A4 NFS_COPY_NAME(rdata_008965A4) = "SFXCTL_3DCarPos";

NFS_COPY_RDATA(0x008965B4)
const Rdata_008965B4 NFS_COPY_NAME(rdata_008965B4) = {"SFXCTL_3DScrapePos", {}};

NFS_COPY_RDATA(0x008965C8)
const Rdata_008965C8 NFS_COPY_NAME(rdata_008965C8) = "SFXCTL_3DObjPos";

NFS_COPY_RDATA(0x008965D8)
const Rdata_008965D8 NFS_COPY_NAME(rdata_008965D8) = "SFXCTL_3DColPos";

NFS_COPY_RDATA(0x008965E8)
const Rdata_008965E8 NFS_COPY_NAME(rdata_008965E8) = {"SFXCTL_GameState", {}};

NFS_COPY_RDATA(0x008965FC)
const Rdata_008965FC NFS_COPY_NAME(rdata_008965FC) = {"SFXCTL_MasterVol", {}};

NFS_COPY_RDATA(0x00896610)
const Rdata_00896610 NFS_COPY_NAME(rdata_00896610) = {"SFXCTL_Tunnel", {}};

NFS_COPY_RDATA(0x00896620)
const Rdata_00896620 NFS_COPY_NAME(rdata_00896620) = "SFXCTL_TruckPhysics";

NFS_COPY_RDATA(0x00896634)
const Rdata_00896634 NFS_COPY_NAME(rdata_00896634) = {"SFXCTL_AIPhysics", {}};

NFS_COPY_RDATA(0x00896648)
const Rdata_00896648 NFS_COPY_NAME(rdata_00896648) = {"SFXCTL_Physics", {}};

NFS_COPY_RDATA(0x00896658)
const Rdata_00896658 NFS_COPY_NAME(rdata_00896658) = {"SFXCTL_HybridMotor", {}};

NFS_COPY_RDATA(0x0089666C)
const Rdata_0089666C NFS_COPY_NAME(rdata_0089666C) = {"SFXCTL_AccelTrans", {}};

NFS_COPY_RDATA(0x00896680)
const Rdata_00896680 NFS_COPY_NAME(rdata_00896680) = {"SFXCTL_Engine", {}};

NFS_COPY_RDATA(0x00896690)
const Rdata_00896690 NFS_COPY_NAME(rdata_00896690) = {"SFXCTL_AIShifting", {}};

NFS_COPY_RDATA(0x008966A4)
const Rdata_008966A4 NFS_COPY_NAME(rdata_008966A4) = "SFXCTL_Shifting";

NFS_COPY_RDATA(0x008966B4)
const Rdata_008966B4 NFS_COPY_NAME(rdata_008966B4) = {"SFXCTL_Wheel", {}};

NFS_COPY_RDATA(0x008966C4)
const Rdata_008966C4 NFS_COPY_NAME(rdata_008966C4) = {"SFXCTL", {}};

NFS_COPY_RDATA(0x008966CC)
const Rdata_008966CC NFS_COPY_NAME(rdata_008966CC) = "EAXTunerCar";

NFS_COPY_RDATA(0x008966D8)
const Rdata_008966D8 NFS_COPY_NAME(rdata_008966D8) = {"EAXTrafficCar", {}};

NFS_COPY_RDATA(0x008966E8)
const Rdata_008966E8 NFS_COPY_NAME(rdata_008966E8) = {"EAXTruck", {}};

NFS_COPY_RDATA(0x008966F4)
const Rdata_008966F4 NFS_COPY_NAME(rdata_008966F4) = {"EAXCopCar", {}};

NFS_COPY_RDATA(0x00896700)
const Rdata_00896700 NFS_COPY_NAME(rdata_00896700) = {"EAXAITunerCar", {}};

NFS_COPY_RDATA(0x00897678)
const Rdata_00897678 NFS_COPY_NAME(rdata_00897678) = {
    &nfs_code_5028208, &nfs_code_5007072, &nfs_code_5007088, &nfs_code_5007040,
    &nfs_code_5007056, &nfs_code_4942176, &nfs_code_5028240, &nfs_code_5007248,
    &nfs_code_5007264, &nfs_code_5007216, &nfs_code_5007232, &nfs_code_4942224,
    &nfs_code_5028272, &nfs_code_5008016, &nfs_code_5008032, &nfs_code_5007984,
    &nfs_code_5008000, &nfs_code_4942720, &nfs_code_5028304, &nfs_code_5008288,
    &nfs_code_5008304, &nfs_code_5008256, &nfs_code_5008272, &nfs_code_4942912,
    &nfs_code_5028336, &nfs_code_5007840, &nfs_code_5007856, &nfs_code_5007808,
    &nfs_code_5007824, &nfs_code_4942480
};

NFS_COPY_RDATA(0x00897A38)
const NfsDouble NFS_COPY_NAME(rdata_00897A38) = 70.0;

NFS_COPY_RDATA(0x00897D2C)
const uint32_t NFS_COPY_NAME(rdata_00897D2C) = 0x00524143u;

NFS_COPY_RDATA(0x008983C4)
const Rdata_008983C4 NFS_COPY_NAME(rdata_008983C4) = "SndBase";

NFS_COPY_RDATA(0x0089B3D0)
const Rdata_0089B3D0 NFS_COPY_NAME(rdata_0089B3D0) = {
    {
        &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
        &nfs_code_8147456, &nfs_code_8147456, &nfs_code_5333888,
        &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
        &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
        &nfs_code_5333904, &nfs_code_8147456, &nfs_code_5333952,
        &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
        &nfs_code_5333968, &nfs_code_5333984, &nfs_code_5334000,
        &nfs_code_5334016, &nfs_code_5334032, &nfs_code_5334048,
        &nfs_code_5334064
    },
    {}
};

NFS_COPY_RDATA(0x0089B7C0)
const Rdata_0089B7C0 NFS_COPY_NAME(rdata_0089B7C0) = {
    &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
    &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
    &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
    &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
    &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456, &nfs_code_5345200
};

NFS_COPY_RDATA(0x0089CD78)
const Rdata_0089CD78 NFS_COPY_NAME(rdata_0089CD78) = {
    &nfs_code_5638528, &nfs_code_5345248, &nfs_code_5610176, &nfs_code_5345296,
    &nfs_code_5401280, &nfs_code_5346032, &nfs_code_5345328, &nfs_code_5401744,
    &nfs_code_5345360, &nfs_code_5345536, &nfs_code_5568016, &nfs_code_5568208,
    &nfs_code_5345568, &nfs_code_5402464, &nfs_code_5639120, &nfs_code_5403104,
    &nfs_code_5639392, &nfs_code_5345760, &nfs_code_5345616, &nfs_code_5345200
};

NFS_COPY_RDATA(0x0089E750)
const Rdata_0089E750 NFS_COPY_NAME(rdata_0089E750) = {
    &nfs_code_5542608, &nfs_code_5447328, &nfs_code_5715984, &nfs_code_5716080,
    &nfs_code_5448224, &nfs_code_5542736, &nfs_code_5449072, &nfs_code_5715984,
    &nfs_code_5716080, &nfs_code_5449872
};

NFS_COPY_RDATA(0x0089E820)
const Rdata_0089E820 NFS_COPY_NAME(rdata_0089E820) = {
    &nfs_code_5547904, &nfs_code_5458896, &nfs_code_5717088, &nfs_code_5459424
};

NFS_COPY_RDATA(0x0089EFF8)
const Rdata_0089EFF8 NFS_COPY_NAME(rdata_0089EFF8) = {
    reinterpret_cast<NfsCodePtr>(&::nfs::frontend::OnlineTrackViewScreen::Delete), &nfs_code_5497056, &nfs_code_5299824, reinterpret_cast<NfsCodePtr>(&::nfs::frontend::OnlineTrackViewScreen::Refresh)
};

NFS_COPY_RDATA(0x008A0D08)
const Rdata_008A0D08 NFS_COPY_NAME(rdata_008A0D08) = {
    "transmission", 0x00, 0x00, 0x00
};

NFS_COPY_RDATA(0x008A0D18)
const Rdata_008A0D18 NFS_COPY_NAME(rdata_008A0D18) = {"tires", 0x00, 0x00};

NFS_COPY_RDATA(0x008A0D20)
const Rdata_008A0D20 NFS_COPY_NAME(rdata_008A0D20) = {0x6e, 0x6f, 0x73, 0x00};

NFS_COPY_RDATA(0x008A0D24)
const Rdata_008A0D24 NFS_COPY_NAME(rdata_008A0D24) = {"induction", 0x00, 0x00};

NFS_COPY_RDATA(0x008A0D30)
const Rdata_008A0D30 NFS_COPY_NAME(rdata_008A0D30) = {"engine", 0x00};

NFS_COPY_RDATA(0x008A0D38)
const Rdata_008A0D38 NFS_COPY_NAME(rdata_008A0D38) = "chassis";

NFS_COPY_RDATA(0x008A0D40)
const Rdata_008A0D40 NFS_COPY_NAME(rdata_008A0D40) = {"brakes", 0x00};

NFS_COPY_RDATA(0x008A316C)
const Rdata_008A316C NFS_COPY_NAME(rdata_008A316C) = {
    60.0f, 60.0f, 50.0f, 60.0f, 0.0f
};

NFS_COPY_RDATA(0x008A3818)
const float NFS_COPY_NAME(rdata_008A3818) = 1609.34f;

NFS_COPY_RDATA(0x008A3AC4)
const Rdata_008A3AC4 NFS_COPY_NAME(rdata_008A3AC4) = {"GManager", {}};

NFS_COPY_RDATA(0x008A66BC)
const Rdata_008A66BC NFS_COPY_NAME(rdata_008A66BC) = {"unload", {}};

NFS_COPY_RDATA(0x008A66C4)
const Rdata_008A66C4 NFS_COPY_NAME(rdata_008A66C4) = {"resume", {}};

NFS_COPY_RDATA(0x008A66CC)
const Rdata_008A66CC NFS_COPY_NAME(rdata_008A66CC) = {"pause", {}};

NFS_COPY_RDATA(0x008A66D4)
const Rdata_008A66D4 NFS_COPY_NAME(rdata_008A66D4) = {"stop", {}};

NFS_COPY_RDATA(0x008A66DC)
const uint32_t NFS_COPY_NAME(rdata_008A66DC) = 0x00646e65u;

NFS_COPY_RDATA(0x008A66E0)
const Rdata_008A66E0 NFS_COPY_NAME(rdata_008A66E0) = {"start", {}};

NFS_COPY_RDATA(0x008A66E8)
const Rdata_008A66E8 NFS_COPY_NAME(rdata_008A66E8) = "trigger";

NFS_COPY_RDATA(0x008A66F0)
const Rdata_008A66F0 NFS_COPY_NAME(rdata_008A66F0) = {"create", {}};

NFS_COPY_RDATA(0x008A6730)
const Rdata_008A6730 NFS_COPY_NAME(rdata_008A6730) = "EAddSMS";

NFS_COPY_RDATA(0x008A67A4)
const Rdata_008A67A4 NFS_COPY_NAME(rdata_008A67A4) = {
    "EAIEngineRev", {}, {&nfs_code_6465552, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EAudioRigidBodyTest)}
};

NFS_COPY_RDATA(0x008A67D8)
const Rdata_008A67D8 NFS_COPY_NAME(rdata_008A67D8) = "EAudioSmackableTest";

NFS_COPY_RDATA(0x008A6828)
const Rdata_008A6828 NFS_COPY_NAME(rdata_008A6828) = {"EAutoSave", {}};

NFS_COPY_RDATA(0x008A6898)
const Rdata_008A6898 NFS_COPY_NAME(rdata_008A6898) = {
    "EBecomePursuitCar", {}, 0x00
};

NFS_COPY_RDATA(0x008A6924)
const Rdata_008A6924 NFS_COPY_NAME(rdata_008A6924) = {"ECellCall", {}};

NFS_COPY_RDATA(0x008A69E0)
const Rdata_008A69E0 NFS_COPY_NAME(rdata_008A69E0) = "EDDaySpeech";

NFS_COPY_RDATA(0x008A69EC)
const Rdata_008A69EC NFS_COPY_NAME(rdata_008A69EC) = "EDebugPrint";

NFS_COPY_RDATA(0x008A6B18)
const Rdata_008A6B18 NFS_COPY_NAME(rdata_008A6B18) = "EEndCarStop";

NFS_COPY_RDATA(0x008A6B54)
const Rdata_008A6B54 NFS_COPY_NAME(rdata_008A6B54) = {"EEngineBlown", {}};

NFS_COPY_RDATA(0x008A6BDC)
const Rdata_008A6BDC NFS_COPY_NAME(rdata_008A6BDC) = {
    "EFadeScreenNoLoadingBarOn", {}
};

NFS_COPY_RDATA(0x008A6CB4)
const Rdata_008A6CB4 NFS_COPY_NAME(rdata_008A6CB4) = {
    "EForceCarStop", {}, {&nfs_code_6475376, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EGPSFinished)}
};

NFS_COPY_RDATA(0x008A6CE4)
const Rdata_008A6CE4 NFS_COPY_NAME(rdata_008A6CE4) = {"EGPSLost", {}};

NFS_COPY_RDATA(0x008A6D20)
const Rdata_008A6D20 NFS_COPY_NAME(rdata_008A6D20) = {"EHidePart", {}};

NFS_COPY_RDATA(0x008A6D2C)
const Rdata_008A6D2C NFS_COPY_NAME(rdata_008A6D2C) = {
    "EHideRaceOverMessage", {}, 0x00
};

NFS_COPY_RDATA(0x008A6DEC)
const Rdata_008A6DEC NFS_COPY_NAME(rdata_008A6DEC) = {"ELoadingScreenOff", {}};

NFS_COPY_RDATA(0x008A6E30)
const Rdata_008A6E30 NFS_COPY_NAME(rdata_008A6E30) = {"EMissShift", 0x00};

NFS_COPY_RDATA(0x008A6E78)
const Rdata_008A6E78 NFS_COPY_NAME(rdata_008A6E78) = {"ENISAeroDynamics", {}};

NFS_COPY_RDATA(0x008A6E8C)
const Rdata_008A6E8C NFS_COPY_NAME(rdata_008A6E8C) = {"ENISBrakelock", {}};

NFS_COPY_RDATA(0x008A6E9C)
const Rdata_008A6E9C NFS_COPY_NAME(rdata_008A6E9C) = "ENISBurnout";

NFS_COPY_RDATA(0x008A6EA8)
const Rdata_008A6EA8 NFS_COPY_NAME(rdata_008A6EA8) = {"ENISCarDamageReset", {}};

NFS_COPY_RDATA(0x008A6EBC)
const Rdata_008A6EBC NFS_COPY_NAME(rdata_008A6EBC) = {"ENISCarPitch", {}};

NFS_COPY_RDATA(0x008A6ECC)
const Rdata_008A6ECC NFS_COPY_NAME(rdata_008A6ECC) = "ENISCarRoll";

NFS_COPY_RDATA(0x008A6ED8)
const Rdata_008A6ED8 NFS_COPY_NAME(rdata_008A6ED8) = {"ENISCarShake", {}};

NFS_COPY_RDATA(0x008A6F58)
const Rdata_008A6F58 NFS_COPY_NAME(rdata_008A6F58) = "ENISFakeFar";

NFS_COPY_RDATA(0x008A6F64)
const Rdata_008A6F64 NFS_COPY_NAME(rdata_008A6F64) = {"ENISFreeze", {}};

NFS_COPY_RDATA(0x008A6F70)
const Rdata_008A6F70 NFS_COPY_NAME(rdata_008A6F70) = {"ENISHideCharacter", {}};

NFS_COPY_RDATA(0x008A6F98)
const Rdata_008A6F98 NFS_COPY_NAME(rdata_008A6F98) = {"ENISMotionBlur", {}};

NFS_COPY_RDATA(0x008A6FA8)
const Rdata_008A6FA8 NFS_COPY_NAME(rdata_008A6FA8) = {"ENISNeutralRev", {}};

NFS_COPY_RDATA(0x008A7074)
const Rdata_008A7074 NFS_COPY_NAME(rdata_008A7074) = "ENISScreenFlash";

NFS_COPY_RDATA(0x008A70CC)
const Rdata_008A70CC NFS_COPY_NAME(rdata_008A70CC) = {"ENISVisualLook", {}};

NFS_COPY_RDATA(0x008A7140)
const Rdata_008A7140 NFS_COPY_NAME(rdata_008A7140) = {"EPerfectShift", {}};

NFS_COPY_RDATA(0x008A71B0)
const Rdata_008A71B0 NFS_COPY_NAME(rdata_008A71B0) = {"EPlayObjectEffect", {}};

NFS_COPY_RDATA(0x008A71C4)
const Rdata_008A71C4 NFS_COPY_NAME(rdata_008A71C4) = {"EPlayRaceMovie", {}};

NFS_COPY_RDATA(0x008A720C)
const Rdata_008A720C NFS_COPY_NAME(rdata_008A720C) = {"EProcessStimulus", {}};

NFS_COPY_RDATA(0x008A7220)
const Rdata_008A7220 NFS_COPY_NAME(rdata_008A7220) = "EPursuitBreaker";

NFS_COPY_RDATA(0x008A7288)
const Rdata_008A7288 NFS_COPY_NAME(rdata_008A7288) = {"ERandomEventList", {}};

NFS_COPY_RDATA(0x008A72E4)
const Rdata_008A72E4 NFS_COPY_NAME(rdata_008A72E4) = {"EReloadHud", 0x00};

NFS_COPY_RDATA(0x008A7300)
const Rdata_008A7300 NFS_COPY_NAME(rdata_008A7300) = {"EReportInfraction", {}};

NFS_COPY_RDATA(0x008A7398)
const Rdata_008A7398 NFS_COPY_NAME(rdata_008A7398) = {"EResetSystem", {}};

NFS_COPY_RDATA(0x008A73E8)
const Rdata_008A73E8 NFS_COPY_NAME(rdata_008A73E8) = {
    "EScheduleEventUpdate", {}, 0x00
};

NFS_COPY_RDATA(0x008A748C)
const Rdata_008A748C NFS_COPY_NAME(rdata_008A748C) = {"EShockObject", {}};

NFS_COPY_RDATA(0x008A74D4)
const Rdata_008A74D4 NFS_COPY_NAME(rdata_008A74D4) = {"EShowMessageScreen", {}};

NFS_COPY_RDATA(0x008A751C)
const Rdata_008A751C NFS_COPY_NAME(rdata_008A751C) = {
    "EShowRaceOverMessage", {}
};

NFS_COPY_RDATA(0x008A7544)
const Rdata_008A7544 NFS_COPY_NAME(rdata_008A7544) = {"EShowResults", {}};

NFS_COPY_RDATA(0x008A7568)
const Rdata_008A7568 NFS_COPY_NAME(rdata_008A7568) = {
    "EShowTimeExtension", {}, {&nfs_code_6494080, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ESimulate)}
};

NFS_COPY_RDATA(0x008A75C8)
const Rdata_008A75C8 NFS_COPY_NAME(rdata_008A75C8) = {"ESpawnFragment", {}};

NFS_COPY_RDATA(0x008A760C)
const Rdata_008A760C NFS_COPY_NAME(rdata_008A760C) = {
    "EStopObjectEffects", 0x00
};

NFS_COPY_RDATA(0x008A7738)
const Rdata_008A7738 NFS_COPY_NAME(rdata_008A7738) = "EWorldMapOn";

NFS_COPY_RDATA(0x008A7984)
const Rdata_008A7984 NFS_COPY_NAME(rdata_008A7984) = {
    &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
    &nfs_code_6449664, &nfs_code_6449680, &nfs_code_6449872, &nfs_code_6449888,
    &nfs_code_6449920, &nfs_code_6502720, &nfs_code_6449936, &nfs_code_6449952,
    &nfs_code_6449984, &nfs_code_6502816, &nfs_code_6450000, &nfs_code_6450032,
    &nfs_code_6450080, &nfs_code_6503008, &nfs_code_6450096, &nfs_code_6450112,
    &nfs_code_6450144, &nfs_code_6503104, &nfs_code_6450160, &nfs_code_6450176,
    &nfs_code_6450208, &nfs_code_6503216, &nfs_code_6450224, &nfs_code_6450240
};

NFS_COPY_RDATA(0x008A7D48)
const Rdata_008A7D48 NFS_COPY_NAME(rdata_008A7D48) = {
    &nfs_code_6567584, &nfs_code_6552656, &nfs_code_6552672, &nfs_code_6552624,
    &nfs_code_6552640, &nfs_code_6459136, &nfs_code_6567648, &nfs_code_6552832,
    &nfs_code_6552848, &nfs_code_6552800, &nfs_code_6552816, &nfs_code_6459088
};

NFS_COPY_RDATA(0x008A7F64)
const Rdata_008A7F64 NFS_COPY_NAME(rdata_008A7F64) = {"stimulus", {}};

NFS_COPY_RDATA(0x008A7F70)
const Rdata_008A7F70 NFS_COPY_NAME(rdata_008A7F70) = {"result", {}};

NFS_COPY_RDATA(0x008A7F78)
const Rdata_008A7F78 NFS_COPY_NAME(rdata_008A7F78) = {"WEAPON", {}};

NFS_COPY_RDATA(0x008A7F80)
const Rdata_008A7F80 NFS_COPY_NAME(rdata_008A7F80) = {
    "GADGET", {},
    {
        0x40490fdbu, 0x40c90fdbu, 0x3e22f983u, 0x358637bdu, 0x40490fdbu,
        0x3a83126fu, 0x42700000u, 0x43000000u, 0x3fcdfefcu, 0x47800000u,
        0x43b40000u, 0x40c90fdbu, 0x41c00000u, 0x3f000000u, 0x3f800000u,
        0x42700000u
    }
};

NFS_COPY_RDATA(0x008AAA20)
const Rdata_008AAA20 NFS_COPY_NAME(rdata_008AAA20) = {"SUBMARINE", {}};

NFS_COPY_RDATA(0x008AAA34)
const Rdata_008AAA34 NFS_COPY_NAME(rdata_008AAA34) = {"BIKE", {}};

NFS_COPY_RDATA(0x008AAA3C)
const Rdata_008AAA3C NFS_COPY_NAME(rdata_008AAA3C) = {"BOAT", {}};

NFS_COPY_RDATA(0x008AAA44)
const Rdata_008AAA44 NFS_COPY_NAME(rdata_008AAA44) = {"SNOWMOBILE", {}};

NFS_COPY_RDATA(0x008AAA50)
const Rdata_008AAA50 NFS_COPY_NAME(rdata_008AAA50) = {"HOVER", {}};

NFS_COPY_RDATA(0x008AAA58)
const Rdata_008AAA58 NFS_COPY_NAME(rdata_008AAA58) = {"PLANE", {}};

NFS_COPY_RDATA(0x008AAA60)
const Rdata_008AAA60 NFS_COPY_NAME(rdata_008AAA60) = {"TANK", {}};

NFS_COPY_RDATA(0x008AAA68)
const Rdata_008AAA68 NFS_COPY_NAME(rdata_008AAA68) = "TRAILER";

NFS_COPY_RDATA(0x008AAA70)
const Rdata_008AAA70 NFS_COPY_NAME(rdata_008AAA70) = {"TRAIN", {}};

NFS_COPY_RDATA(0x008AAA78)
const Rdata_008AAA78 NFS_COPY_NAME(rdata_008AAA78) = {"TRANSPORT", {}};

NFS_COPY_RDATA(0x008AAA84)
const uint32_t NFS_COPY_NAME(rdata_008AAA84) = 0x00004352u;

NFS_COPY_RDATA(0x008AAA88)
const Rdata_008AAA88 NFS_COPY_NAME(rdata_008AAA88) = "TRACTOR";

NFS_COPY_RDATA(0x008AAAAC)
const Rdata_008AAAAC NFS_COPY_NAME(rdata_008AAAAC) = {
    "VehicleSystem", 0x00, 0x00
};

NFS_COPY_RDATA(0x008AABC4)
const Rdata_008AABC4 NFS_COPY_NAME(rdata_008AABC4) = {"SceneryModel", {}};

NFS_COPY_RDATA(0x008ACC00)
const Rdata_008ACC00 NFS_COPY_NAME(rdata_008ACC00) = {"RBTractor", {}};

NFS_COPY_RDATA(0x008ADD1C)
const Rdata_008ADD1C NFS_COPY_NAME(rdata_008ADD1C) = {
    "pvehicle", 0x00, 0x00, 0x00
};

NFS_COPY_RDATA(0x008ADD28)
const Rdata_008ADD28 NFS_COPY_NAME(rdata_008ADD28) = {
    "chopperspecs", 0x00, 0x00, 0x00
};

NFS_COPY_RDATA(0x008ADD38)
const Rdata_008ADD38 NFS_COPY_NAME(rdata_008ADD38) = "damagespecs";

NFS_COPY_RDATA(0x008ADD44)
const Rdata_008ADD44 NFS_COPY_NAME(rdata_008ADD44) = {"rigidbodyspecs", 0x00};

NFS_COPY_RDATA(0x008ADD54)
const Rdata_008ADD54 NFS_COPY_NAME(rdata_008ADD54) = {"RBVehicle", {}};

NFS_COPY_RDATA(0x008ADD60)
const Rdata_008ADD60 NFS_COPY_NAME(rdata_008ADD60) = {"RBTrailer", {}};

NFS_COPY_RDATA(0x008ADD6C)
const Rdata_008ADD6C NFS_COPY_NAME(rdata_008ADD6C) = {"RBCop", {}};

NFS_COPY_RDATA(0x008ADD74)
const Rdata_008ADD74 NFS_COPY_NAME(rdata_008ADD74) = {"EffectsVehicle", {}};

NFS_COPY_RDATA(0x008ADD84)
const Rdata_008ADD84 NFS_COPY_NAME(rdata_008ADD84) = {"EffectsCar", {}};

NFS_COPY_RDATA(0x008ADD90)
const Rdata_008ADD90 NFS_COPY_NAME(rdata_008ADD90) = "EffectsFragment";

NFS_COPY_RDATA(0x008ADDA0)
const Rdata_008ADDA0 NFS_COPY_NAME(rdata_008ADDA0) = "DamageRacer";

NFS_COPY_RDATA(0x008ADDAC)
const Rdata_008ADDAC NFS_COPY_NAME(rdata_008ADDAC) = {"DamageHeli", {}};

NFS_COPY_RDATA(0x008ADDB8)
const Rdata_008ADDB8 NFS_COPY_NAME(rdata_008ADDB8) = {"DamageCopCar", {}};

NFS_COPY_RDATA(0x008ADDC8)
const Rdata_008ADDC8 NFS_COPY_NAME(rdata_008ADDC8) = {"SuspensionTraffic", {}};

NFS_COPY_RDATA(0x008ADDDC)
const Rdata_008ADDDC NFS_COPY_NAME(rdata_008ADDDC) = {"SuspensionTrailer", {}};

NFS_COPY_RDATA(0x008ADDF0)
const Rdata_008ADDF0 NFS_COPY_NAME(rdata_008ADDF0) = "EngineRacer";

NFS_COPY_RDATA(0x008ADDFC)
const Rdata_008ADDFC NFS_COPY_NAME(rdata_008ADDFC) = {"SimpleChopper", {}};

NFS_COPY_RDATA(0x008ADE0C)
const Rdata_008ADE0C NFS_COPY_NAME(rdata_008ADE0C) = {"EngineTraffic", {}};

NFS_COPY_RDATA(0x008ADE1C)
const Rdata_008ADE1C NFS_COPY_NAME(rdata_008ADE1C) = {"DrawHeli", {}};

NFS_COPY_RDATA(0x008ADE28)
const Rdata_008ADE28 NFS_COPY_NAME(rdata_008ADE28) = "DrawTraffic";

NFS_COPY_RDATA(0x008ADE34)
const Rdata_008ADE34 NFS_COPY_NAME(rdata_008ADE34) = {"DrawNISCar", {}};

NFS_COPY_RDATA(0x008ADE40)
const Rdata_008ADE40 NFS_COPY_NAME(rdata_008ADE40) = {"DrawCopCar", {}};

NFS_COPY_RDATA(0x008ADE4C)
const Rdata_008ADE4C NFS_COPY_NAME(rdata_008ADE4C) = "DrawRaceCar";

NFS_COPY_RDATA(0x008ADE58)
const Rdata_008ADE58 NFS_COPY_NAME(rdata_008ADE58) = {"SoundTraffic", {}};

NFS_COPY_RDATA(0x008ADE68)
const Rdata_008ADE68 NFS_COPY_NAME(rdata_008ADE68) = {"SoundCop", {}};

NFS_COPY_RDATA(0x008ADE74)
const Rdata_008ADE74 NFS_COPY_NAME(rdata_008ADE74) = {"SoundRacer", {}};

NFS_COPY_RDATA(0x008ADE80)
const Rdata_008ADE80 NFS_COPY_NAME(rdata_008ADE80) = {"SoundHeli", {}};

NFS_COPY_RDATA(0x008ADE8C)
const Rdata_008ADE8C NFS_COPY_NAME(rdata_008ADE8C) = {"SpikeStrip", {}};

NFS_COPY_RDATA(0x008ADEA8)
const Rdata_008ADEA8 NFS_COPY_NAME(rdata_008ADEA8) = "Finnish";

NFS_COPY_RDATA(0x008ADEB0)
const Rdata_008ADEB0 NFS_COPY_NAME(rdata_008ADEB0) = {"Polish", {}};

NFS_COPY_RDATA(0x008ADEB8)
const Rdata_008ADEB8 NFS_COPY_NAME(rdata_008ADEB8) = {"Thai", {}};

NFS_COPY_RDATA(0x008ADEC0)
const Rdata_008ADEC0 NFS_COPY_NAME(rdata_008ADEC0) = {"Japanese", {}};

NFS_COPY_RDATA(0x008ADECC)
const Rdata_008ADECC NFS_COPY_NAME(rdata_008ADECC) = {
    "Chinese (Simplified)", {}
};

NFS_COPY_RDATA(0x008ADEE4)
const Rdata_008ADEE4 NFS_COPY_NAME(rdata_008ADEE4) = {
    "Chinese (Traditional)", {}
};

NFS_COPY_RDATA(0x008ADEFC)
const Rdata_008ADEFC NFS_COPY_NAME(rdata_008ADEFC) = {"Korean", {}};

NFS_COPY_RDATA(0x008ADF04)
const Rdata_008ADF04 NFS_COPY_NAME(rdata_008ADF04) = {"Dutch", {}};

NFS_COPY_RDATA(0x008ADF0C)
const Rdata_008ADF0C NFS_COPY_NAME(rdata_008ADF0C) = {"Danish", {}};

NFS_COPY_RDATA(0x008ADF14)
const Rdata_008ADF14 NFS_COPY_NAME(rdata_008ADF14) = "Swedish";

NFS_COPY_RDATA(0x008ADF1C)
const Rdata_008ADF1C NFS_COPY_NAME(rdata_008ADF1C) = "Spanish";

NFS_COPY_RDATA(0x008ADF24)
const Rdata_008ADF24 NFS_COPY_NAME(rdata_008ADF24) = "Italian";

NFS_COPY_RDATA(0x008ADF2C)
const Rdata_008ADF2C NFS_COPY_NAME(rdata_008ADF2C) = {"German", {}};

NFS_COPY_RDATA(0x008ADF34)
const Rdata_008ADF34 NFS_COPY_NAME(rdata_008ADF34) = {"French", {}};

NFS_COPY_RDATA(0x008ADF3C)
const Rdata_008ADF3C NFS_COPY_NAME(rdata_008ADF3C) = {"English UK", {}};

NFS_COPY_RDATA(0x008B00D4)
const Rdata_008B00D4 NFS_COPY_NAME(rdata_008B00D4) = {
    "CarSkin GlossMap", {},
    {
        0x40490fdbu, 0x40c90fdbu, 0x3e22f983u, 0x358637bdu, 0x40490fdbu,
        0x00000000u
    }
};

NFS_COPY_RDATA(0x008B0674)
const Rdata_008B0674 NFS_COPY_NAME(rdata_008B0674) = {
    &nfs_code_7299712, &nfs_code_7288880, &nfs_code_7288896, &nfs_code_7288848,
    &nfs_code_7288864, &nfs_code_7253024, &nfs_code_7299776, &nfs_code_7289152,
    &nfs_code_7289168, &nfs_code_7289120, &nfs_code_7289136, &nfs_code_7253168,
    &nfs_code_7299840, &nfs_code_7289456, &nfs_code_7289472, &nfs_code_7289424,
    &nfs_code_7289440, &nfs_code_7253280
};

NFS_COPY_RDATA(0x008B21B4)
const Rdata_008B21B4 NFS_COPY_NAME(rdata_008B21B4) = {
    &nfs_code_7386240, &nfs_code_7374208, &nfs_code_7374224, &nfs_code_7374176,
    &nfs_code_7374192, &nfs_code_7348896, &nfs_code_7386304, &nfs_code_7374448,
    &nfs_code_7374464, &nfs_code_7374416, &nfs_code_7374432, &nfs_code_7349216
};

NFS_COPY_RDATA(0x008B2B60)
const Rdata_008B2B60 NFS_COPY_NAME(rdata_008B2B60) = "Screen Tint SunRise";

NFS_COPY_RDATA(0x008B2B74)
const Rdata_008B2B74 NFS_COPY_NAME(rdata_008B2B74) = {
    "Screen Tint Midday", {}, 0x40490fdbu
};

NFS_COPY_RDATA(0x008B4B18)
const Rdata_008B4B18 NFS_COPY_NAME(rdata_008B4B18) = {
    &nfs_code_7599488, &nfs_code_8147456, &nfs_code_8147456, &nfs_code_7653040,
    &nfs_code_7597568, &nfs_code_7597584
};

NFS_COPY_RDATA(0x008B5078)
const Rdata_008B5078 NFS_COPY_NAME(rdata_008B5078) = {
    &nfs_code_7702992, &nfs_code_7686144, &nfs_code_7686160, &nfs_code_7686112,
    &nfs_code_7686128, &nfs_code_7597584
};

NFS_COPY_RDATA(0x008B5C00)
const Rdata_008B5C00 NFS_COPY_NAME(rdata_008B5C00) = {
    &nfs_code_7773184, &nfs_code_8147456, &nfs_code_8147456, &nfs_code_7802976,
    &nfs_code_7772064, &nfs_code_7772080
};

NFS_COPY_RDATA(0x008B5CA8)
const Rdata_008B5CA8 NFS_COPY_NAME(rdata_008B5CA8) = {
    &nfs_code_7849536, &nfs_code_7839104, &nfs_code_7839120, &nfs_code_7839072,
    &nfs_code_7839088, &nfs_code_7772080
};

NFS_COPY_RDATA(0x008B5DF0)
const Rdata_008B5DF0 NFS_COPY_NAME(rdata_008B5DF0) = {"WRoadNetwork", {}};

NFS_COPY_RDATA(0x008B80D8)
const RdataWithRemovedTail<Rdata_008B80D8, 12> NFS_COPY_NAME(group_008B80D8) = {
    {
        "Unknown exception", {},
        runtime::VtableLocatorPointer(runtime::exceptionRttiGraph.badCast.locator),
        {&nfs_code_8149264, &nfs_code_8149168},
        runtime::VtableLocatorPointer(runtime::exceptionRttiGraph.badTypeId.locator),
        {&nfs_code_8149440, &nfs_code_8149168},
        runtime::VtableLocatorPointer(runtime::exceptionRttiGraph.nonRttiObject.locator),
        {&nfs_code_8149616, &nfs_code_8149168},
        runtime::VtableLocatorPointer(runtime::exceptionRttiGraph.typeInfo.locator),
        reinterpret_cast<NfsCodePtr>(&::nfs::runtime::ExceptionTypeDescriptor::Delete)
    },
    {}
};
NFS_COPY_ALIAS(rdata_008B80D8, group_008B80D8, 0);

NFS_COPY_RDATA(0x008B8134)
const Rdata_008B8134 NFS_COPY_NAME(rdata_008B8134) = {"onexit.c", {}};

NFS_COPY_RDATA(0x008B8140)
const Rdata_008B8140 NFS_COPY_NAME(rdata_008B8140) = {"printf.c", {}};

NFS_COPY_RDATA(0x008B814C)
const Group_008B814C NFS_COPY_NAME(group_008B814C) = {
    {"format != NULL", {}}, {}
};
NFS_COPY_ALIAS(rdata_008B814C, group_008B814C, 0);

NFS_COPY_RDATA(0x008B816C)
const Rdata_008B816C NFS_COPY_NAME(rdata_008B816C) = {"string != NULL", {}};

NFS_COPY_RDATA(0x008B817C)
const Rdata_008B817C NFS_COPY_NAME(rdata_008B817C) = {"sprintf.c", {}};

NFS_COPY_RDATA(0x008B81A4)
const RdataWithRemovedTail<Rdata_008B81A4, 12> NFS_COPY_NAME(group_008B81A4) = {
    {"Free", {}}, {}
};
NFS_COPY_ALIAS(rdata_008B81A4, group_008B81A4, 0);

NFS_COPY_RDATA(0x008B81BC)
const Rdata_008B81BC NFS_COPY_NAME(rdata_008B81BC) = {
    "Error: memory allocation: bad memory block type.\012", {}
};

NFS_COPY_RDATA(0x008B81F0)
const Rdata_008B81F0 NFS_COPY_NAME(rdata_008B81F0) = {
    "Invalid allocation size: %Iu bytes.\012", {}
};

NFS_COPY_RDATA(0x008B8218)
const Rdata_008B8218 NFS_COPY_NAME(rdata_008B8218) = {
    "Client hook allocation failure.\012", {}
};

NFS_COPY_RDATA(0x008B823C)
const Rdata_008B823C NFS_COPY_NAME(rdata_008B823C) = {
    "Client hook allocation failure at file %hs line %d.\012", {}
};

NFS_COPY_RDATA(0x008B8274)
const Rdata_008B8274 NFS_COPY_NAME(rdata_008B8274) = {"dbgheap.c", {}};

NFS_COPY_RDATA(0x008B8280)
const RdataWithRemovedTail<Rdata_008B8280, 12> NFS_COPY_NAME(group_008B8280) = {
    {"_CrtCheckMemory()", {}}, {}
};
NFS_COPY_ALIAS(rdata_008B8280, group_008B8280, 0);

NFS_COPY_RDATA(0x008B82A4)
const Rdata_008B82A4 NFS_COPY_NAME(rdata_008B82A4) = {
    "_pFirstBlock == pOldBlock", {}
};

NFS_COPY_RDATA(0x008B82C0)
const Rdata_008B82C0 NFS_COPY_NAME(rdata_008B82C0) = {
    "_pLastBlock == pOldBlock", {}
};

NFS_COPY_RDATA(0x008B82DC)
const Rdata_008B82DC NFS_COPY_NAME(rdata_008B82DC) = {
    "fRealloc || (!fRealloc && pNewBlock == pOldBlock)", {}
};

NFS_COPY_RDATA(0x008B8310)
const Rdata_008B8310 NFS_COPY_NAME(rdata_008B8310) = {
    "pOldBlock->nLine == IGNORE_LINE && pOldBlock->lRequest == IGNORE_REQ", {}
};

NFS_COPY_RDATA(0x008B8358)
const Rdata_008B8358 NFS_COPY_NAME(rdata_008B8358) = {
    "_CrtIsValidHeapPointer(pUserData)", {}
};

NFS_COPY_RDATA(0x008B8380)
const Rdata_008B8380 NFS_COPY_NAME(rdata_008B8380) =
    "The Block at 0x%p was allocated by aligned routines, use _aligned_realloc()";

NFS_COPY_RDATA(0x008B83CC)
const Rdata_008B83CC NFS_COPY_NAME(rdata_008B83CC) = {
    "Allocation too large or negative: %Iu bytes.\012", {}
};

NFS_COPY_RDATA(0x008B83FC)
const Rdata_008B83FC NFS_COPY_NAME(rdata_008B83FC) =
    "Client hook re-allocation failure.\012";

NFS_COPY_RDATA(0x008B8420)
const RdataWithRemovedTail<Rdata_008B8420, 12> NFS_COPY_NAME(group_008B8420) = {
    "Client hook re-allocation failure at file %hs line %d.\012", {}
};
NFS_COPY_ALIAS(rdata_008B8420, group_008B8420, 0);

NFS_COPY_RDATA(0x008B8474)
const Rdata_008B8474 NFS_COPY_NAME(rdata_008B8474) = {
    "_pFirstBlock == pHead", {}
};

NFS_COPY_RDATA(0x008B848C)
const Rdata_008B848C NFS_COPY_NAME(rdata_008B848C) = {
    "_pLastBlock == pHead", {}
};

NFS_COPY_RDATA(0x008B84A4)
const Rdata_008B84A4 NFS_COPY_NAME(rdata_008B84A4) = {
    "pHead->nBlockUse == nBlockUse", {}
};

NFS_COPY_RDATA(0x008B84C4)
const Rdata_008B84C4 NFS_COPY_NAME(rdata_008B84C4) = {
    "pHead->nLine == IGNORE_LINE && pHead->lRequest == IGNORE_REQ", {}
};

NFS_COPY_RDATA(0x008B8504)
const Rdata_008B8504 NFS_COPY_NAME(rdata_008B8504) =
    "DAMAGE: after %hs block (#%d) at 0x%p.\012";

NFS_COPY_RDATA(0x008B852C)
const Rdata_008B852C NFS_COPY_NAME(rdata_008B852C) = {
    "DAMAGE: before %hs block (#%d) at 0x%p.\012", {}
};

NFS_COPY_RDATA(0x008B8558)
const Rdata_008B8558 NFS_COPY_NAME(rdata_008B8558) = {
    "_BLOCK_TYPE_IS_VALID(pHead->nBlockUse)", {}
};

NFS_COPY_RDATA(0x008B8580)
const Rdata_008B8580 NFS_COPY_NAME(rdata_008B8580) = {
    "Client hook free failure.\012", {}
};

NFS_COPY_RDATA(0x008B85A0)
const RdataWithRemovedTail<Rdata_008B85A0, 12> NFS_COPY_NAME(group_008B85A0) = {
    {
        "The Block at 0x%p was allocated by aligned routines, use _aligned_free()",
        {}
    },
    {}
};
NFS_COPY_ALIAS(rdata_008B85A0, group_008B85A0, 0);

NFS_COPY_RDATA(0x008B860C)
const Rdata_008B860C NFS_COPY_NAME(rdata_008B860C) =
    "%hs located at 0x%p is %Iu bytes long.\012";

NFS_COPY_RDATA(0x008B8634)
const Rdata_008B8634 NFS_COPY_NAME(rdata_008B8634) =
    "%hs allocated at file %hs(%d).\012";

NFS_COPY_RDATA(0x008B8654)
const Rdata_008B8654 NFS_COPY_NAME(rdata_008B8654) = {
    "DAMAGE: on top of Free block at 0x%p.\012", {}
};

NFS_COPY_RDATA(0x008B867C)
const Rdata_008B867C NFS_COPY_NAME(rdata_008B867C) = "DAMAGED";

NFS_COPY_RDATA(0x008B8684)
const Rdata_008B8684 NFS_COPY_NAME(rdata_008B8684) = {
    "_heapchk fails with unknown return value!\012", {}
};

NFS_COPY_RDATA(0x008B86B0)
const Rdata_008B86B0 NFS_COPY_NAME(rdata_008B86B0) = {
    "_heapchk fails with _HEAPBADPTR.\012", {}
};

NFS_COPY_RDATA(0x008B86D4)
const Rdata_008B86D4 NFS_COPY_NAME(rdata_008B86D4) = {
    "_heapchk fails with _HEAPBADEND.\012", {}
};

NFS_COPY_RDATA(0x008B86F8)
const Rdata_008B86F8 NFS_COPY_NAME(rdata_008B86F8) = {
    "_heapchk fails with _HEAPBADNODE.\012", {}
};

NFS_COPY_RDATA(0x008B871C)
const Group_008B871C NFS_COPY_NAME(group_008B871C) = {
    "_heapchk fails with _HEAPBADBEGIN.\012", {-1, nullptr, nullptr},
    0x00000000u, {}, 0x00000000u,
    {}, 0x00000000u, {-1, nullptr, nullptr}
};
NFS_COPY_ALIAS(rdata_008B871C, group_008B871C, 0);
NFS_COPY_ALIAS(rdata_008B8740, group_008B871C, 36);
NFS_COPY_ALIAS(rdata_008B8770, group_008B871C, 84);
NFS_COPY_ALIAS(rdata_008B874C, group_008B871C, 48);
NFS_COPY_ALIAS(rdata_008B875C, group_008B871C, 64);
NFS_COPY_ALIAS(rdata_008B876C, group_008B871C, 80);

NFS_COPY_RDATA(0x008B877C)
const Rdata_008B877C NFS_COPY_NAME(rdata_008B877C) = {
    "Bad memory block found at 0x%p.\012", {}
};

NFS_COPY_RDATA(0x008B87A0)
const Group_008B87A0 NFS_COPY_NAME(group_008B87A0) = {
    "_CrtMemCheckPoint: NULL state pointer.\012", {}
};
NFS_COPY_ALIAS(rdata_008B87A0, group_008B87A0, 0);

NFS_COPY_RDATA(0x008B87D4)
const Rdata_008B87D4 NFS_COPY_NAME(rdata_008B87D4) =
    "_CrtMemDifference: NULL state pointer.\012";

NFS_COPY_RDATA(0x008B87FC)
const Rdata_008B87FC NFS_COPY_NAME(rdata_008B87FC) = {
    "Object dump complete.\012", {}
};

NFS_COPY_RDATA(0x008B8814)
const Rdata_008B8814 NFS_COPY_NAME(rdata_008B8814) =
    "crt block at 0x%p, subtype %x, %Iu bytes long.\012";

NFS_COPY_RDATA(0x008B8844)
const Rdata_008B8844 NFS_COPY_NAME(rdata_008B8844) = {
    "normal block at 0x%p, %Iu bytes long.\012", {}
};

NFS_COPY_RDATA(0x008B886C)
const Rdata_008B886C NFS_COPY_NAME(rdata_008B886C) = {
    "client block at 0x%p, subtype %x, %Iu bytes long.\012", {}
};

NFS_COPY_RDATA(0x008B88A0)
const Rdata_008B88A0 NFS_COPY_NAME(rdata_008B88A0) = {"{%ld} ", {}};

NFS_COPY_RDATA(0x008B88A8)
const Rdata_008B88A8 NFS_COPY_NAME(rdata_008B88A8) = {"%hs(%d) : ", {}};

NFS_COPY_RDATA(0x008B88B4)
const Rdata_008B88B4 NFS_COPY_NAME(rdata_008B88B4) = "#File Error#(%d) : ";

NFS_COPY_RDATA(0x008B88C8)
const Group_008B88C8 NFS_COPY_NAME(group_008B88C8) = {
    {"Dumping objects ->\012", 0x00000000u}, {}
};
NFS_COPY_ALIAS(rdata_008B88C8, group_008B88C8, 0);

NFS_COPY_RDATA(0x008B88EC)
const Rdata_008B88EC NFS_COPY_NAME(rdata_008B88EC) = " Data: <%s> %s\012";

NFS_COPY_RDATA(0x008B88FC)
const Rdata_008B88FC NFS_COPY_NAME(rdata_008B88FC) = {"%.2X ", {}};

NFS_COPY_RDATA(0x008B8904)
const Rdata_008B8904 NFS_COPY_NAME(rdata_008B8904) =
    "Detected memory leaks!\012";

NFS_COPY_RDATA(0x008B891C)
const Rdata_008B891C NFS_COPY_NAME(rdata_008B891C) = {
    "Total allocations: %Id bytes.\012", {}
};

NFS_COPY_RDATA(0x008B893C)
const Rdata_008B893C NFS_COPY_NAME(rdata_008B893C) = {
    "Largest number used: %Id bytes.\012", {}
};

NFS_COPY_RDATA(0x008B8960)
const Rdata_008B8960 NFS_COPY_NAME(rdata_008B8960) = {
    "%Id bytes in %Id %hs Blocks.\012", {}
};

NFS_COPY_RDATA(0x008B8980)
const Rdata_008B8980 NFS_COPY_NAME(rdata_008B8980) = {
    "(\"offset must be within size\", 0)", {}
};

NFS_COPY_RDATA(0x008B89A4)
const Rdata_008B89A4 NFS_COPY_NAME(rdata_008B89A4) = {
    "(\"alignment must be a power of 2\",0)", {}
};

NFS_COPY_RDATA(0x008B89CC)
const Rdata_008B89CC NFS_COPY_NAME(rdata_008B89CC) = {
    "Damage before 0x%p which was allocated by aligned routine\012", {}
};

NFS_COPY_RDATA(0x008B8A08)
const Rdata_008B8A08 NFS_COPY_NAME(rdata_008B8A08) =
    "The block at 0x%p was not allocated by _aligned routines, use realloc()";

NFS_COPY_RDATA(0x008B8A50)
const Group_008B8A50 NFS_COPY_NAME(group_008B8A50) = {
    {"The block at 0x%p was not allocated by _aligned routines, use free()", {}},
    {}, 0x00000000u, {}
};
NFS_COPY_ALIAS(rdata_008B8A50, group_008B8A50, 0);
NFS_COPY_ALIAS(rdata_008B8AB4, group_008B8A50, 84);

NFS_COPY_RDATA(0x008B8AC4)
const Rdata_008B8AC4 NFS_COPY_NAME(rdata_008B8AC4) = {"vfprintf.c", {}};

NFS_COPY_RDATA(0x008B8AD0)
const Group_008B8AD0 NFS_COPY_NAME(group_008B8AD0) = {
    {"str != NULL", 0x00000000u}, {}
};
NFS_COPY_ALIAS(rdata_008B8AD0, group_008B8AD0, 0);

NFS_COPY_RDATA(0x008B8AEC)
const Rdata_008B8AEC NFS_COPY_NAME(rdata_008B8AEC) = "_file.c";

NFS_COPY_RDATA(0x008B8AF4)
const Rdata_008B8AF4 NFS_COPY_NAME(rdata_008B8AF4) = {"fclose.c", {}};

NFS_COPY_RDATA(0x008B8B00)
const Group_008B8B00 NFS_COPY_NAME(group_008B8B00) = {
    {"stream != NULL", {}}, {}
};
NFS_COPY_ALIAS(rdata_008B8B00, group_008B8B00, 0);

NFS_COPY_RDATA(0x008B8B1C)
const Rdata_008B8B1C NFS_COPY_NAME(rdata_008B8B1C) = {"*mode != _T('\\0')", {}};

NFS_COPY_RDATA(0x008B8B30)
const Rdata_008B8B30 NFS_COPY_NAME(rdata_008B8B30) = {"mode != NULL", {}};

NFS_COPY_RDATA(0x008B8B40)
const Rdata_008B8B40 NFS_COPY_NAME(rdata_008B8B40) = {"*file != _T('\\0')", {}};

NFS_COPY_RDATA(0x008B8B54)
const Rdata_008B8B54 NFS_COPY_NAME(rdata_008B8B54) = "fopen.c";

NFS_COPY_RDATA(0x008B8B5C)
const Group_008B8B5C NFS_COPY_NAME(group_008B8B5C) = {
    {"file != NULL", {}}, {-1, nullptr, nullptr}, {}
};
NFS_COPY_ALIAS(rdata_008B8B5C, group_008B8B5C, 0);
NFS_COPY_ALIAS(rdata_008B8B70, group_008B8B5C, 20);
NFS_COPY_ALIAS(rdata_008B8B7C, group_008B8B5C, 32);

NFS_COPY_RDATA(0x008B8C20)
const Group_008B8C20 NFS_COPY_NAME(group_008B8C20) = {{"vsprintf.c", {}}, {}};
NFS_COPY_ALIAS(rdata_008B8C20, group_008B8C20, 0);

NFS_COPY_RDATA(0x008B8C3C)
const Rdata_008B8C3C NFS_COPY_NAME(rdata_008B8C3C) = {"CorExitProcess", {}};

NFS_COPY_RDATA(0x008B8C4C)
const Group_008B8C4C NFS_COPY_NAME(group_008B8C4C) = {"mscoree.dll", {-1, nullptr, nullptr}};
NFS_COPY_ALIAS(rdata_008B8C4C, group_008B8C4C, 0);
NFS_COPY_ALIAS(rdata_008B8C58, group_008B8C4C, 12);

NFS_COPY_RDATA(0x008B8C64)
const Rdata_008B8C64 NFS_COPY_NAME(rdata_008B8C64) = {"strerror.c", {}};

NFS_COPY_RDATA(0x008B8C70)
const Group_008B8C70 NFS_COPY_NAME(group_008B8C70) = {{"fprintf.c", {}}, {}};
NFS_COPY_ALIAS(rdata_008B8C70, group_008B8C70, 0);

NFS_COPY_RDATA(0x008B8C8C)
const Group_008B8C8C NFS_COPY_NAME(group_008B8C8C) = {{"ungetc.c", {}}, {}};
NFS_COPY_ALIAS(rdata_008B8C8C, group_008B8C8C, 0);

NFS_COPY_RDATA(0x008B8CA4)
const Group_008B8CA4 NFS_COPY_NAME(group_008B8CA4) = {
    {"fgetc.c", 0x00000000u}, {}, 0x00000000u, {}, 0x00000000u,
    {-1, nullptr, nullptr}
};
NFS_COPY_ALIAS(rdata_008B8CA4, group_008B8CA4, 0);
NFS_COPY_ALIAS(rdata_008B8CD0, group_008B8CA4, 44);
NFS_COPY_ALIAS(rdata_008B8CBC, group_008B8CA4, 24);
NFS_COPY_ALIAS(rdata_008B8CCC, group_008B8CA4, 40);

NFS_COPY_RDATA(0x008B8CDC)
const Rdata_008B8CDC NFS_COPY_NAME(rdata_008B8CDC) = {"stdenvp.c", {}};

NFS_COPY_RDATA(0x008B8CE8)
const Rdata_008B8CE8 NFS_COPY_NAME(rdata_008B8CE8) = {"stdargv.c", {}};

NFS_COPY_RDATA(0x008B8CFC)
const Group_008B8CFC NFS_COPY_NAME(group_008B8CFC) = {{"ioinit.c", {}}, {}};
NFS_COPY_ALIAS(rdata_008B8CFC, group_008B8CFC, 0);

NFS_COPY_RDATA(0x008B8D24)
const Rdata_008B8D24 NFS_COPY_NAME(rdata_008B8D24) = {"tidtable.c", {}};

NFS_COPY_RDATA(0x008B8D30)
const Rdata_008B8D30 NFS_COPY_NAME(rdata_008B8D30) = "FlsFree";

NFS_COPY_RDATA(0x008B8D38)
const Rdata_008B8D38 NFS_COPY_NAME(rdata_008B8D38) = "FlsSetValue";

NFS_COPY_RDATA(0x008B8D44)
const Rdata_008B8D44 NFS_COPY_NAME(rdata_008B8D44) = "FlsGetValue";

NFS_COPY_RDATA(0x008B8D50)
const Rdata_008B8D50 NFS_COPY_NAME(rdata_008B8D50) = {"FlsAlloc", {}};

NFS_COPY_RDATA(0x008B8D5C)
const Group_008B8D5C NFS_COPY_NAME(group_008B8D5C) = {
    {"kernel32.dll", {}}, {{-1, nullptr, nullptr},
                         {-1, nullptr, nullptr}}
};
NFS_COPY_ALIAS(rdata_008B8D5C, group_008B8D5C, 0);
NFS_COPY_ALIAS(rdata_008B8D70, group_008B8D5C, 20);

NFS_COPY_RDATA(0x008B8D88)
const Rdata_008B8D88 NFS_COPY_NAME(rdata_008B8D88) = {"runtime error ", {}};

NFS_COPY_RDATA(0x008B8D98)
const Rdata_008B8D98 NFS_COPY_NAME(rdata_008B8D98) = {
    "TLOSS error\015\012", {}
};

NFS_COPY_RDATA(0x008B8DA8)
const Rdata_008B8DA8 NFS_COPY_NAME(rdata_008B8DA8) = {"SING error\015\012", {}};

NFS_COPY_RDATA(0x008B8DB8)
const Rdata_008B8DB8 NFS_COPY_NAME(rdata_008B8DB8) = {
    "DOMAIN error\015\012", {}
};

NFS_COPY_RDATA(0x008B8DC8)
const Rdata_008B8DC8 NFS_COPY_NAME(rdata_008B8DC8) = {
    "R6029\015\012- This application cannot run using the active version of the Microsoft .NET Runtime\012Please contact the application's support team for more information.\015\012",
    {}
};

NFS_COPY_RDATA(0x008B8E6C)
const Rdata_008B8E6C NFS_COPY_NAME(rdata_008B8E6C) = {
    "R6028\015\012- unable to initialize heap\015\012", {}
};

NFS_COPY_RDATA(0x008B8E94)
const Rdata_008B8E94 NFS_COPY_NAME(rdata_008B8E94) = {
    "R6027\015\012- not enough space for lowio initialization\015\012", {}
};

NFS_COPY_RDATA(0x008B8ECC)
const Rdata_008B8ECC NFS_COPY_NAME(rdata_008B8ECC) = {
    "R6026\015\012- not enough space for stdio initialization\015\012", {}
};

NFS_COPY_RDATA(0x008B8F04)
const Rdata_008B8F04 NFS_COPY_NAME(rdata_008B8F04) = {
    "R6025\015\012- pure virtual function call\015\012", {}
};

NFS_COPY_RDATA(0x008B8F2C)
const Rdata_008B8F2C NFS_COPY_NAME(rdata_008B8F2C) = {
    "R6024\015\012- not enough space for _onexit/atexit table\015\012", {}
};

NFS_COPY_RDATA(0x008B8F64)
const Rdata_008B8F64 NFS_COPY_NAME(rdata_008B8F64) = {
    "R6019\015\012- unable to open console device\015\012", {}
};

NFS_COPY_RDATA(0x008B8F90)
const Rdata_008B8F90 NFS_COPY_NAME(rdata_008B8F90) = {
    "R6018\015\012- unexpected heap error\015\012", {}
};

NFS_COPY_RDATA(0x008B8FB4)
const Rdata_008B8FB4 NFS_COPY_NAME(rdata_008B8FB4) = {
    "R6017\015\012- unexpected multithread lock error\015\012", {}
};

NFS_COPY_RDATA(0x008B8FE4)
const Rdata_008B8FE4 NFS_COPY_NAME(rdata_008B8FE4) =
    "R6016\015\012- not enough space for thread data\015\012";

NFS_COPY_RDATA(0x008B9010)
const Rdata_008B9010 NFS_COPY_NAME(rdata_008B9010) = {
    "\015\012This application has requested the Runtime to terminate it in an unusual way.\012Please contact the application's support team for more information.\015\012",
    {}
};

NFS_COPY_RDATA(0x008B90A8)
const Rdata_008B90A8 NFS_COPY_NAME(rdata_008B90A8) =
    "R6009\015\012- not enough space for environment\015\012";

NFS_COPY_RDATA(0x008B90D4)
const Rdata_008B90D4 NFS_COPY_NAME(rdata_008B90D4) = {
    "R6008\015\012- not enough space for arguments\015\012", {}
};

NFS_COPY_RDATA(0x008B9100)
const Rdata_008B9100 NFS_COPY_NAME(rdata_008B9100) = {
    "R6002\015\012- floating point not loaded\015\012", {0x00, 0x00, 0x00}
};

NFS_COPY_RDATA(0x008B9154)
const Rdata_008B9154 NFS_COPY_NAME(rdata_008B9154) = {
    "Runtime Error!\012\012Program: ", {}
};

NFS_COPY_RDATA(0x008B9170)
const Rdata_008B9170 NFS_COPY_NAME(rdata_008B9170) = {
    "<program name unknown>", {}
};

NFS_COPY_RDATA(0x008B91B4)
const Rdata_008B91B4 NFS_COPY_NAME(rdata_008B91B4) = {"KERNEL32", {}};

NFS_COPY_RDATA(0x008B91C0)
const Rdata_008B91C0 NFS_COPY_NAME(rdata_008B91C0) = {"e+000", {}};

NFS_COPY_RDATA(0x008B91D0)
const Rdata_008B91D0 NFS_COPY_NAME(rdata_008B91D0) = {
    1.0, {0xc235027fu, 0xdaa22168u, 0x403ec90fu}
};

NFS_COPY_RDATA(0x008B91E4)
const NfsDouble NFS_COPY_NAME(rdata_008B91E4) = 1.7976931348623157e+308;

NFS_COPY_RDATA(0x008B91EC)
const NfsDouble NFS_COPY_NAME(rdata_008B91EC) = 2.2250738585072014e-308;

NFS_COPY_RDATA(0x008B91F4)
const NfsDouble NFS_COPY_NAME(rdata_008B91F4) = -1536.0;

NFS_COPY_RDATA(0x008B91FC)
const NfsDouble NFS_COPY_NAME(rdata_008B91FC) = 1536.0;

NFS_COPY_RDATA(0x008B9204)
const NfsDouble NFS_COPY_NAME(rdata_008B9204) = __builtin_huge_val();

NFS_COPY_RDATA(0x008B920C)
const NfsDouble NFS_COPY_NAME(rdata_008B920C) = 0.0;

NFS_COPY_RDATA(0x008BCB70)
const Rdata_008BCB70 NFS_COPY_NAME(rdata_008BCB70) = {
    2.0, 0xffffffffu, 0x00000000u, nullptr, {},
    {nullptr, nullptr}, 0xffffffffu, 0x00000000u,
    nullptr, {}, {nullptr, nullptr}, 0xffffffffu,
    {nullptr, nullptr}, 0x00000000u, 0xffffffffu,
    {nullptr, nullptr}, 0x00000000u, 0xffffffffu,
    {nullptr, nullptr}, 0x00000000u, 0xffffffffu,
    {nullptr, nullptr}, 0x00000000u, 0x00000000u,
    {nullptr, nullptr}, 0x00000000u, 0x00000000u,
    {nullptr, nullptr}
};

NFS_COPY_RDATA(0x008BCC04)
const Group_008BCC04 NFS_COPY_NAME(group_008BCC04) = {
    {"mlock.c", 0x00000000u}, {-1, nullptr, nullptr},
    0x00000000u, {-1, nullptr, nullptr}
};
NFS_COPY_ALIAS(rdata_008BCC04, group_008BCC04, 0);
NFS_COPY_ALIAS(rdata_008BCC10, group_008BCC04, 12);
NFS_COPY_ALIAS(rdata_008BCC1C, group_008BCC04, 24);
NFS_COPY_ALIAS(rdata_008BCC20, group_008BCC04, 28);

NFS_COPY_RDATA(0x008BCC2C)
const Rdata_008BCC2C NFS_COPY_NAME(rdata_008BCC2C) = {"_sftbuf.c", {}};

NFS_COPY_RDATA(0x008BCC38)
const Rdata_008BCC38 NFS_COPY_NAME(rdata_008BCC38) = {
    "flag == 0 || flag == 1", {}
};

NFS_COPY_ALIAS(rdata_008BCC50, printfParseTable, 0x00);
NFS_COPY_ALIAS(rdata_008BCC89, printfParseTable, 0x39);

NFS_COPY_RDATA(0x008BCCBC)
const Rdata_008BCCBC NFS_COPY_NAME(rdata_008BCCBC) = {"output.c", {}};

NFS_COPY_RDATA(0x008BCCC8)
const Rdata_008BCCC8 NFS_COPY_NAME(rdata_008BCCC8) = {"ch != _T('\\0')", {}};

NFS_COPY_RDATA(0x008BCCD8)
const Rdata_008BCCD8 NFS_COPY_NAME(rdata_008BCCD8) = {"Assertion Failed", {}};

NFS_COPY_RDATA(0x008BCCEC)
const Rdata_008BCCEC NFS_COPY_NAME(rdata_008BCCEC) = "Warning";

NFS_COPY_RDATA(0x008BCCF4)
const Group_008BCCF4 NFS_COPY_NAME(group_008BCCF4) = {
    {"dbgrpt.c", {}}, {-1, nullptr, nullptr}
};
NFS_COPY_ALIAS(rdata_008BCCF4, group_008BCCF4, 0);
NFS_COPY_ALIAS(rdata_008BCD00, group_008BCCF4, 12);

NFS_COPY_RDATA(0x008BCDB0)
const Group_008BCDB0 NFS_COPY_NAME(group_008BCDB0) = {
    {"user32.dll", {}}, {-1, nullptr, nullptr}
};
NFS_COPY_ALIAS(rdata_008BCDB0, group_008BCDB0, 0);
NFS_COPY_ALIAS(rdata_008BCDC0, group_008BCDB0, 16);

NFS_COPY_RDATA(0x008BCDCC)
const Rdata_008BCDCC NFS_COPY_NAME(rdata_008BCDCC) = {
    "Microsoft Visual C++ Debug Library", {}
};

NFS_COPY_RDATA(0x008BCDF0)
const Rdata_008BCDF0 NFS_COPY_NAME(rdata_008BCDF0) = {
    "Debug %s!\012\012Program: %s%s%s%s%s%s%s%s%s%s%s\012\012(Press Retry to debug the application)",
    {}
};

NFS_COPY_RDATA(0x008BCE44)
const Rdata_008BCE44 NFS_COPY_NAME(rdata_008BCE44) = {"\012Module: ", {}};

NFS_COPY_RDATA(0x008BCE50)
const Rdata_008BCE50 NFS_COPY_NAME(rdata_008BCE50) = "\012File: ";

NFS_COPY_RDATA(0x008BCE58)
const Rdata_008BCE58 NFS_COPY_NAME(rdata_008BCE58) = "\012Line: ";

NFS_COPY_RDATA(0x008BCE60)
const Rdata_008BCE60 NFS_COPY_NAME(rdata_008BCE60) = {"Expression: ", {}};

NFS_COPY_RDATA(0x008BCE70)
const Rdata_008BCE70 NFS_COPY_NAME(rdata_008BCE70) = {
    "\012\012For information on how your program can cause an assertion\012failure, see the Visual C++ documentation on asserts.",
    {}
};

NFS_COPY_RDATA(0x008BCEE4)
const Rdata_008BCEE4 NFS_COPY_NAME(rdata_008BCEE4) = {
    "szUserMessage != NULL", {}
};

NFS_COPY_RDATA(0x008BD080)
const Rdata_008BD080 NFS_COPY_NAME(rdata_008BD080) = "LC_TIME";

NFS_COPY_RDATA(0x008BD088)
const Rdata_008BD088 NFS_COPY_NAME(rdata_008BD088) = {"LC_NUMERIC", {}};

NFS_COPY_RDATA(0x008BD094)
const Rdata_008BD094 NFS_COPY_NAME(rdata_008BD094) = "LC_MONETARY";

NFS_COPY_RDATA(0x008BD0B8)
const Group_008BD0B8 NFS_COPY_NAME(group_008BD0B8) = {
    {"LC_ALL", {}}, {-1, nullptr, nullptr}
};
NFS_COPY_ALIAS(rdata_008BD0B8, group_008BD0B8, 0);
NFS_COPY_ALIAS(rdata_008BD0C0, group_008BD0B8, 8);

NFS_COPY_RDATA(0x008BD124)
const Rdata_008BD124 NFS_COPY_NAME(rdata_008BD124) = {"isctype.c", {}};

NFS_COPY_RDATA(0x008BD130)
const Rdata_008BD130 NFS_COPY_NAME(rdata_008BD130) = {
    "(unsigned)(c + 1) <= 256", {}
};

NFS_COPY_RDATA(0x008BD14C)
const Rdata_008BD14C NFS_COPY_NAME(rdata_008BD14C) = {
    "(\"inconsistent IOB fields\", stream->_ptr - stream->_base >= 0)", {}
};

static_assert(offsetof(Group_008BD18C, retiredScope_4C) == 0x4C);
static_assert(sizeof(Group_008BD18C) == 128);

NFS_COPY_RDATA(0x008BD18C)
const Group_008BD18C NFS_COPY_NAME(group_008BD18C) = {
    {"_flsbuf.c", {}}, {-1, nullptr, nullptr}, 0x00000000u,
    {-1, nullptr, nullptr},
    0x00000000u, {-1, nullptr, nullptr}, 0x00000000u,
    {-1, nullptr, nullptr}, {},
    {},
    0x00000000u, {}, 0x00000000u, {}, 0x00000000u, {}
};
NFS_COPY_ALIAS(rdata_008BD18C, group_008BD18C, 0);
NFS_COPY_ALIAS(rdata_008BD198, group_008BD18C, 12);
NFS_COPY_ALIAS(rdata_008BD1A4, group_008BD18C, 24);
NFS_COPY_ALIAS(rdata_008BD1A8, group_008BD18C, 28);
NFS_COPY_ALIAS(rdata_008BD1B4, group_008BD18C, 40);
NFS_COPY_ALIAS(rdata_008BD1B8, group_008BD18C, 44);
NFS_COPY_ALIAS(rdata_008BD1C4, group_008BD18C, 56);
NFS_COPY_ALIAS(rdata_008BD1C8, group_008BD18C, 60);
NFS_COPY_ALIAS(rdata_008BD1E4, group_008BD18C, 88);
NFS_COPY_ALIAS(rdata_008BD1F4, group_008BD18C, 104);
NFS_COPY_ALIAS(rdata_008BD204, group_008BD18C, 120);

NFS_COPY_RDATA(0x008BD22C)
const Rdata_008BD22C NFS_COPY_NAME(rdata_008BD22C) = {"_freebuf.c", {}};

NFS_COPY_RDATA(0x008BD238)
const Rdata_008BD238 NFS_COPY_NAME(rdata_008BD238) = "_open.c";

NFS_COPY_RDATA(0x008BD240)
const Rdata_008BD240 NFS_COPY_NAME(rdata_008BD240) = {"filename != NULL", {}};

NFS_COPY_RDATA(0x008BD254)
const Group_008BD254 NFS_COPY_NAME(group_008BD254) = {
    {"stream.c", {}}, {-1, nullptr, nullptr},
    {
        {},
        {
            0x7ff00000u, 0x00000000u, 0xfff00000u, 0x00000000u, 0x7fe00000u,
            0x00000000u, 0x00200000u
        },
        {},
        {
            0x80000000u, 0x7f800000u, 0xff800000u, 0x7fc00000u, 0xffc00000u,
            0x00000000u, 0x80000000u, 0x7149f2cau, 0xf149f2cau, 0x0da24260u,
            0x8da24260u, 0xc2f8f359u, 0x01a56e1fu, 0xc2f8f359u, 0x81a56e1fu
        }
    }
};
NFS_COPY_ALIAS(rdata_008BD254, group_008BD254, 0);
NFS_COPY_ALIAS(rdata_008BD260, group_008BD254, 12);
NFS_COPY_ALIAS(rdata_008BD26C, group_008BD254, 24);

NFS_COPY_RDATA(0x008BD2D8)
const Rdata_008BD2D8 NFS_COPY_NAME(rdata_008BD2D8) = {"modf", {}};

NFS_COPY_RDATA(0x008BD2E0)
const Rdata_008BD2E0 NFS_COPY_NAME(rdata_008BD2E0) = {"exp10", {}};

NFS_COPY_RDATA(0x008BD2E8)
const Rdata_008BD2E8 NFS_COPY_NAME(rdata_008BD2E8) = {"exp2", {}};

NFS_COPY_RDATA(0x008BD2F0)
const Rdata_008BD2F0 NFS_COPY_NAME(rdata_008BD2F0) = {"log2", {}};

NFS_COPY_RDATA(0x008BD300)
const NfsDouble NFS_COPY_NAME(rdata_008BD300) = 1.7976931348623157e+308;

NFS_COPY_RDATA(0x008BD308)
const NfsDouble NFS_COPY_NAME(rdata_008BD308) = 2.2250738585072014e-308;

NFS_COPY_RDATA(0x008BD310)
const NfsDouble NFS_COPY_NAME(rdata_008BD310) = -1536.0;

NFS_COPY_RDATA(0x008BD318)
const NfsDouble NFS_COPY_NAME(rdata_008BD318) = 1536.0;

NFS_COPY_RDATA(0x008BD320)
const NfsDouble NFS_COPY_NAME(rdata_008BD320) = __builtin_huge_val();

NFS_COPY_RDATA(0x008BD328)
const NfsDouble NFS_COPY_NAME(rdata_008BD328) = 0.0;

NFS_COPY_RDATA(0x008BD330)
const Rdata_008BD330 NFS_COPY_NAME(rdata_008BD330) = {"_nextafter", {}};

NFS_COPY_RDATA(0x008BD33C)
const Rdata_008BD33C NFS_COPY_NAME(rdata_008BD33C) = {
    "_logb", {}, {0x006e795fu, 0x0031795fu, 0x0030795fu}
};

NFS_COPY_RDATA(0x008BD350)
const Rdata_008BD350 NFS_COPY_NAME(rdata_008BD350) = {"frexp", {}};

NFS_COPY_RDATA(0x008BD358)
const Rdata_008BD358 NFS_COPY_NAME(rdata_008BD358) = {"fmod", {}};

NFS_COPY_RDATA(0x008BD360)
const Rdata_008BD360 NFS_COPY_NAME(rdata_008BD360) = {"_hypot", {}};

NFS_COPY_RDATA(0x008BD368)
const Rdata_008BD368 NFS_COPY_NAME(rdata_008BD368) = {"_cabs", {}};

NFS_COPY_RDATA(0x008BD370)
const Rdata_008BD370 NFS_COPY_NAME(rdata_008BD370) = {"ldexp", {}};

NFS_COPY_RDATA(0x008BD378)
const Rdata_008BD378 NFS_COPY_NAME(rdata_008BD378) = {
    "fabs", {}, 0xffffffffu, {}
};

NFS_COPY_RDATA(0x008BD38C)
const Rdata_008BD38C NFS_COPY_NAME(rdata_008BD38C) = "a_cmp.c";

NFS_COPY_RDATA(0x008BD394)
const Group_008BD394 NFS_COPY_NAME(group_008BD394) = {
    {"cchCount1==0 && cchCount2==1 || cchCount1==1 && cchCount2==0", {}},
    {}
};
NFS_COPY_ALIAS(rdata_008BD394, group_008BD394, 0);

NFS_COPY_RDATA(0x008BD3F0)
const Group_008BD3F0 NFS_COPY_NAME(group_008BD3F0) = {
    {"_filbuf.c", {}}, {-1, nullptr, nullptr}
};
NFS_COPY_ALIAS(rdata_008BD3F0, group_008BD3F0, 0);
NFS_COPY_ALIAS(rdata_008BD400, group_008BD3F0, 16);

NFS_COPY_RDATA(0x008BD744)
const Group_008BD744 NFS_COPY_NAME(group_008BD744) = {
    {"_getbuf.c", {}}, {-1, nullptr, nullptr}
};
NFS_COPY_ALIAS(rdata_008BD744, group_008BD744, 0);
NFS_COPY_ALIAS(rdata_008BD750, group_008BD744, 12);

NFS_COPY_RDATA(0x008BD774)
const Group_008BD774 NFS_COPY_NAME(group_008BD774) = {
    {"JanFebMarAprMayJunJulAugSepOctNovDec", {}}, {}, 0x00000000u, {}
};
NFS_COPY_ALIAS(rdata_008BD774, group_008BD774, 0);
NFS_COPY_ALIAS(rdata_008BD7AC, group_008BD774, 56);

NFS_COPY_RDATA(0x008BD7BC)
const Rdata_008BD7BC NFS_COPY_NAME(rdata_008BD7BC) = "tzset.c";

NFS_COPY_RDATA(0x008BD7C4)
const Group_008BD7C4 NFS_COPY_NAME(group_008BD7C4) = {
    {0x54, {0x5a, 0x00, 0x00}}, {}, 0x00000000u, {}
};
NFS_COPY_ALIAS(rdata_008BD7C4, group_008BD7C4, 0);
NFS_COPY_ALIAS(rdata_008BD7D4, group_008BD7C4, 16);

NFS_COPY_RDATA(0x008BD7E4)
const Group_008BD7E4 NFS_COPY_NAME(group_008BD7E4) = {
    {"winsig.c", {}}, {}, 0x00000000u, {}, 0x00000000u, {}, 0x00000000u, {}
};
NFS_COPY_ALIAS(rdata_008BD7E4, group_008BD7E4, 0);
NFS_COPY_ALIAS(rdata_008BD7FC, group_008BD7E4, 24);
NFS_COPY_ALIAS(rdata_008BD80C, group_008BD7E4, 40);
NFS_COPY_ALIAS(rdata_008BD81C, group_008BD7E4, 56);

NFS_COPY_RDATA(0x008BD82C)
const Group_008BD82C NFS_COPY_NAME(group_008BD82C) = {{"mbctype.c", {}}, {}};
NFS_COPY_ALIAS(rdata_008BD82C, group_008BD82C, 0);

NFS_COPY_RDATA(0x008BD844)
const Group_008BD844 NFS_COPY_NAME(group_008BD844) = {
    {"InitializeCriticalSectionAndSpinCount", {}},
    {-1, nullptr, nullptr}
};
NFS_COPY_ALIAS(rdata_008BD844, group_008BD844, 0);
NFS_COPY_ALIAS(rdata_008BD870, group_008BD844, 44);

NFS_COPY_RDATA(0x008BD87C)
const Rdata_008BD87C NFS_COPY_NAME(rdata_008BD87C) = "GetProcessWindowStation";

NFS_COPY_RDATA(0x008BD894)
const Rdata_008BD894 NFS_COPY_NAME(rdata_008BD894) = {
    "GetUserObjectInformationA", {}
};

NFS_COPY_RDATA(0x008BD8B0)
const Rdata_008BD8B0 NFS_COPY_NAME(rdata_008BD8B0) = {"GetLastActivePopup", {}};

NFS_COPY_RDATA(0x008BD8C4)
const Rdata_008BD8C4 NFS_COPY_NAME(rdata_008BD8C4) = "GetActiveWindow";

NFS_COPY_RDATA(0x008BD8D4)
const Rdata_008BD8D4 NFS_COPY_NAME(rdata_008BD8D4) = {"MessageBoxA", {}};

NFS_COPY_RDATA(0x008BD9E0)
const Group_008BD9E0 NFS_COPY_NAME(group_008BD9E0) = {
    {
        {
            0x00200020u, 0x00200020u, 0x00200020u, 0x00200020u, 0x00280020u,
            0x00280028u, 0x00280028u, 0x00200020u, 0x00200020u, 0x00200020u,
            0x00200020u, 0x00200020u, 0x00200020u, 0x00200020u, 0x00200020u,
            0x00200020u, 0x00100048u, 0x00100010u, 0x00100010u, 0x00100010u,
            0x00100010u, 0x00100010u, 0x00100010u, 0x00100010u, 0x00840084u,
            0x00840084u, 0x00840084u, 0x00840084u, 0x00840084u, 0x00100010u,
            0x00100010u, 0x00100010u, 0x00810010u, 0x00810081u, 0x00810081u,
            0x00010081u, 0x00010001u, 0x00010001u, 0x00010001u, 0x00010001u,
            0x00010001u, 0x00010001u, 0x00010001u, 0x00010001u, 0x00010001u,
            0x00100001u, 0x00100010u, 0x00100010u, 0x00820010u, 0x00820082u,
            0x00820082u, 0x00020082u, 0x00020002u, 0x00020002u, 0x00020002u,
            0x00020002u, 0x00020002u, 0x00020002u, 0x00020002u, 0x00020002u,
            0x00020002u, 0x00100002u, 0x00100010u, 0x00200010u
        },
        {}
    },
    {
        {0x20, 0x00},
        {
            0x00200020u, 0x00200020u, 0x00200020u, 0x00200020u, 0x00280068u,
            0x00280028u, 0x00200028u, 0x00200020u, 0x00200020u, 0x00200020u,
            0x00200020u, 0x00200020u, 0x00200020u, 0x00200020u, 0x00200020u,
            0x00480020u, 0x00100010u, 0x00100010u, 0x00100010u, 0x00100010u,
            0x00100010u, 0x00100010u, 0x00100010u, 0x00840010u, 0x00840084u,
            0x00840084u, 0x00840084u, 0x00840084u, 0x00100084u, 0x00100010u,
            0x00100010u, 0x00100010u, 0x01810181u, 0x01810181u, 0x01810181u,
            0x01010101u, 0x01010101u, 0x01010101u, 0x01010101u, 0x01010101u,
            0x01010101u, 0x01010101u, 0x01010101u, 0x01010101u, 0x01010101u,
            0x00100010u, 0x00100010u, 0x00100010u, 0x01820182u, 0x01820182u,
            0x01820182u, 0x01020102u, 0x01020102u, 0x01020102u, 0x01020102u,
            0x01020102u, 0x01020102u, 0x01020102u, 0x01020102u, 0x01020102u,
            0x01020102u, 0x00100010u, 0x00100010u
        }
    }
};
NFS_COPY_ALIAS(rdata_008BD9E0, group_008BD9E0, 0);
NFS_COPY_ALIAS(rdata_008BDBE2, group_008BD9E0, 514);

NFS_COPY_RDATA(0x008BDDE4)
const Rdata_008BDDE4 NFS_COPY_NAME(rdata_008BDDE4) = {
    "f:\\vs70builds\\3077\\vc\\crtbld\\crt\\src\\sprintf.c", {}
};

NFS_COPY_RDATA(0x008BDE14)
const Rdata_008BDE14 NFS_COPY_NAME(rdata_008BDE14) =
    "f:\\vs70builds\\3077\\vc\\crtbld\\crt\\src\\vsprintf.c";

NFS_COPY_RDATA(0x008BDF70)
const Rdata_008BDF70 NFS_COPY_NAME(rdata_008BDF70) = {"strftime.c", {}};

NFS_COPY_RDATA(0x008BDF7C)
const Rdata_008BDF7C NFS_COPY_NAME(rdata_008BDF7C) = {
    "(\"Invalid MBCS character sequence passed to strftime\",0)", {}
};

NFS_COPY_RDATA(0x008BDFB8)
const Rdata_008BDFB8 NFS_COPY_NAME(rdata_008BDFB8) = {
    "(\"Zero length output buffer passed to strftime\",0)", {}
};

NFS_COPY_RDATA(0x008BDFEC)
const Rdata_008BDFEC NFS_COPY_NAME(rdata_008BDFEC) = {
    "(\"Invalid MBCS character sequence passed into strftime\",0)", {}
};

NFS_COPY_RDATA(0x008BE028)
const Rdata_008BE028 NFS_COPY_NAME(rdata_008BE028) = {
    "(\"Invalid MBCS character sequence found in locale AMPM string\",0)", {},
    0x00702f61u
};

NFS_COPY_RDATA(0x008BE070)
const Group_008BE070 NFS_COPY_NAME(group_008BE070) = {
    {"am/pm", {0x00, 0x00}},
    {}
};
NFS_COPY_ALIAS(rdata_008BE070, group_008BE070, 0);

NFS_COPY_RDATA(0x008BE084)
const Rdata_008BE084 NFS_COPY_NAME(rdata_008BE084) = {"inittime.c", {}};

NFS_COPY_RDATA(0x008BE090)
const Rdata_008BE090 NFS_COPY_NAME(rdata_008BE090) = {"initnum.c", {}};

NFS_COPY_RDATA(0x008BE09C)
const Rdata_008BE09C NFS_COPY_NAME(rdata_008BE09C) = {"initmon.c", {}};

NFS_COPY_RDATA(0x008BE0A8)
const Rdata_008BE0A8 NFS_COPY_NAME(rdata_008BE0A8) = {"initctyp.c", {}};

NFS_COPY_RDATA(0x008BE0B4)
const Group_008BE0B4 NFS_COPY_NAME(group_008BE0B4) = {
    {"a_str.c", 0x00000000u}, {}, {}
};
NFS_COPY_ALIAS(rdata_008BE0B4, group_008BE0B4, 0);
NFS_COPY_ALIAS(rdata_008BE0CC, group_008BE0B4, 24);

NFS_COPY_RDATA(0x008BE0D0)
const uint32_t NFS_COPY_NAME(rdata_008BE0D0) = 0x0000040au;

NFS_COPY_RDATA(0x008BE0D4)
const Rdata_008BE0D4 NFS_COPY_NAME(rdata_008BE0D4) = {"040a", {}};

NFS_COPY_RDATA(0x008BE0DC)
const Rdata_008BE0DC NFS_COPY_NAME(rdata_008BE0DC) = {
    rdata_008BE6A0_ref, 0x00505345u
};

NFS_COPY_RDATA(0x008BE0E4)
const Rdata_008BE0E4 NFS_COPY_NAME(rdata_008BE0E4) = {
    rdata_008BE698_ref, 0x00505345u, 0x00303538u, 0x00000000u
};

NFS_COPY_RDATA(0x008BE0F4)
const Rdata_008BE0F4 NFS_COPY_NAME(rdata_008BE0F4) = {"1252", {}, 0x0000040bu};

NFS_COPY_RDATA(0x008BE698)
const Rdata_008BE698 NFS_COPY_NAME(rdata_008BE698) = {"Spain", {}};

NFS_COPY_RDATA(0x008BE6A0)
const Rdata_008BE6A0 NFS_COPY_NAME(rdata_008BE6A0) = {
    "Spanish - Traditional Sort", {}
};

NFS_COPY_RDATA(0x008BE6BC)
const Rdata_008BE6BC NFS_COPY_NAME(rdata_008BE6BC) = {
    0x0c0c, 0x0c1a, 0x1007, 0x0436, 0x080c, 0x042d, 0x0403, 0x100c, 0x0810,
    0x081d
};

NFS_COPY_RDATA(0x008BE6D0)
const Rdata_008BE6D0 NFS_COPY_NAME(rdata_008BE6D0) = {
    {rdata_008BE874_ref, 0x00415355u}, {rdata_008BE86C_ref, 0x00524247u},
    {rdata_008BE864_ref, 0x004e4843u}, {rdata_008BE85C_ref, 0x00455a43u},
    {rdata_008BE854_ref, 0x00524247u}, {rdata_008BE844_ref, 0x00524247u},
    {rdata_008BE83C_ref, 0x00444c4eu}, {rdata_008BE830_ref, 0x00474b48u},
    {rdata_008BE824_ref, 0x004c5a4eu}, {rdata_008BE814_ref + 0xc, 0x004c5a4eu},
    {rdata_008BE814_ref, 0x004e4843u}, {rdata_008BE808_ref, 0x004e4843u},
    {rdata_008BE7FC_ref, 0x00495250u}, {rdata_008BE7F4_ref, 0x004b5653u},
    {rdata_008BE7E4_ref, 0x0046415au}, {rdata_008BE7D8_ref, 0x00524f4bu},
    {rdata_008BE7C8_ref, 0x0046415au}, {rdata_008BE7BC_ref, 0x00524f4bu},
    {rdata_008BE7A8_ref, 0x004f5454u},
    {rdata_008BE880_ref + 0x210, 0x00524247u},
    {rdata_008BE798_ref, 0x00524247u}, {rdata_008BE788_ref, 0x00415355u},
    {rdata_008BE880_ref + 0x20c, 0x00415355u}
};

NFS_COPY_RDATA(0x008BE788)
const Rdata_008BE788 NFS_COPY_NAME(rdata_008BE788) = {"united-states", {}};

NFS_COPY_RDATA(0x008BE798)
const Rdata_008BE798 NFS_COPY_NAME(rdata_008BE798) = {"united-kingdom", {}};

NFS_COPY_RDATA(0x008BE7A8)
const Rdata_008BE7A8 NFS_COPY_NAME(rdata_008BE7A8) = {"trinidad & tobago", {}};

NFS_COPY_RDATA(0x008BE7BC)
const Rdata_008BE7BC NFS_COPY_NAME(rdata_008BE7BC) = "south-korea";

NFS_COPY_RDATA(0x008BE7C8)
const Rdata_008BE7C8 NFS_COPY_NAME(rdata_008BE7C8) = {"south-africa", {}};

NFS_COPY_RDATA(0x008BE7D8)
const Rdata_008BE7D8 NFS_COPY_NAME(rdata_008BE7D8) = "south korea";

NFS_COPY_RDATA(0x008BE7E4)
const Rdata_008BE7E4 NFS_COPY_NAME(rdata_008BE7E4) = {"south africa", {}};

NFS_COPY_RDATA(0x008BE7F4)
const Rdata_008BE7F4 NFS_COPY_NAME(rdata_008BE7F4) = {"slovak", {}};

NFS_COPY_RDATA(0x008BE7FC)
const Rdata_008BE7FC NFS_COPY_NAME(rdata_008BE7FC) = "puerto-rico";

NFS_COPY_RDATA(0x008BE808)
const Rdata_008BE808 NFS_COPY_NAME(rdata_008BE808) = {"pr-china", {}};

NFS_COPY_RDATA(0x008BE814)
const Rdata_008BE814 NFS_COPY_NAME(rdata_008BE814) = {
    "pr china", {}, 0x00007a6eu
};

NFS_COPY_RDATA(0x008BE824)
const Rdata_008BE824 NFS_COPY_NAME(rdata_008BE824) = "new-zealand";

NFS_COPY_RDATA(0x008BE830)
const Rdata_008BE830 NFS_COPY_NAME(rdata_008BE830) = {"hong-kong", {}};

NFS_COPY_RDATA(0x008BE83C)
const Rdata_008BE83C NFS_COPY_NAME(rdata_008BE83C) = "holland";

NFS_COPY_RDATA(0x008BE844)
const Rdata_008BE844 NFS_COPY_NAME(rdata_008BE844) = {"great britain", {}};

NFS_COPY_RDATA(0x008BE854)
const Rdata_008BE854 NFS_COPY_NAME(rdata_008BE854) = "england";

NFS_COPY_RDATA(0x008BE85C)
const Rdata_008BE85C NFS_COPY_NAME(rdata_008BE85C) = {"czech", {}};

NFS_COPY_RDATA(0x008BE864)
const Rdata_008BE864 NFS_COPY_NAME(rdata_008BE864) = {"china", {}};

NFS_COPY_RDATA(0x008BE86C)
const Rdata_008BE86C NFS_COPY_NAME(rdata_008BE86C) = "britain";

NFS_COPY_RDATA(0x008BE874)
const Rdata_008BE874 NFS_COPY_NAME(rdata_008BE874) = {"america", {}};

NFS_COPY_RDATA(0x008BE880)
const Rdata_008BE880 NFS_COPY_NAME(rdata_008BE880) = {
    rdata_008BEE90_ref, 0x00554e45u, rdata_008BEE7C_ref, 0x00554e45u,
    rdata_008BEE68_ref, 0x00554e45u, rdata_008BEE5C_ref, 0x00414e45u,
    rdata_008BEE54_ref, 0x00424c4eu, rdata_008BEE48_ref, 0x00434e45u,
    rdata_008BEE38_ref + 0xc, 0x0048485au, rdata_008BEE38_ref + 0x8,
    0x0049485au, rdata_008BEE38_ref, 0x00534843u, rdata_008BEE24_ref,
    0x0048485au, rdata_008BEE10_ref, 0x00534843u, rdata_008BEDFC_ref,
    0x0049485au, rdata_008BEDE8_ref, 0x00544843u, rdata_008BEDD8_ref,
    0x00424c4eu, rdata_008BEDC4_ref, 0x00554e45u, rdata_008BEDB8_ref,
    0x00414e45u, rdata_008BEDA8_ref, 0x004c4e45u, rdata_008BED9C_ref,
    0x00434e45u, rdata_008BED88_ref, 0x00424e45u, rdata_008BED7C_ref,
    0x00494e45u, rdata_008BED6C_ref, 0x004a4e45u, rdata_008BED60_ref,
    0x005a4e45u, rdata_008BED48_ref, 0x00534e45u, rdata_008BED2C_ref,
    0x00544e45u, rdata_008BED20_ref, 0x00474e45u, rdata_008BED14_ref,
    0x00554e45u, rdata_008BED08_ref, 0x00554e45u, rdata_008BECF8_ref,
    0x00425246u, rdata_008BECE8_ref, 0x00435246u, rdata_008BECD4_ref,
    0x004c5246u, rdata_008BECC4_ref, 0x00535246u, rdata_008BECB4_ref,
    0x00414544u, rdata_008BECA0_ref, 0x00434544u, rdata_008BEC8C_ref,
    0x004c4544u, rdata_008BEC7C_ref, 0x00534544u, rdata_008BEC6C_ref,
    0x00494e45u, rdata_008BEC5C_ref, 0x00535449u, rdata_008BEC50_ref,
    0x00524f4eu, rdata_008BEC3C_ref, 0x00524f4eu, rdata_008BEC28_ref,
    0x004e4f4eu, rdata_008BEC10_ref, 0x00425450u, rdata_008BEBFC_ref,
    0x00535345u, rdata_008BEBEC_ref, 0x00425345u, rdata_008BEBDC_ref,
    0x004c5345u, rdata_008BEBC8_ref, 0x004f5345u, rdata_008BEBB4_ref,
    0x00435345u, rdata_008BEB98_ref, 0x00445345u, rdata_008BEB88_ref,
    0x00465345u, rdata_008BEB74_ref, 0x00455345u, rdata_008BEB60_ref,
    0x00475345u, rdata_008BEB4C_ref, 0x00485345u, rdata_008BEB3C_ref,
    0x004d5345u, rdata_008BEB2C_ref, 0x004e5345u, rdata_008BEB18_ref,
    0x00495345u, rdata_008BEB08_ref, 0x00415345u, rdata_008BEAF4_ref,
    0x005a5345u, rdata_008BEAE4_ref, 0x00525345u, rdata_008BEAD0_ref,
    0x00555345u, rdata_008BEAC0_ref, 0x00595345u, rdata_008BEAAC_ref,
    0x00565345u, rdata_008BEA9C_ref, 0x00465653u, rdata_008BEA94_ref,
    0x00534544u, rdata_008BE880_ref + 0x210, 0x00474e45u,
    rdata_008BE880_ref + 0x20c, 0x00554e45u, rdata_008BE880_ref + 0x208,
    0x00554e45u, 0x00617375u, 0x00007375u, 0x00006b75u
};

NFS_COPY_RDATA(0x008BEA94)
const Rdata_008BEA94 NFS_COPY_NAME(rdata_008BEA94) = {"swiss", {}};

NFS_COPY_RDATA(0x008BEA9C)
const Rdata_008BEA9C NFS_COPY_NAME(rdata_008BEA9C) = "swedish-finland";

NFS_COPY_RDATA(0x008BEAAC)
const Rdata_008BEAAC NFS_COPY_NAME(rdata_008BEAAC) = {"spanish-venezuela", {}};

NFS_COPY_RDATA(0x008BEAC0)
const Rdata_008BEAC0 NFS_COPY_NAME(rdata_008BEAC0) = "spanish-uruguay";

NFS_COPY_RDATA(0x008BEAD0)
const Rdata_008BEAD0 NFS_COPY_NAME(rdata_008BEAD0) = "spanish-puerto rico";

NFS_COPY_RDATA(0x008BEAE4)
const Rdata_008BEAE4 NFS_COPY_NAME(rdata_008BEAE4) = {"spanish-peru", {}};

NFS_COPY_RDATA(0x008BEAF4)
const Rdata_008BEAF4 NFS_COPY_NAME(rdata_008BEAF4) = {"spanish-paraguay", {}};

NFS_COPY_RDATA(0x008BEB08)
const Rdata_008BEB08 NFS_COPY_NAME(rdata_008BEB08) = {"spanish-panama", {}};

NFS_COPY_RDATA(0x008BEB18)
const Rdata_008BEB18 NFS_COPY_NAME(rdata_008BEB18) = {"spanish-nicaragua", {}};

NFS_COPY_RDATA(0x008BEB2C)
const Rdata_008BEB2C NFS_COPY_NAME(rdata_008BEB2C) = {"spanish-modern", {}};

NFS_COPY_RDATA(0x008BEB3C)
const Rdata_008BEB3C NFS_COPY_NAME(rdata_008BEB3C) = "spanish-mexican";

NFS_COPY_RDATA(0x008BEB4C)
const Rdata_008BEB4C NFS_COPY_NAME(rdata_008BEB4C) = {"spanish-honduras", {}};

NFS_COPY_RDATA(0x008BEB60)
const Rdata_008BEB60 NFS_COPY_NAME(rdata_008BEB60) = {"spanish-guatemala", {}};

NFS_COPY_RDATA(0x008BEB74)
const Rdata_008BEB74 NFS_COPY_NAME(rdata_008BEB74) = "spanish-el salvador";

NFS_COPY_RDATA(0x008BEB88)
const Rdata_008BEB88 NFS_COPY_NAME(rdata_008BEB88) = "spanish-ecuador";

NFS_COPY_RDATA(0x008BEB98)
const Rdata_008BEB98 NFS_COPY_NAME(rdata_008BEB98) = {
    "spanish-dominican republic", {}
};

NFS_COPY_RDATA(0x008BEBB4)
const Rdata_008BEBB4 NFS_COPY_NAME(rdata_008BEBB4) = {"spanish-costa rica", {}};

NFS_COPY_RDATA(0x008BEBC8)
const Rdata_008BEBC8 NFS_COPY_NAME(rdata_008BEBC8) = {"spanish-colombia", {}};

NFS_COPY_RDATA(0x008BEBDC)
const Rdata_008BEBDC NFS_COPY_NAME(rdata_008BEBDC) = {"spanish-chile", {}};

NFS_COPY_RDATA(0x008BEBEC)
const Rdata_008BEBEC NFS_COPY_NAME(rdata_008BEBEC) = "spanish-bolivia";

NFS_COPY_RDATA(0x008BEBFC)
const Rdata_008BEBFC NFS_COPY_NAME(rdata_008BEBFC) = {"spanish-argentina", {}};

NFS_COPY_RDATA(0x008BEC10)
const Rdata_008BEC10 NFS_COPY_NAME(rdata_008BEC10) = {
    "portuguese-brazilian", {}
};

NFS_COPY_RDATA(0x008BEC28)
const Rdata_008BEC28 NFS_COPY_NAME(rdata_008BEC28) = {"norwegian-nynorsk", {}};

NFS_COPY_RDATA(0x008BEC3C)
const Rdata_008BEC3C NFS_COPY_NAME(rdata_008BEC3C) = {"norwegian-bokmal", {}};

NFS_COPY_RDATA(0x008BEC50)
const Rdata_008BEC50 NFS_COPY_NAME(rdata_008BEC50) = {"norwegian", {}};

NFS_COPY_RDATA(0x008BEC5C)
const Rdata_008BEC5C NFS_COPY_NAME(rdata_008BEC5C) = {"italian-swiss", {}};

NFS_COPY_RDATA(0x008BEC6C)
const Rdata_008BEC6C NFS_COPY_NAME(rdata_008BEC6C) = {"irish-english", {}};

NFS_COPY_RDATA(0x008BEC7C)
const Rdata_008BEC7C NFS_COPY_NAME(rdata_008BEC7C) = {"german-swiss", {}};

NFS_COPY_RDATA(0x008BEC8C)
const Rdata_008BEC8C NFS_COPY_NAME(rdata_008BEC8C) = {"german-luxembourg", {}};

NFS_COPY_RDATA(0x008BECA0)
const Rdata_008BECA0 NFS_COPY_NAME(rdata_008BECA0) = "german-lichtenstein";

NFS_COPY_RDATA(0x008BECB4)
const Rdata_008BECB4 NFS_COPY_NAME(rdata_008BECB4) = "german-austrian";

NFS_COPY_RDATA(0x008BECC4)
const Rdata_008BECC4 NFS_COPY_NAME(rdata_008BECC4) = {"french-swiss", {}};

NFS_COPY_RDATA(0x008BECD4)
const Rdata_008BECD4 NFS_COPY_NAME(rdata_008BECD4) = {"french-luxembourg", {}};

NFS_COPY_RDATA(0x008BECE8)
const Rdata_008BECE8 NFS_COPY_NAME(rdata_008BECE8) = "french-canadian";

NFS_COPY_RDATA(0x008BECF8)
const Rdata_008BECF8 NFS_COPY_NAME(rdata_008BECF8) = {"french-belgian", {}};

NFS_COPY_RDATA(0x008BED08)
const Rdata_008BED08 NFS_COPY_NAME(rdata_008BED08) = "english-usa";

NFS_COPY_RDATA(0x008BED14)
const Rdata_008BED14 NFS_COPY_NAME(rdata_008BED14) = {"english-us", {}};

NFS_COPY_RDATA(0x008BED20)
const Rdata_008BED20 NFS_COPY_NAME(rdata_008BED20) = {"english-uk", {}};

NFS_COPY_RDATA(0x008BED2C)
const Rdata_008BED2C NFS_COPY_NAME(rdata_008BED2C) = {
    "english-trinidad y tobago", {}
};

NFS_COPY_RDATA(0x008BED48)
const Rdata_008BED48 NFS_COPY_NAME(rdata_008BED48) = {
    "english-south africa", {}
};

NFS_COPY_RDATA(0x008BED60)
const Rdata_008BED60 NFS_COPY_NAME(rdata_008BED60) = {"english-nz", {}};

NFS_COPY_RDATA(0x008BED6C)
const Rdata_008BED6C NFS_COPY_NAME(rdata_008BED6C) = "english-jamaica";

NFS_COPY_RDATA(0x008BED7C)
const Rdata_008BED7C NFS_COPY_NAME(rdata_008BED7C) = "english-ire";

NFS_COPY_RDATA(0x008BED88)
const Rdata_008BED88 NFS_COPY_NAME(rdata_008BED88) = {"english-caribbean", {}};

NFS_COPY_RDATA(0x008BED9C)
const Rdata_008BED9C NFS_COPY_NAME(rdata_008BED9C) = "english-can";

NFS_COPY_RDATA(0x008BEDA8)
const Rdata_008BEDA8 NFS_COPY_NAME(rdata_008BEDA8) = {"english-belize", {}};

NFS_COPY_RDATA(0x008BEDB8)
const Rdata_008BEDB8 NFS_COPY_NAME(rdata_008BEDB8) = "english-aus";

NFS_COPY_RDATA(0x008BEDC4)
const Rdata_008BEDC4 NFS_COPY_NAME(rdata_008BEDC4) = {"english-american", {}};

NFS_COPY_RDATA(0x008BEDD8)
const Rdata_008BEDD8 NFS_COPY_NAME(rdata_008BEDD8) = {"dutch-belgian", {}};

NFS_COPY_RDATA(0x008BEDE8)
const Rdata_008BEDE8 NFS_COPY_NAME(rdata_008BEDE8) = "chinese-traditional";

NFS_COPY_RDATA(0x008BEDFC)
const Rdata_008BEDFC NFS_COPY_NAME(rdata_008BEDFC) = {"chinese-singapore", {}};

NFS_COPY_RDATA(0x008BEE10)
const Rdata_008BEE10 NFS_COPY_NAME(rdata_008BEE10) = {"chinese-simplified", {}};

NFS_COPY_RDATA(0x008BEE24)
const Rdata_008BEE24 NFS_COPY_NAME(rdata_008BEE24) = {"chinese-hongkong", {}};

NFS_COPY_RDATA(0x008BEE38)
const Rdata_008BEE38 NFS_COPY_NAME(rdata_008BEE38) = {
    "chinese", {0x00696863u, 0x00686863u}
};

NFS_COPY_RDATA(0x008BEE48)
const Rdata_008BEE48 NFS_COPY_NAME(rdata_008BEE48) = {"canadian", {}};

NFS_COPY_RDATA(0x008BEE54)
const Rdata_008BEE54 NFS_COPY_NAME(rdata_008BEE54) = "belgian";

NFS_COPY_RDATA(0x008BEE5C)
const Rdata_008BEE5C NFS_COPY_NAME(rdata_008BEE5C) = {"australian", {}};

NFS_COPY_RDATA(0x008BEE68)
const Rdata_008BEE68 NFS_COPY_NAME(rdata_008BEE68) = {"american-english", {}};

NFS_COPY_RDATA(0x008BEE7C)
const Rdata_008BEE7C NFS_COPY_NAME(rdata_008BEE7C) = {"american english", {}};

NFS_COPY_RDATA(0x008BEE90)
const Rdata_008BEE90 NFS_COPY_NAME(rdata_008BEE90) = {"american", {}};

NFS_COPY_RDATA(0x008BEEB8)
const Group_008BEEB8 NFS_COPY_NAME(group_008BEEB8) = {
    {"convrtcp.c", {}}, {}, 0x00000000u, {}
};
NFS_COPY_ALIAS(rdata_008BEEB8, group_008BEEB8, 0);
NFS_COPY_ALIAS(rdata_008BEED4, group_008BEEB8, 28);

NFS_COPY_RDATA(0x008BEEE4)
const Rdata_008BEEE4 NFS_COPY_NAME(rdata_008BEEE4) = {
    "Program: ", {0x00, 0x00}
};

NFS_COPY_RDATA(0x008BEEF0)
const Rdata_008BEEF0 NFS_COPY_NAME(rdata_008BEEF0) =
    "A buffer overrun has been detected which has corrupted the program's\012internal state.  The program cannot safely continue execution and must\012now be terminated.\012";

NFS_COPY_RDATA(0x008BEF90)
const Rdata_008BEF90 NFS_COPY_NAME(rdata_008BEF90) = {
    "Buffer overrun detected!", {}
};

NFS_COPY_RDATA(0x008BEFB0)
const Rdata_008BEFB0 NFS_COPY_NAME(rdata_008BEFB0) = {
    "A security error of unknown cause has been detected which has\012corrupted the program's internal state.  The program cannot safely\012continue execution and must now be terminated.\012",
    {}
};

NFS_COPY_RDATA(0x008BF064)
const Group_008BF064 NFS_COPY_NAME(group_008BF064) = {
    {"Unknown security failure detected!", {}},
    {}, 0x00000000u, {}
};
NFS_COPY_ALIAS(rdata_008BF064, group_008BF064, 0);
NFS_COPY_ALIAS(rdata_008BF094, group_008BF064, 48);

NFS_COPY_RDATA(0x008BF0A4)
const Group_008BF0A4 NFS_COPY_NAME(group_008BF0A4) = {
    {"osfinfo.c", {}}, {}, 0x00000000u, {-1, nullptr, nullptr},
    0x00000000u, {}, 0x00000000u,
    {-1, nullptr, nullptr},
    0x00000000u, {}, 0x00000000u, {}
};
NFS_COPY_ALIAS(rdata_008BF0A4, group_008BF0A4, 0);
NFS_COPY_ALIAS(rdata_008BF0D4, group_008BF0A4, 16);
NFS_COPY_ALIAS(rdata_008BF0D8, group_008BF0A4, 20);
NFS_COPY_ALIAS(rdata_008BF0E4, group_008BF0A4, 32);
NFS_COPY_ALIAS(rdata_008BF0F4, group_008BF0A4, 48);
NFS_COPY_ALIAS(rdata_008BF0F8, group_008BF0A4, 52);
NFS_COPY_ALIAS(rdata_008BF104, group_008BF0A4, 64);
NFS_COPY_ALIAS(rdata_008BF114, group_008BF0A4, 80);

NFS_COPY_RDATA(0x008BF144)
const Group_008BF144 NFS_COPY_NAME(group_008BF144) = {
    {"inithelp.c", {}}, {-1, nullptr, nullptr}
};
NFS_COPY_ALIAS(rdata_008BF144, group_008BF144, 0);
NFS_COPY_ALIAS(rdata_008BF150, group_008BF144, 12);

NFS_COPY_RDATA(0x008BF15C)
const Rdata_008BF15C NFS_COPY_NAME(rdata_008BF15C) = {"chsize.c", {}};

NFS_COPY_RDATA(0x008BF168)
const Rdata_008BF168 NFS_COPY_NAME(rdata_008BF168) = {"size >= 0", {}};

NFS_COPY_RDATA(0x008BF174)
const Rdata_008BF174 NFS_COPY_NAME(rdata_008BF174) = {"wtombenv.c", {}};

NFS_COPY_RDATA(0x008BF180)
const Group_008BF180 NFS_COPY_NAME(group_008BF180) = {
    "w_loc.c", {}
};
NFS_COPY_ALIAS(rdata_008BF180, group_008BF180, 0);

NFS_COPY_RDATA(0x008BF194)
const Group_008BF194 NFS_COPY_NAME(group_008BF194) = {
    {"a_loc.c", 0x00000000u}, {}, 0x00000000u, {}
};
NFS_COPY_ALIAS(rdata_008BF194, group_008BF194, 0);
NFS_COPY_ALIAS(rdata_008BF1AC, group_008BF194, 24);

NFS_COPY_RDATA(0x008BF1BC)
const Rdata_008BF1BC NFS_COPY_NAME(rdata_008BF1BC) = {"setenv.c", {}};

NFS_COPY_RDATA(0x008BF1C8)
const Rdata_008BF1C8 NFS_COPY_NAME(rdata_008BF1C8) = {
    "FALSE", {},
    {
        0x00000002u, 0x00000001u, 0x00000000u, 0x00000020u, 0x00000080u,
        0x00000040u, 0x00000010u, 0x00000008u, 0x00000004u, 0x00000002u,
        0x00000001u, 0x00000010u, 0x00000004u, 0x00000002u, 0x00000001u,
        0x00000000u, 0x00003000u, 0x00000e00u, 0x000001c0u, 0x00008000u,
        0x00004000u, 0x00002000u, 0x00001000u, 0x00000800u, 0x00000400u,
        0x00000200u, 0x00000100u, 0x00000080u, 0x00000040u, 0x00000020u,
        0x00000010u, 0x00000008u, 0x00000004u, 0x00000002u, 0x00000001u,
        0x00000000u, 0x0000003fu, 0x00000020u, 0x00000010u, 0x00000008u,
        0x00000004u, 0x00000002u, 0x00000001u
    }
};

NFS_COPY_RDATA(0x008C7B0C)
const Rdata_008C7B0C NFS_COPY_NAME(rdata_008C7B0C) =
    "f:\\vs70builds\\3077\\vc\\crtbld\\crt\\src\\vswprint.c";

NFS_COPY_RDATA(0x008C7B3C)
const Group_008C7B3C NFS_COPY_NAME(group_008C7B3C) = {
    {"drive.c", 0x00000000u}, {}, 0x00000000u,
    {}, 0x00000000u, {}
};
NFS_COPY_ALIAS(rdata_008C7B3C, group_008C7B3C, 0);
NFS_COPY_ALIAS(rdata_008C7B54, group_008C7B3C, 24);
NFS_COPY_ALIAS(rdata_008C7B64, group_008C7B3C, 40);

NFS_COPY_RDATA(0x008C7B74)
const Group_008C7B74 NFS_COPY_NAME(group_008C7B74) = {{"vprintf.c", {}}, {}};
NFS_COPY_ALIAS(rdata_008C7B74, group_008C7B74, 0);

NFS_COPY_RDATA(0x008C7B8C)
const Rdata_008C7B8C NFS_COPY_NAME(rdata_008C7B8C) = {"gmtime.c", {}};

NFS_COPY_RDATA(0x008C7B98)
const Group_008C7B98 NFS_COPY_NAME(group_008C7B98) = {
    {"f:\\vs70builds\\3077\\vc\\crtbld\\crt\\src\\output.c", {}}, {},
    0x00000000u, {},
    {{}, {0x80000000u, 0x00000000u, 0x80000000u}}
};
NFS_COPY_ALIAS(rdata_008C7B98, group_008C7B98, 0);
NFS_COPY_ALIAS(rdata_008C7BD4, group_008C7B98, 60);
NFS_COPY_ALIAS(rdata_008C7BE4, group_008C7B98, 76);

NFS_COPY_RDATA(0x008C8130)
const Group_008C8130 NFS_COPY_NAME(group_008C8130) = {{"fputwc.c", {}}, {}};
NFS_COPY_ALIAS(rdata_008C8130, group_008C8130, 0);

// Restore 8 physical bytes after the removed run at 0x008C849C (24 original bytes).
using Group_008C8480WithTail = RdataWithRemovedTail<Group_008C8480, 8>;
static_assert(sizeof(Group_008C8480WithTail) == sizeof(Group_008C8480) + 8);
static_assert(offsetof(Group_008C8480WithTail, payload) == 0);

NFS_COPY_RDATA(0x008C8480)
const Group_008C8480WithTail NFS_COPY_NAME(group_008C8480_with_tail) = {{
    {"strlwr.c", {}}, {}
}, {}};
NFS_COPY_ALIAS(group_008C8480, group_008C8480_with_tail, 0);
NFS_COPY_ALIAS(rdata_008C8480, group_008C8480, 0);

NFS_COPY_RDATA(0x008A922C)
const Rdata_008A922C NFS_COPY_NAME(loadingRegionStepName) = {"LoadingRegion", {}};
NFS_COPY_ALIAS(rdata_008A922C, loadingRegionStepName, 0);

NFS_COPY_RDATA(0x008A8EF4)
const float NFS_COPY_NAME(frameDeltaScale) = 1.1111112f;
NFS_COPY_ALIAS(rdata_008A8EF4, frameDeltaScale, 0);

}  // namespace nfs::copy
