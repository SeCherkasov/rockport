// .data: audio.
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
#include "game/audio/speech/ramp_storage.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/audio/banks/effect_bank_catalog.h"
#include "game/audio/banks/message_bank_generator_storage.h"
#include "game/audio/registry/audio_factory_storage.h"

#include <bit>

namespace nfs::copy {

NFS_COPY_DATA(0x00901BC0)
constinit float NFS_COPY_NAME(speechActivityRamp) = 1.0f;
NFS_COPY_ALIAS(data_00901BC0, speechActivityRamp, 0);

using ::nfs::audio::AudioFactoryStorage;

NFS_COPY_CODE(5085088);
NFS_COPY_CODE(5091776);
NFS_COPY_CODE(5091968);
NFS_COPY_CODE(5095280);
NFS_COPY_CODE(5095472);
NFS_COPY_CODE(5102128);
NFS_COPY_CODE(5114688);
NFS_COPY_CODE(5133152);
NFS_COPY_CODE(5139456);
NFS_COPY_CODE(5139792);
NFS_COPY_CODE(5145376);
NFS_COPY_CODE(5145936);
NFS_COPY_CODE(5159248);
NFS_COPY_CODE(5159376);
NFS_COPY_CODE(5159504);
NFS_COPY_CODE(5159616);
NFS_COPY_CODE(5159744);
NFS_COPY_CODE(5160048);
NFS_COPY_CODE(5208384);
NFS_COPY_CODE(5208560);
NFS_COPY_CODE(5208672);
NFS_COPY_CODE(5208848);
NFS_COPY_CODE(5208960);
NFS_COPY_CODE(5209072);
NFS_COPY_CODE(5209184);
NFS_COPY_CODE(5209328);
NFS_COPY_CODE(5209472);
NFS_COPY_CODE(5209648);
NFS_COPY_CODE(5209792);
NFS_COPY_CODE(5209904);
NFS_COPY_CODE(5210016);
NFS_COPY_CODE(5210192);
NFS_COPY_CODE(5210368);
NFS_COPY_CODE(5210480);
NFS_COPY_CODE(5210592);
NFS_COPY_CODE(5210704);
NFS_COPY_CODE(5210848);
NFS_COPY_CODE(5210960);
NFS_COPY_CODE(5211104);
NFS_COPY_CODE(5211248);
NFS_COPY_CODE(5211392);
NFS_COPY_CODE(5211616);
NFS_COPY_CODE(5211760);
NFS_COPY_CODE(5211872);
NFS_COPY_CODE(5211984);
NFS_COPY_CODE(5212128);
NFS_COPY_CODE(5213120);
NFS_COPY_CODE(5213232);
NFS_COPY_CODE(5213344);
NFS_COPY_CODE(5213520);
NFS_COPY_CODE(5213696);
NFS_COPY_CODE(5213840);
NFS_COPY_CODE(5217232);
NFS_COPY_CODE(5217440);
NFS_COPY_CODE(8495036);
NFS_COPY_CODE(8495037);
NFS_COPY_CODE(8495094);
NFS_COPY_CODE(8495151);
NFS_COPY_CODE(8495276);
NFS_COPY_CODE(8495315);
NFS_COPY_CODE(8495370);
NFS_COPY_CODE(8495462);
NFS_COPY_CODE(8495498);
NFS_COPY_CODE(8495534);
NFS_COPY_CODE(8495640);
NFS_COPY_CODE(8495672);
NFS_COPY_CODE(8495705);
NFS_COPY_CODE(8495738);
NFS_COPY_CODE(8495752);
NFS_COPY_CODE(8495787);
NFS_COPY_CODE(8495821);
NFS_COPY_CODE(8495853);
NFS_COPY_CODE(8495885);
NFS_COPY_CODE(8495919);
NFS_COPY_REF(data_008EE784);
NFS_COPY_REF(data_008EE7C0);
NFS_COPY_REF(data_008EF998);
NFS_COPY_REF(data_008EF9A8);
NFS_COPY_REF(data_008EFADC);
NFS_COPY_REF(data_008EFC2C);
NFS_COPY_REF(data_008EFC4C);
NFS_COPY_REF(data_008EFD04);
NFS_COPY_REF(rdata_00890978);
NFS_COPY_REF(rdata_008967D4);
NFS_COPY_REF(rdata_008970AC);
NFS_COPY_REF(rdata_00897A40);
NFS_COPY_REF(rdata_00897A54);
NFS_COPY_REF(rdata_00897A64);
NFS_COPY_REF(rdata_00897A74);
NFS_COPY_REF(rdata_00897A80);
NFS_COPY_REF(rdata_00897AA0);
NFS_COPY_REF(rdata_00897AC0);
NFS_COPY_REF(rdata_00897AE0);
NFS_COPY_REF(rdata_00897AFC);
NFS_COPY_REF(rdata_00897B0C);
NFS_COPY_REF(rdata_00897B24);
NFS_COPY_REF(rdata_00897B34);
NFS_COPY_REF(rdata_00897B48);
NFS_COPY_REF(rdata_00897B54);
NFS_COPY_REF(rdata_00897B68);
NFS_COPY_REF(rdata_00897B78);
NFS_COPY_REF(rdata_00897B8C);
NFS_COPY_REF(rdata_00897B98);
NFS_COPY_REF(rdata_00897BA4);
NFS_COPY_REF(rdata_00897BAC);
NFS_COPY_REF(rdata_00897BB8);
NFS_COPY_REF(rdata_00897BC4);
NFS_COPY_REF(rdata_00897BD4);
NFS_COPY_REF(rdata_00897BE4);
NFS_COPY_REF(rdata_00897BF4);
NFS_COPY_REF(rdata_00897BFC);
NFS_COPY_REF(rdata_00897C0C);
NFS_COPY_REF(rdata_00897C1C);
NFS_COPY_REF(rdata_00897C28);
NFS_COPY_REF(rdata_00897C34);
NFS_COPY_REF(rdata_00897C40);
NFS_COPY_REF(rdata_00897C58);
NFS_COPY_REF(rdata_00897C6C);
NFS_COPY_REF(rdata_00897C80);
NFS_COPY_REF(rdata_00897C8C);
NFS_COPY_REF(rdata_00897C98);
NFS_COPY_REF(rdata_00897CA8);
NFS_COPY_REF(rdata_00897CB0);
NFS_COPY_REF(rdata_00897CBC);
NFS_COPY_REF(rdata_00897CC8);
NFS_COPY_REF(rdata_00897CDC);
NFS_COPY_REF(rdata_00897CEC);
NFS_COPY_REF(rdata_00897CFC);
NFS_COPY_REF(rdata_00897D08);
NFS_COPY_REF(rdata_00897D14);
NFS_COPY_REF(rdata_00897D20);
NFS_COPY_REF(rdata_00897D2C);
NFS_COPY_REF(rdata_00897D30);
NFS_COPY_REF(rdata_00897D40);
NFS_COPY_REF(rdata_00897D4C);
NFS_COPY_REF(rdata_00897F34);
NFS_COPY_REF(rdata_00897F4C);
NFS_COPY_REF(rdata_00897F60);
NFS_COPY_REF(rdata_00897F70);
NFS_COPY_REF(rdata_00897F84);
NFS_COPY_REF(rdata_00897F9C);
NFS_COPY_REF(rdata_00897FB0);
NFS_COPY_REF(rdata_00897FC4);
NFS_COPY_REF(rdata_00897FD8);
NFS_COPY_REF(rdata_00897FEC);
NFS_COPY_REF(rdata_00897FFC);
NFS_COPY_REF(rdata_00898010);
NFS_COPY_REF(rdata_00898020);
NFS_COPY_REF(rdata_0089802C);
NFS_COPY_REF(rdata_0089803C);
NFS_COPY_REF(rdata_00898054);
NFS_COPY_REF(rdata_00898068);
NFS_COPY_REF(rdata_00898078);
NFS_COPY_REF(rdata_00898084);
NFS_COPY_REF(rdata_00898094);
NFS_COPY_REF(rdata_008980A0);
NFS_COPY_REF(rdata_008980B0);
NFS_COPY_REF(rdata_008980C0);
NFS_COPY_REF(rdata_008980D4);
NFS_COPY_REF(rdata_008980E8);
NFS_COPY_REF(rdata_008980FC);
NFS_COPY_REF(rdata_00898110);
NFS_COPY_REF(rdata_00898124);
NFS_COPY_REF(rdata_0089813C);
NFS_COPY_REF(rdata_0089814C);
NFS_COPY_REF(rdata_0089815C);
NFS_COPY_REF(rdata_00898174);
NFS_COPY_REF(rdata_00898184);
NFS_COPY_REF(rdata_00898194);
NFS_COPY_REF(rdata_008981A8);
NFS_COPY_REF(rdata_008981B8);
NFS_COPY_REF(rdata_008981CC);
NFS_COPY_REF(rdata_008981D8);
NFS_COPY_REF(rdata_008981E8);
NFS_COPY_REF(rdata_008981FC);
NFS_COPY_REF(rdata_00898210);
NFS_COPY_REF(rdata_00898228);
NFS_COPY_REF(rdata_0089823C);
NFS_COPY_REF(rdata_00898250);
NFS_COPY_REF(rdata_00898268);
NFS_COPY_REF(rdata_00898280);
NFS_COPY_REF(rdata_00898290);
NFS_COPY_REF(rdata_008982A4);
NFS_COPY_REF(rdata_008982B8);
NFS_COPY_REF(rdata_008982D0);
NFS_COPY_REF(rdata_008982E8);
NFS_COPY_REF(rdata_008982FC);
NFS_COPY_REF(rdata_00898310);
NFS_COPY_REF(rdata_00898320);
NFS_COPY_REF(rdata_00898330);
NFS_COPY_REF(rdata_0089833C);
NFS_COPY_REF(rdata_00898350);
NFS_COPY_REF(rdata_00898364);
NFS_COPY_REF(rdata_00898378);
NFS_COPY_REF(rdata_00898388);
NFS_COPY_REF(rdata_00898398);
NFS_COPY_REF(rdata_008983A4);
NFS_COPY_REF(rdata_008983B8);
NFS_COPY_REF(rdata_008B0EB8);
NFS_COPY_REF(rdata_008B0ED4);
NFS_COPY_REF(rdata_008B0EF0);
NFS_COPY_REF(rdata_008B0F08);
NFS_COPY_REF(rdata_008B0F20);
NFS_COPY_REF(rdata_008B0F38);
NFS_COPY_REF(rdata_008B0F50);
NFS_COPY_REF(rdata_008B0F64);
NFS_COPY_REF(rdata_008B0F80);
NFS_COPY_REF(rdata_008B0F98);
NFS_COPY_REF(rdata_008B0FB0);
NFS_COPY_REF(rdata_008B0FC4);
NFS_COPY_REF(rdata_008B0FDC);
NFS_COPY_REF(rdata_008B0FF4);
NFS_COPY_REF(rdata_008B1010);
NFS_COPY_REF(rdata_008B1024);
NFS_COPY_REF(rdata_008B1040);
NFS_COPY_REF(rdata_008B1060);
NFS_COPY_REF(rdata_008B109C);
NFS_COPY_REF(rdata_008B10D0);
NFS_COPY_REF(rdata_008B10DC);
NFS_COPY_REF(rdata_008B11D8);
NFS_COPY_REF(rdata_008B13A4);
NFS_COPY_REF(rdata_008B1480);
NFS_COPY_REF(rdata_008B149C);
NFS_COPY_REF(rdata_008B14F0);
NFS_COPY_REF(rdata_008B1514);
NFS_COPY_REF(rdata_008B1534);
NFS_COPY_REF(rdata_008B15F8);
NFS_COPY_REF(rdata_008B1618);
NFS_COPY_REF(rdata_008B1634);
NFS_COPY_REF(rdata_008B1670);
NFS_COPY_REF(rdata_008B1810);
NFS_COPY_REF(rdata_008B1830);
NFS_COPY_REF(rdata_008B1850);
NFS_COPY_REF(rdata_008B186C);
NFS_COPY_REF(rdata_008B1888);
NFS_COPY_REF(rdata_008B18A4);
NFS_COPY_REF(rdata_008B18C0);
NFS_COPY_REF(rdata_008B1934);
NFS_COPY_REF(rdata_008B1974);
NFS_COPY_REF(rdata_008B1994);
NFS_COPY_REF(rdata_008B19B0);
NFS_COPY_REF(rdata_008B19D0);
NFS_COPY_REF(rdata_008B19EC);
NFS_COPY_REF(rdata_008B1A08);
NFS_COPY_REF(rdata_008B1A4C);
NFS_COPY_REF(rdata_008B1A60);
NFS_COPY_REF(rdata_008B1A78);
NFS_COPY_REF(rdata_008B1AA4);
NFS_COPY_REF(rdata_008B1AD0);
NFS_COPY_REF(rdata_008B1AE4);
NFS_COPY_REF(rdata_008B1B00);
NFS_COPY_REF(rdata_008B1B18);
NFS_COPY_REF(rdata_008B1B54);
NFS_COPY_REF(rdata_008B1B6C);
NFS_COPY_REF(rdata_008B1B94);
NFS_COPY_REF(rdata_008B1BE0);
NFS_COPY_REF(rdata_008B1C0C);
NFS_COPY_REF(rdata_008B1C4C);
NFS_COPY_REF(rdata_008B1C60);
NFS_COPY_REF(rdata_008B1C74);
NFS_COPY_REF(rdata_008C69D0);
NFS_COPY_REF(rdata_008C69DC);
NFS_COPY_REF(rdata_008C69E8);
NFS_COPY_REF(rdata_008C69F4);
NFS_COPY_REF(rdata_008C6A00);
NFS_COPY_REF(rdata_008C6A0C);
NFS_COPY_REF(rdata_008C6A18);
NFS_COPY_REF(rdata_008C6A24);
NFS_COPY_REF(rdata_008C8224);
NFS_COPY_REF(rdata_008C822C);
NFS_COPY_REF(rdata_008C8234);

NFS_COPY_DATA(0x008EE4E0)
uint32_t NFS_COPY_NAME(data_008EE4E0) = 0x00000100u;

NFS_COPY_DATA(0x008EE558)
Data_008EE558 NFS_COPY_NAME(data_008EE558) = {0xffffffffu, 0xffffffffu};

NFS_COPY_DATA(0x008EE560)
NfsPtr NFS_COPY_NAME(data_008EE560) = rdata_008967D4_ref;

NFS_COPY_DATA(0x008EE564)
float NFS_COPY_NAME(data_008EE564) = 1.0f;

NFS_COPY_DATA(0x008EE568)
Data_008EE568 NFS_COPY_NAME(data_008EE568) = {0x00007fffu, 0x3f7fffefu};

NFS_COPY_DATA(0x008EE570)
Data_008EE570 NFS_COPY_NAME(data_008EE570) = {
    {
        0xffffffffu, 0x0000003fu, 0x00000000u, 0x0000001cu, 0x000000beu,
        0x000000bcu
    },
    {
        0x00000479u, 0x00000121u, 0x00000200u, 0x00000033u, 0x00000838u,
        0x0000007fu
    },
    {
        0x00000001u, 0x0000007fu, 0x00000038u, 0x00001000u, 0xffffffffu,
        0xffffffffu
    }
};

NFS_COPY_DATA(0x008EE5B8)
float NFS_COPY_NAME(data_008EE5B8) = -1.0f;

NFS_COPY_DATA(0x008EE5BC)
Data_008EE5BC NFS_COPY_NAME(data_008EE5BC) = {0x01, {0x00, 0x00, 0x00}};

NFS_COPY_DATA(0x008EE5F4)
float NFS_COPY_NAME(data_008EE5F4) = 1.0f;

namespace {

// State class registration passes the tag address; the same descriptor also
// supplies the class name, parent link and factory to the registry readers.
struct SoundStateFactoryDescriptor {
    ::nfs::audio::AudioFactoryTag tag;
    NfsPtr className;
    NfsPtr parent;
    NfsCodePtr factory;
};
static_assert(sizeof(SoundStateFactoryDescriptor) == 0x10);
static_assert(offsetof(SoundStateFactoryDescriptor, tag) == 0);
static_assert(offsetof(SoundStateFactoryDescriptor, className) == 4);
static_assert(offsetof(SoundStateFactoryDescriptor, parent) == 8);
static_assert(offsetof(SoundStateFactoryDescriptor, factory) == 0xc);

}  // namespace

NFS_COPY_DATA(0x008EE648)
uint32_t NFS_COPY_NAME(data_008EE648) = 0x00007d00u;

NFS_COPY_DATA(0x008EE64C)
uint32_t NFS_COPY_NAME(data_008EE64C) = 0x42480000u;

NFS_COPY_DATA(0x008EE650)
Data_008EE650 NFS_COPY_NAME(data_008EE650) = {
    0x0000ac44u,
    {
        0x00000086u, 0x0000006eu, 0x00003a98u, 0x00005dc0u, 0x00007d00u,
        0x00005dc0u
    }
};

NFS_COPY_DATA(0x008EE6C0)
float NFS_COPY_NAME(data_008EE6C0) = 100.0f;

NFS_COPY_DATA(0x008EE6C4)
uint32_t NFS_COPY_NAME(data_008EE6C4) = 0x000000d7u;

NFS_COPY_DATA(0x008EE764)
uint32_t NFS_COPY_NAME(data_008EE764) = 0x3f000000u;

NFS_COPY_DATA(0x008EE768)
float NFS_COPY_NAME(data_008EE768) = 100.0f;

NFS_COPY_DATA(0x008EEB04)
NfsPtr NFS_COPY_NAME(data_008EEB04) = rdata_008970AC_ref + 0x4;

NFS_COPY_DATA(0x008EF9C4)
SoundStateFactoryDescriptor NFS_COPY_NAME(group_008EF9C4) = {
    {0x0000, 0x07, 0x00}, rdata_008983A4_ref, data_008EF9A8_ref + 0xc, &nfs_code_5159248
};
NFS_COPY_ALIAS(data_008EF9C4, group_008EF9C4, 0);
NFS_COPY_ALIAS(data_008EF9C8, group_008EF9C4, 4);

NFS_COPY_DATA(0x008EF9D4)
SoundStateFactoryDescriptor NFS_COPY_NAME(group_008EF9D4) = {
    {0x0000, 0x00, 0x00}, rdata_00898398_ref, data_008EF9A8_ref + 0xc, &nfs_code_5159376
};
NFS_COPY_ALIAS(data_008EF9D4, group_008EF9D4, 0);
NFS_COPY_ALIAS(data_008EF9D8, group_008EF9D4, 4);

NFS_COPY_DATA(0x008EF9E4)
SoundStateFactoryDescriptor NFS_COPY_NAME(group_008EF9E4) = {
    {0x0000, 0x08, 0x00}, rdata_00898388_ref, data_008EF9A8_ref + 0xc, &nfs_code_5159504
};
NFS_COPY_ALIAS(data_008EF9E4, group_008EF9E4, 0);
NFS_COPY_ALIAS(data_008EF9E8, group_008EF9E4, 4);

NFS_COPY_DATA(0x008EF9F4)
SoundStateFactoryDescriptor NFS_COPY_NAME(group_008EF9F4) = {
    {0x0000, 0x01, 0x01}, rdata_00898378_ref, data_008EF9A8_ref + 0xc, &nfs_code_5159616
};
NFS_COPY_ALIAS(data_008EF9F4, group_008EF9F4, 0);
NFS_COPY_ALIAS(data_008EF9F8, group_008EF9F4, 4);

NFS_COPY_DATA(0x008EFA04)
SoundStateFactoryDescriptor NFS_COPY_NAME(group_008EFA04) = {
    {0x0000, 0x0b, 0x00}, rdata_00898364_ref, data_008EF9A8_ref + 0xc, &nfs_code_5159744
};
NFS_COPY_ALIAS(data_008EFA04, group_008EFA04, 0);
NFS_COPY_ALIAS(data_008EFA08, group_008EFA04, 4);

using SfxClass_008EFA14 = AudioFactoryStorage<Data_008EFA14, Data_008EFA18>;
static_assert(offsetof(SfxClass_008EFA14, details) == 0x4);
NFS_COPY_DATA(0x008EFA14)
SfxClass_008EFA14 NFS_COPY_NAME(group_008EFA14) = {
    {0x0080, 0x02, 0x00},
    {
        rdata_00898350_ref, data_008EE7C0_ref, &nfs_code_5085088
    }
};
NFS_COPY_ALIAS(data_008EFA14, group_008EFA14, 0x0);
NFS_COPY_ALIAS(data_008EFA18, group_008EFA14, 0x4);

NFS_COPY_DATA(0x008EFA28)
SoundStateFactoryDescriptor NFS_COPY_NAME(group_008EFA28) = {
    {0x0000, 0x06, 0x00}, rdata_0089833C_ref, data_008EF9A8_ref + 0xc, &nfs_code_5160048
};
NFS_COPY_ALIAS(data_008EFA28, group_008EFA28, 0);
NFS_COPY_ALIAS(data_008EFA2C, group_008EFA28, 4);

NFS_COPY_DATA(0x008EFA3C)
uint32_t NFS_COPY_NAME(data_008EFA3C) = 0xffffffffu;

using SfxClass_008EFA40 = AudioFactoryStorage<Data_008EFA40, Data_008EFA44>;
static_assert(offsetof(SfxClass_008EFA40, details) == 0x4);
NFS_COPY_DATA(0x008EFA40)
SfxClass_008EFA40 NFS_COPY_NAME(group_008EFA40) = {
    {0x0040, 0x00, 0x00},
    {
        rdata_00898330_ref, data_008EF998_ref + 0xc, &nfs_code_5208384,
        0x41f00000u
    }
};
NFS_COPY_ALIAS(data_008EFA40, group_008EFA40, 0x0);
NFS_COPY_ALIAS(data_008EFA44, group_008EFA40, 0x4);

using SfxClass_008EFA54 = AudioFactoryStorage<Data_008EFA54, Data_008EFA58>;
static_assert(offsetof(SfxClass_008EFA54, details) == 0x4);
NFS_COPY_DATA(0x008EFA54)
SfxClass_008EFA54 NFS_COPY_NAME(group_008EFA54) = {
    {0x0030, 0x02, 0x00},
    {
        rdata_00898320_ref, data_008EF998_ref + 0xc, &nfs_code_5208560
    }
};
NFS_COPY_ALIAS(data_008EFA54, group_008EFA54, 0x0);
NFS_COPY_ALIAS(data_008EFA58, group_008EFA54, 0x4);

NFS_COPY_DATA(0x008EFA64)
float NFS_COPY_NAME(data_008EFA64) = 20.0f;

using SfxClass_008EFA68 = AudioFactoryStorage<::nfs::audio::AudioFactoryTag, Data_008EFA6C>;
static_assert(offsetof(SfxClass_008EFA68, details) == 0x4);
NFS_COPY_DATA(0x008EFA68)
SfxClass_008EFA68 NFS_COPY_NAME(group_008EFA68) = {
    {0x0040, 0x02, 0x00},
    {
        rdata_00898310_ref, data_008EF998_ref + 0xc, &nfs_code_5208672
    }
};
NFS_COPY_ALIAS(data_008EFA68, group_008EFA68, 0x0);
NFS_COPY_ALIAS(data_008EFA6C, group_008EFA68, 0x4);

using SfxClass_008EFA78 = AudioFactoryStorage<Data_008EFA78, Data_008EFA7C>;
static_assert(offsetof(SfxClass_008EFA78, details) == 0x4);
NFS_COPY_DATA(0x008EFA78)
SfxClass_008EFA78 NFS_COPY_NAME(group_008EFA78) = {
    {0x0060, 0x02, 0x00},
    {
        rdata_008982FC_ref, data_008EF998_ref + 0xc, &nfs_code_5208848,
        0x00007d00u
    }
};
NFS_COPY_ALIAS(data_008EFA78, group_008EFA78, 0x0);
NFS_COPY_ALIAS(data_008EFA7C, group_008EFA78, 0x4);

using SfxClass_008EFA8C = AudioFactoryStorage<Data_008EFA8C, Data_008EFA90>;
static_assert(offsetof(SfxClass_008EFA8C, details) == 0x4);
NFS_COPY_DATA(0x008EFA8C)
SfxClass_008EFA8C NFS_COPY_NAME(group_008EFA8C) = {
    {0x0080, 0x02, 0x00},
    {
        rdata_008982E8_ref, data_008EF998_ref + 0xc, &nfs_code_5208960
    }
};
NFS_COPY_ALIAS(data_008EFA8C, group_008EFA8C, 0x0);
NFS_COPY_ALIAS(data_008EFA90, group_008EFA8C, 0x4);

using SfxClass_008EFA9C = AudioFactoryStorage<Data_008EFA9C, Data_008EFAA0>;
static_assert(offsetof(SfxClass_008EFA9C, details) == 0x4);
NFS_COPY_DATA(0x008EFA9C)
SfxClass_008EFA9C NFS_COPY_NAME(group_008EFA9C) = {
    {0x00d0, 0x02, 0x00},
    {
        rdata_008982D0_ref, data_008EE784_ref + 0xc, &nfs_code_5091776
    }
};
NFS_COPY_ALIAS(data_008EFA9C, group_008EFA9C, 0x0);
NFS_COPY_ALIAS(data_008EFAA0, group_008EFA9C, 0x4);

using SfxClass_008EFAAC = AudioFactoryStorage<Data_008EFAAC, Data_008EFAB0>;
static_assert(offsetof(SfxClass_008EFAAC, details) == 0x4);
NFS_COPY_DATA(0x008EFAAC)
SfxClass_008EFAAC NFS_COPY_NAME(group_008EFAAC) = {
    {0x00e0, 0x02, 0x00},
    {
        rdata_008982B8_ref, data_008EE784_ref + 0xc, &nfs_code_5091968
    }
};
NFS_COPY_ALIAS(data_008EFAAC, group_008EFAAC, 0x0);
NFS_COPY_ALIAS(data_008EFAB0, group_008EFAAC, 0x4);

using SfxClass_008EFABC = AudioFactoryStorage<Data_008EFABC, Data_008EFAC0>;
static_assert(offsetof(SfxClass_008EFABC, details) == 0x4);
NFS_COPY_DATA(0x008EFABC)
SfxClass_008EFABC NFS_COPY_NAME(group_008EFABC) = {
    {0x0090, 0x02, 0x00},
    {
        rdata_008982A4_ref, data_008EF998_ref + 0xc, &nfs_code_5209072
    }
};
NFS_COPY_ALIAS(data_008EFABC, group_008EFABC, 0x0);
NFS_COPY_ALIAS(data_008EFAC0, group_008EFABC, 0x4);

using SfxClass_008EFACC = AudioFactoryStorage<Data_008EFACC, Data_008EFAD0>;
static_assert(offsetof(SfxClass_008EFACC, details) == 0x4);
NFS_COPY_DATA(0x008EFACC)
SfxClass_008EFACC NFS_COPY_NAME(group_008EFACC) = {
    {0x00c0, 0x02, 0x00},
    {
        rdata_00898290_ref, data_008EF998_ref + 0xc, &nfs_code_5209184
    }
};
NFS_COPY_ALIAS(data_008EFACC, group_008EFACC, 0x0);
NFS_COPY_ALIAS(data_008EFAD0, group_008EFACC, 0x4);

using SfxClass_008EFADC = AudioFactoryStorage<Data_008EFADC, Data_008EFAE0>;
static_assert(offsetof(SfxClass_008EFADC, details) == 0x4);
NFS_COPY_DATA(0x008EFADC)
SfxClass_008EFADC NFS_COPY_NAME(group_008EFADC) = {
    {0x0070, 0x02, 0x00},
    {
        rdata_00898280_ref, data_008EF998_ref + 0xc, &nfs_code_5209328
    }
};
NFS_COPY_ALIAS(data_008EFADC, group_008EFADC, 0x0);
NFS_COPY_ALIAS(data_008EFAE0, group_008EFADC, 0x4);

using SfxClass_008EFAEC = AudioFactoryStorage<Data_008EFAEC, Data_008EFAF0>;
static_assert(offsetof(SfxClass_008EFAEC, details) == 0x4);
NFS_COPY_DATA(0x008EFAEC)
SfxClass_008EFAEC NFS_COPY_NAME(group_008EFAEC) = {
    {0x00b0, 0x02, 0x00},
    {
        rdata_00898268_ref, data_008EE784_ref + 0xc, &nfs_code_5095280
    }
};
NFS_COPY_ALIAS(data_008EFAEC, group_008EFAEC, 0x0);
NFS_COPY_ALIAS(data_008EFAF0, group_008EFAEC, 0x4);

using SfxClass_008EFAFC = AudioFactoryStorage<Data_008EFAFC, Data_008EFB00>;
static_assert(offsetof(SfxClass_008EFAFC, details) == 0x4);
NFS_COPY_DATA(0x008EFAFC)
SfxClass_008EFAFC NFS_COPY_NAME(group_008EFAFC) = {
    {0x00c0, 0x02, 0x00},
    {
        rdata_00898250_ref, data_008EE784_ref + 0xc, &nfs_code_5095472
    }
};
NFS_COPY_ALIAS(data_008EFAFC, group_008EFAFC, 0x0);
NFS_COPY_ALIAS(data_008EFB00, group_008EFAFC, 0x4);

using SfxClass_008EFB0C = AudioFactoryStorage<Data_008EFB0C, Data_008EFB10>;
static_assert(offsetof(SfxClass_008EFB0C, details) == 0x4);
NFS_COPY_DATA(0x008EFB0C)
SfxClass_008EFB0C NFS_COPY_NAME(group_008EFB0C) = {
    {0x0030, 0x05, 0x00},
    {
        rdata_0089823C_ref, data_008EFADC_ref, &nfs_code_5209472,
        {0x00000000u, 0x00000001u, 0x00000001u, 0x00000001u}
    }
};
NFS_COPY_ALIAS(data_008EFB0C, group_008EFB0C, 0x0);
NFS_COPY_ALIAS(data_008EFB10, group_008EFB0C, 0x4);

using SfxClass_008EFB2C = AudioFactoryStorage<Data_008EFB2C, Data_008EFB30>;
static_assert(offsetof(SfxClass_008EFB2C, details) == 0x4);
NFS_COPY_DATA(0x008EFB2C)
SfxClass_008EFB2C NFS_COPY_NAME(group_008EFB2C) = {
    {0x0000, 0x02, 0x00},
    {
        rdata_00898228_ref, data_008EF998_ref + 0xc, &nfs_code_5209648
    }
};
NFS_COPY_ALIAS(data_008EFB2C, group_008EFB2C, 0x0);
NFS_COPY_ALIAS(data_008EFB30, group_008EFB2C, 0x4);

using SfxClass_008EFB3C = AudioFactoryStorage<Data_008EFB3C, Data_008EFB40>;
static_assert(offsetof(SfxClass_008EFB3C, details) == 0x4);
NFS_COPY_DATA(0x008EFB3C)
SfxClass_008EFB3C NFS_COPY_NAME(group_008EFB3C) = {
    {0x0010, 0x02, 0x00},
    {
        rdata_00898210_ref, data_008EF998_ref + 0xc, &nfs_code_5209792
    }
};
NFS_COPY_ALIAS(data_008EFB3C, group_008EFB3C, 0x0);
NFS_COPY_ALIAS(data_008EFB40, group_008EFB3C, 0x4);

using SfxClass_008EFB4C = AudioFactoryStorage<Data_008EFB4C, Data_008EFB50>;
static_assert(offsetof(SfxClass_008EFB4C, details) == 0x4);
NFS_COPY_DATA(0x008EFB4C)
SfxClass_008EFB4C NFS_COPY_NAME(group_008EFB4C) = {
    {0x0020, 0x02, 0x00},
    {
        rdata_008981FC_ref, data_008EF998_ref + 0xc, &nfs_code_5209904
    }
};
NFS_COPY_ALIAS(data_008EFB4C, group_008EFB4C, 0x0);
NFS_COPY_ALIAS(data_008EFB50, group_008EFB4C, 0x4);

using SfxClass_008EFB5C = AudioFactoryStorage<Data_008EFB5C, Data_008EFB60>;
static_assert(offsetof(SfxClass_008EFB5C, details) == 0x4);
NFS_COPY_DATA(0x008EFB5C)
SfxClass_008EFB5C NFS_COPY_NAME(group_008EFB5C) = {
    {0x0120, 0x02, 0x00},
    {
        rdata_008981E8_ref, data_008EF998_ref + 0xc, &nfs_code_5210016
    }
};
NFS_COPY_ALIAS(data_008EFB5C, group_008EFB5C, 0x0);
NFS_COPY_ALIAS(data_008EFB60, group_008EFB5C, 0x4);

using SfxClass_008EFB6C = AudioFactoryStorage<Data_008EFB6C, Data_008EFB70>;
static_assert(offsetof(SfxClass_008EFB6C, details) == 0x4);
NFS_COPY_DATA(0x008EFB6C)
SfxClass_008EFB6C NFS_COPY_NAME(group_008EFB6C) = {
    {0x0050, 0x02, 0x00},
    {
        rdata_008981D8_ref, data_008EF998_ref + 0xc, &nfs_code_5210192
    }
};
NFS_COPY_ALIAS(data_008EFB6C, group_008EFB6C, 0x0);
NFS_COPY_ALIAS(data_008EFB70, group_008EFB6C, 0x4);

using SfxClass_008EFB7C = AudioFactoryStorage<Data_008EFB7C, Data_008EFB80>;
static_assert(offsetof(SfxClass_008EFB7C, details) == 0x4);
NFS_COPY_DATA(0x008EFB7C)
SfxClass_008EFB7C NFS_COPY_NAME(group_008EFB7C) = {
    {0x00b0, 0x02, 0x00},
    {
        rdata_008981CC_ref, data_008EF998_ref + 0xc, &nfs_code_5210368
    }
};
NFS_COPY_ALIAS(data_008EFB7C, group_008EFB7C, 0x0);
NFS_COPY_ALIAS(data_008EFB80, group_008EFB7C, 0x4);

using SfxClass_008EFB8C = AudioFactoryStorage<Data_008EFB8C, Data_008EFB90>;
static_assert(offsetof(SfxClass_008EFB8C, details) == 0x4);
NFS_COPY_DATA(0x008EFB8C)
SfxClass_008EFB8C NFS_COPY_NAME(group_008EFB8C) = {
    {0x0000, 0x07, 0x00},
    {
        rdata_008981B8_ref, data_008EF998_ref + 0xc, &nfs_code_5210480
    }
};
NFS_COPY_ALIAS(data_008EFB8C, group_008EFB8C, 0x0);
NFS_COPY_ALIAS(data_008EFB90, group_008EFB8C, 0x4);

using SfxClass_008EFB9C = AudioFactoryStorage<Data_008EFB9C, Data_008EFBA0>;
static_assert(offsetof(SfxClass_008EFB9C, details) == 0x4);
NFS_COPY_DATA(0x008EFB9C)
SfxClass_008EFB9C NFS_COPY_NAME(group_008EFB9C) = {
    {0x0000, 0x08, 0x00},
    {
        rdata_008981A8_ref, data_008EF998_ref + 0xc, &nfs_code_5210592
    }
};
NFS_COPY_ALIAS(data_008EFB9C, group_008EFB9C, 0x0);
NFS_COPY_ALIAS(data_008EFBA0, group_008EFB9C, 0x4);

using SfxClass_008EFBAC = AudioFactoryStorage<Data_008EFBAC, Data_008EFBB0>;
static_assert(offsetof(SfxClass_008EFBAC, details) == 0x4);
NFS_COPY_DATA(0x008EFBAC)
SfxClass_008EFBAC NFS_COPY_NAME(group_008EFBAC) = {
    {0x0000, 0x08, 0x00},
    {
        rdata_00898194_ref, data_008EE784_ref + 0xc, &nfs_code_5102128
    }
};
NFS_COPY_ALIAS(data_008EFBAC, group_008EFBAC, 0x0);
NFS_COPY_ALIAS(data_008EFBB0, group_008EFBAC, 0x4);

using SfxClass_008EFBBC = AudioFactoryStorage<Data_008EFBBC, Data_008EFBC0>;
static_assert(offsetof(SfxClass_008EFBBC, details) == 0x4);
NFS_COPY_DATA(0x008EFBBC)
SfxClass_008EFBBC NFS_COPY_NAME(group_008EFBBC) = {
    {0x0020, 0x00, 0x00},
    {
        rdata_00898184_ref, data_008EF998_ref + 0xc, &nfs_code_5210704
    }
};
NFS_COPY_ALIAS(data_008EFBBC, group_008EFBBC, 0x0);
NFS_COPY_ALIAS(data_008EFBC0, group_008EFBBC, 0x4);

using SfxClass_008EFBCC = AudioFactoryStorage<Data_008EFBCC, Data_008EFBD0>;
static_assert(offsetof(SfxClass_008EFBCC, details) == 0x4);
NFS_COPY_DATA(0x008EFBCC)
SfxClass_008EFBCC NFS_COPY_NAME(group_008EFBCC) = {
    {0x0010, 0x00, 0x00},
    {
        rdata_00898174_ref, data_008EF998_ref + 0xc, &nfs_code_5210848
    }
};
NFS_COPY_ALIAS(data_008EFBCC, group_008EFBCC, 0x0);
NFS_COPY_ALIAS(data_008EFBD0, group_008EFBCC, 0x4);

using SfxClass_008EFBDC = AudioFactoryStorage<Data_008EFBDC, Data_008EFBE0>;
static_assert(offsetof(SfxClass_008EFBDC, details) == 0x4);
NFS_COPY_DATA(0x008EFBDC)
SfxClass_008EFBDC NFS_COPY_NAME(group_008EFBDC) = {
    {0x0030, 0x00, 0x00},
    {
        rdata_0089815C_ref, data_008EE784_ref + 0xc, &nfs_code_5139456,
        {0x0030, 0x00, 0x00}
    }
};
NFS_COPY_ALIAS(data_008EFBDC, group_008EFBDC, 0x0);
NFS_COPY_ALIAS(data_008EFBE0, group_008EFBDC, 0x4);

NFS_COPY_DATA(0x008EFBF0)
Data_008EFBF0 NFS_COPY_NAME(data_008EFBF0) = {
    {rdata_0089814C_ref, data_008EF998_ref + 0xc}, &nfs_code_5210960
};

using SfxClass_008EFBFC = AudioFactoryStorage<Data_008EFBFC, Data_008EFC00>;
static_assert(offsetof(SfxClass_008EFBFC, details) == 0x4);
NFS_COPY_DATA(0x008EFBFC)
SfxClass_008EFBFC NFS_COPY_NAME(group_008EFBFC) = {
    {0x0070, 0x00, 0x00},
    {
        rdata_0089813C_ref, data_008EF998_ref + 0xc, &nfs_code_5211104
    }
};
NFS_COPY_ALIAS(data_008EFBFC, group_008EFBFC, 0x0);
NFS_COPY_ALIAS(data_008EFC00, group_008EFBFC, 0x4);

using SfxClass_008EFC0C = AudioFactoryStorage<Data_008EFC0C, Data_008EFC10>;
static_assert(offsetof(SfxClass_008EFC0C, details) == 0x4);
NFS_COPY_DATA(0x008EFC0C)
SfxClass_008EFC0C NFS_COPY_NAME(group_008EFC0C) = {
    {0x0000, 0x05, 0x00},
    {
        rdata_00898124_ref, data_008EF998_ref + 0xc, &nfs_code_5211248
    }
};
NFS_COPY_ALIAS(data_008EFC0C, group_008EFC0C, 0x0);
NFS_COPY_ALIAS(data_008EFC10, group_008EFC0C, 0x4);

using SfxClass_008EFC1C = AudioFactoryStorage<Data_008EFC1C, Data_008EFC20>;
static_assert(offsetof(SfxClass_008EFC1C, details) == 0x4);
NFS_COPY_DATA(0x008EFC1C)
SfxClass_008EFC1C NFS_COPY_NAME(group_008EFC1C) = {
    {0x0000, 0x05, 0x00},
    {
        rdata_00898110_ref, data_008EE7C0_ref, &nfs_code_5139792
    }
};
NFS_COPY_ALIAS(data_008EFC1C, group_008EFC1C, 0x0);
NFS_COPY_ALIAS(data_008EFC20, group_008EFC1C, 0x4);

using SfxClass_008EFC2C = AudioFactoryStorage<Data_008EFC2C, Data_008EFC30>;
static_assert(offsetof(SfxClass_008EFC2C, details) == 0x4);
NFS_COPY_DATA(0x008EFC2C)
SfxClass_008EFC2C NFS_COPY_NAME(group_008EFC2C) = {
    {0x0020, 0x05, 0x00},
    {
        rdata_008980FC_ref, data_008EF998_ref + 0xc, &nfs_code_5211392
    }
};
NFS_COPY_ALIAS(data_008EFC2C, group_008EFC2C, 0x0);
NFS_COPY_ALIAS(data_008EFC30, group_008EFC2C, 0x4);

using SfxClass_008EFC3C = AudioFactoryStorage<Data_008EFC3C, Data_008EFC40>;
static_assert(offsetof(SfxClass_008EFC3C, details) == 0x4);
NFS_COPY_DATA(0x008EFC3C)
SfxClass_008EFC3C NFS_COPY_NAME(group_008EFC3C) = {
    {0x0140, 0x0c, 0x00},
    {
        rdata_008980E8_ref, data_008EFC2C_ref, &nfs_code_5217232
    }
};
NFS_COPY_ALIAS(data_008EFC3C, group_008EFC3C, 0x0);
NFS_COPY_ALIAS(data_008EFC40, group_008EFC3C, 0x4);

using SfxClass_008EFC4C = AudioFactoryStorage<Data_008EFC4C, Data_008EFC50>;
static_assert(offsetof(SfxClass_008EFC4C, details) == 0x4);
NFS_COPY_DATA(0x008EFC4C)
SfxClass_008EFC4C NFS_COPY_NAME(group_008EFC4C) = {
    {0x0010, 0x05, 0x00},
    {
        rdata_008980D4_ref, data_008EF998_ref + 0xc, &nfs_code_5211616
    }
};
NFS_COPY_ALIAS(data_008EFC4C, group_008EFC4C, 0x0);
NFS_COPY_ALIAS(data_008EFC50, group_008EFC4C, 0x4);

NFS_COPY_DATA(0x008EFC5C)
float NFS_COPY_NAME(data_008EFC5C) = 0.8f;

using SfxClass_008EFC70 = AudioFactoryStorage<Data_008EFC70, Data_008EFC74>;
static_assert(offsetof(SfxClass_008EFC70, details) == 0x4);
NFS_COPY_DATA(0x008EFC70)
SfxClass_008EFC70 NFS_COPY_NAME(group_008EFC70) = {
    {0x00d0, 0x02, 0x00},
    {
        rdata_008980C0_ref, data_008EF998_ref + 0xc, &nfs_code_5211760
    }
};
NFS_COPY_ALIAS(data_008EFC70, group_008EFC70, 0x0);
NFS_COPY_ALIAS(data_008EFC74, group_008EFC70, 0x4);

using SfxClass_008EFC80 = AudioFactoryStorage<Data_008EFC80, Data_008EFC84>;
static_assert(offsetof(SfxClass_008EFC80, details) == 0x4);
NFS_COPY_DATA(0x008EFC80)
SfxClass_008EFC80 NFS_COPY_NAME(group_008EFC80) = {
    {0x0100, 0x02, 0x00},
    {
        rdata_008980B0_ref, data_008EF998_ref + 0xc, &nfs_code_5211872
    }
};
NFS_COPY_ALIAS(data_008EFC80, group_008EFC80, 0x0);
NFS_COPY_ALIAS(data_008EFC84, group_008EFC80, 0x4);

NFS_COPY_DATA(0x008EFC90)
Data_008EFC90 NFS_COPY_NAME(data_008EFC90) = {
    0x00000000u, 0x00000001u, 0x00000002u, 0x00000003u, 0x00000004u,
    0x00000005u, 0x00000006u, 0x00000007u, 0x00000008u, 0x00000009u,
    0x0000000au, 0x0000000bu
};

NFS_COPY_DATA(0x008F86F8)
constinit audio::AudioFeatureGates NFS_COPY_NAME(audioFeatureGates){1u, 1u, 1u, 1u};

NFS_COPY_ALIAS(data_008F86F8, audioFeatureGates, 0);
NFS_COPY_ALIAS(data_008F86FC, audioFeatureGates, 4);
NFS_COPY_ALIAS(data_008F8700, audioFeatureGates, 8);
NFS_COPY_ALIAS(data_008F8704, audioFeatureGates, 12);

NFS_COPY_DATA(0x008EFA38)
Data_008EFA38 NFS_COPY_NAME(data_008EFA38) = {0x01, {0x00, 0x00, 0x00}};

NFS_COPY_DATA(0x00901BC8)
uint32_t NFS_COPY_NAME(data_00901BC8) = 0x00000003u;

}  // namespace nfs::copy

namespace nfs::audio {

using namespace ::nfs::copy;

NFS_COPY_DATA(0x008EFCC0)
EffectBankNameArray NFS_COPY_NAME(effectBankNames) = {
    reinterpret_cast<const char*>(rdata_008980A0_ref),
    reinterpret_cast<const char*>(rdata_00898094_ref),
    reinterpret_cast<const char*>(rdata_00898084_ref),
    reinterpret_cast<const char*>(rdata_00898078_ref),
    reinterpret_cast<const char*>(rdata_00898068_ref),
    reinterpret_cast<const char*>(rdata_00898054_ref),
    reinterpret_cast<const char*>(rdata_0089803C_ref),
    reinterpret_cast<const char*>(rdata_0089802C_ref),
    reinterpret_cast<const char*>(rdata_00898020_ref),
    reinterpret_cast<const char*>(rdata_00898084_ref),
    reinterpret_cast<const char*>(rdata_008980A0_ref),
    reinterpret_cast<const char*>(rdata_00898094_ref)
};
NFS_COPY_ALIAS(data_008EFCC0, effectBankNames, 0);

}  // namespace nfs::audio

namespace nfs::copy {

NFS_COPY_DATA(0x008EFCF0)
uint32_t NFS_COPY_NAME(data_008EFCF0) = 0x00000001u;

using SfxClass_008EFCF4 = AudioFactoryStorage<Data_008EFCF4, Data_008EFCF8>;
static_assert(offsetof(SfxClass_008EFCF4, details) == 0x4);
NFS_COPY_DATA(0x008EFCF4)
SfxClass_008EFCF4 NFS_COPY_NAME(group_008EFCF4) = {
    {0x0110, 0x04, 0x00},
    {
        rdata_00898010_ref, data_008EF998_ref + 0xc, &nfs_code_5211984
    }
};
NFS_COPY_ALIAS(data_008EFCF4, group_008EFCF4, 0x0);
NFS_COPY_ALIAS(data_008EFCF8, group_008EFCF4, 0x4);

using SfxClass_008EFD04 = AudioFactoryStorage<Data_008EFD04, Data_008EFD0C>;
static_assert(offsetof(SfxClass_008EFD04, details) == 0x8);
NFS_COPY_DATA(0x008EFD04)
SfxClass_008EFD04 NFS_COPY_NAME(group_008EFD04) = {
    {40, {0x0000, 0x01, 0x01}},
    {
        {rdata_00897FFC_ref, data_008EF998_ref + 0xc}, &nfs_code_5212128
    }
};
NFS_COPY_ALIAS(data_008EFD04, group_008EFD04, 0x0);
NFS_COPY_ALIAS(data_008EFD0C, group_008EFD04, 0x8);

using SfxClass_008EFD58 = AudioFactoryStorage<Data_008EFD58, Data_008EFD5C>;
static_assert(offsetof(SfxClass_008EFD58, details) == 0x4);
NFS_COPY_DATA(0x008EFD58)
SfxClass_008EFD58 NFS_COPY_NAME(group_008EFD58) = {
    {0x0010, 0x01, 0x01},
    {
        rdata_00897FEC_ref, data_008EFD04_ref + 0x4, &nfs_code_5217440
    }
};
NFS_COPY_ALIAS(data_008EFD58, group_008EFD58, 0x0);
NFS_COPY_ALIAS(data_008EFD5C, group_008EFD58, 0x4);

using SfxClass_008EFD68 = AudioFactoryStorage<Data_008EFD68, Data_008EFD6C>;
static_assert(offsetof(SfxClass_008EFD68, details) == 0x4);
NFS_COPY_DATA(0x008EFD68)
SfxClass_008EFD68 NFS_COPY_NAME(group_008EFD68) = {
    {0x0000, 0x0b, 0x00},
    {
        rdata_00897FD8_ref, data_008EF998_ref + 0xc, &nfs_code_5213120
    }
};
NFS_COPY_ALIAS(data_008EFD68, group_008EFD68, 0x0);
NFS_COPY_ALIAS(data_008EFD6C, group_008EFD68, 0x4);

NFS_COPY_DATA(0x008EFD78)
uint32_t NFS_COPY_NAME(data_008EFD78) = 0xffffffffu;

NFS_COPY_DATA(0x008EFD7C)
uint32_t NFS_COPY_NAME(data_008EFD7C) = 0xffffffffu;

NFS_COPY_DATA(0x008EFD80)
Data_008EFD80 NFS_COPY_NAME(data_008EFD80) = {0x01, {0x00, 0x00, 0x00}};

using SfxClass_008EFD84 = AudioFactoryStorage<Data_008EFD84, Data_008EFD88>;
static_assert(offsetof(SfxClass_008EFD84, details) == 0x4);
NFS_COPY_DATA(0x008EFD84)
SfxClass_008EFD84 NFS_COPY_NAME(group_008EFD84) = {
    {0x0050, 0x00, 0x00},
    {
        rdata_00897FC4_ref, data_008EF998_ref + 0xc, &nfs_code_5213232
    }
};
NFS_COPY_ALIAS(data_008EFD84, group_008EFD84, 0x0);
NFS_COPY_ALIAS(data_008EFD88, group_008EFD84, 0x4);

using SfxClass_008EFD94 = AudioFactoryStorage<Data_008EFD94, Data_008EFD98>;
static_assert(offsetof(SfxClass_008EFD94, details) == 0x4);
NFS_COPY_DATA(0x008EFD94)
SfxClass_008EFD94 NFS_COPY_NAME(group_008EFD94) = {
    {0x0060, 0x00, 0x00},
    {
        rdata_00897FB0_ref, data_008EF998_ref + 0xc, &nfs_code_5213344
    }
};
NFS_COPY_ALIAS(data_008EFD94, group_008EFD94, 0x0);
NFS_COPY_ALIAS(data_008EFD98, group_008EFD94, 0x4);

using SfxClass_008EFDA4 = AudioFactoryStorage<Data_008EFDA4, Data_008EFDA8>;
static_assert(offsetof(SfxClass_008EFDA4, details) == 0x4);
NFS_COPY_DATA(0x008EFDA4)
SfxClass_008EFDA4 NFS_COPY_NAME(group_008EFDA4) = {
    {0x0020, 0x00, 0x00},
    {
        rdata_00897F9C_ref, data_008EE784_ref + 0xc, &nfs_code_5145376
    }
};
NFS_COPY_ALIAS(data_008EFDA4, group_008EFDA4, 0x0);
NFS_COPY_ALIAS(data_008EFDA8, group_008EFDA4, 0x4);

using SfxClass_008EFDB4 = AudioFactoryStorage<Data_008EFDB4, Data_008EFDB8>;
static_assert(offsetof(SfxClass_008EFDB4, details) == 0x4);
NFS_COPY_DATA(0x008EFDB4)
SfxClass_008EFDB4 NFS_COPY_NAME(group_008EFDB4) = {
    {0x0000, 0x06, 0x00},
    {
        rdata_00897F84_ref, data_008EE784_ref + 0xc, &nfs_code_5114688
    }
};
NFS_COPY_ALIAS(data_008EFDB4, group_008EFDB4, 0x0);
NFS_COPY_ALIAS(data_008EFDB8, group_008EFDB4, 0x4);

using SfxClass_008EFDC4 = AudioFactoryStorage<Data_008EFDC4, Data_008EFDC8>;
static_assert(offsetof(SfxClass_008EFDC4, details) == 0x4);
NFS_COPY_DATA(0x008EFDC4)
SfxClass_008EFDC4 NFS_COPY_NAME(group_008EFDC4) = {
    {0x0000, 0x06, 0x00},
    {
        rdata_00897F70_ref, data_008EF998_ref + 0xc, &nfs_code_5213520
    }
};
NFS_COPY_ALIAS(data_008EFDC4, group_008EFDC4, 0x0);
NFS_COPY_ALIAS(data_008EFDC8, group_008EFDC4, 0x4);

using SfxClass_008EFDD4 = AudioFactoryStorage<Data_008EFDD4, Data_008EFDD8>;
static_assert(offsetof(SfxClass_008EFDD4, details) == 0x4);
NFS_COPY_DATA(0x008EFDD4)
SfxClass_008EFDD4 NFS_COPY_NAME(group_008EFDD4) = {
    {0x0130, 0x02, 0x00},
    {
        rdata_00897F60_ref, data_008EF998_ref + 0xc, &nfs_code_5213696
    }
};
NFS_COPY_ALIAS(data_008EFDD4, group_008EFDD4, 0x0);
NFS_COPY_ALIAS(data_008EFDD8, group_008EFDD4, 0x4);

using SfxClass_008EFDE4 = AudioFactoryStorage<Data_008EFDE4, Data_008EFDE8>;
static_assert(offsetof(SfxClass_008EFDE4, details) == 0x4);
NFS_COPY_DATA(0x008EFDE4)
SfxClass_008EFDE4 NFS_COPY_NAME(group_008EFDE4) = {
    {0x00e0, 0x0c, 0x00},
    {
        rdata_00897F4C_ref, data_008EFC4C_ref, &nfs_code_5213840
    }
};
NFS_COPY_ALIAS(data_008EFDE4, group_008EFDE4, 0x0);
NFS_COPY_ALIAS(data_008EFDE8, group_008EFDE4, 0x4);

using SfxClass_008EFDF4 = AudioFactoryStorage<Data_008EFDF4, Data_008EFDF8>;
static_assert(offsetof(SfxClass_008EFDF4, details) == 0x4);
NFS_COPY_DATA(0x008EFDF4)
SfxClass_008EFDF4 NFS_COPY_NAME(group_008EFDF4) = {
    {0x00f0, 0x0c, 0x00},
    {
        rdata_00897F34_ref + 0x4, data_008EE7C0_ref, &nfs_code_5145936,
        {0x00000018u, 0x00000120u}, rdata_00890978_ref
    }
};
NFS_COPY_ALIAS(data_008EFDF4, group_008EFDF4, 0x0);
NFS_COPY_ALIAS(data_008EFDF8, group_008EFDF4, 0x4);

NFS_COPY_DATA(0x008F0230)
Data_008F0230 NFS_COPY_NAME(data_008F0230) = {
    reinterpret_cast<const char*>(rdata_00897D4C_ref), 0x4683, 0x0362
};

NFS_COPY_DATA(0x008F0238)
Data_008F0238 NFS_COPY_NAME(data_008F0238) = {
    reinterpret_cast<const char*>(rdata_00897D40_ref), 0x4683, 0x4321
};

NFS_COPY_DATA(0x008F0240)
Data_008F0240 NFS_COPY_NAME(data_008F0240) = {
    reinterpret_cast<const char*>(rdata_00897D30_ref), 0x383f, 0x0783
};

NFS_COPY_DATA(0x008F0248)
Data_008F0248 NFS_COPY_NAME(data_008F0248) = {
    reinterpret_cast<const char*>(rdata_00897D2C_ref), 0x383f, 0x198b
};

NFS_COPY_DATA(0x008F0250)
Data_008F0250 NFS_COPY_NAME(data_008F0250) = {
    reinterpret_cast<const char*>(rdata_00897D20_ref), 0x383f, 0x7859
};

NFS_COPY_DATA(0x008F0258)
Data_008F0258 NFS_COPY_NAME(data_008F0258) = {
    reinterpret_cast<const char*>(rdata_00897D14_ref), 0x383f, 0x603f
};

NFS_COPY_DATA(0x008F0260)
Data_008F0260 NFS_COPY_NAME(data_008F0260) = {
    reinterpret_cast<const char*>(rdata_00897D08_ref), 0x383f, 0x6f12
};

NFS_COPY_DATA(0x008F0268)
Data_008F0268 NFS_COPY_NAME(data_008F0268) = {
    reinterpret_cast<const char*>(rdata_00897CFC_ref), 0x383f, 0x3686
};

NFS_COPY_DATA(0x008F0270)
Data_008F0270 NFS_COPY_NAME(data_008F0270) = {
    reinterpret_cast<const char*>(rdata_00897CEC_ref), 0x383f, 0x1901
};

NFS_COPY_DATA(0x008F0278)
Data_008F0278 NFS_COPY_NAME(data_008F0278) = {
    reinterpret_cast<const char*>(rdata_00897CDC_ref), 0x1981, 0x2c48
};

NFS_COPY_DATA(0x008F0280)
Data_008F0280 NFS_COPY_NAME(data_008F0280) = {
    reinterpret_cast<const char*>(rdata_00897CC8_ref), 0x1981, 0x1b49
};

NFS_COPY_DATA(0x008F0288)
Data_008F0288 NFS_COPY_NAME(data_008F0288) = {
    reinterpret_cast<const char*>(rdata_00897CBC_ref), 0x1981, 0x0002
};

NFS_COPY_DATA(0x008F0290)
Data_008F0290 NFS_COPY_NAME(data_008F0290) = {
    reinterpret_cast<const char*>(rdata_00897CB0_ref), 0x1981, 0x58ab
};

NFS_COPY_DATA(0x008F0298)
Data_008F0298 NFS_COPY_NAME(data_008F0298) = {
    reinterpret_cast<const char*>(rdata_00897CA8_ref), 0x1981, 0x0dd5
};

NFS_COPY_DATA(0x008F02A0)
Data_008F02A0 NFS_COPY_NAME(data_008F02A0) = {
    reinterpret_cast<const char*>(rdata_00897C98_ref), 0x1981, 0x31ed
};

NFS_COPY_DATA(0x008F02A8)
Data_008F02A8 NFS_COPY_NAME(data_008F02A8) = {
    reinterpret_cast<const char*>(rdata_00897C8C_ref), 0x1981, 0x5be3
};

NFS_COPY_DATA(0x008F02B0)
Data_008F02B0 NFS_COPY_NAME(data_008F02B0) = {
    reinterpret_cast<const char*>(rdata_00897C80_ref), 0x1981, 0x5d9e
};

NFS_COPY_DATA(0x008F02B8)
Data_008F02B8 NFS_COPY_NAME(data_008F02B8) = {
    reinterpret_cast<const char*>(rdata_00897C6C_ref), 0x3332, 0x2629
};

NFS_COPY_DATA(0x008F02C0)
Data_008F02C0 NFS_COPY_NAME(data_008F02C0) = {
    reinterpret_cast<const char*>(rdata_00897C58_ref), 0x3332, 0x1e3d
};

NFS_COPY_DATA(0x008F02C8)
Data_008F02C8 NFS_COPY_NAME(data_008F02C8) = {
    reinterpret_cast<const char*>(rdata_00897C40_ref), 0x3332, 0x60e7
};

NFS_COPY_DATA(0x008F02D0)
Data_008F02D0 NFS_COPY_NAME(data_008F02D0) = {
    reinterpret_cast<const char*>(rdata_00897C34_ref), 0x3332, 0x0de5
};

NFS_COPY_DATA(0x008F02D8)
Data_008F02D8 NFS_COPY_NAME(data_008F02D8) = {
    reinterpret_cast<const char*>(rdata_00897C28_ref), 0x3ee6, 0x1a8b
};

NFS_COPY_DATA(0x008F02E0)
Data_008F02E0 NFS_COPY_NAME(data_008F02E0) = {
    reinterpret_cast<const char*>(rdata_00897C1C_ref), 0x3ee6, 0x439c
};

NFS_COPY_DATA(0x008F02E8)
Data_008F02E8 NFS_COPY_NAME(data_008F02E8) = {
    reinterpret_cast<const char*>(rdata_00897C0C_ref), 0x3ee6, 0x7937
};

NFS_COPY_DATA(0x008F02F0)
Data_008F02F0 NFS_COPY_NAME(data_008F02F0) = {
    reinterpret_cast<const char*>(rdata_00897BFC_ref), 0x3ee6, 0x723e
};

NFS_COPY_DATA(0x008F02F8)
Data_008F02F8 NFS_COPY_NAME(data_008F02F8) = {
    reinterpret_cast<const char*>(rdata_00897BF4_ref), 0x3ee6, 0x005f
};

NFS_COPY_DATA(0x008F0300)
Data_008F0300 NFS_COPY_NAME(data_008F0300) = {
    reinterpret_cast<const char*>(rdata_00897BE4_ref), 0x3ee6, 0x6508
};

NFS_COPY_DATA(0x008F0308)
Data_008F0308 NFS_COPY_NAME(data_008F0308) = {
    reinterpret_cast<const char*>(rdata_00897BD4_ref), 0x3ee6, 0x0990
};

NFS_COPY_DATA(0x008F0310)
Data_008F0310 NFS_COPY_NAME(data_008F0310) = {
    reinterpret_cast<const char*>(rdata_00897BC4_ref), 0x3ee6, 0x6048
};

NFS_COPY_DATA(0x008F0318)
Data_008F0318 NFS_COPY_NAME(data_008F0318) = {
    reinterpret_cast<const char*>(rdata_00897BB8_ref), 0x3ee6, 0x5390
};

NFS_COPY_DATA(0x008F0320)
Data_008F0320 NFS_COPY_NAME(data_008F0320) = {
    reinterpret_cast<const char*>(rdata_00897BAC_ref), 0x3ee6, 0x23b1
};

NFS_COPY_DATA(0x008F0328)
Data_008F0328 NFS_COPY_NAME(data_008F0328) = {
    reinterpret_cast<const char*>(rdata_00897BA4_ref), 0x3ee6, 0x61f6
};

NFS_COPY_DATA(0x008F0330)
Data_008F0330 NFS_COPY_NAME(data_008F0330) = {
    reinterpret_cast<const char*>(rdata_00897B98_ref), 0x3ee6, 0x46af
};

NFS_COPY_DATA(0x008F0338)
Data_008F0338 NFS_COPY_NAME(data_008F0338) = {
    reinterpret_cast<const char*>(rdata_00897B8C_ref), 0x3ee6, 0x0625
};

NFS_COPY_DATA(0x008F0340)
Data_008F0340 NFS_COPY_NAME(data_008F0340) = {
    reinterpret_cast<const char*>(rdata_00897B78_ref), 0x344f, 0x1f9a
};

NFS_COPY_DATA(0x008F0348)
Data_008F0348 NFS_COPY_NAME(data_008F0348) = {
    reinterpret_cast<const char*>(rdata_00897B68_ref), 0x344f, 0x3512
};

NFS_COPY_DATA(0x008F0350)
Data_008F0350 NFS_COPY_NAME(data_008F0350) = {
    reinterpret_cast<const char*>(rdata_00897B54_ref), 0x344f, 0x5fa3
};

NFS_COPY_DATA(0x008F0358)
Data_008F0358 NFS_COPY_NAME(data_008F0358) = {
    reinterpret_cast<const char*>(rdata_00897B48_ref), 0x5ef2, 0x5ef2
};

NFS_COPY_DATA(0x008F0360)
Data_008F0360 NFS_COPY_NAME(data_008F0360) = {
    reinterpret_cast<const char*>(rdata_00897B34_ref), 0x0be4, 0x67d1
};

NFS_COPY_DATA(0x008F0368)
Data_008F0368 NFS_COPY_NAME(data_008F0368) = {
    reinterpret_cast<const char*>(rdata_00897B24_ref), 0x0be4, 0x2052
};

NFS_COPY_DATA(0x008F0370)
Data_008F0370 NFS_COPY_NAME(data_008F0370) = {
    reinterpret_cast<const char*>(rdata_00897B0C_ref), 0x0be4, 0x3b39
};

NFS_COPY_DATA(0x008F0378)
Data_008F0378 NFS_COPY_NAME(data_008F0378) = {
    reinterpret_cast<const char*>(rdata_00897AFC_ref), 0x0be4, 0x4888,
    {0x00000000u, 0x0000000eu, 0x0000000du, 0x0000000bu, 0x00000000u}
};

NFS_COPY_DATA(0x008F0394)
Data_008F0394 NFS_COPY_NAME(data_008F0394) = {
    {
        rdata_00897AE0_ref, rdata_00897AC0_ref, rdata_00897AA0_ref,
        rdata_00897A80_ref, rdata_00897A74_ref, rdata_00897A64_ref,
        rdata_00897A54_ref, rdata_00897A40_ref + 0x8
    },
    {
        0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
        0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00007fffu
    }
};

NFS_COPY_DATA(0x008F2268)
Data_008F2268 NFS_COPY_NAME(data_008F2268) = {"MAIN_CAR", {}};

NFS_COPY_DATA(0x00901BC4)
float NFS_COPY_NAME(data_00901BC4) = 1.0f;

NFS_COPY_DATA(0x009020A0)
Data_009020A0 NFS_COPY_NAME(data_009020A0) = {1.0f, {}};

NFS_COPY_DATA(0x0090BB90)
Data_0090BB90 NFS_COPY_NAME(data_0090BB90) = {
    &nfs_code_8495037, &nfs_code_8495094, &nfs_code_8495151, &nfs_code_8495276,
    &nfs_code_8495315, &nfs_code_8495370, &nfs_code_8495462, &nfs_code_8495498,
    &nfs_code_8495534, &nfs_code_8495036, &nfs_code_8495036, &nfs_code_8495036
};

NFS_COPY_DATA(0x0090BBC0)
Data_0090BBC0 NFS_COPY_NAME(data_0090BBC0) = {
    &nfs_code_8495640, &nfs_code_8495672, &nfs_code_8495705, &nfs_code_8495738,
    &nfs_code_8495752, &nfs_code_8495787, &nfs_code_8495821, &nfs_code_8495853,
    &nfs_code_8495885, &nfs_code_8495919, &nfs_code_8495919, &nfs_code_8495919
};

NFS_COPY_DATA(0x0090BCE0)
uint32_t NFS_COPY_NAME(data_0090BCE0) = 0x00000064u;

NFS_COPY_DATA(0x0090BCE4)
uint32_t NFS_COPY_NAME(data_0090BCE4) = 0x00000001u;

NFS_COPY_DATA(0x0090C540)
Data_0090C540 NFS_COPY_NAME(data_0090C540) = {
    0x00000020u, 0x00000028u, 0x00000058u, 0x00000058u, 0x00000058u,
    0x00000040u, 0x00000020u, 0x00000034u, 0x00000024u, 0x00000028u
};

NFS_COPY_DATA(0x0090C568)
Data_0090C568 NFS_COPY_NAME(data_0090C568) = {
    0x00000004u, 0x00000008u, 0x00000004u, 0x00000004u, 0x00000008u,
    0x00000008u, 0x00000004u, 0x00000008u, 0x00000004u, 0x00000004u
};

NFS_COPY_DATA(0x0090D1E0)
Group_0090D1E0 NFS_COPY_NAME(group_0090D1E0) = {0x64, {0x20, {0x00, 0x00}}};
NFS_COPY_ALIAS(data_0090D1E0, group_0090D1E0, 0);
NFS_COPY_ALIAS(data_0090D1E1, group_0090D1E0, 1);

NFS_COPY_DATA(0x0090D1E4)
Data_0090D1E4 NFS_COPY_NAME(data_0090D1E4) = {0x00, {0x01, 0x00, 0x00}};

NFS_COPY_DATA(0x0090D234)
constinit ::nfs::audio::MessageBankGeneratorStorage NFS_COPY_NAME(messageBankGeneratorStorage) = {
    0xf22d0e56u, 0x883126e9u, 0xc624dd2fu,
    0x0702c49cu, 0x9e353f7du, 0x6fdf3b64u
};
NFS_COPY_ALIAS(data_0090D234, messageBankGeneratorStorage, 0x0);
NFS_COPY_ALIAS(data_0090D238, messageBankGeneratorStorage, 0x4);
NFS_COPY_ALIAS(data_0090D23C, messageBankGeneratorStorage, 0x8);
NFS_COPY_ALIAS(data_0090D240, messageBankGeneratorStorage, 0xc);
NFS_COPY_ALIAS(data_0090D244, messageBankGeneratorStorage, 0x10);
NFS_COPY_ALIAS(data_0090D248, messageBankGeneratorStorage, 0x14);

NFS_COPY_DATA(0x0090D24C)
uint32_t NFS_COPY_NAME(data_0090D24C) = 0x00000001u;

NFS_COPY_DATA(0x0090D250)
Data_0090D250 NFS_COPY_NAME(data_0090D250) = {
    0x00000001u, 0x00000004u, 0x00000010u, 0x00000040u, 0x00000100u,
    0x00000400u, 0x00001000u, 0x00004000u
};

NFS_COPY_DATA(0x0090D270)
uint32_t NFS_COPY_NAME(data_0090D270) = 0xf22d0e56u;

NFS_COPY_DATA(0x0090D274)
uint32_t NFS_COPY_NAME(data_0090D274) = 0x883126e9u;

NFS_COPY_DATA(0x0090D278)
uint32_t NFS_COPY_NAME(data_0090D278) = 0xc624dd2fu;

NFS_COPY_DATA(0x0090D27C)
uint32_t NFS_COPY_NAME(data_0090D27C) = 0x0702c49cu;

NFS_COPY_DATA(0x0090D280)
uint32_t NFS_COPY_NAME(data_0090D280) = 0x9e353f7du;

NFS_COPY_DATA(0x0090D284)
Data_0090D284 NFS_COPY_NAME(data_0090D284) = {
    {0x64, 0x3b, 0xdf},
    "oSPCHAUTHOR:  Tlbuild, Tuesday 05:07PM Aug 03, 2004, V3.18.00", {}
};

NFS_COPY_DATA(0x0090D334)
Data_0090D334 NFS_COPY_NAME(data_0090D334) = {
    rdata_00890978_ref, rdata_008C6A24_ref, rdata_008C6A18_ref,
    rdata_008C6A0C_ref, rdata_008C6A00_ref, rdata_008C69F4_ref,
    rdata_008C69E8_ref, rdata_008C69DC_ref, rdata_008C69D0_ref
};

NFS_COPY_DATA(0x0090D4E4)
Data_0090D4E4 NFS_COPY_NAME(data_0090D4E4) = {
    rdata_008C8234_ref, rdata_008C822C_ref, rdata_008C8224_ref
};

NFS_COPY_DATA(0x0090DB20)
Data_0090DB20 NFS_COPY_NAME(data_0090DB20) = {0x00, {}};

}  // namespace nfs::copy
