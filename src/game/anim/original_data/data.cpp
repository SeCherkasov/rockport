// .data: anim.
//
// The original's .data, one definition per object of the `make
// globals` map, at the place the linker gives it: every object is in its
// own subsection `.odata$0x<address>`, which cmake/win32_layout.ld
// concatenates sorted by name, that is by the original's address, each
// aligned to four as the original laid them out. The symbol is the
// object's label: `nfs_data_N` resolves to it (tools/nfsre/datanames.py),
// and `make datasrc` compares the built executable with the original image
// object by object, a pointer by what it points at. `field_XX` has a type
// the original's own reads prove (tools/nfsre/datatypes.py); `unk_XX` is a
// word or byte nothing proves a type for. Only the self-boot executable
// builds this file: the ASI module reads the same bytes inside speed.exe.

#define NFS_COPY_DEFINITIONS
#include "game/anim/blending/reverse_sample_policy.h"
#include "game/anim/original_data/objects.h"
#include "game/anim/resources/animation_library_allocators.h"
#include "game/anim/resources/scene_resource_state.h"
#include "game/anim/character_entity/bone_marker_table.h"
#include "game/anim/world_scene/animation_origin.h"
#include "game/anim/legacy/canimplayer.h"

namespace nfs::anim {
NFS_COPY_DATA(0x0090DAC4)
constinit CAnimPlayer NFS_COPY_NAME(worldAnimationPlayer) = {};
NFS_COPY_ALIAS(data_0090DAC4, worldAnimationPlayer, 0);

NFS_COPY_CODE(4789072);
NFS_COPY_CODE(4789088);

NFS_COPY_DATA(0x008EE4D0)
constinit NfsCodePtr NFS_COPY_NAME(animationAllocationSlot) = &nfs_code_4789072;
NFS_COPY_ALIAS(data_008EE4D0, animationAllocationSlot, 0);

NFS_COPY_DATA(0x008EE4D4)
constinit AnimationReleaseSlot NFS_COPY_NAME(animationReleaseSlot) = {&nfs_code_4789088, 1u};
NFS_COPY_ALIAS(data_008EE4D4, animationReleaseSlot, 0);

NFS_COPY_DATA(0x008EC2C0)
BoneMarkerRows NFS_COPY_NAME(boneMarkerRows) = {
    {5, 9, {18, 28, 30}},
    {5, 8, {15, 21, 30}},
    {4, 8, {15, 21, 28}},
    {4, 8, {15, 21, 28}}
};
}

NFS_COPY_ALIAS(data_008EC2C0, boneMarkerRows, 0x00);
NFS_COPY_ALIAS(data_008EC2C4, boneMarkerRows, 0x04);
NFS_COPY_ALIAS(data_008EC30C, boneMarkerRows, 0x4c);

namespace nfs::copy {

NFS_COPY_CODE(4851104);
NFS_COPY_REF(rdata_008961F8);

NFS_COPY_DATA(0x008EC210)
Data_008EC210 NFS_COPY_NAME(data_008EC210) = {25.0f, {}};

NFS_COPY_DATA(0x008EC278)
Data_008EC278 NFS_COPY_NAME(data_008EC278) = {"IntroNis07", {}};

NFS_COPY_DATA(0x008EC2A8)
float NFS_COPY_NAME(data_008EC2A8) = 0.08f;

NFS_COPY_DATA(0x008EC2AC)
uint32_t NFS_COPY_NAME(data_008EC2AC) = 0x00000001u;

NFS_COPY_DATA(0x008EC2B0)
uint32_t NFS_COPY_NAME(data_008EC2B0) = 0x00000001u;

NFS_COPY_DATA(0x008EC2B4)
uint32_t NFS_COPY_NAME(data_008EC2B4) = 0x00000001u;


NFS_COPY_DATA(0x008EE4DC)
uint32_t NFS_COPY_NAME(data_008EE4DC) = 0x00000002u;

NFS_COPY_DATA(0x008EE4E8)
Group_008EE4E8 NFS_COPY_NAME(group_008EE4E8) = {
    {0x0014, 0x0018, 0x0014, 0x001c, 0x002c, 0x0014, 0x0080, 0x001c, 0x0080},
    {{0x5c, 0x00}, {0x00240024u, 0x00240024u, 0x00180018u}, {0x14, 0x00}},
    {{0x30, 0x00}, {0x00300040u, 0x00300030u, 0x00180018u, 0x00000018u}}
};
NFS_COPY_ALIAS(data_008EE4E8, group_008EE4E8, 0);
NFS_COPY_ALIAS(data_008EE4FA, group_008EE4E8, 18);
NFS_COPY_ALIAS(data_008EE50A, group_008EE4E8, 34);

NFS_COPY_DATA(0x008EE51C)
Data_008EE51C NFS_COPY_NAME(data_008EE51C) = {
    &nfs_code_4851104, {0x00800000u, 0x7e800000u}
};

NFS_COPY_DATA(0x008EE540)
Data_008EE540 NFS_COPY_NAME(data_008EE540) = {
    0x00000000u, {}, rdata_008961F8_ref + 0x28
};

NFS_COPY_DATA(0x0090D9B0)
NfsPtr NFS_COPY_NAME(data_0090D9B0) = nullptr;

NFS_COPY_DATA(0x0090D9B4)
Data_0090D9B4 NFS_COPY_NAME(data_0090D9B4) = {0x00, {}};

NFS_COPY_DATA(0x0090D9DC)
Data_0090D9DC NFS_COPY_NAME(data_0090D9DC) = {nullptr, {}};

NFS_COPY_DATA(0x0090D9E8)
NfsPtr NFS_COPY_NAME(data_0090D9E8) = nullptr;

NFS_COPY_DATA(0x0090D9EC)
Data_0090D9EC NFS_COPY_NAME(data_0090D9EC) = {0x00, {}};

NFS_COPY_DATA(0x0090D9F0)
uint32_t NFS_COPY_NAME(data_0090D9F0) = 0x00000000u;

NFS_COPY_DATA(0x0090D9F4)
uint32_t NFS_COPY_NAME(data_0090D9F4) = 0x00000000u;

NFS_COPY_DATA(0x0090D9F8)
uint32_t NFS_COPY_NAME(data_0090D9F8) = 0x00000000u;

NFS_COPY_DATA(0x0090D9FC)
uint32_t NFS_COPY_NAME(data_0090D9FC) = 0x00000000u;

NFS_COPY_DATA(0x0090DA00)
uint32_t NFS_COPY_NAME(data_0090DA00) = 0x00000000u;

NFS_COPY_DATA(0x0090DA04)
uint32_t NFS_COPY_NAME(data_0090DA04) = 0x00000000u;

NFS_COPY_DATA(0x0090DA08)
uint32_t NFS_COPY_NAME(data_0090DA08) = 0x00000000u;

NFS_COPY_DATA(0x0090DA0C)
uint32_t NFS_COPY_NAME(data_0090DA0C) = 0x00000000u;

NFS_COPY_DATA(0x0090DA68)
NfsPtr NFS_COPY_NAME(data_0090DA68) = nullptr;

NFS_COPY_DATA(0x0090DA6C)
Data_0090DA6C NFS_COPY_NAME(data_0090DA6C) = {0x00, {}};

NFS_COPY_DATA(0x0090DA74)
Data_0090DA74 NFS_COPY_NAME(data_0090DA74) = {0x00, {}};

NFS_COPY_DATA(0x0090DA7C)
uint32_t NFS_COPY_NAME(data_0090DA7C) = 0x00000000u;

NFS_COPY_DATA(0x0090DA80)
NfsPtr NFS_COPY_NAME(data_0090DA80) = nullptr;

NFS_COPY_DATA(0x0090DA84)
Data_0090DA84 NFS_COPY_NAME(data_0090DA84) = {0x00, {}};

NFS_COPY_DATA(0x0090DA8C)
uint32_t NFS_COPY_NAME(data_0090DA8C) = 0x00000000u;

NFS_COPY_DATA(0x0090DA90)
uint32_t NFS_COPY_NAME(data_0090DA90) = 0x00000000u;

NFS_COPY_DATA(0x0090DA94)
uint32_t NFS_COPY_NAME(data_0090DA94) = 0x00000000u;

NFS_COPY_DATA(0x0090DA98)
Data_0090DA98 NFS_COPY_NAME(data_0090DA98) = {0x00000000u, {}};

struct AnimationOriginStorage {
    anim::AnimationOriginPosition position;
    unsigned char unk_0c[4];
};
static_assert(offsetof(AnimationOriginStorage, position) == 0);
static_assert(offsetof(anim::AnimationOriginPosition, yWord) == 0x04);
static_assert(offsetof(anim::AnimationOriginPosition, zWord) == 0x08);
static_assert(offsetof(AnimationOriginStorage, unk_0c) == 0x0c);
static_assert(sizeof(AnimationOriginStorage) == 0x10);

NFS_COPY_DATA(0x0090DAA0)
constinit AnimationOriginStorage NFS_COPY_NAME(animationOriginStorage){};

NFS_COPY_ALIAS(data_0090DAA0, animationOriginStorage, 0x00);
NFS_COPY_ALIAS(data_0090DAA4, animationOriginStorage, 0x04);
NFS_COPY_ALIAS(data_0090DAA8, animationOriginStorage, 0x08);

NFS_COPY_DATA(0x0090DABC)
Data_0090DABC NFS_COPY_NAME(data_0090DABC) = {0x00000000u, nullptr};

NFS_COPY_DATA(0x0090DAE0)
Data_0090DAE0 NFS_COPY_NAME(data_0090DAE0) = {nullptr, nullptr};

NFS_COPY_DATA(0x0090DAF0)
Data_0090DAF0 NFS_COPY_NAME(data_0090DAF0) = {nullptr, nullptr};

NFS_COPY_DATA(0x0090DAF8)
uint32_t NFS_COPY_NAME(data_0090DAF8) = 0x00000000u;

NFS_COPY_DATA(0x0090DB00)
Data_0090DB00 NFS_COPY_NAME(data_0090DB00) = {nullptr, nullptr};

NFS_COPY_DATA(0x0090DB24)
Data_0090DB24 NFS_COPY_NAME(data_0090DB24) = {0x00000000u, nullptr};

NFS_COPY_DATA(0x0090DCA0)
Data_0090DCA0 NFS_COPY_NAME(data_0090DCA0) = {0x00000000u, 0x00000000u};

NFS_COPY_DATA(0x0090DCA8)
uint32_t NFS_COPY_NAME(data_0090DCA8) = 0x00000000u;

NFS_COPY_DATA(0x0090DCAC)
uint32_t NFS_COPY_NAME(data_0090DCAC) = 0x00000000u;

NFS_COPY_DATA(0x0090DCB0)
Data_0090DCB0 NFS_COPY_NAME(data_0090DCB0) = {0x00000000u, {}};

NFS_COPY_DATA(0x0090D9D0)
constinit void* NFS_COPY_NAME(sceneChunk37070) = nullptr;
NFS_COPY_ALIAS(data_0090D9D0, sceneChunk37070, 0);

NFS_COPY_DATA(0x0090D9E4)
constinit void* NFS_COPY_NAME(sceneChunk37060) = nullptr;
NFS_COPY_ALIAS(data_0090D9E4, sceneChunk37060, 0);

NFS_COPY_DATA(0x0090DA10)
constinit anim::SceneLoadProgress NFS_COPY_NAME(sceneLoadProgress){};
NFS_COPY_ALIAS(data_0090DA10, sceneLoadProgress, 0);
NFS_COPY_ALIAS(data_0090DA14, sceneLoadProgress, 4);
NFS_COPY_ALIAS(data_0090DA18, sceneLoadProgress, 8);

NFS_COPY_DATA(0x0090DA1C)
constinit anim::SceneResourceArena NFS_COPY_NAME(sceneResourceArena){};
NFS_COPY_ALIAS(data_0090DA1C, sceneResourceArena, 0);
NFS_COPY_ALIAS(data_0090DA20, sceneResourceArena, 4);
NFS_COPY_ALIAS(data_0090DA24, sceneResourceArena, 8);

NFS_COPY_DATA(0x0090DB38)
constinit unsigned NFS_COPY_NAME(selectedSceneKey) = 0;
NFS_COPY_ALIAS(data_0090DB38, selectedSceneKey, 0);

NFS_COPY_DATA(0x0090DB3C)
constinit unsigned NFS_COPY_NAME(selectedSceneBands) = 0;
NFS_COPY_ALIAS(data_0090DB3C, selectedSceneBands, 0);

}  // namespace nfs::copy

namespace nfs::anim {

NFS_COPY_DATA(0x008EE4E4)
constinit ReverseSamplePolicy NFS_COPY_NAME(reverseSamplePolicy) = {1u, {}};
NFS_COPY_ALIAS(data_008EE4E4, reverseSamplePolicy, 0);

}  // namespace nfs::anim
