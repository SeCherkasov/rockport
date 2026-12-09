#define NFS_COPY_DEFINITIONS
// .rdata: anim.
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

#include "game/anim/banks/bank_dispatch_tables.h"
#include "game/anim/directory/animation_tree_definition.h"
#include "game/anim/scenes/scene_dispatch_tables.h"
#include "game/anim/world_scene/animated_prop_names.h"

#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/anim/legacy/canimscene.h"
#include "game/anim/sequences/keyed_pose_clip_sampler.h"
#include "game/message/names/event_names.h"

namespace nfs::copy {

NFS_COPY_CODE(4492480);
NFS_COPY_CODE(4492496);
NFS_COPY_CODE(4492544);
NFS_COPY_CODE(4492512);
NFS_COPY_CODE(4492528);
NFS_COPY_CODE(4492592);
NFS_COPY_CODE(4492608);
NFS_COPY_CODE(4492624);
NFS_COPY_CODE(4506640);
NFS_COPY_CODE(4506768);

NFS_COPY_RDATA(0x008936E8)
const Rdata_008936E8 NFS_COPY_NAME(animationBankDispatchTables) = {
    &nfs_code_4492480, &nfs_code_4492496, &nfs_code_4492544, &nfs_code_4492512,
    &nfs_code_4492528, &nfs_code_4492592, &nfs_code_4492608, &nfs_code_4492624,
    &nfs_code_4506640, &nfs_code_4506768
};
NFS_COPY_ALIAS(rdata_008936E8, animationBankDispatchTables, 0);

NFS_COPY_CODE(4509488);
NFS_COPY_CODE(4509520);
NFS_COPY_RDATA(0x0089371C)
const anim::ScenePropertyDispatch NFS_COPY_NAME(scenePropertyDispatch) = {&nfs_code_4509488, &nfs_code_4509520};
NFS_COPY_ALIAS(rdata_0089371C, scenePropertyDispatch, 0);
NFS_COPY_ALIAS(rdata_00893720, scenePropertyDispatch, 4);

NFS_COPY_CODE(4494288);
NFS_COPY_RDATA(0x008933D8)
const NfsCodePtr NFS_COPY_NAME(animationStartupDispatch) = &nfs_code_4494288;
NFS_COPY_ALIAS(rdata_008933D8, animationStartupDispatch, 0);

NFS_COPY_CODE(4204768);
NFS_COPY_CODE(4204800);
NFS_COPY_CODE(4204832);
NFS_COPY_CODE(4204848);
NFS_COPY_CODE(4220416);
NFS_COPY_CODE(4220432);
NFS_COPY_CODE(4220464);
NFS_COPY_CODE(4220496);
NFS_COPY_CODE(4259264);
NFS_COPY_CODE(4259280);
NFS_COPY_CODE(4259296);
NFS_COPY_CODE(4478656);
NFS_COPY_CODE(4479072);
NFS_COPY_CODE(4482592);
NFS_COPY_CODE(4482608);
NFS_COPY_CODE(4482624);
NFS_COPY_CODE(4482640);
NFS_COPY_CODE(4482768);
NFS_COPY_CODE(4487312);
NFS_COPY_CODE(4487376);
NFS_COPY_CODE(4487456);
NFS_COPY_CODE(4492384);
NFS_COPY_CODE(4492400);
NFS_COPY_CODE(4492416);
NFS_COPY_CODE(4492432);
NFS_COPY_CODE(4494240);
NFS_COPY_CODE(4495840);
NFS_COPY_CODE(4496624);
NFS_COPY_CODE(4504016);
NFS_COPY_CODE(4507104);
NFS_COPY_CODE(4510496);
NFS_COPY_CODE(4515424);
NFS_COPY_CODE(4515440);
NFS_COPY_CODE(4515456);
NFS_COPY_CODE(4515472);
NFS_COPY_CODE(4515488);
NFS_COPY_CODE(4515504);
NFS_COPY_CODE(4516480);
NFS_COPY_CODE(4518432);
NFS_COPY_CODE(4520848);
NFS_COPY_CODE(4521280);
NFS_COPY_CODE(4521648);
NFS_COPY_CODE(4521680);
NFS_COPY_CODE(4524432);
NFS_COPY_CODE(4524464);
NFS_COPY_CODE(4525024);
NFS_COPY_CODE(4772800);
NFS_COPY_CODE(4772816);
NFS_COPY_CODE(4772848);
NFS_COPY_CODE(4772864);
NFS_COPY_CODE(4772880);
NFS_COPY_CODE(4772896);
NFS_COPY_CODE(4772912);
NFS_COPY_CODE(4772928);
NFS_COPY_CODE(4772944);
NFS_COPY_CODE(4772960);
NFS_COPY_CODE(4772976);
NFS_COPY_CODE(4772992);
NFS_COPY_CODE(4773008);
NFS_COPY_CODE(4783392);
NFS_COPY_CODE(4783488);
NFS_COPY_CODE(4783520);
NFS_COPY_CODE(4783552);
NFS_COPY_CODE(4783808);
NFS_COPY_CODE(4783840);
NFS_COPY_CODE(4802224);
NFS_COPY_CODE(4802288);
NFS_COPY_CODE(4802304);
NFS_COPY_CODE(4802320);
NFS_COPY_CODE(4802336);
NFS_COPY_CODE(4802416);
NFS_COPY_CODE(4802448);
NFS_COPY_CODE(4802496);
NFS_COPY_CODE(4802528);
NFS_COPY_CODE(4811680);
NFS_COPY_CODE(4811696);
NFS_COPY_CODE(4811760);
NFS_COPY_CODE(4813088);
NFS_COPY_CODE(4813152);
NFS_COPY_CODE(4823376);
NFS_COPY_CODE(4825728);
NFS_COPY_CODE(4825760);
NFS_COPY_CODE(4825792);
NFS_COPY_CODE(4825920);
NFS_COPY_CODE(4835536);
NFS_COPY_CODE(4835888);
NFS_COPY_CODE(4835920);
NFS_COPY_CODE(4838944);
NFS_COPY_CODE(4838976);
NFS_COPY_CODE(4839328);
NFS_COPY_CODE(4854544);
NFS_COPY_CODE(4854640);
NFS_COPY_CODE(4854928);
NFS_COPY_CODE(4855616);
NFS_COPY_CODE(4866592);
NFS_COPY_CODE(4866752);
NFS_COPY_CODE(4869232);
NFS_COPY_CODE(4872128);
NFS_COPY_CODE(4872368);
NFS_COPY_CODE(4873920);
NFS_COPY_CODE(4875200);
NFS_COPY_CODE(4876112);
NFS_COPY_CODE(4876160);
NFS_COPY_CODE(4884704);
NFS_COPY_CODE(4885072);
NFS_COPY_CODE(4885408);
NFS_COPY_CODE(4885872);
NFS_COPY_CODE(4887888);
NFS_COPY_CODE(4890560);
NFS_COPY_CODE(4890624);
NFS_COPY_CODE(4890688);
NFS_COPY_CODE(4890752);
NFS_COPY_CODE(6484176);
NFS_COPY_CODE(7302912);
NFS_COPY_CODE(8147456);


NFS_COPY_RDATA(0x00893368)
const Rdata_00893368 NFS_COPY_NAME(rdata_00893368) = {
    "Anim_CNFSAnimBank_SlotPool", {}
};

NFS_COPY_RDATA(0x00893384)
const Rdata_00893384 NFS_COPY_NAME(rdata_00893384) = {
    &nfs_code_4478656, &nfs_code_8147456, &nfs_code_4492432, &nfs_code_4479072,
    &nfs_code_4492416, &nfs_code_4259264, &nfs_code_4259280, &nfs_code_4220464,
    &nfs_code_4204832, &nfs_code_4204848, &nfs_code_4259296, &nfs_code_4492400,
    &nfs_code_7302912, &nfs_code_4204800, &nfs_code_4220432, &nfs_code_4220496,
    &nfs_code_4492384, &nfs_code_4204768, &nfs_code_4494240, &nfs_code_4220416
};

NFS_COPY_RDATA(0x008933E8)
const Rdata_008933E8 NFS_COPY_NAME(rdata_008933E8) = {
    "AnimCtrlSlotPool", {}, 0x00000029u
};

NFS_COPY_RDATA(0x00893400)
const Rdata_00893400 NFS_COPY_NAME(rdata_00893400) = {
    "AC_START_FLAG_RANDOM_START_FRAME", {}
};

NFS_COPY_RDATA(0x00893424)
const Rdata_00893424 NFS_COPY_NAME(rdata_00893424) = {
    "AC_START_FLAG_RANDOM_DELAY", {}
};

NFS_COPY_RDATA(0x00893440)
const Rdata_00893440 NFS_COPY_NAME(rdata_00893440) = {
    "AC_START_FLAG_DELAY_LOCAL", {}
};

NFS_COPY_RDATA(0x0089345C)
const Rdata_0089345C NFS_COPY_NAME(rdata_0089345C) = {
    "AC_START_FLAG_DELAY_MASTER", {}
};

NFS_COPY_RDATA(0x00893478)
const Rdata_00893478 NFS_COPY_NAME(rdata_00893478) = {"AC_PLAY_FLAG_RANGE", {}};

NFS_COPY_RDATA(0x0089348C)
const Rdata_0089348C NFS_COPY_NAME(rdata_0089348C) = {"AC_PLAY_FLAG_LOOP", {}};

NFS_COPY_RDATA(0x008934A0)
const Rdata_008934A0 NFS_COPY_NAME(rdata_008934A0) = {
    "AC_PLAY_TYPE_FLAG_PINGPONG", {}
};

NFS_COPY_RDATA(0x008934BC)
const Rdata_008934BC NFS_COPY_NAME(rdata_008934BC) = {"%s%s,", {}};

NFS_COPY_RDATA(0x008934C4)
const Rdata_008934C4 NFS_COPY_NAME(rdata_008934C4) = {
    "AC_PLAY_TYPE_FLAG_LINEAR", {}
};

NFS_COPY_RDATA(0x00893508)
const Rdata_00893508 NFS_COPY_NAME(rdata_00893508) = "CHARACTERSHADOW";

NFS_COPY_RDATA(0x00893518)
const Rdata_00893518 NFS_COPY_NAME(rdata_00893518) = {
    &nfs_code_4524432, &nfs_code_4507104, &nfs_code_4518432, &nfs_code_4482608,
    &nfs_code_4482624, &nfs_code_4482768, &nfs_code_4495840, &nfs_code_4496624,
    &nfs_code_4482640, &nfs_code_4482592
};

NFS_COPY_RDATA(0x00893540)
const float NFS_COPY_NAME(rdata_00893540) = 9999999.0f;

NFS_COPY_RDATA(0x0089359C)
const uint32_t NFS_COPY_NAME(rdata_0089359C) = 0x0000735fu;

NFS_COPY_RDATA(0x008935A0)
const uint32_t NFS_COPY_NAME(rdata_008935A0) = 0x0000715fu;

NFS_COPY_RDATA(0x008935A4)
const uint32_t NFS_COPY_NAME(rdata_008935A4) = 0x0000745fu;

NFS_COPY_RDATA(0x008935A8)
const Rdata_008935A8 NFS_COPY_NAME(rdata_008935A8) = {
    "Anim_CAnimPart_SlotPool",
    {
        &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
        &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
        &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
        &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
        &nfs_code_8147456
    }
};

NFS_COPY_RDATA(0x008935F4)
const Rdata_008935F4 NFS_COPY_NAME(rdata_008935F4) =
    "Anim_CAnimSkeleton_SlotPool";

NFS_COPY_RDATA(0x00893610)
const Rdata_00893610 NFS_COPY_NAME(rdata_00893610) = {
    "WAC_START_FLAG_RANDOM_START_FRAME", {}
};

NFS_COPY_RDATA(0x00893634)
const Rdata_00893634 NFS_COPY_NAME(rdata_00893634) =
    "WAC_START_FLAG_RANDOM_DELAY";

NFS_COPY_RDATA(0x00893650)
const Rdata_00893650 NFS_COPY_NAME(rdata_00893650) = {
    "WAC_START_FLAG_DELAY_LOCAL", {}
};

NFS_COPY_RDATA(0x0089366C)
const Rdata_0089366C NFS_COPY_NAME(rdata_0089366C) =
    "WAC_START_FLAG_DELAY_MASTER";

NFS_COPY_RDATA(0x00893688)
const Rdata_00893688 NFS_COPY_NAME(rdata_00893688) = "WAC_PLAY_FLAG_RANGE";

NFS_COPY_RDATA(0x0089369C)
const Rdata_0089369C NFS_COPY_NAME(rdata_0089369C) = {"WAC_PLAY_FLAG_LOOP", {}};

NFS_COPY_RDATA(0x008936B0)
const Rdata_008936B0 NFS_COPY_NAME(rdata_008936B0) =
    "WAC_PLAY_TYPE_FLAG_PINGPONG";

NFS_COPY_RDATA(0x008936CC)
const Rdata_008936CC NFS_COPY_NAME(rdata_008936CC) = {
    "WAC_PLAY_TYPE_FLAG_LINEAR", {}
};

NFS_COPY_RDATA(0x00893714)
const float NFS_COPY_NAME(rdata_00893714) = 10000000000000.0f;

NFS_COPY_RDATA(0x0089378C)
const Rdata_0089378C NFS_COPY_NAME(rdata_0089378C) = {"EN_Chopshop_55", {}};

NFS_COPY_RDATA(0x0089379C)
const Rdata_0089379C NFS_COPY_NAME(rdata_0089379C) = {"EN_Chopshop_12", {}};

NFS_COPY_RDATA(0x008937AC)
const Rdata_008937AC NFS_COPY_NAME(rdata_008937AC) = {"EN_Chopshop_80", {}};

NFS_COPY_RDATA(0x008937BC)
const Rdata_008937BC NFS_COPY_NAME(rdata_008937BC) = {"EN_Chopshop_35", {}};

NFS_COPY_RDATA(0x008937CC)
const Rdata_008937CC NFS_COPY_NAME(rdata_008937CC) = {"EN_Chopshop_70", {}};

NFS_COPY_RDATA(0x008937DC)
const Rdata_008937DC NFS_COPY_NAME(rdata_008937DC) = {"EN_Chopshop_60", {}};

NFS_COPY_RDATA(0x008937EC)
const Rdata_008937EC NFS_COPY_NAME(rdata_008937EC) = {"EN_Chopshop_11", {}};

NFS_COPY_RDATA(0x008937FC)
const Rdata_008937FC NFS_COPY_NAME(rdata_008937FC) = {"EN_Chopshop_90", {}};

NFS_COPY_RDATA(0x0089380C)
const Rdata_0089380C NFS_COPY_NAME(rdata_0089380C) = {"EN_Chopshop_45", {}};

NFS_COPY_RDATA(0x0089381C)
const Rdata_0089381C NFS_COPY_NAME(rdata_0089381C) = {"EN_Chopshop_50", {}};

NFS_COPY_RDATA(0x0089382C)
const Rdata_0089382C NFS_COPY_NAME(rdata_0089382C) = {"EN_Chopshop_40", {}};

NFS_COPY_RDATA(0x0089383C)
const Rdata_0089383C NFS_COPY_NAME(rdata_0089383C) = {"EN_Chopshop_14", {}};

NFS_COPY_RDATA(0x0089384C)
const Rdata_0089384C NFS_COPY_NAME(rdata_0089384C) = {"EN_Chopshop_20", {}};

NFS_COPY_RDATA(0x0089385C)
const Rdata_0089385C NFS_COPY_NAME(rdata_0089385C) = {"EN_Chopshop_13", {}};

NFS_COPY_RDATA(0x0089386C)
const Rdata_0089386C NFS_COPY_NAME(rdata_0089386C) = {
    "EN_Chopshop_30", {}, {&nfs_code_4504016, &nfs_code_4510496}
};

NFS_COPY_RDATA(0x00893884)
const Rdata_00893884 NFS_COPY_NAME(rdata_00893884) = {"Bip23", {}};

NFS_COPY_RDATA(0x0089388C)
const Rdata_0089388C NFS_COPY_NAME(rdata_0089388C) = {
    "StartCountdown", {}, &nfs_code_4524464
};

NFS_COPY_RDATA(0x008938AC)
const Rdata_008938AC NFS_COPY_NAME(rdata_008938AC) = {
    "Found Animation for trigger\012", {}
};

NFS_COPY_RDATA(0x008938CC)
const Rdata_008938CC NFS_COPY_NAME(rdata_008938CC) = {
    "WorldAnimations", &nfs_code_4516480
};

NFS_COPY_RDATA(0x00893908)
const Rdata_00893908 NFS_COPY_NAME(rdata_00893908) = {
    "WorldAnimCtrl_SlotPool", {}
};

NFS_COPY_RDATA(0x00893920)
const Rdata_00893920 NFS_COPY_NAME(rdata_00893920) = {
    "WorldAnimEntityTreeInfo_SlotPool", {}
};

NFS_COPY_RDATA(0x00893944)
const Rdata_00893944 NFS_COPY_NAME(rdata_00893944) = {
    "WorldAnimEntityTree_SlotPool", {}
};

NFS_COPY_RDATA(0x00893964)
const Rdata_00893964 NFS_COPY_NAME(rdata_00893964) = {
    "WorldAnimEntity_SlotPool", {}
};

NFS_COPY_RDATA(0x00893AC8)
const Rdata_00893AC8 NFS_COPY_NAME(rdata_00893AC8) = {"car1", {}};

NFS_COPY_RDATA(0x00893AF4)
const Rdata_00893AF4 NFS_COPY_NAME(rdata_00893AF4) = {
    &nfs_code_4520848, &nfs_code_4487312, &nfs_code_4487376, &nfs_code_4515472,
    &nfs_code_4515488, &nfs_code_4525024, &nfs_code_4521648, &nfs_code_4521680,
    &nfs_code_4487456, &nfs_code_4515440, &nfs_code_4515456, &nfs_code_4515424,
    &nfs_code_4515504,
    reinterpret_cast<NfsCodePtr>(&::nfs::anim::CAnimScene::CombinedMatrixEntry),
    &nfs_code_4521280
};

NFS_COPY_RDATA(0x00893B30)
const Rdata_00893B30 NFS_COPY_NAME(rdata_00893B30) = {"%s%s_q", {}};

NFS_COPY_RDATA(0x00893B38)
const Rdata_00893B38 NFS_COPY_NAME(rdata_00893B38) = {"%s%s_t", {}};

NFS_COPY_RDATA(0x00893B48)
const Rdata_00893B48 NFS_COPY_NAME(rdata_00893B48) = {"ROOT", {}};

NFS_COPY_RDATA(0x00895450)
const Rdata_00895450 NFS_COPY_NAME(rdata_00895450) = {0.00001f, "Model", {}};

NFS_COPY_RDATA(0x00895478)
const Rdata_00895478 NFS_COPY_NAME(rdata_00895478) = {
    "AnimationBank", 0x00, 0x00
};

NFS_COPY_RDATA(0x00895490)
const Rdata_00895490 NFS_COPY_NAME(rdata_00895490) = {
    "Skeleton", 0x00, 0x00, 0x00
};

NFS_COPY_RDATA(0x00895708)
const Rdata_00895708 NFS_COPY_NAME(rdata_00895708) = {"EAGL4::SymbolEntry", {}};

NFS_COPY_RDATA(0x00895770)
const Rdata_00895770 NFS_COPY_NAME(rdata_00895770) = {
    &nfs_code_4802528, &nfs_code_4802336, &nfs_code_4772816, &nfs_code_4802496,
    &nfs_code_4772848, &nfs_code_4772864, &nfs_code_4772880, &nfs_code_4772896,
    &nfs_code_4772912, &nfs_code_4802448, &nfs_code_4772944, &nfs_code_4772960,
    &nfs_code_4772976, &nfs_code_4772992, &nfs_code_4773008, &nfs_code_4802224,
    &nfs_code_4802416, &nfs_code_4802320, &nfs_code_4802304
};

NFS_COPY_RDATA(0x00895868)
const Rdata_00895868 NFS_COPY_NAME(rdata_00895868) = {
    {
        &nfs_code_4866592, &nfs_code_4802336, &nfs_code_4772816,
        &nfs_code_4811760, &nfs_code_4811696, &nfs_code_4772864,
        &nfs_code_4866752, &nfs_code_4772896, &nfs_code_4772912,
        &nfs_code_4772928, &nfs_code_4772944, &nfs_code_4772960,
        &nfs_code_4772976, &nfs_code_4772992, &nfs_code_4773008,
        &nfs_code_4802224, &nfs_code_4811680, &nfs_code_4802320,
        &nfs_code_4802304, &nfs_code_4869232, &nfs_code_4872128,
        &nfs_code_4802336, &nfs_code_4772816, &nfs_code_4813152,
        &nfs_code_4813088, &nfs_code_4772864, &nfs_code_4887888,
        &nfs_code_4772896, &nfs_code_4772912, &nfs_code_4772928,
        &nfs_code_4772944, &nfs_code_4772960, &nfs_code_4772976,
        &nfs_code_4772992, &nfs_code_4773008, &nfs_code_4802224,
        &nfs_code_4872368, &nfs_code_4802320, &nfs_code_4802304
    },
    {}
};

NFS_COPY_RDATA(0x00895A38)
const Rdata_00895A38 NFS_COPY_NAME(rdata_00895A38) = {
    {
        &nfs_code_4823376, &nfs_code_4772800, &nfs_code_4772816,
        &nfs_code_4875200, &nfs_code_4772848, &nfs_code_4772864,
        &nfs_code_4873920, &nfs_code_4772896, &nfs_code_4772912,
        &nfs_code_4772928, &nfs_code_4772944, &nfs_code_4772960,
        &nfs_code_4772976, &nfs_code_4772992, &nfs_code_4773008,
        &nfs_code_4802224, &nfs_code_4825792, &nfs_code_4802336,
        &nfs_code_4772816, &nfs_code_4825760, &nfs_code_4772848,
        &nfs_code_4772864, &nfs_code_4772880, &nfs_code_4772896,
        &nfs_code_4772912, &nfs_code_4876112, &nfs_code_4772944,
        &nfs_code_4772960, &nfs_code_4772976, &nfs_code_4772992,
        &nfs_code_4773008, &nfs_code_4802224, &nfs_code_4825728,
        &nfs_code_4802320, &nfs_code_4802304
    },
    {}
};

NFS_COPY_RDATA(0x00895AC8)
const Rdata_00895AC8 NFS_COPY_NAME(rdata_00895AC8) = {
    &nfs_code_4876160, &nfs_code_4802336, &nfs_code_4772816, &nfs_code_4838976,
    &nfs_code_4838944, &nfs_code_4772864, &nfs_code_4772880, &nfs_code_4772896,
    &nfs_code_4772912, &nfs_code_4772928, &nfs_code_4772944, &nfs_code_4772960,
    &nfs_code_4772976, &nfs_code_4772992, &nfs_code_4825920, &nfs_code_4802224,
    &nfs_code_4839328, &nfs_code_4802320, &nfs_code_4802304
};

NFS_COPY_RDATA(0x00895B18)
const Rdata_00895B18 NFS_COPY_NAME(rdata_00895B18) = {1.4117647f, {}};

NFS_COPY_RDATA(0x00895C48)
const Rdata_00895C48 NFS_COPY_NAME(rdata_00895C48) = {
    {
        &nfs_code_4835920, &nfs_code_4802336, &nfs_code_4772816,
        &nfs_code_4835536, &nfs_code_4835888, &nfs_code_4772864,
        &nfs_code_4772880, &nfs_code_4772896, &nfs_code_4772912,
        &nfs_code_4772928, &nfs_code_4772944, &nfs_code_4772960,
        &nfs_code_4772976, &nfs_code_4772992, &nfs_code_4773008,
        &nfs_code_4802224, &nfs_code_4802288, &nfs_code_4802320,
        &nfs_code_4802304
    },
    {}
};

NFS_COPY_RDATA(0x00895DA4)
const Rdata_00895DA4 NFS_COPY_NAME(rdata_00895DA4) = {
    "EAGL4Anim Memory Pool", {}
};

NFS_COPY_RDATA(0x00895DBC)
const Rdata_00895DBC NFS_COPY_NAME(rdata_00895DBC) =
    "Bad signature channel type\012";

NFS_COPY_RDATA(0x00895F10)
const Rdata_00895F10 NFS_COPY_NAME(rdata_00895F10) = {"Pair: %d, %f\012", {}};

NFS_COPY_RDATA(0x00895F20)
const Rdata_00895F20 NFS_COPY_NAME(rdata_00895F20) = {"Clip 0x%x\012", {}};

NFS_COPY_RDATA(0x00895FCC)
const Rdata_00895FCC NFS_COPY_NAME(rdata_00895FCC) = {"RenderMethod", {}};

NFS_COPY_RDATA(0x00895FDC)
const Rdata_00895FDC NFS_COPY_NAME(rdata_00895FDC) = {
    "EAGL4::dynamic destructor list", {}
};

NFS_COPY_RDATA(0x00896038)
const Rdata_00896038 NFS_COPY_NAME(rdata_00896038) = {"Facing: %g %g\012", {}};

NFS_COPY_RDATA(0x00896048)
const Rdata_00896048 NFS_COPY_NAME(rdata_00896048) = {
    {
        &nfs_code_4890560, &nfs_code_4802336, &nfs_code_4772816,
        &nfs_code_4854928, &nfs_code_4854640, &nfs_code_4772864,
        &nfs_code_4884704, &nfs_code_4772896, &nfs_code_4783520,
        &nfs_code_4772928, &nfs_code_4783488, &nfs_code_4772960,
        &nfs_code_4772976, &nfs_code_4772992, &nfs_code_4773008,
        &nfs_code_4802224, &nfs_code_4783392, &nfs_code_4802320,
        &nfs_code_4802304
    },
    {}
};

NFS_COPY_RDATA(0x00896098)
const Rdata_00896098 NFS_COPY_NAME(rdata_00896098) = {
    {
        &nfs_code_4890624, &nfs_code_4802336, &nfs_code_4772816,
        &nfs_code_4855616, &nfs_code_4854640, &nfs_code_4772864,
        &nfs_code_4885072, &nfs_code_4772896, &nfs_code_4772912,
        &nfs_code_4772928, &nfs_code_4772944, &nfs_code_4772960,
        &nfs_code_4772976, &nfs_code_4772992, &nfs_code_4773008,
        &nfs_code_4802224, &nfs_code_4783392, &nfs_code_4802320,
        &nfs_code_4802304
    },
    {}
};

NFS_COPY_RDATA(0x008960E8)
const Rdata_008960E8 NFS_COPY_NAME(rdata_008960E8) = {
    {
        &nfs_code_4890688, &nfs_code_4802336, &nfs_code_4772816,
        &nfs_code_4783808, &nfs_code_4854544, &nfs_code_4772864,
        &nfs_code_4885408, &nfs_code_4772896, &nfs_code_4772912,
        &nfs_code_4772928, &nfs_code_4772944, &nfs_code_4772960,
        &nfs_code_4772976, &nfs_code_4772992, &nfs_code_4773008,
        &nfs_code_4802224, &nfs_code_4783552, &nfs_code_4802320,
        &nfs_code_4802304
    },
    {}
};

NFS_COPY_RDATA(0x00896138)
const Rdata_00896138 NFS_COPY_NAME(rdata_00896138) = {
    &nfs_code_4890752, &nfs_code_4802336, &nfs_code_4772816, &nfs_code_4783840,
    &nfs_code_4854544, &nfs_code_4772864, &nfs_code_4885872, &nfs_code_4772896,
    &nfs_code_4772912, &nfs_code_4772928, &nfs_code_4772944, &nfs_code_4772960,
    &nfs_code_4772976, &nfs_code_4772992, &nfs_code_4773008, &nfs_code_4802224,
    &nfs_code_4783552, &nfs_code_4802320, &nfs_code_4802304
};

NFS_COPY_RDATA(0x00896184)
const Rdata_00896184 NFS_COPY_NAME(rdata_00896184) =
    "turn align[%d] Q: %g %g %g %g\012\012";

NFS_COPY_RDATA(0x008961A4)
const Rdata_008961A4 NFS_COPY_NAME(rdata_008961A4) = {
    "before offset t0: %g  t1: %g\012", {}
};

NFS_COPY_RDATA(0x008961C4)
const Rdata_008961C4 NFS_COPY_NAME(rdata_008961C4) =
    "cycle0: %g  cycle1: %g\012";

NFS_COPY_RDATA(0x008961DC)
const Rdata_008961DC NFS_COPY_NAME(rdata_008961DC) = {
    "offset0: %g  offset1: %g\012", {}
};

NFS_COPY_RDATA(0x008961F8)
const Rdata_008961F8 NFS_COPY_NAME(rdata_008961F8) = {
    "currTime: %g  offset: %g   cycle: %g\012", {},
    {
        0x00535046u, 0x00000000u, 0x40490fdbu, 0x40c90fdbu, 0x3e22f983u,
        0x358637bdu, 0x40490fdbu, 0x43000000u, 0xfbffb107u, 0x11b47832u,
        0x10080400u, 0x00102018u, 0x01010101u, 0x02020202u, 0x10080804u,
        0x00201010u, 0x00100804u, 0x0004000cu, 0x00182010u, 0x00000000u,
        0x00201000u, 0x18201020u, 0x20101010u, 0x00000000u, 0x00001020u,
        0x00000000u, 0x18100820u
    },
    {},
    {
        0x10100804u, 0x00201810u, 0x00080804u, 0x10181008u, 0x00200010u,
        0x0000100cu
    },
    {}, {0x08040410u, 0x18102000u, 0x01010101u, 0x01010101u, 0x00000001u}, {},
    {
        0x3fcdfefcu, 0x47800000u, 0x43b40000u, 0x40c90fdbu, 0x41c00000u,
        0x3f000000u, 0x3f800000u
    }
};

NFS_COPY_RDATA(0x008A70DC)
const Rdata_008A70DC NFS_COPY_NAME(rdata_008A70DC) = {
    "ENISWolrdGeometry", {}, {&nfs_code_6484176, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ENISWorldAnimTrigger)}
};

// Animated entity and control-scenario interface tables.
NFS_COPY_CODE(4481968);
NFS_COPY_CODE(4481984);
NFS_COPY_CODE(4482000);
NFS_COPY_CODE(4483184);
NFS_COPY_CODE(4483200);
NFS_COPY_CODE(4483216);
NFS_COPY_CODE(4483232);
NFS_COPY_CODE(4483248);
NFS_COPY_CODE(4483312);
NFS_COPY_CODE(4483328);
NFS_COPY_CODE(4483696);
NFS_COPY_CODE(4484272);
NFS_COPY_CODE(4484288);
NFS_COPY_CODE(4484304);
NFS_COPY_CODE(4484320);
NFS_COPY_CODE(4497520);
NFS_COPY_CODE(4508096);
NFS_COPY_CODE(4508128);
NFS_COPY_CODE(4508160);
NFS_COPY_CODE(4513616);
NFS_COPY_CODE(4518720);
NFS_COPY_CODE(4523568);

NFS_COPY_RDATA(0x008934E4)
const Rdata_008934E4 NFS_COPY_NAME(rdata_008934E4) = {
    &nfs_code_4482000, &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
    &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456, &nfs_code_4481968,
    &nfs_code_4481984
};

NFS_COPY_RDATA(0x00893544)
const Rdata_00893544 NFS_COPY_NAME(rdata_00893544) = {
    &nfs_code_4508096, &nfs_code_4497520, &nfs_code_4483248, &nfs_code_4483200,
    &nfs_code_4483216, &nfs_code_4483312, &nfs_code_4483328, &nfs_code_4481968,
    &nfs_code_4483232, &nfs_code_4483184, &nfs_code_4483696, &nfs_code_8147456,
    &nfs_code_4523568, &nfs_code_4518720, &nfs_code_4513616, &nfs_code_4484288,
    &nfs_code_4484304, &nfs_code_4508128, &nfs_code_4508160, &nfs_code_4481968,
    &nfs_code_4484320, &nfs_code_4484272
};

// Animation channel base, channel bank, and channel variant tables.
NFS_COPY_CODE(4772832);
NFS_COPY_CODE(4773024);
NFS_COPY_CODE(4815392);
NFS_COPY_CODE(4815408);
NFS_COPY_CODE(4815472);
NFS_COPY_CODE(4815760);
NFS_COPY_CODE(4817952);
NFS_COPY_CODE(4820288);
NFS_COPY_CODE(4820416);
NFS_COPY_CODE(4820736);
NFS_COPY_CODE(4820752);
NFS_COPY_CODE(4820768);
NFS_COPY_CODE(4837136);
NFS_COPY_CODE(4837152);
NFS_COPY_CODE(4837248);
NFS_COPY_CODE(4837328);
NFS_COPY_CODE(4837408);
NFS_COPY_CODE(4837600);
NFS_COPY_CODE(4837664);
NFS_COPY_CODE(4837696);
NFS_COPY_CODE(4837824);
NFS_COPY_CODE(4837856);
NFS_COPY_CODE(4837888);
NFS_COPY_CODE(4851328);
NFS_COPY_CODE(4873520);
NFS_COPY_CODE(4873568);
NFS_COPY_CODE(4889872);
NFS_COPY_CODE(4892368);

NFS_COPY_RDATA(0x00895528)
const Rdata_00895528 NFS_COPY_NAME(rdata_00895528) = {
    &nfs_code_4773024, &nfs_code_4772800, &nfs_code_4772816, &nfs_code_4772832,
    &nfs_code_4772848, &nfs_code_4772864, &nfs_code_4772880, &nfs_code_4772896,
    &nfs_code_4772912, &nfs_code_4772928, &nfs_code_4772944, &nfs_code_4772960,
    &nfs_code_4772976, &nfs_code_4772992, &nfs_code_4773008, &nfs_code_4802224,
    &nfs_code_4851328, &nfs_code_4837600, &nfs_code_4837664, &nfs_code_4837136,
    &nfs_code_4837152, &nfs_code_4837328, &nfs_code_4837856, &nfs_code_4837248,
    &nfs_code_4837824, &nfs_code_4837696, &nfs_code_4889872, &nfs_code_4837888,
    &nfs_code_4892368, &nfs_code_4837408
};

NFS_COPY_RDATA(0x00895908)
const Rdata_00895908 NFS_COPY_NAME(rdata_00895908) = {
    &nfs_code_4873520, &nfs_code_4802336, &nfs_code_4772816, &nfs_code_4815472,
    &nfs_code_4815408, &nfs_code_4772864, &nfs_code_4815760, &nfs_code_4772896,
    &nfs_code_4772912, &nfs_code_4772928, &nfs_code_4772944, &nfs_code_4772960,
    &nfs_code_4772976, &nfs_code_4772992, &nfs_code_4773008, &nfs_code_4802224,
    &nfs_code_4815392, &nfs_code_4802320, &nfs_code_4802304, &nfs_code_4817952,
    &nfs_code_4820288, &nfs_code_4772800, &nfs_code_4772816, &nfs_code_4820416,
    &nfs_code_4772848, &nfs_code_4772864, &nfs_code_4772880, &nfs_code_4772896,
    &nfs_code_4772912, &nfs_code_4772928, &nfs_code_4772944, &nfs_code_4772960,
    &nfs_code_4772976, &nfs_code_4772992, &nfs_code_4773008, &nfs_code_4802224,
    &nfs_code_4873568, &nfs_code_4820736, &nfs_code_4772816, &nfs_code_4772832,
    &nfs_code_4820768, &nfs_code_4772864, &nfs_code_4772880, &nfs_code_4772896,
    &nfs_code_4772912, &nfs_code_4772928, &nfs_code_4772944, &nfs_code_4772960,
    reinterpret_cast<NfsCodePtr>(&::nfs::anim::KeyedPoseClipSampler::Sample), &nfs_code_4772992, &nfs_code_4773008, &nfs_code_4802224,
    &nfs_code_4820752, &nfs_code_4802320, &nfs_code_4802304
};

NFS_COPY_CODE(4519680);

NFS_COPY_RDATA(0x008938E0)
const Rdata_008938E0 NFS_COPY_NAME(animationDirectoryPoolDescriptor) = {
    0.000001, "WorldAnimInstanceEntry_SlotPool"
};
NFS_COPY_ALIAS(rdata_008938E0, animationDirectoryPoolDescriptor, 0);

NFS_COPY_RDATA(0x00893AD0)
const Rdata_00893AD0 NFS_COPY_NAME(nisActivityNameAndTreeDispatch) = {
    "NISActivity", {reinterpret_cast<NfsCodePtr>(&::nfs::anim::AnimationTreeDefinition::DeleteEntry), &nfs_code_4519680}
};
NFS_COPY_ALIAS(rdata_00893AD0, nisActivityNameAndTreeDispatch, 0);

}  // namespace nfs::copy

namespace nfs::anim {

NFS_COPY_RDATA(0x0089373C)
const TollboothArmNames NFS_COPY_NAME(anim_tollbooth_arm_names) = {
    "EN_TollBoothArm_04", "EN_TollBoothArm_03", "EN_TollBoothArm_02", "EN_TollBoothArm_01",
};
NFS_COPY_ALIAS(rdata_0089373C, anim_tollbooth_arm_names, 0x0);
NFS_COPY_ALIAS(rdata_00893750, anim_tollbooth_arm_names, 0x14);
NFS_COPY_ALIAS(rdata_00893764, anim_tollbooth_arm_names, 0x28);
NFS_COPY_ALIAS(rdata_00893778, anim_tollbooth_arm_names, 0x3C);

}  // namespace nfs::anim
