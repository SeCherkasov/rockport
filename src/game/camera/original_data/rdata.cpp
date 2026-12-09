// .rdata: camera.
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

#define NFS_COPY_DEFINITIONS
#include "game/camera/original_data/split_scalar_operands.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/camera/actions/camera_action_motion.h"
#include "game/camera/actions/cd_action_drive.h"
#include "game/camera/controllers/cubiccameramover.h"

namespace nfs::copy {

// Physical remnants belong to the removed run, not to the live EH object.
template <typename T, unsigned N>
struct __attribute__((packed)) RdataWithRemovedTail {
    T payload;
    uint8_t removed_tail[N];
};

// Keep the original 36-byte slot and its four padding bytes in the data image.


NFS_COPY_CODE(8824064);
NFS_COPY_REF(rdata_008CC440);
// Restore 12 physical bytes after the removed run at 0x008CC464 (1432 original bytes).
using Group_008CC440WithTail = RdataWithRemovedTail<Rdata_008CC440, 12>;
static_assert(sizeof(Group_008CC440WithTail) == sizeof(Rdata_008CC440) + 12);
static_assert(offsetof(Group_008CC440WithTail, payload) == 0);

NFS_COPY_RDATA(0x008CC440)
const Group_008CC440WithTail NFS_COPY_NAME(group_008CC440_with_tail) = {{
    -1, nfs_code_8824064, 0x19930520u, 1,
    rdata_008CC440_ref, 0, {}
}, {}};
NFS_COPY_ALIAS(rdata_008CC440, group_008CC440_with_tail, 0);

NFS_COPY_CODE(8826144);
NFS_COPY_REF(rdata_008CCB1C);
NFS_COPY_RDATA(0x008CCB1C)
const Rdata_008CCB1C NFS_COPY_NAME(rdata_008CCB1C) = {
    -1, nfs_code_8826144, 0x19930520u, 1,
    rdata_008CCB1C_ref, 0, {}
};


NFS_COPY_CODE(8825952); // 0x0086AC60: 485B00 allocation cleanup.
NFS_COPY_REF(rdata_008CCA44);
// Restore 4 physical bytes after the removed run at 0x008CCA68 (180 original bytes).
using Group_008CCA44WithTail = RdataWithRemovedTail<Rdata_008CCA44, 4>;
static_assert(sizeof(Group_008CCA44WithTail) == sizeof(Rdata_008CCA44) + 4);

NFS_COPY_RDATA(0x008CCA44)
const Group_008CCA44WithTail NFS_COPY_NAME(group_008CCA44_with_tail) = {{
    -1, nfs_code_8825952, 0x19930520u, 1,
    rdata_008CCA44_ref, 0, {}
}, {}};
NFS_COPY_ALIAS(rdata_008CCA44, group_008CCA44_with_tail, 0);

NFS_COPY_CODE(4620320);
NFS_COPY_CODE(4622320);
NFS_COPY_CODE(4622336);
NFS_COPY_CODE(4622400);
NFS_COPY_CODE(4623072);
NFS_COPY_CODE(4623280);
NFS_COPY_CODE(4631184);
NFS_COPY_CODE(4632464);
NFS_COPY_CODE(4632768);
NFS_COPY_CODE(4634160);
NFS_COPY_CODE(4634416);
NFS_COPY_CODE(4635360);
NFS_COPY_CODE(4648800);
NFS_COPY_CODE(4648880);
NFS_COPY_CODE(4655472);
NFS_COPY_CODE(4655488);
NFS_COPY_CODE(4655504);
NFS_COPY_CODE(4655520);
NFS_COPY_CODE(4655536);
NFS_COPY_CODE(4655552);
NFS_COPY_CODE(4655568);
NFS_COPY_CODE(4655584);
NFS_COPY_CODE(4655600);
NFS_COPY_CODE(4655616);
NFS_COPY_CODE(4669856);
NFS_COPY_CODE(4669872);
NFS_COPY_CODE(4669904);
NFS_COPY_CODE(4669920);
NFS_COPY_CODE(4670624);
NFS_COPY_CODE(4673872);
NFS_COPY_CODE(4673888);
NFS_COPY_CODE(4678352);
NFS_COPY_CODE(4682928);
NFS_COPY_CODE(4683200);
NFS_COPY_CODE(4696192);
NFS_COPY_CODE(4696512);
NFS_COPY_CODE(4696576);
NFS_COPY_CODE(4696800);
NFS_COPY_CODE(4697392);
NFS_COPY_CODE(4697760);
NFS_COPY_CODE(4698032);
NFS_COPY_CODE(4698064);
NFS_COPY_CODE(4698768);
NFS_COPY_CODE(4700080);
NFS_COPY_CODE(4700096);
NFS_COPY_CODE(4700112);
NFS_COPY_CODE(4700128);
NFS_COPY_CODE(4700256);
NFS_COPY_CODE(4700272);
NFS_COPY_CODE(4700288);
NFS_COPY_CODE(4700304);
NFS_COPY_CODE(4705648);
NFS_COPY_CODE(4707264);
NFS_COPY_CODE(4709936);
NFS_COPY_CODE(4710800);
NFS_COPY_CODE(4721232);
NFS_COPY_CODE(4721296);
NFS_COPY_CODE(4725440);
NFS_COPY_CODE(4725568);
NFS_COPY_CODE(4725648);
NFS_COPY_CODE(4725664);
NFS_COPY_CODE(4725680);
NFS_COPY_CODE(4725696);
NFS_COPY_CODE(4730560);
NFS_COPY_CODE(4735072);
NFS_COPY_CODE(4736656);

NFS_COPY_RDATA(0x008945B4)
const Rdata_008945B4 NFS_COPY_NAME(rdata_008945B4) = {
    0.15f, {0x3f000000u, 0x3e800000u, 0x3fc00000u, 0x3f800000u}
};

NFS_COPY_RDATA(0x008945C8)
const Group_008945C8 NFS_COPY_NAME(group_008945C8) = {
    {
        40.0f,
        {
            0x42a00000u, 0x40490fdbu, 0x00000000u, 0x54442d18u, 0x400921fbu,
            0x42820000u
        },
        {}
    },
    {{0x70, 0x41}, 0.7f, 3.0f, "333\?", {0x00, 0x00, 0x3e}, 0x3f000000u}
};
NFS_COPY_ALIAS(rdata_008945C8, group_008945C8, 0);
NFS_COPY_ALIAS(rdata_008945E6, group_008945C8, 30);

NFS_COPY_RDATA(0x00894604)
const Rdata_00894604 NFS_COPY_NAME(rdata_00894604) = {0.9f, 0x400ccccdu};

NFS_COPY_RDATA(0x0089460C)
const float NFS_COPY_NAME(rdata_0089460C) = 0.85f;

NFS_COPY_RDATA(0x00894610)
const float NFS_COPY_NAME(rdata_00894610) = 0.8f;

NFS_COPY_RDATA(0x00894648)
const Rdata_00894648 NFS_COPY_NAME(rdata_00894648) = {
    0.75f, {0x40200000u, 0x3f000000u, 0x40400000u}
};

NFS_COPY_RDATA(0x00894658)
const Rdata_00894658 NFS_COPY_NAME(rdata_00894658) = {2.5f, 1.8f};

NFS_COPY_RDATA(0x00894660)
const Rdata_00894660 NFS_COPY_NAME(rdata_00894660) = {
    25.0f, 15.0f, 2.0f, 4.0f, 2.0f, 5.0f
};

NFS_COPY_RDATA(0x008946A4)
const Rdata_008946A4 NFS_COPY_NAME(rdata_008946A4) = {
    500.0f,
    {
        0x3e800000u, 0x41f00000u, 0x3fc00000u, 0x0dd41450u, 0x3f800000u,
        0x3f800000u, 0x3f800000u, 0x3f800000u, 0x3e800000u, 0x40600000u,
        0x3f000000u, 0xbf19999au, 0x3e800000u
    }
};

NFS_COPY_RDATA(0x008946DC)
const Group_008946DC NFS_COPY_NAME(group_008946DC) = {
    {50.0f, {0x40000000u, 0x3f4ccccdu}, {0x66, 0x66, 0xa6}},
    {
        "\?fff\?", {0x00, 0x80, 0x3f},
        {
            0x428e0000u, 0xbf800000u, 0x457a0000u, 0x41f00000u, 0x42c80000u,
            0x43fa0000u, 0x447a0000u, 0x3dcccccdu
        }
    }
};
NFS_COPY_ALIAS(rdata_008946DC, group_008946DC, 0);
NFS_COPY_ALIAS(rdata_008946EB, group_008946DC, 15);

NFS_COPY_RDATA(0x00894714)
const Group_00894714 NFS_COPY_NAME(group_00894714) = {
    {{0.5f, 1.3f, 1.0f, 1.5f}, {0x00, 0x00, 0x80}},
    {0x40, 0x3f666666u, 4.0f, 0x3f000000u, {}},
    {"@33S@33S@33S@", {}, 0x00000000u}
};
NFS_COPY_ALIAS(rdata_00894714, group_00894714, 0);
NFS_COPY_ALIAS(rdata_00894727, group_00894714, 19);
NFS_COPY_ALIAS(rdata_00894737, group_00894714, 35);

NFS_COPY_RDATA(0x0089474C)
const Rdata_0089474C NFS_COPY_NAME(rdata_0089474C) = {
    0x3f99999au, 0xc0800000u, 0x3f99999au
};

NFS_COPY_RDATA(0x00894758)
const Rdata_00894758 NFS_COPY_NAME(rdata_00894758) = {
    0x00000000u, 0x00000000u, 0x00000000u
};

NFS_COPY_RDATA(0x00894764)
const Rdata_00894764 NFS_COPY_NAME(rdata_00894764) = {
    0xbe4ccccdu, 0xbe4ccccdu, 0x3f800000u
};

NFS_COPY_RDATA(0x00894780)
const Rdata_00894780 NFS_COPY_NAME(rdata_00894780) = {
    6.27f, {0x40f00000u, 0x3ed70a3du, 0x40400000u, 0x40400000u}, {},
    {0x40c8a3d7u, 0x40f00000u}
};

NFS_COPY_RDATA(0x008947B0)
const Rdata_008947B0 NFS_COPY_NAME(rdata_008947B0) = {
    2.25f, {0x3e800000u, 0x00000000u, 0x3ed70a3du}
};

NFS_COPY_RDATA(0x008947C0)
const float NFS_COPY_NAME(rdata_008947C0) = 1.275f;

NFS_COPY_RDATA(0x008947C4)
const Group_008947C4 NFS_COPY_NAME(group_008947C4) = {
    {0.765f, {0x0a, 0xd7}},
    {
        "C\?333\?333\?333\?", {},
        {0x428f0ac0u, 0x41a00000u, 0x3f800000u, 0x3f800000u}
    }
};
NFS_COPY_ALIAS(rdata_008947C4, group_008947C4, 0);
NFS_COPY_ALIAS(rdata_008947CA, group_008947C4, 6);

NFS_COPY_RDATA(0x008947EC)
const float NFS_COPY_NAME(rdata_008947EC) = 0.125f;

NFS_COPY_RDATA(0x008947F0)
const float NFS_COPY_NAME(rdata_008947F0) = 110.0f;

NFS_COPY_RDATA(0x008947F4)
const float NFS_COPY_NAME(rdata_008947F4) = 94.5f;

NFS_COPY_RDATA(0x008947F8)
const float NFS_COPY_NAME(rdata_008947F8) = 6.65f;

NFS_COPY_RDATA(0x008947FC)
const Rdata_008947FC NFS_COPY_NAME(rdata_008947FC) = {
    4.65f, {}, {0x3f400000u, 0x00000000u, 0x42340000u, 0x3f0e147bu, 0x42b40000u}
};

NFS_COPY_RDATA(0x0089490C)
const Rdata_0089490C NFS_COPY_NAME(rdata_0089490C) = {"BLACK_FADE_OUT.fng", {}};

NFS_COPY_RDATA(0x00894920)
const Rdata_00894920 NFS_COPY_NAME(rdata_00894920) = {"FLASHERS.fng", {}};

NFS_COPY_RDATA(0x00894930)
const Rdata_00894930 NFS_COPY_NAME(rdata_00894930) = {"<NONE>", {}};

NFS_COPY_RDATA(0x00894B6C)
const Rdata_00894B6C NFS_COPY_NAME(rdata_00894B6C) = {"Uknown", {}};

NFS_COPY_RDATA(0x00894C18)
const float NFS_COPY_NAME(rdata_00894C18) = 4.5f;

NFS_COPY_RDATA(0x00894C70)
const Rdata_00894C70 NFS_COPY_NAME(rdata_00894C70) = {
    "CDActionShowcase", 0x00, 0x00, 0x00
};

NFS_COPY_RDATA(0x00894CC8)
const Rdata_00894CC8 NFS_COPY_NAME(rdata_00894CC8) = {
    &nfs_code_4623280, &nfs_code_4696576, &nfs_code_4707264, &nfs_code_4622320,
    &nfs_code_4669920, &nfs_code_4669856, &nfs_code_4655504, &nfs_code_4669872,
    reinterpret_cast<NfsCodePtr>(&::nfs::camera::CubicCameraMover::RequestPovTypeEntry), reinterpret_cast<NfsCodePtr>(&::nfs::camera::CubicCameraMover::OutsidePovEntry), reinterpret_cast<NfsCodePtr>(&::nfs::camera::CubicCameraMover::RenderCarPovEntry), &nfs_code_4632464,
    &nfs_code_4669904, &nfs_code_4632768, &nfs_code_4622336, &nfs_code_4622400,
    reinterpret_cast<NfsCodePtr>(&::nfs::camera::CubicCameraMover::InCarPovEntry), &nfs_code_4620320, &nfs_code_4623280, &nfs_code_4696800,
    &nfs_code_4709936, &nfs_code_4622320, &nfs_code_4670624, &nfs_code_4655488,
    &nfs_code_4655504, &nfs_code_4655520, &nfs_code_4655536, &nfs_code_4655552,
    &nfs_code_4655568, &nfs_code_4623072, &nfs_code_4655584, &nfs_code_4655600,
    &nfs_code_4622336, &nfs_code_4622400, &nfs_code_4655616, &nfs_code_4634160
};

NFS_COPY_RDATA(0x00894D60)
const Rdata_00894D60 NFS_COPY_NAME(rdata_00894D60) = {
    &nfs_code_4623280, &nfs_code_4697392, &nfs_code_4710800, &nfs_code_4622320,
    &nfs_code_4673872, &nfs_code_4655488, &nfs_code_4655504, &nfs_code_4655520,
    &nfs_code_4655536, &nfs_code_4655552, &nfs_code_4673888, &nfs_code_4623072,
    &nfs_code_4655584, &nfs_code_4655600, &nfs_code_4622336, &nfs_code_4622400,
    &nfs_code_4655616, &nfs_code_4634416, &nfs_code_4623280, &nfs_code_4697760,
    &nfs_code_4678352, &nfs_code_4622320, &nfs_code_4655472, &nfs_code_4655488,
    &nfs_code_4655504, &nfs_code_4655520, &nfs_code_4655536, &nfs_code_4655552,
    &nfs_code_4655568, &nfs_code_4623072, &nfs_code_4655584, &nfs_code_4655600,
    &nfs_code_4622336, &nfs_code_4622400, &nfs_code_4655616, &nfs_code_4620320
};

NFS_COPY_RDATA(0x00894DF0)
const Rdata_00894DF0 NFS_COPY_NAME(rdata_00894DF0) = {
    12000.0f, "DebugWorld", {}
};

NFS_COPY_RDATA(0x00894EDC)
const float NFS_COPY_NAME(rdata_00894EDC) = 3.1415925f;

NFS_COPY_RDATA(0x00894EE0)
const Rdata_00894EE0 NFS_COPY_NAME(rdata_00894EE0) = {
    &nfs_code_4623280, &nfs_code_4698032, &nfs_code_4682928, &nfs_code_4622320,
    &nfs_code_4655472, &nfs_code_4655488, &nfs_code_4655504, &nfs_code_4655520,
    &nfs_code_4655536, &nfs_code_4655552, &nfs_code_4655568, &nfs_code_4623072,
    &nfs_code_4655584, &nfs_code_4635360, &nfs_code_4622336, &nfs_code_4622400,
    &nfs_code_4655616, &nfs_code_4620320, &nfs_code_4623280, &nfs_code_4698064,
    &nfs_code_4683200, &nfs_code_4622320, &nfs_code_4655472, &nfs_code_4655488,
    &nfs_code_4655504, &nfs_code_4655520, &nfs_code_4655536, &nfs_code_4655552,
    &nfs_code_4655568, &nfs_code_4623072, &nfs_code_4655584, &nfs_code_4655600,
    &nfs_code_4622336, &nfs_code_4622400, &nfs_code_4655616, &nfs_code_4620320,
    &nfs_code_4623280, &nfs_code_4698768, &nfs_code_4730560, &nfs_code_4622320,
    &nfs_code_4655472, &nfs_code_4655488, &nfs_code_4655504, &nfs_code_4655520,
    &nfs_code_4655536, &nfs_code_4655552, &nfs_code_4655568, &nfs_code_4623072,
    &nfs_code_4655584, &nfs_code_4655600, &nfs_code_4622336, &nfs_code_4622400,
    &nfs_code_4655616, &nfs_code_4620320
};

NFS_COPY_RDATA(0x00894FC0)
const Rdata_00894FC0 NFS_COPY_NAME(rdata_00894FC0) = {"clip", {}, 0x00};

NFS_COPY_RDATA(0x00894FC8)
const Rdata_00894FC8 NFS_COPY_NAME(rdata_00894FC8) = {
    "replay", 0x00, 0x00564d46u
};

NFS_COPY_RDATA(0x00894FD4)
const Rdata_00894FD4 NFS_COPY_NAME(rdata_00894FD4) = {"ICECut%d", {}};

NFS_COPY_RDATA(0x00894FE0)
const Rdata_00894FE0 NFS_COPY_NAME(rdata_00894FE0) = {"ICEEnd", {}};

NFS_COPY_RDATA(0x00894FFC)
const Rdata_00894FFC NFS_COPY_NAME(rdata_00894FFC) = {
    "CDActionTrackCop", 0x00, 0x00, 0x00
};

NFS_COPY_RDATA(0x00895010)
const float NFS_COPY_NAME(rdata_00895010) = 3.1f;

NFS_COPY_RDATA(0x00895014)
const float NFS_COPY_NAME(rdata_00895014) = 20.1f;

NFS_COPY_RDATA(0x00895028)
const Rdata_00895028 NFS_COPY_NAME(rdata_00895028) = {
    &nfs_code_4721232, &nfs_code_4700112, &nfs_code_4700128, &nfs_code_4700080,
    &nfs_code_4700096, &nfs_code_4648800, &nfs_code_4721296, &nfs_code_4700288,
    &nfs_code_4700304, &nfs_code_4700256, &nfs_code_4700272, &nfs_code_4648880
};

NFS_COPY_RDATA(0x00895078)
const float NFS_COPY_NAME(rdata_00895078) = 0.014084507f;

NFS_COPY_RDATA(0x008950C0)
const Rdata_008950C0 NFS_COPY_NAME(rdata_008950C0) = {0.866f, "....", {}};

NFS_COPY_RDATA(0x00895104)
const Rdata_00895104 NFS_COPY_NAME(rdata_00895104) = {
    "CameraAI", {}, &nfs_code_4735072
};

NFS_COPY_RDATA(0x00895238)
const Rdata_00895238 NFS_COPY_NAME(rdata_00895238) = {
    &nfs_code_4705648, &nfs_code_4725696, &nfs_code_4725680, &nfs_code_4696192,
    &nfs_code_4736656, &nfs_code_4696512, &nfs_code_4631184, &nfs_code_4725440,
    &nfs_code_4725568, &nfs_code_4725648, &nfs_code_4725664
};

NFS_COPY_RDATA(0x00895264)
const Rdata_00895264 NFS_COPY_NAME(rdata_00895264) = {
    "CDActionDebugWatchCar", 0x00, 0x00
};

NFS_COPY_RDATA(0x00895288)
const float NFS_COPY_NAME(rdata_00895288) = -0.9f;

NFS_COPY_RDATA(0x00895290)
const float NFS_COPY_NAME(rdata_00895290) = 0.00125f;

NFS_COPY_RDATA(0x00895294)
const float NFS_COPY_NAME(rdata_00895294) = 1.382f;

NFS_COPY_RDATA(0x008CC0C0)
const Group_008CC0C0 NFS_COPY_NAME(group_008CC0C0) = {{}};

NFS_COPY_RDATA(0x008CC234)
const Group_008CC234 NFS_COPY_NAME(group_008CC234) = {{}};

NFS_COPY_RDATA(0x008CC258)
const Group_008CC258 NFS_COPY_NAME(group_008CC258) = {{}};

NFS_COPY_RDATA(0x008CC294)
const Group_008CC294 NFS_COPY_NAME(group_008CC294) = {{}};

NFS_COPY_RDATA(0x008CC2B8)
const Group_008CC2B8 NFS_COPY_NAME(group_008CC2B8) = {{}};

NFS_COPY_RDATA(0x008CC55C)
const Group_008CC55C NFS_COPY_NAME(group_008CC55C) = {{}};

NFS_COPY_RDATA(0x008CC580)
const Group_008CC580 NFS_COPY_NAME(group_008CC580) = {{}};

NFS_COPY_RDATA(0x008CC5BC)
const Group_008CC5BC NFS_COPY_NAME(group_008CC5BC) = {{}};

NFS_COPY_RDATA(0x008CC5E0)
const Group_008CC5E0 NFS_COPY_NAME(group_008CC5E0) = {{}};

NFS_COPY_RDATA(0x008CC61C)
const Group_008CC61C NFS_COPY_NAME(group_008CC61C) = {{}};

NFS_COPY_RDATA(0x008CC67C)
const Group_008CC67C NFS_COPY_NAME(group_008CC67C) = {{}};

NFS_COPY_CODE(4630080);
NFS_COPY_CODE(4630096);
NFS_COPY_CODE(4630224);
NFS_COPY_CODE(4630336);
NFS_COPY_CODE(4630352);
NFS_COPY_CODE(4630368);
NFS_COPY_CODE(4630432);
NFS_COPY_CODE(4630448);
NFS_COPY_CODE(4630464);
NFS_COPY_CODE(4630528);
NFS_COPY_CODE(4630544);
NFS_COPY_CODE(4630560);
NFS_COPY_CODE(4630624);
NFS_COPY_CODE(4630640);
NFS_COPY_CODE(4631072);
NFS_COPY_CODE(4631088);
NFS_COPY_CODE(4631104);
NFS_COPY_CODE(4662272);
NFS_COPY_CODE(4663104);
NFS_COPY_CODE(4665808);
NFS_COPY_CODE(4665952);
NFS_COPY_CODE(4666352);
NFS_COPY_CODE(4666640);
NFS_COPY_CODE(4666720);
NFS_COPY_CODE(4667120);
NFS_COPY_CODE(4667408);
NFS_COPY_CODE(4667712);
NFS_COPY_CODE(4667840);
NFS_COPY_CODE(4667872);
NFS_COPY_CODE(4667888);
NFS_COPY_CODE(4667904);
NFS_COPY_CODE(4667920);
NFS_COPY_CODE(4667936);
NFS_COPY_CODE(4667952);
NFS_COPY_CODE(4667968);
NFS_COPY_CODE(4668336);
NFS_COPY_CODE(4668928);
NFS_COPY_CODE(4669056);
NFS_COPY_CODE(4669168);
NFS_COPY_CODE(4669184);
NFS_COPY_CODE(4669200);
NFS_COPY_CODE(4669216);
NFS_COPY_CODE(4669232);
NFS_COPY_CODE(4669248);
NFS_COPY_CODE(4669264);
NFS_COPY_CODE(4679280);
NFS_COPY_CODE(4679312);
NFS_COPY_CODE(4680160);
NFS_COPY_CODE(4696096);
NFS_COPY_CODE(4696144);
NFS_COPY_CODE(4697792);
NFS_COPY_CODE(4697824);
NFS_COPY_CODE(4697856);
NFS_COPY_CODE(4705520);
NFS_COPY_CODE(4712368);
NFS_COPY_CODE(4721856);
NFS_COPY_CODE(4722544);
NFS_COPY_CODE(4722704);
NFS_COPY_CODE(4723024);
NFS_COPY_CODE(4723152);
NFS_COPY_CODE(4723184);
NFS_COPY_CODE(4723200);
NFS_COPY_CODE(4723248);
NFS_COPY_CODE(4723264);
NFS_COPY_CODE(4723280);
NFS_COPY_CODE(4723296);
NFS_COPY_CODE(4723312);
NFS_COPY_CODE(4723568);
NFS_COPY_CODE(4723696);
NFS_COPY_CODE(4723728);
NFS_COPY_CODE(4723744);
NFS_COPY_CODE(4723760);
NFS_COPY_CODE(4723776);
NFS_COPY_CODE(4723792);
NFS_COPY_CODE(4723808);
NFS_COPY_CODE(4723824);
NFS_COPY_CODE(4724080);
NFS_COPY_CODE(4724208);
NFS_COPY_CODE(4724240);
NFS_COPY_CODE(4724256);
NFS_COPY_CODE(4724272);
NFS_COPY_CODE(4724288);
NFS_COPY_CODE(4724304);
NFS_COPY_CODE(4724320);
NFS_COPY_CODE(4724336);
NFS_COPY_CODE(4724752);
NFS_COPY_CODE(4724880);
NFS_COPY_CODE(4724992);
NFS_COPY_CODE(4725008);
NFS_COPY_CODE(4725024);
NFS_COPY_CODE(4734928);
NFS_COPY_CODE(4735264);
NFS_COPY_CODE(4735344);
NFS_COPY_CODE(4735392);
NFS_COPY_CODE(4735552);
NFS_COPY_CODE(4735600);
NFS_COPY_CODE(4737840);
NFS_COPY_CODE(8147456);

// Camera action, mover and controller interfaces.
NFS_COPY_RDATA(0x00894C34)
const Rdata_00894C34 NFS_COPY_NAME(rdata_00894C34) = {
    2.75f,
    {
        &nfs_code_4667952, &nfs_code_4630528, &nfs_code_4630544,
        &nfs_code_4667904, &nfs_code_4667920, &nfs_code_4667968,
        &nfs_code_4667936, &nfs_code_4696096, &nfs_code_4668336,
        &nfs_code_4630560, &nfs_code_4667712, &nfs_code_4667840,
        &nfs_code_4667872, &nfs_code_4667888
    }
};

NFS_COPY_RDATA(0x00894C84)
const Rdata_00894C84 NFS_COPY_NAME(rdata_00894C84) = {
    &nfs_code_4669248, &nfs_code_4631072, &nfs_code_4631088, &nfs_code_4669200,
    &nfs_code_4669216, &nfs_code_4669264, &nfs_code_4669232, &nfs_code_4696144,
    &nfs_code_4735600, &nfs_code_4631104, &nfs_code_4668928, &nfs_code_4669056,
    &nfs_code_4669168, &nfs_code_4669184
};

NFS_COPY_RDATA(0x00894E00)
const Rdata_00894E00 NFS_COPY_NAME(rdata_00894E00) = {
    &nfs_code_4623280, &nfs_code_4697792, &nfs_code_4712368, &nfs_code_4622320,
    &nfs_code_4655472, &nfs_code_4655488, &nfs_code_4655504, &nfs_code_4655520,
    &nfs_code_4655536, &nfs_code_4655552, &nfs_code_4655568, &nfs_code_4623072,
    &nfs_code_4655584, &nfs_code_4655600, &nfs_code_4622336, &nfs_code_4622400,
    &nfs_code_4655616, &nfs_code_4620320, &nfs_code_4623280, &nfs_code_4697824,
    &nfs_code_4679312, &nfs_code_4622320, &nfs_code_4679280, &nfs_code_4655488,
    &nfs_code_4655504, &nfs_code_4655520, &nfs_code_4655536, &nfs_code_4655552,
    &nfs_code_4655568, &nfs_code_4623072, &nfs_code_4655584, &nfs_code_4655600,
    &nfs_code_4622336, &nfs_code_4622400, &nfs_code_4655616, &nfs_code_4620320,
    &nfs_code_4623280, &nfs_code_4697856, &nfs_code_4680160, &nfs_code_4622320,
    &nfs_code_4655472, &nfs_code_4655488, &nfs_code_4655504, &nfs_code_4655520,
    &nfs_code_4655536, &nfs_code_4655552, &nfs_code_4655568, &nfs_code_4623072,
    &nfs_code_4655584, &nfs_code_4655600, &nfs_code_4622336, &nfs_code_4622400,
    &nfs_code_4655616, &nfs_code_4620320
};

NFS_COPY_RDATA(0x008950CC)
const Rdata_008950CC NFS_COPY_NAME(rdata_008950CC) = {
    &nfs_code_4722544, &nfs_code_4700112, &nfs_code_4700128, &nfs_code_4700080,
    &nfs_code_4700096, &nfs_code_4648800, &nfs_code_4734928, &nfs_code_4700288,
    &nfs_code_4700304, &nfs_code_4700256, &nfs_code_4700272, &nfs_code_4648880,
    &nfs_code_4721856, &nfs_code_8147456
};

NFS_COPY_RDATA(0x00895120)
const Rdata_00895120 NFS_COPY_NAME(rdata_00895120) = {
    &nfs_code_8147456, &nfs_code_4722704, &nfs_code_4665808, &nfs_code_4723312,
    reinterpret_cast<NfsCodePtr>(&::nfs::camera::CameraActionMotionState::AccumulateEntry), &nfs_code_4723296, &nfs_code_4630080, &nfs_code_4630096,
    &nfs_code_4723248, &nfs_code_4723264, &nfs_code_4662272, &nfs_code_4723280,
    reinterpret_cast<NfsCodePtr>(&::nfs::camera::CDActionDrive::Delete), &nfs_code_4663104, &nfs_code_4630224, &nfs_code_4723024,
    &nfs_code_4723152, &nfs_code_4723184, &nfs_code_4723200, &nfs_code_4666640,
    &nfs_code_4723824, &nfs_code_4723808, &nfs_code_4630336, &nfs_code_4630352,
    &nfs_code_4723760, &nfs_code_4723776, &nfs_code_4665952, &nfs_code_4723792,
    &nfs_code_4735344, &nfs_code_4666352, &nfs_code_4630368, &nfs_code_4723568,
    &nfs_code_4723696, &nfs_code_4723728, &nfs_code_4723744, &nfs_code_4667408,
    &nfs_code_4724336, &nfs_code_4724320, &nfs_code_4630432, &nfs_code_4630448,
    &nfs_code_4724272, &nfs_code_4724288, &nfs_code_4666720, &nfs_code_4724304,
    &nfs_code_4735392, &nfs_code_4667120, &nfs_code_4630464, &nfs_code_4724080,
    &nfs_code_4724208, &nfs_code_4724240, &nfs_code_4724256
};

NFS_COPY_RDATA(0x00895204)
const Rdata_00895204 NFS_COPY_NAME(rdata_00895204) = {
    &nfs_code_4705520, &nfs_code_4725024, &nfs_code_4735552, &nfs_code_4630640,
    &nfs_code_4630624, &nfs_code_4724752, &nfs_code_4724880, &nfs_code_4724992,
    &nfs_code_4725008
};

NFS_COPY_RDATA(0x00895298)
const Rdata_00895298 NFS_COPY_NAME(rdata_00895298) = {
    1.618f,
    {
        &nfs_code_4735264, &nfs_code_4700112, &nfs_code_4700128,
        &nfs_code_4700080, &nfs_code_4700096, &nfs_code_4648800,
        &nfs_code_4737840, &nfs_code_4700288, &nfs_code_4700304,
        &nfs_code_4700256, &nfs_code_4700272, &nfs_code_4648880
    }
};

// Debug camera action name.
NFS_COPY_RDATA(0x00895228)
const Rdata_00895228 NFS_COPY_NAME(rdata_00895228) = {
    "CDActionDebug", 0x00, 0x00
};

// Camera actions and their message port.
NFS_COPY_RDATA(0x00894C1C)
const Rdata_00894C1C NFS_COPY_NAME(rdata_00894C1C) = {
    24.9f, "CDActionDrive", 0x00, 0x00
};

NFS_COPY_RDATA(0x00894CBC)
const Rdata_00894CBC NFS_COPY_NAME(rdata_00894CBC) = "CDActionIce";

NFS_COPY_RDATA(0x00894FE8)
const Rdata_00894FE8 NFS_COPY_NAME(rdata_00894FE8) = {
    "CDActionTrackCar", 0x00, 0x00, 0x00
};

NFS_COPY_RDATA(0x00895310)
const Rdata_00895310 NFS_COPY_NAME(rdata_00895310) = {"CameraMessagePort", {}};

static_assert(sizeof(Group_00894820) == 0xD8);
static_assert(offsetof(Group_00894820, rdata_008948DF) == 0xBF);
NFS_COPY_RDATA(0x00894820)
const Group_00894820 NFS_COPY_NAME(cameraMotionAndOverlayDescriptor) = {
    {
        5.0f, 0x42b40000u, {},
        {
            0x358637bdu, 0x3a83126fu, 0x3dcccccdu, 0x3f800000u, 0x3faa3d71u,
            0x41400000u, 0x3d088889u, 0x00000000u, 0x45027000u, 0x453ab000u,
            0x43120000u, 0x00000037u, 0x43ea0000u, 0x458d7800u, 0x43670000u,
            0x00000000u, 0x450d0000u, 0x45231000u, 0x43040000u, 0x00000041u,
            0x42820000u, 0x454e9000u, 0x433c0000u, 0x00000000u, 0x449d2000u,
            0x454cc000u, 0x434c0000u, 0x0000002du, 0x4523f000u, 0x440d0000u,
            0x42840000u, 0x00000000u, 0x41500000u, 0x454ef000u, 0x43400000u,
            0x000000b4u, 0x3f800000u, 0x40a00000u, 0x3f800000u, 0x3f800000u,
            0x3f800000u, 0x3f800000u, 0x41200000u
        },
        {0xcd, 0xcc, 0xcc}
    },
    {"=BLACK_BACKGROUND.fng", {}}
};
NFS_COPY_ALIAS(rdata_00894820, cameraMotionAndOverlayDescriptor, 0);
NFS_COPY_ALIAS(rdata_008948DF, cameraMotionAndOverlayDescriptor, 191);
NFS_COPY_ALIAS(group_00894820, cameraMotionAndOverlayDescriptor, 0);

NFS_COPY_RDATA(0x008A89E4)
const float NFS_COPY_NAME(cameraFloat0p4Lower) = 0.39999998f;
NFS_COPY_ALIAS(rdata_008A89E4, cameraFloat0p4Lower, 0);

using IceTrackNameFormatStorage = char[12];
NFS_COPY_RDATA(0x0089501C)
const IceTrackNameFormatStorage NFS_COPY_NAME(iceTrackNameFormat) = "Track %d";

}  // namespace nfs::copy
