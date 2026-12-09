// .rdata: attrib.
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
#include "game/attrib/original_data/fog_sampling_coefficients.h"
#include "game/attrib/profiles/licensed_music_context_token.h"
#include "game/attrib/database/lua_array_argument_text.h"
#include "game/attrib/original_data/objects.h"
#include "game/attrib/keys/pursuit_stat_names.h"
#include "core/original_data/shared/objects.h"
#include "game/memory/allocation/attribute_allocators.h"

namespace nfs::copy {

NFS_COPY_RDATA(0x008AFB5C)
const float NFS_COPY_NAME(fogLowSampleScale) = 0.059683103f;

NFS_COPY_RDATA(0x008AFB58)
const float NFS_COPY_NAME(fogHighSampleScale) = 0.07957747f;
NFS_COPY_ALIAS(rdata_008AFB58, fogHighSampleScale, 0);
NFS_COPY_RDATA(0x00892FE8)
const Rdata_00892FE8 NFS_COPY_NAME(pursuitDurationName) = {"pursuit_length", 0x00};
NFS_COPY_ALIAS(rdata_00892FE8, pursuitDurationName, 0);

NFS_COPY_RDATA(0x00892EF0)
const Rdata_00892EF0 NFS_COPY_NAME(policeDestroyedName) = {"cops_destroyed", 0x00};
NFS_COPY_ALIAS(rdata_00892EF0, policeDestroyedName, 0);

NFS_COPY_RDATA(0x00892B98)
const Rdata_00892B98 NFS_COPY_NAME(roadblocksDodgedName) = {
    "roadblocks_dodged", 0x00, 0x00
};
NFS_COPY_ALIAS(rdata_00892B98, roadblocksDodgedName, 0);

NFS_COPY_RDATA(0x00892B7C)
const Rdata_00892B7C NFS_COPY_NAME(spikeStripsDodgedName) = {
    "tire_spikes_dodged", 0x00
};
NFS_COPY_ALIAS(rdata_00892B7C, spikeStripsDodgedName, 0);


NFS_COPY_RDATA(0x00891120)
const PoliceDestroyedInPursuitName NFS_COPY_NAME(policeDestroyedInPursuitName) = {
    "cops_destroyed_in_pursuit", {}
};
NFS_COPY_ALIAS(rdata_00891120, policeDestroyedInPursuitName, 0);

// Physical remnants belong to the removed run, not to the live EH object.
template <typename T, unsigned N>
struct __attribute__((packed)) RdataWithRemovedTail {
    T payload;
    uint8_t removed_tail[N];
};

NFS_COPY_CODE(4370736);
NFS_COPY_CODE(4388400);
NFS_COPY_CODE(4388656);
NFS_COPY_CODE(4424240);
NFS_COPY_CODE(4424256);
NFS_COPY_CODE(4424272);
NFS_COPY_CODE(4424288);
NFS_COPY_CODE(4453584);
NFS_COPY_CODE(4453600);
NFS_COPY_CODE(4454176);
NFS_COPY_CODE(4454192);
NFS_COPY_CODE(4455104);
NFS_COPY_CODE(4456016);
NFS_COPY_CODE(4456432);
NFS_COPY_CODE(4456448);
NFS_COPY_CODE(4456464);
NFS_COPY_CODE(4456992);
NFS_COPY_CODE(6059440);
NFS_COPY_CODE(6059456);
NFS_COPY_CODE(6059472);
NFS_COPY_CODE(6181040);
NFS_COPY_CODE(6181088);
NFS_COPY_CODE(6181264);
NFS_COPY_CODE(6181312);
NFS_COPY_CODE(6238560);
NFS_COPY_CODE(6238896);
NFS_COPY_CODE(6255456);
NFS_COPY_CODE(6258784);

NFS_COPY_RDATA(0x008928F8)
const Rdata_008928F8 NFS_COPY_NAME(rdata_008928F8) = {"list<T> too long", {}};

NFS_COPY_RDATA(0x00892920)
const Rdata_00892920 NFS_COPY_NAME(rdata_00892920) =
    "invalid map/set<T> iterator";

NFS_COPY_RDATA(0x00892B50)
const Rdata_00892B50 NFS_COPY_NAME(rdata_00892B50) = "map/set<T> too long";

NFS_COPY_RDATA(0x00892F00)
const Rdata_00892F00 NFS_COPY_NAME(rdata_00892F00) = {"AIGoalRam", {}};

NFS_COPY_RDATA(0x00892F0C)
const Rdata_00892F0C NFS_COPY_NAME(rdata_00892F0C) = {
    {
        &nfs_code_4453600, &nfs_code_4388400, &nfs_code_4424256,
        &nfs_code_4453584, &nfs_code_4424288
    },
    {0x00000001u, 0x00000002u, 0x00000002u, 0x00000003u, 0x00000003u}
};

NFS_COPY_RDATA(0x00892F34)
const Rdata_00892F34 NFS_COPY_NAME(rdata_00892F34) = {
    &nfs_code_4454192, &nfs_code_4388656, &nfs_code_4424256, &nfs_code_4454176,
    &nfs_code_4424288, &nfs_code_4455104, &nfs_code_4424240, &nfs_code_4424256,
    &nfs_code_4424272, &nfs_code_4424288, &nfs_code_4456016, &nfs_code_4424240,
    &nfs_code_4424256, &nfs_code_4424272, &nfs_code_4424288, &nfs_code_4456464,
    &nfs_code_4424240, &nfs_code_4456448, &nfs_code_4424272, &nfs_code_4456432
};

NFS_COPY_RDATA(0x00892F84)
const Rdata_00892F84 NFS_COPY_NAME(rdata_00892F84) = {"AIGoalPit", {}};

NFS_COPY_RDATA(0x00892F90)
const Rdata_00892F90 NFS_COPY_NAME(rdata_00892F90) = {
    &nfs_code_4456992, &nfs_code_4370736, &nfs_code_4424256, &nfs_code_4424272,
    &nfs_code_4424288
};

NFS_COPY_RDATA(0x00893C70)
const Rdata_00893C70 NFS_COPY_NAME(rdata_00893C70) = {
    "%s\\%s\\%s\\%s\\%d\\%s\\[]:", {}
};

NFS_COPY_RDATA(0x00893C88)
const Rdata_00893C88 NFS_COPY_NAME(rdata_00893C88) = {"AttribSys.pc", {}};

NFS_COPY_RDATA(0x00893C98)
const Rdata_00893C98 NFS_COPY_NAME(rdata_00893C98) = "%s_%08x";

NFS_COPY_RDATA(0x00893CA0)
const Rdata_00893CA0 NFS_COPY_NAME(rdata_00893CA0) = {
    "Attrib::attribute_data", {}
};

NFS_COPY_RDATA(0x00893CB8)
const Rdata_00893CB8 NFS_COPY_NAME(rdata_00893CB8) = {
    "Attrib.StringKey", 0x00, 0x00, 0x00
};

NFS_COPY_RDATA(0x00893CEC)
const Rdata_00893CEC NFS_COPY_NAME(rdata_00893CEC) = {
    "Attrib::DatabaseLoadData", 0x00, 0x00, 0x00
};

NFS_COPY_RDATA(0x00893D08)
const Rdata_00893D08 NFS_COPY_NAME(rdata_00893D08) = {
    "Attrib::ClassLoadData", 0x00, 0x00
};

NFS_COPY_RDATA(0x00893D20)
const Rdata_00893D20 NFS_COPY_NAME(rdata_00893D20) = {
    "Attrib::CollectionLoadData", 0x00, 0x00, 0x00, 0x00, 0x00, 0xdb, 0x0f,
    0x49, 0x40, 0xdb, 0x0f, 0xc9, 0x40, 0x83, 0xf9, 0x22, 0x3e, 0xbd, 0x37,
    0x86, 0x35, 0xdb, 0x0f, 0x49, 0x40, 0x00, 0x00, 0x00, 0x00
};

NFS_COPY_RDATA(0x00897184)
const float NFS_COPY_NAME(rdata_00897184) = 1023.0f;

NFS_COPY_RDATA(0x008974A8)
const float NFS_COPY_NAME(rdata_008974A8) = -1023.0f;

NFS_COPY_RDATA(0x0089D414)
const Rdata_0089D414 NFS_COPY_NAME(rdata_0089D414) = {"RAP_SUMMARY_%.2d", {}};

NFS_COPY_RDATA(0x0089D428)
const Rdata_0089D428 NFS_COPY_NAME(rdata_0089D428) = {
    "rapsheet_summary_strings", 0x00, 0x00, 0x00
};

NFS_COPY_RDATA(0x008A0E14)
const float NFS_COPY_NAME(rdata_008A0E14) = 22.75f;

NFS_COPY_RDATA(0x008A0E18)
const float NFS_COPY_NAME(rdata_008A0E18) = 134.0f;

NFS_COPY_RDATA(0x008A0E1C)
const float NFS_COPY_NAME(rdata_008A0E1C) = 145.0f;

NFS_COPY_RDATA(0x008A0E20)
const float NFS_COPY_NAME(rdata_008A0E20) = 31.5f;

NFS_COPY_RDATA(0x008A0E24)
const float NFS_COPY_NAME(rdata_008A0E24) = 156.0f;

NFS_COPY_RDATA(0x008A0E28)
const float NFS_COPY_NAME(rdata_008A0E28) = 167.0f;

NFS_COPY_RDATA(0x008A0E2C)
const float NFS_COPY_NAME(rdata_008A0E2C) = 41.5f;

NFS_COPY_RDATA(0x008A0E30)
const float NFS_COPY_NAME(rdata_008A0E30) = 9500.0f;

NFS_COPY_RDATA(0x008A0E34)
const float NFS_COPY_NAME(rdata_008A0E34) = 115.0f;

NFS_COPY_RDATA(0x008A0E38)
const float NFS_COPY_NAME(rdata_008A0E38) = 27.0f;

NFS_COPY_RDATA(0x008A0E3C)
const float NFS_COPY_NAME(rdata_008A0E3C) = 140.5f;

NFS_COPY_RDATA(0x008A0E40)
const float NFS_COPY_NAME(rdata_008A0E40) = 154.0f;

NFS_COPY_RDATA(0x008A0E44)
const float NFS_COPY_NAME(rdata_008A0E44) = 166.0f;

NFS_COPY_RDATA(0x008A0E48)
const float NFS_COPY_NAME(rdata_008A0E48) = 42.0f;

NFS_COPY_RDATA(0x008A0E4C)
const float NFS_COPY_NAME(rdata_008A0E4C) = 8500.0f;

NFS_COPY_RDATA(0x008A0E54)
const float NFS_COPY_NAME(rdata_008A0E54) = 17.25f;

NFS_COPY_RDATA(0x008A0E58)
const float NFS_COPY_NAME(rdata_008A0E58) = 123.0f;

NFS_COPY_RDATA(0x008A0E5C)
const float NFS_COPY_NAME(rdata_008A0E5C) = 22.5f;

NFS_COPY_RDATA(0x008A0E60)
const float NFS_COPY_NAME(rdata_008A0E60) = 138.0f;

NFS_COPY_RDATA(0x008A0E64)
const float NFS_COPY_NAME(rdata_008A0E64) = 28.25f;

NFS_COPY_RDATA(0x008A0E68)
const float NFS_COPY_NAME(rdata_008A0E68) = 152.0f;

NFS_COPY_RDATA(0x008A0E6C)
const float NFS_COPY_NAME(rdata_008A0E6C) = 34.0f;

NFS_COPY_RDATA(0x008A0E70)
const float NFS_COPY_NAME(rdata_008A0E70) = 165.0f;

NFS_COPY_RDATA(0x008A0E74)
const float NFS_COPY_NAME(rdata_008A0E74) = 7500.0f;

NFS_COPY_RDATA(0x008A0E78)
const float NFS_COPY_NAME(rdata_008A0E78) = 113.5f;

NFS_COPY_RDATA(0x008A0E7C)
const float NFS_COPY_NAME(rdata_008A0E7C) = 19.25f;

NFS_COPY_RDATA(0x008A0E80)
const float NFS_COPY_NAME(rdata_008A0E80) = 131.5f;

NFS_COPY_RDATA(0x008A0E84)
const float NFS_COPY_NAME(rdata_008A0E84) = 26.0f;

NFS_COPY_RDATA(0x008A0E88)
const float NFS_COPY_NAME(rdata_008A0E88) = 5500.0f;

NFS_COPY_RDATA(0x008A0E8C)
const float NFS_COPY_NAME(rdata_008A0E8C) = 149.5f;

NFS_COPY_RDATA(0x008A0E90)
const float NFS_COPY_NAME(rdata_008A0E90) = 32.25f;

NFS_COPY_RDATA(0x008A0E94)
const float NFS_COPY_NAME(rdata_008A0E94) = 164.5f;

NFS_COPY_RDATA(0x008A0E98)
const float NFS_COPY_NAME(rdata_008A0E98) = 39.25f;

NFS_COPY_RDATA(0x008A0EB0)
const Rdata_008A0EB0 NFS_COPY_NAME(rdata_008A0EB0) = {"DRAG_RPM_%d_LINES", {}};

NFS_COPY_RDATA(0x008A2FAC)
const uint32_t NFS_COPY_NAME(rdata_008A2FAC) = 0x00000000u;

NFS_COPY_RDATA(0x008A2FB0)
const uint32_t NFS_COPY_NAME(rdata_008A2FB0) = 0x00000000u;

NFS_COPY_RDATA(0x008A3320)
const Rdata_008A3320 NFS_COPY_NAME(rdata_008A3320) = {
    "<unknown>", {}, {&nfs_code_6059440, &nfs_code_6059456, &nfs_code_6059472}
};

NFS_COPY_RDATA(0x008A3338)
const Rdata_008A3338 NFS_COPY_NAME(rdata_008A3338) = {"%04x", {}};

NFS_COPY_RDATA(0x008A34E8)
const Rdata_008A34E8 NFS_COPY_NAME(rdata_008A34E8) = {"Null Reference", {}};

NFS_COPY_RDATA(0x008A34F8)
const Rdata_008A34F8 NFS_COPY_NAME(rdata_008A34F8) = {
    "Invalid TagReference", {}
};

NFS_COPY_RDATA(0x008A3510)
const Rdata_008A3510 NFS_COPY_NAME(rdata_008A3510) = "Container Reference";

NFS_COPY_RDATA(0x008A354C)
const Rdata_008A354C NFS_COPY_NAME(rdata_008A354C) = {"StringToNumber", {}};

NFS_COPY_RDATA(0x008A3704)
const Rdata_008A3704 NFS_COPY_NAME(rdata_008A3704) = {
    0x277566f3u,
    {
        0x43000000u, 0x457a0000u, 0x41f00000u, 0x42c80000u, 0x43fa0000u,
        0x447a0000u
    }
};

NFS_COPY_RDATA(0x008A37C8)
const Rdata_008A37C8 NFS_COPY_NAME(rdata_008A37C8) = {
    0.00005f, {0x3c23d70au, 0x3c23d70au, 0x3f000000u}
};

NFS_COPY_RDATA(0x008A37D8)
const Rdata_008A37D8 NFS_COPY_NAME(rdata_008A37D8) = {0.0f, 0.5f, 1.0f};

// Keep the following copied data's alignment after moving the 40-byte table.
__attribute__((section(".ordata$0x008A37E4"), used, aligned(4)))
static const uint8_t ddayRaceNamesLayoutPadding[8] = {};

NFS_COPY_RDATA(0x008A3A04)
const Rdata_008A3A04 NFS_COPY_NAME(rdata_008A3A04) = {"GCollectionKey", {}};

NFS_COPY_RDATA(0x008A3A14)
const Rdata_008A3A14 NFS_COPY_NAME(rdata_008A3A14) = "career_start_%s";

NFS_COPY_RDATA(0x008A3A24)
const Rdata_008A3A24 NFS_COPY_NAME(rdata_008A3A24) = {
    &nfs_code_6181040, &nfs_code_6181088, reinterpret_cast<NfsCodePtr>(&::nfs::memory::CountingAllocator::Delete), &nfs_code_6181264,
    &nfs_code_6181312, reinterpret_cast<NfsCodePtr>(&::nfs::memory::LinearAllocator::Delete)
};

NFS_COPY_RDATA(0x008A3A50)
const Rdata_008A3A50 NFS_COPY_NAME(rdata_008A3A50) = {"%s.vlt", {}};

NFS_COPY_RDATA(0x008A3A58)
const Rdata_008A3A58 NFS_COPY_NAME(rdata_008A3A58) = {"%s.bin", {}};

NFS_COPY_RDATA(0x008A3A98)
const Rdata_008A3A98 NFS_COPY_NAME(rdata_008A3A98) = {
    "Gameplay resident data: %s", {}
};

NFS_COPY_RDATA(0x008A3AB4)
const Rdata_008A3AB4 NFS_COPY_NAME(rdata_008A3AB4) = {
    &nfs_code_6258784, &nfs_code_6255456, &nfs_code_6238560, &nfs_code_6238896
};

NFS_COPY_RDATA(0x008A3AF0)
const Rdata_008A3AF0 NFS_COPY_NAME(rdata_008A3AF0) = {".LZC", {}};

NFS_COPY_RDATA(0x008A3BA4)
const Rdata_008A3BA4 NFS_COPY_NAME(rdata_008A3BA4) = "character_smart";

NFS_COPY_RDATA(0x008A3BF4)
const Rdata_008A3BF4 NFS_COPY_NAME(rdata_008A3BF4) = "GRaceCustom";

NFS_COPY_RDATA(0x008A42EC)
const Rdata_008A42EC NFS_COPY_NAME(rdata_008A42EC) = "19.8.69";

NFS_COPY_RDATA(0x008A47F0)
const Rdata_008A47F0 NFS_COPY_NAME(rdata_008A47F0) = {"Count", {}};

NFS_COPY_RDATA(0x008A8FAC)
const Rdata_008A8FAC NFS_COPY_NAME(rdata_008A8FAC) = "Attributes - %s.bin";

NFS_COPY_RDATA(0x008A8FC0)
const Rdata_008A8FC0 NFS_COPY_NAME(rdata_008A8FC0) = {"frontend", {}};

NFS_COPY_RDATA(0x008A8FCC)
const Rdata_008A8FCC NFS_COPY_NAME(rdata_008A8FCC) = {
    "GLOBAL\\FE_ATTRIB.BIN", {}
};

NFS_COPY_RDATA(0x008A8FE4)
const Rdata_008A8FE4 NFS_COPY_NAME(rdata_008A8FE4) = "LoadingFrontEnd";

NFS_COPY_RDATA(0x008A8FF4)
const Rdata_008A8FF4 NFS_COPY_NAME(rdata_008A8FF4) = {
    "frontend.vlt", 0x00, 0x00, 0x00
};

NFS_COPY_RDATA(0x008A9004)
const Rdata_008A9004 NFS_COPY_NAME(rdata_008A9004) = {
    "frontend.bin", 0x00, 0x00, 0x00
};

NFS_COPY_RDATA(0x008A934C)
const float NFS_COPY_NAME(rdata_008A934C) = 0.33f;

NFS_COPY_RDATA(0x008A9A54)
const Rdata_008A9A54 NFS_COPY_NAME(rdata_008A9A54) = {"junk_upgrade", {}};

NFS_COPY_RDATA(0x008A9A64)
const Rdata_008A9A64 NFS_COPY_NAME(rdata_008A9A64) = {"part_upgrade", {}};

NFS_COPY_RDATA(0x008AA9F0)
const Rdata_008AA9F0 NFS_COPY_NAME(rdata_008AA9F0) = {"EffectsSmackable", {}};

NFS_COPY_RDATA(0x008AAA04)
const Rdata_008AAA04 NFS_COPY_NAME(rdata_008AAA04) = "RBSmackable";

NFS_COPY_RDATA(0x008AAE90)
const Rdata_008AAE90 NFS_COPY_NAME(rdata_008AAE90) = {0.017453f, {}};

NFS_COPY_RDATA(0x008AB384)
const float NFS_COPY_NAME(rdata_008AB384) = 1000000.0f;

NFS_COPY_RDATA(0x008AFB18)
const float NFS_COPY_NAME(rdata_008AFB18) = 0.0721f;

NFS_COPY_RDATA(0x008AFB1C)
const float NFS_COPY_NAME(rdata_008AFB1C) = 0.7154f;

NFS_COPY_RDATA(0x008AFB20)
const float NFS_COPY_NAME(rdata_008AFB20) = 0.2125f;

NFS_COPY_RDATA(0x008B2F54)
const float NFS_COPY_NAME(rdata_008B2F54) = 100.0f;

NFS_COPY_RDATA(0x008B4924)
const Rdata_008B4924 NFS_COPY_NAME(rdata_008B4924) = {
    0.33f, "SpaceNodeSlotPool", {}
};

NFS_COPY_RDATA(0x008B4BB8)
const NfsDouble NFS_COPY_NAME(rdata_008B4BB8) = 0.949999988079071;

NFS_COPY_RDATA(0x008B4BC0)
const float NFS_COPY_NAME(rdata_008B4BC0) = 0.10204081f;

NFS_COPY_RDATA(0x008B4BC4)
const float NFS_COPY_NAME(rdata_008B4BC4) = -0.10204081f;

NFS_COPY_RDATA(0x008B5B04)
const Rdata_008B5B04 NFS_COPY_NAME(rdata_008B5B04) = {
    0.25f, 0xbf800000u, {}, 0xbf800000u
};

NFS_COPY_RDATA(0x008B7444)
const Rdata_008B7444 NFS_COPY_NAME(rdata_008B7444) = "online_";

NFS_COPY_RDATA(0x008B744C)
const Rdata_008B744C NFS_COPY_NAME(rdata_008B744C) = "manager";

NFS_COPY_RDATA(0x008B7454)
const Rdata_008B7454 NFS_COPY_NAME(rdata_008B7454) = {"options_", {}};

NFS_COPY_RDATA(0x008B7460)
const Rdata_008B7460 NFS_COPY_NAME(rdata_008B7460) = {"quickracemain_", {}};

NFS_COPY_RDATA(0x008B7470)
const Rdata_008B7470 NFS_COPY_NAME(rdata_008B7470) = {"quickrace_", {}};

NFS_COPY_RDATA(0x008B747C)
const Rdata_008B747C NFS_COPY_NAME(rdata_008B747C) = "career_";

NFS_COPY_RDATA(0x008B7484)
const Rdata_008B7484 NFS_COPY_NAME(rdata_008B7484) = "carlot_";

NFS_COPY_RDATA(0x008B748C)
const Rdata_008B748C NFS_COPY_NAME(rdata_008B748C) = {"%s_%d", {}};

NFS_COPY_RDATA(0x008B7494)
const Rdata_008B7494 NFS_COPY_NAME(rdata_008B7494) = {"customize_", {}};

NFS_COPY_RDATA(0x008B74A0)
const Rdata_008B74A0 NFS_COPY_NAME(rdata_008B74A0) = {"angle_entry_", {}};

NFS_COPY_RDATA(0x008B74B0)
const Rdata_008B74B0 NFS_COPY_NAME(rdata_008B74B0) = {"angle_final_", {}};

NFS_COPY_RDATA(0x008C8744)
const Group_008C8744 NFS_COPY_NAME(group_008C8744) = {{}};

NFS_COPY_RDATA(0x008C8E10)
const Group_008C8E10 NFS_COPY_NAME(group_008C8E10) = {{}};

NFS_COPY_RDATA(0x008CD4DC)
const Group_008CD4DC NFS_COPY_NAME(group_008CD4DC) = {{}};

NFS_COPY_RDATA(0x008CE9EC)
const Group_008CE9EC NFS_COPY_NAME(group_008CE9EC) = {{}};


NFS_COPY_RDATA(0x008DA638)
const Group_008DA638 NFS_COPY_NAME(group_008DA638) = {{}};

NFS_COPY_RDATA(0x008DF544)
const Group_008DF544 NFS_COPY_NAME(group_008DF544) = {{}};

NFS_COPY_RDATA(0x008E1CA0)
const Group_008E1CA0 NFS_COPY_NAME(group_008E1CA0) = {{}};

NFS_COPY_RDATA(0x008E1DFC)
const Group_008E1DFC NFS_COPY_NAME(group_008E1DFC) = {{}};

NFS_COPY_RDATA(0x008E5498)
const Group_008E5498 NFS_COPY_NAME(group_008E5498) = {{}};

NFS_COPY_CODE(8823232); // 0x0086A1C0: ecar constructor native cleanup.
NFS_COPY_REF(rdata_008CC134);
NFS_COPY_RDATA(0x008CC134)
const Rdata_008CC134 NFS_COPY_NAME(rdata_008CC134) = {
    -1, nfs_code_8823232, 0x19930520u, 1,
    rdata_008CC134_ref, 0, nullptr, 0, nullptr
};

NFS_COPY_CODE(8823264); // 0x0086A1E0: camerainfo constructor native cleanup.
NFS_COPY_REF(rdata_008CC158);
NFS_COPY_RDATA(0x008CC158)
const Rdata_008CC158 NFS_COPY_NAME(rdata_008CC158) = {
    -1, nfs_code_8823264, 0x19930520u, 1,
    rdata_008CC158_ref, 0, nullptr, 0, nullptr
};


NFS_COPY_REF(rdata_008DDD98);
NFS_COPY_RDATA(0x008DDD98)
const Rdata_008DDD98 NFS_COPY_NAME(rdata_008DDD98) = {};
NFS_COPY_ALIAS(rdata_008DDDA0, rdata_008DDD98, 8);


NFS_COPY_CODE(8834448); // 0x0086CD90: pvehicle constructor native cleanup.
NFS_COPY_REF(rdata_008CEE7C);
// Restore 8 physical bytes after the removed run at 0x008CEEA0 (5320 original bytes).
using Group_008CEE7CWithTail = RdataWithRemovedTail<Rdata_008CEE7C, 8>;
static_assert(sizeof(Group_008CEE7CWithTail) == sizeof(Rdata_008CEE7C) + 8);

NFS_COPY_RDATA(0x008CEE7C)
const Group_008CEE7CWithTail NFS_COPY_NAME(group_008CEE7C_with_tail) = {{
    -1, nfs_code_8834448, 0x19930520u, 1,
    rdata_008CEE7C_ref, 0, nullptr, 0, nullptr
}, {}};
NFS_COPY_ALIAS(rdata_008CEE7C, group_008CEE7C_with_tail, 0);
NFS_COPY_ALIAS(rdata_008CEE84, rdata_008CEE7C, 8);


NFS_COPY_CODE(8899184); // 0x0087CA70: pvehicle default-bind cleanup.
NFS_COPY_REF(rdata_008DFEA4);
// Keep 8 physical bytes after the following removed run.
using Group_008DFEA4WithTail = RdataWithRemovedTail<Rdata_008DFEA4, 8>;
static_assert(sizeof(Group_008DFEA4WithTail) == sizeof(Rdata_008DFEA4) + 8);
static_assert(offsetof(Group_008DFEA4WithTail, payload) == 0);
NFS_COPY_RDATA(0x008DFEA4)
const Group_008DFEA4WithTail NFS_COPY_NAME(group_008DFEA4_with_tail) = {{
    -1, nfs_code_8899184, 0x19930520u, 1,
    rdata_008DFEA4_ref, 0, nullptr, 0, nullptr
}, {}};
NFS_COPY_ALIAS(rdata_008DFEA4, group_008DFEA4_with_tail, 0);
NFS_COPY_ALIAS(rdata_008DFEAC, rdata_008DFEA4, 8);

NFS_COPY_CODE(6503328);
NFS_COPY_CODE(6503344);
NFS_COPY_CODE(6503360);
NFS_COPY_CODE(6503376);

using AICollisionReactionTable = NfsCodePtr[4];
static_assert(sizeof(AICollisionReactionTable) == 0x10);
NFS_COPY_RDATA(0x008A7B40)
const AICollisionReactionTable NFS_COPY_NAME(rdata_008A7B40) = {
    &nfs_code_6503328, &nfs_code_6503376, &nfs_code_6503344, &nfs_code_6503360,
};

NFS_COPY_CODE(4440624);

// Pursuit attribute dispatch and the names used by the statistic collections.
NFS_COPY_RDATA(0x00892B68)
const Rdata_00892B68 NFS_COPY_NAME(rdata_00892B68) = {
    &nfs_code_4440624, &nfs_code_4424240, &nfs_code_4424256, &nfs_code_4424272,
    &nfs_code_4424288
};

NFS_COPY_RDATA(0x0089D5A0)
const Rdata_0089D5A0 NFS_COPY_NAME(rdata_0089D5A0) = {
    "bounty_in_pursuit", 0x00, 0x00
};

NFS_COPY_RDATA(0x0089D5B4)
const Rdata_0089D5B4 NFS_COPY_NAME(rdata_0089D5B4) = {"bounty", 0x00};

NFS_COPY_RDATA(0x0089D5BC)
const Rdata_0089D5BC NFS_COPY_NAME(rdata_0089D5BC) = {
    "cost_to_state_in_pursuit", 0x00, 0x00, 0x00
};

NFS_COPY_RDATA(0x0089D5D8)
const Rdata_0089D5D8 NFS_COPY_NAME(rdata_0089D5D8) = {
    "cost_to_state", 0x00, 0x00
};

NFS_COPY_RDATA(0x0089D5E8)
const Rdata_0089D5E8 NFS_COPY_NAME(rdata_0089D5E8) = {
    "total_infractions_in_pursuit", 0x00, 0x00, 0x00
};

NFS_COPY_RDATA(0x0089D608)
const Rdata_0089D608 NFS_COPY_NAME(rdata_0089D608) = {
    "total_infractions", 0x00, 0x00
};

NFS_COPY_RDATA(0x0089D61C)
const Rdata_0089D61C NFS_COPY_NAME(rdata_0089D61C) = {
    "helis_involved_in_pursuit", 0x00, 0x00
};

NFS_COPY_RDATA(0x0089D638)
const Rdata_0089D638 NFS_COPY_NAME(rdata_0089D638) = {"helis_involved", 0x00};

NFS_COPY_RDATA(0x0089D648)
const Rdata_0089D648 NFS_COPY_NAME(rdata_0089D648) = {
    "roadblocks_dodged_in_pursuit", 0x00, 0x00, 0x00
};

NFS_COPY_RDATA(0x0089D668)
const Rdata_0089D668 NFS_COPY_NAME(rdata_0089D668) = {
    "tire_spikes_dodged_in_pursuit", 0x00, 0x00
};

NFS_COPY_RDATA(0x0089D688)
const Rdata_0089D688 NFS_COPY_NAME(rdata_0089D688) = "cops_damaged_in_pursuit";

NFS_COPY_RDATA(0x0089D6A0)
const Rdata_0089D6A0 NFS_COPY_NAME(rdata_0089D6A0) = {
    "cops_involved_in_pursuit", 0x00, 0x00, 0x00
};

NFS_COPY_RDATA(0x0089D6BC)
const Rdata_0089D6BC NFS_COPY_NAME(rdata_0089D6BC) = {
    "cops_involved", 0x00, 0x00
};

NFS_COPY_RDATA(0x0089D6CC)
const Rdata_0089D6CC NFS_COPY_NAME(rdata_0089D6CC) = {
    "pursuit_length_in_pursuit", 0x00, 0x00
};

NFS_COPY_RDATA(0x008A3A8C)
const Rdata_008A3A8C NFS_COPY_NAME(rdata_008A3A8C) = {"IconMarker", {}};

using CopsDamagedStatNameStorage = char[16];
NFS_COPY_RDATA(0x00890EB0)
constinit const CopsDamagedStatNameStorage NFS_COPY_NAME(copsDamagedStatName) = "cops_damaged";

NFS_COPY_RDATA(0x008A475C)
const Rdata_008A475C NFS_COPY_NAME(luaAttribArrayInfoMetatableName) = {
    "LuaAttribArrayInfo", 0x00
};
NFS_COPY_ALIAS(rdata_008A475C, luaAttribArrayInfoMetatableName, 0);

using GameplayCoreVaultNameStorage = char[8];
NFS_COPY_RDATA(0x008A3A7C)
const GameplayCoreVaultNameStorage NFS_COPY_NAME(gameplayCoreVaultName) = "gpcore";
NFS_COPY_ALIAS(rdata_008A3A7C, gameplayCoreVaultName, 0);

using GameplayManagerTransientPoolNameStorage = char[16];
NFS_COPY_RDATA(0x008A3AD0)
const GameplayManagerTransientPoolNameStorage NFS_COPY_NAME(gameplayManagerTransientPoolName) = "GManager Temp";
NFS_COPY_ALIAS(rdata_008A3AD0, gameplayManagerTransientPoolName, 0);

NFS_COPY_CODE(6600208);
NFS_COPY_CODE(6600256);
using FrontEndAttributeChunkBaseTableStorage = NfsCodePtr[2];
NFS_COPY_RDATA(0x008A8998)
const FrontEndAttributeChunkBaseTableStorage NFS_COPY_NAME(frontEndAttributeChunkBaseTable) = {&nfs_code_6600208, &nfs_code_6600256};

using CarPartsAttributeNameStorage = char[12];
NFS_COPY_RDATA(0x008A1584)
const CarPartsAttributeNameStorage NFS_COPY_NAME(carPartsAttributeName) = "carparts";
NFS_COPY_ALIAS(rdata_008A1584, carPartsAttributeName, 0);

}  // namespace nfs::copy

namespace nfs::copy {

NFS_COPY_CODE(8147456);
NFS_COPY_CODE(4539840);
NFS_COPY_CODE(4566352);
NFS_COPY_CODE(4545056);
NFS_COPY_CODE(4539776);
NFS_COPY_CODE(4572688);
NFS_COPY_CODE(4571504);
NFS_COPY_CODE(4545152);
NFS_COPY_CODE(4539808);
NFS_COPY_CODE(4563728);
NFS_COPY_CODE(4556016);
NFS_COPY_CODE(4545248);
NFS_COPY_CODE(4556288);
NFS_COPY_CODE(4563872);

using AttributeTypeDispatchTables = Rdata_00893C2C;
NFS_COPY_RDATA(0x00893C2C)
const AttributeTypeDispatchTables NFS_COPY_NAME(attributeTypeDispatchTables) = {
    &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
    &nfs_code_4539840, &nfs_code_4566352, &nfs_code_4545056, &nfs_code_4539776,
    &nfs_code_4572688, &nfs_code_4571504, &nfs_code_4545152, &nfs_code_4539808,
    &nfs_code_4563728, &nfs_code_4556016, &nfs_code_4545248, &nfs_code_4556288,
    &nfs_code_4563872
};
NFS_COPY_ALIAS(rdata_00893C2C, attributeTypeDispatchTables, 0);

}  // namespace nfs::copy

namespace nfs::attrib {

NFS_COPY_RDATA(0x008A47F8)
constinit const LuaArrayArgumentText NFS_COPY_NAME(luaArrayArgumentTypeError) =
    "LuaAttribArrayInfo expected";
NFS_COPY_ALIAS(rdata_008A47F8, luaArrayArgumentTypeError, 0);

}  // namespace nfs::attrib

namespace nfs::copy {

using licensedMusicAllContextsTokenStorage = char[4];
NFS_COPY_RDATA(0x008A2AD0)
const licensedMusicAllContextsTokenStorage NFS_COPY_NAME(licensedMusicAllContextsToken) = "AL";

}  // namespace nfs::copy
