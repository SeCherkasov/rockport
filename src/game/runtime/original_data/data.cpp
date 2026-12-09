// .data: msvc.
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
#include "game/runtime/frame_timing_storage.h"
#include "game/anim/scenes/scene_dispatch_tables.h"
#include "game/runtime/frame_time_limit.h"
#include "game/runtime/original_data/objects.h"
#include "game/audio/registry/audio_factory_storage.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/runtime/diagnostics/math_errors.h"
#include "game/runtime/security_cookie_storage.h"
#include "game/runtime/thread_exception_handlers.h"
#include "game/runtime/locale/calendar_month_tables.h"
#include "game/runtime/locale/character_category.h"
#include "game/runtime/locale/conversion_category.h"
#include "game/runtime/locale/locale_category.h"
#include "game/runtime/locale/locale_category_registry.h"
#include "game/runtime/locale/time_category.h"
#include "game/runtime/locale/state.h"
#include "game/string/numbers/decimal_scale_factors.h"

namespace nfs::runtime {

NFS_COPY_DATA(0x00906980)
constinit unsigned securityCookieWord = 0xbb40e64eu;
NFS_COPY_ALIAS(data_00906980, runtime_security_cookie_word, 0);

NFS_COPY_DATA(0x00907394) __attribute__((aligned(4)))
constinit CalendarMonthTable NFS_COPY_NAME(leapCalendarMonths) = {{
        -1, 30, 59, 90, 120, 151, 181, 212,
        243, 273, 304, 334, 365,
}};
NFS_COPY_ALIAS(data_00907394, leapCalendarMonths, 0);
NFS_COPY_ALIAS(data_009073C4, leapCalendarMonths, 48);

NFS_COPY_DATA(0x009073C8) __attribute__((aligned(4)))
constinit CalendarMonthTable NFS_COPY_NAME(commonCalendarMonths) = {{
        -1, 30, 58, 89, 119, 150, 180, 211,
        242, 272, 303, 333, 364,
    }};
NFS_COPY_ALIAS(data_009073C8, commonCalendarMonths, 0);

}  // namespace nfs::runtime

namespace nfs::str::numbers {

NFS_COPY_DATA(0x009073FC) __attribute__((aligned(4)))
constinit DecimalScaleFactors NFS_COPY_NAME(decimalScaleFactors) = {
    0,
    {
        {{0x00000000u, 0x00000000u, 0x4002a000u}},
        {{0x00000000u, 0x00000000u, 0x4005c800u}},
        {{0x00000000u, 0x00000000u, 0x4008fa00u}},
        {{0x00000000u, 0x00000000u, 0x400c9c40u}},
        {{0x00000000u, 0x00000000u, 0x400fc350u}},
        {{0x00000000u, 0x00000000u, 0x4012f424u}},
        {{0x00000000u, 0x80000000u, 0x40169896u}},
        {{0x00000000u, 0x20000000u, 0x4019bebcu}},
        {{0x00000000u, 0xc9bf0400u, 0x40348e1bu}},
        {{0xa1000000u, 0x1bceccedu, 0x404ed3c2u}},
        {{0xb59ef020u, 0xada82b70u, 0x40699dc5u}},
        {{0x25fd5dd0u, 0x4f8e1ae5u, 0x4083eb19u}},
        {{0x95d79671u, 0x8d050e43u, 0x409eaf29u}},
        {{0x44a0bff9u, 0x8f1281edu, 0x40b98281u}},
        {{0xa6d53cbfu, 0x1f49ffcfu, 0x40d3c278u}},
        {{0x8ce0c66fu, 0x47c980e9u, 0x41a893bau}},
        {{0x556b85bcu, 0xf78d3927u, 0x427ce070u}},
        {{0xde8eddbcu, 0xebfb9df9u, 0x4351aa7eu}},
        {{0xe376e6a1u, 0x2f29f2ccu, 0x44268184u}},
        {{0xaa171028u, 0xe310aef8u, 0x44fac4c5u}},
        {{0xf3d4a7ebu, 0x4ae1ebf7u, 0x45cf957au}},
        {{0x91c7cc65u, 0xa0aea60eu, 0x46a3e319u}},
        {{0x0c17650du, 0x75868175u, 0x4d48c976u}},
        {{0xa7e44258u, 0x353b3993u, 0x53edb2b8u}},
        {{0x5de5a74du, 0x3b5dc53du, 0x5a929e8bu}},
        {{0xf0a65dffu, 0x54c020a1u, 0x61378ca5u}},
        {{0x5a8bfdd1u, 0x5d25d88bu, 0x67dbf989u}},
        {{0xf3f895aau, 0xc8a2bf27u, 0x6e80dd5du}},
        {{0x979bc94cu, 0x52028a20u, 0x7525c460u}},
    },
    0,
    {
        {{0xcccdcccdu, 0xccccccccu, 0x3ffbccccu}},
        {{0xd70a3d71u, 0x0a3d70a3u, 0x3ff8a3d7u}},
        {{0xdf3b645au, 0x6e978d4fu, 0x3ff58312u}},
        {{0x652cd3c3u, 0x1758e219u, 0x3ff1d1b7u}},
        {{0x84230fd0u, 0xac471b47u, 0x3feea7c5u}},
        {{0x69b6a640u, 0xbd05af6cu, 0x3feb8637u}},
        {{0x42bc3d33u, 0x94d5e57au, 0x3fe7d6bfu}},
        {{0xcefdfdc2u, 0x77118461u, 0x3fe4abccu}},
        {{0xe15b4c2fu, 0x94bec44du, 0x3fc9e695u}},
        {{0x3b53c492u, 0x14cd4475u, 0x3faf9abeu}},
        {{0x94ba67deu, 0x1ead4539u, 0x3f94cfb1u}},
        {{0xe2c62324u, 0x313bbabcu, 0x3f7a8b61u}},
        {{0xc1595561u, 0x7c53b17eu, 0x3f5fbb12u}},
        {{0x8d2feed7u, 0x8592be06u, 0x3f44fb15u}},
        {{0xe9a53f24u, 0xea27a539u, 0x3f2aa87fu}},
        {{0xe4a1ac7du, 0x467c64bcu, 0x3e55ddd0u}},
        {{0xcc067b63u, 0x83775423u, 0x3d8191ffu}},
        {{0x193afa91u, 0x4325637au, 0x3cacc031u}},
        {{0x38d18921u, 0xb8974782u, 0x3bd7fd00u}},
        {{0x085888dcu, 0xe3e8b11bu, 0x3b03a686u}},
        {{0x424584c6u, 0x7599b607u, 0x3a2edb37u}},
        {{0xd21c7133u, 0xee32db23u, 0x395a9049u}},
        {{0xc0be87a6u, 0x82a5da57u, 0x32b5a2a6u}},
        {{0x11b268e2u, 0x449f52a7u, 0x2c10b759u}},
        {{0x2de44925u, 0x534f3436u, 0x256bceaeu}},
        {{0xa404598fu, 0x7dc2dec0u, 0x1ec6e8fbu}},
        {{0x5a88e79eu, 0xbf3c9157u, 0x18228350u}},
        {{0x62654b4eu, 0xaf8f83fdu, 0x117d9406u}},
        {{0x9fde2de4u, 0x04c8d2ceu, 0x0ad8a6ddu}},
    },
};
NFS_COPY_ALIAS(data_009073FC, decimalScaleFactors, 0);

}  // namespace nfs::str::numbers

namespace nfs::runtime {
namespace locale_category_data {
extern const char nameAll[] __asm__("rdata_008BD0B8");
extern const char nameCollate[] __asm__("rdata_008BD0AC");
extern const char nameCharacter[] __asm__("rdata_008BD0A0");
extern const char nameMonetary[] __asm__("rdata_008BD094");
extern const char nameNumeric[] __asm__("rdata_008BD088");
extern const char nameTime[] __asm__("rdata_008BD080");
constexpr char* kInvariantName = locale_state_data::invariantName;
}  // namespace locale_category_data

NFS_COPY_DATA(0x00906BF0) __attribute__((aligned(4)))
constinit LocaleCategoryRegistry NFS_COPY_NAME(localeCategoryRegistry) = {
    {'C'},
    {
        {locale_category_data::nameAll, nullptr, &LocaleCategory::AcceptWithoutExtraResources},
        {locale_category_data::nameCollate, locale_category_data::kInvariantName,
         &LocaleCategory::AcceptWithoutExtraResources},
        {locale_category_data::nameCharacter, locale_category_data::kInvariantName,
         &LocaleCharacterCategory::Install},
        {locale_category_data::nameMonetary, locale_category_data::kInvariantName,
         &LocaleConversionCategory::InstallMonetary},
        {locale_category_data::nameNumeric, locale_category_data::kInvariantName,
         &LocaleConversionCategory::InstallNumeric},
        {locale_category_data::nameTime, locale_category_data::kInvariantName,
         &TimeLocaleCategory::Install},
    },
};
NFS_COPY_ALIAS(data_00906BF0, localeCategoryRegistry, 0);
NFS_COPY_ALIAS(data_00906C78, localeCategoryRegistry, 136);
NFS_COPY_ALIAS(data_00906C7C, localeCategoryRegistry, 140);
NFS_COPY_ALIAS(data_00906C80, localeCategoryRegistry, 144);
NFS_COPY_ALIAS(data_00906C94, localeCategoryRegistry, 164);

}  // namespace nfs::runtime

namespace nfs::copy {

NFS_COPY_DATA(0x008F82F0)
constinit unsigned NFS_COPY_NAME(videoTimingMode) = 0x00000002u;
NFS_COPY_ALIAS(data_008F82F0, videoTimingMode, 0);

using ::nfs::audio::AudioFactoryStorage;
NFS_COPY_CODE(5133152);
NFS_COPY_REF(rdata_008983B8);

NFS_COPY_CODE(4962704);
NFS_COPY_CODE(4964992);
NFS_COPY_CODE(4967296);
NFS_COPY_CODE(4968464);
NFS_COPY_CODE(4973392);
NFS_COPY_CODE(4976544);
NFS_COPY_CODE(4976896);
NFS_COPY_CODE(4977904);
NFS_COPY_CODE(4978608);
NFS_COPY_CODE(4978880);
NFS_COPY_CODE(4999792);
NFS_COPY_CODE(5004976);
NFS_COPY_CODE(5005248);
NFS_COPY_CODE(5005632);
NFS_COPY_CODE(5013408);
NFS_COPY_CODE(5015072);
NFS_COPY_CODE(5016096);
NFS_COPY_CODE(5016784);
NFS_COPY_CODE(5017200);
NFS_COPY_CODE(8168256);
NFS_COPY_REF(data_008EE66C);
NFS_COPY_REF(data_008EE6C8);
NFS_COPY_REF(data_008EE724);
NFS_COPY_REF(data_008EE728);
NFS_COPY_REF(data_008EE784);
NFS_COPY_REF(data_008EF998);
NFS_COPY_REF(rdata_00890978);
NFS_COPY_REF(animationStartupDispatch);
NFS_COPY_REF(rdata_00896564);
NFS_COPY_REF(rdata_0089657C);
NFS_COPY_REF(rdata_00896590);
NFS_COPY_REF(rdata_008965A4);
NFS_COPY_REF(rdata_008965B4);
NFS_COPY_REF(rdata_008965C8);
NFS_COPY_REF(rdata_008965D8);
NFS_COPY_REF(rdata_008965E8);
NFS_COPY_REF(rdata_008965FC);
NFS_COPY_REF(rdata_00896610);
NFS_COPY_REF(rdata_00896620);
NFS_COPY_REF(rdata_00896634);
NFS_COPY_REF(rdata_00896648);
NFS_COPY_REF(rdata_00896658);
NFS_COPY_REF(rdata_0089666C);
NFS_COPY_REF(rdata_00896680);
NFS_COPY_REF(rdata_00896690);
NFS_COPY_REF(rdata_008966A4);
NFS_COPY_REF(rdata_008966B4);
NFS_COPY_REF(rdata_008966C4);
NFS_COPY_REF(rdata_008983C4);
NFS_COPY_REF(rdata_0089B028);
NFS_COPY_REF(rdata_0089B63C);
NFS_COPY_REF(rdata_0089B650);
NFS_COPY_REF(rdata_008BCCD8);
NFS_COPY_REF(rdata_008BCCEC);
NFS_COPY_REF(rdata_008BD9E0);

NFS_COPY_DATA(0x008EB1F4)
Data_008EB1F4 NFS_COPY_NAME(data_008EB1F4) = {0x01, {0x00, 0x00, 0x00}};

NFS_COPY_DATA(0x008EC438)
Data_008EC438 NFS_COPY_NAME(data_008EC438) = {
    animationStartupDispatch_ref, {0x00000000u, 0x01010000u}, {},
    {
        0x3f800000u, 0x3f800000u, 0xc0966666u, 0x00000000u, 0x3fcccccdu,
        0xc0966666u, 0x00000000u, 0x3fcccccdu
    },
    {}, {0x41c00000u, 0x41c00000u, 0x3f000000u, 0x3f000000u}, {},
    {0x00002525u, 0x00006464u, 0x00000000u, 0x00800000u, 0x7e800000u}, {},
    rdata_00890978_ref
};

NFS_COPY_DATA(0x008EE550)
Data_008EE550 NFS_COPY_NAME(data_008EE550) = {
    0x0000, {0x06, 0x00}, 0x00010001u
};

using SfxClass_008EE66C = AudioFactoryStorage<Data_008EE66C, Data_008EE68C>;
static_assert(offsetof(SfxClass_008EE66C, details) == 0x20);
NFS_COPY_DATA(0x008EE66C)
SfxClass_008EE66C NFS_COPY_NAME(group_008EE66C) = {
    {
        0x00005dc0u,
        {
            0x00002ee0u, 0x00004a38u, 0x00007ef4u, 0x00007ef4u, 0xffffffffu,
            0xffffffffu
        },
        {0xffff, 0xff, 0xff}
    },
    {
        {rdata_008966C4_ref, data_008EF998_ref + 0xc}, {}
    }
};
NFS_COPY_ALIAS(data_008EE66C, group_008EE66C, 0x0);
NFS_COPY_ALIAS(data_008EE68C, group_008EE66C, 0x20);

using SfxClass_008EE698 = AudioFactoryStorage<Data_008EE698, Data_008EE69C>;
static_assert(offsetof(SfxClass_008EE698, details) == 0x4);
NFS_COPY_DATA(0x008EE698)
SfxClass_008EE698 NFS_COPY_NAME(group_008EE698) = {
    {0x0010, 0x02, 0x00},
    {
        rdata_008966B4_ref, data_008EE66C_ref + 0x1c, &nfs_code_4999792
    }
};
NFS_COPY_ALIAS(data_008EE698, group_008EE698, 0x0);
NFS_COPY_ALIAS(data_008EE69C, group_008EE698, 0x4);

NFS_COPY_DATA(0x008EE6B8)
float NFS_COPY_NAME(data_008EE6B8) = 4000.0f;

NFS_COPY_DATA(0x008EE6BC)
float NFS_COPY_NAME(data_008EE6BC) = 10000.0f;

using SfxClass_008EE6C8 = AudioFactoryStorage<Data_008EE6C8, Data_008EE6CC>;
static_assert(offsetof(SfxClass_008EE6C8, details) == 0x4);
NFS_COPY_DATA(0x008EE6C8)
SfxClass_008EE6C8 NFS_COPY_NAME(group_008EE6C8) = {
    {0x0020, 0x02, 0x00},
    {
        rdata_008966A4_ref, data_008EE66C_ref + 0x1c, &nfs_code_4962704,
        {0x0020, 0x03, 0x00}
    }
};
NFS_COPY_ALIAS(data_008EE6C8, group_008EE6C8, 0x0);
NFS_COPY_ALIAS(data_008EE6CC, group_008EE6C8, 0x4);

NFS_COPY_DATA(0x008EE6DC)
Data_008EE6DC NFS_COPY_NAME(data_008EE6DC) = {
    {rdata_00896690_ref, data_008EE6C8_ref}, &nfs_code_4964992
};

using SfxClass_008EE6E8 = AudioFactoryStorage<Data_008EE6E8, Data_008EE6EC>;
static_assert(offsetof(SfxClass_008EE6E8, details) == 0x4);
NFS_COPY_DATA(0x008EE6E8)
SfxClass_008EE6E8 NFS_COPY_NAME(group_008EE6E8) = {
    {0x0040, 0x02, 0x00},
    {
        rdata_00896680_ref, data_008EE66C_ref + 0x1c, &nfs_code_5013408,
        {0x3fc00000u, 0x3f800000u, 0xffffffffu}
    }
};
NFS_COPY_ALIAS(data_008EE6E8, group_008EE6E8, 0x0);
NFS_COPY_ALIAS(data_008EE6EC, group_008EE6E8, 0x4);

using SfxClass_008EE704 = AudioFactoryStorage<Data_008EE704, Data_008EE708>;
static_assert(offsetof(SfxClass_008EE704, details) == 0x4);
NFS_COPY_DATA(0x008EE704)
SfxClass_008EE704 NFS_COPY_NAME(group_008EE704) = {
    {0x0030, 0x02, 0x00},
    {
        rdata_0089666C_ref, data_008EE66C_ref + 0x1c, &nfs_code_4967296
    }
};
NFS_COPY_ALIAS(data_008EE704, group_008EE704, 0x0);
NFS_COPY_ALIAS(data_008EE708, group_008EE704, 0x4);

using SfxClass_008EE714 = AudioFactoryStorage<Data_008EE714, Data_008EE718>;
static_assert(offsetof(SfxClass_008EE714, details) == 0x4);
NFS_COPY_DATA(0x008EE714)
SfxClass_008EE714 NFS_COPY_NAME(group_008EE714) = {
    {0x0050, 0x02, 0x00},
    {
        rdata_00896658_ref, data_008EE66C_ref + 0x1c, &nfs_code_4968464
    }
};
NFS_COPY_ALIAS(data_008EE714, group_008EE714, 0x0);
NFS_COPY_ALIAS(data_008EE718, group_008EE714, 0x4);

using SfxClass_008EE724 = AudioFactoryStorage<AudioFactoryStorage<Data_008EE724, Data_008EE728>, Data_008EE738>;
static_assert(offsetof(SfxClass_008EE724, prefix.details) == 0x4);
static_assert(offsetof(SfxClass_008EE724, details) == 0x14);
NFS_COPY_DATA(0x008EE724)
SfxClass_008EE724 NFS_COPY_NAME(group_008EE724) = {
    {
        {0x0000, 0x02, 0x00},
        {
            rdata_00896648_ref, data_008EE66C_ref + 0x1c, &nfs_code_5015072,
            {0x0000, 0x03, 0x00}
        }
    },
    {
        {rdata_00896634_ref, data_008EE724_ref}, &nfs_code_5016096
    }
};
NFS_COPY_ALIAS(data_008EE724, group_008EE724, 0x0);
NFS_COPY_ALIAS(data_008EE728, group_008EE724, 0x4);
NFS_COPY_ALIAS(data_008EE738, group_008EE724, 0x14);

using SfxClass_008EE744 = AudioFactoryStorage<Data_008EE744, Data_008EE748>;
static_assert(offsetof(SfxClass_008EE744, details) == 0x4);
NFS_COPY_DATA(0x008EE744)
SfxClass_008EE744 NFS_COPY_NAME(group_008EE744) = {
    {0x0000, 0x0c, 0x00},
    {
        rdata_00896620_ref, data_008EE728_ref + 0xc, &nfs_code_5016784
    }
};
NFS_COPY_ALIAS(data_008EE744, group_008EE744, 0x0);
NFS_COPY_ALIAS(data_008EE748, group_008EE744, 0x4);

using SfxClass_008EE754 = AudioFactoryStorage<Data_008EE754, Data_008EE758>;
static_assert(offsetof(SfxClass_008EE754, details) == 0x4);
NFS_COPY_DATA(0x008EE754)
SfxClass_008EE754 NFS_COPY_NAME(group_008EE754) = {
    {0x0060, 0x02, 0x00},
    {
        rdata_00896610_ref, data_008EE66C_ref + 0x1c, &nfs_code_4973392
    }
};
NFS_COPY_ALIAS(data_008EE754, group_008EE754, 0x0);
NFS_COPY_ALIAS(data_008EE758, group_008EE754, 0x4);

using SfxClass_008EE76C = AudioFactoryStorage<Data_008EE76C, Data_008EE770>;
static_assert(offsetof(SfxClass_008EE76C, details) == 0x4);
NFS_COPY_DATA(0x008EE76C)
SfxClass_008EE76C NFS_COPY_NAME(group_008EE76C) = {
    {0x0000, 0x00, 0x00},
    {
        rdata_008965FC_ref, data_008EE66C_ref + 0x1c, &nfs_code_4976544,
        0x00007fffu
    }
};
NFS_COPY_ALIAS(data_008EE76C, group_008EE76C, 0x0);
NFS_COPY_ALIAS(data_008EE770, group_008EE76C, 0x4);

using SfxClass_008EE780 = AudioFactoryStorage<AudioFactoryStorage<Data_008EE780, Data_008EE784>, Data_008EE794>;
static_assert(offsetof(SfxClass_008EE780, prefix.details) == 0x4);
static_assert(offsetof(SfxClass_008EE780, details) == 0x14);
NFS_COPY_DATA(0x008EE780)
SfxClass_008EE780 NFS_COPY_NAME(group_008EE780) = {
    {
        {0x0010, 0x00, 0x00},
        {
            rdata_008965E8_ref, data_008EE66C_ref + 0x1c, &nfs_code_4976896,
            0x00020090u
        }
    },
    {
        {rdata_008965C8_ref, data_008EE66C_ref + 0x1c}, &nfs_code_5005632
    }
};
NFS_COPY_ALIAS(data_008EE780, group_008EE780, 0x0);
NFS_COPY_ALIAS(data_008EE784, group_008EE780, 0x4);
NFS_COPY_ALIAS(data_008EE794, group_008EE780, 0x14);

using SfxClass_008EE7A0 = AudioFactoryStorage<Data_008EE7A0, Data_008EE7A4>;
static_assert(offsetof(SfxClass_008EE7A0, details) == 0x4);
NFS_COPY_DATA(0x008EE7A0)
SfxClass_008EE7A0 NFS_COPY_NAME(group_008EE7A0) = {
    {0x0000, 0x07, 0x00},
    {
        rdata_008965D8_ref, data_008EE784_ref + 0xc, &nfs_code_5004976
    }
};
NFS_COPY_ALIAS(data_008EE7A0, group_008EE7A0, 0x0);
NFS_COPY_ALIAS(data_008EE7A4, group_008EE7A0, 0x4);

using SfxClass_008EE7B0 = AudioFactoryStorage<Data_008EE7B0, Data_008EE7B4>;
static_assert(offsetof(SfxClass_008EE7B0, details) == 0x4);
NFS_COPY_DATA(0x008EE7B0)
SfxClass_008EE7B0 NFS_COPY_NAME(group_008EE7B0) = {
    {0x0010, 0x07, 0x00},
    {
        rdata_008965B4_ref, data_008EE784_ref + 0xc, &nfs_code_5005248
    }
};
NFS_COPY_ALIAS(data_008EE7B0, group_008EE7B0, 0x0);
NFS_COPY_ALIAS(data_008EE7B4, group_008EE7B0, 0x4);

using SfxClass_008EE7C0 = AudioFactoryStorage<Data_008EE7C0, Data_008EE7C4>;
static_assert(offsetof(SfxClass_008EE7C0, details) == 0x4);
NFS_COPY_DATA(0x008EE7C0)
SfxClass_008EE7C0 NFS_COPY_NAME(group_008EE7C0) = {
    {0x0070, 0x02, 0x00},
    {
        rdata_008965A4_ref, data_008EE784_ref + 0xc, &nfs_code_5017200,
        {0xeaaa1555u, 0x3f800000u}
    }
};
NFS_COPY_ALIAS(data_008EE7C0, group_008EE7C0, 0x0);
NFS_COPY_ALIAS(data_008EE7C4, group_008EE7C0, 0x4);

using SfxClass_008EE7D8 = AudioFactoryStorage<Data_008EE7D8, Data_008EE7DC>;
static_assert(offsetof(SfxClass_008EE7D8, details) == 0x4);
NFS_COPY_DATA(0x008EE7D8)
SfxClass_008EE7D8 NFS_COPY_NAME(group_008EE7D8) = {
    {0x0000, 0x01, 0x01},
    {
        rdata_00896590_ref, data_008EE66C_ref + 0x1c, &nfs_code_4977904
    }
};
NFS_COPY_ALIAS(data_008EE7D8, group_008EE7D8, 0x0);
NFS_COPY_ALIAS(data_008EE7DC, group_008EE7D8, 0x4);

using SfxClass_008EEA88 = AudioFactoryStorage<Data_008EEA88, Data_008EEA8C>;
static_assert(offsetof(SfxClass_008EEA88, details) == 0x4);
NFS_COPY_DATA(0x008EEA88)
SfxClass_008EEA88 NFS_COPY_NAME(group_008EEA88) = {
    {0x0010, 0x0b, 0x00},
    {
        rdata_0089657C_ref, data_008EE784_ref + 0xc, &nfs_code_4978608
    }
};
NFS_COPY_ALIAS(data_008EEA88, group_008EEA88, 0x0);
NFS_COPY_ALIAS(data_008EEA8C, group_008EEA88, 0x4);

using SfxClass_008EEA98 = AudioFactoryStorage<Data_008EEA98, Data_008EEA9C>;
static_assert(offsetof(SfxClass_008EEA98, details) == 0x4);
NFS_COPY_DATA(0x008EEA98)
SfxClass_008EEA98 NFS_COPY_NAME(group_008EEA98) = {
    {0x0000, 0x0b, 0x00},
    {
        rdata_00896564_ref + 0x4, data_008EE66C_ref + 0x1c, &nfs_code_4978880,
        {
            0x00800000u, 0x7e800000u, 0x3c000000u, 0x00000000u, 0x3f800000u,
            0x455ac000u
        }
    }
};
NFS_COPY_ALIAS(data_008EEA98, group_008EEA98, 0x0);
NFS_COPY_ALIAS(data_008EEA9C, group_008EEA98, 0x4);

NFS_COPY_DATA(0x008EEAC0)
Data_008EEAC0 NFS_COPY_NAME(data_008EEAC0) = {
    0x458ca000u, {}, {0x453b8000u, 0x459c4000u, 0x41f00000u}
};

using SfxClass_008EF998 = AudioFactoryStorage<AudioFactoryStorage<Data_008EF998, Data_008EF9A8>, Data_008EF9B8>;
static_assert(offsetof(SfxClass_008EF998, prefix.details) == 0x10);
static_assert(offsetof(SfxClass_008EF998, details) == 0x20);
NFS_COPY_DATA(0x008EF998)
SfxClass_008EF998 NFS_COPY_NAME(group_008EF998) = {
    {
        {
            0x00000001u, {0x41a00000u, 0x40a00000u}, {0xffff, 0xff, 0xff}
        },
        {
            rdata_008983C4_ref, {}, {0x0000, 0x00, 0x00}
        }
    },
    {
        rdata_008983B8_ref, {}, &nfs_code_5133152
    }
};
NFS_COPY_ALIAS(data_008EF998, group_008EF998, 0x0);
NFS_COPY_ALIAS(data_008EF9A8, group_008EF998, 0x10);
NFS_COPY_ALIAS(data_008EF9B8, group_008EF998, 0x20);

NFS_COPY_DATA(0x008F50FC)
NfsPtr NFS_COPY_NAME(data_008F50FC) = rdata_0089B650_ref;

NFS_COPY_DATA(0x008F5100)
Data_008F5100 NFS_COPY_NAME(data_008F5100) = {
    rdata_0089B63C_ref, rdata_0089B028_ref
};

NFS_COPY_DATA(0x008F535C)
uint32_t NFS_COPY_NAME(data_008F535C) = 0x00000000u;

NFS_COPY_DATA(0x008F8918)
uint32_t NFS_COPY_NAME(data_008F8918) = 0x00000000u;

NFS_COPY_DATA(0x008F891C)
uint32_t NFS_COPY_NAME(data_008F891C) = 0x00000000u;

NFS_COPY_DATA(0x008FADC0)
Data_008FADC0 NFS_COPY_NAME(data_008FADC0) = {
    0x41300000u, {}, {0x3e0f5c29u, 0x3e23d70au, 0x3e6147aeu, 0x405130beu}
};

NFS_COPY_DATA(0x008FAEBC)
float NFS_COPY_NAME(data_008FAEBC) = 0.2f;

NFS_COPY_DATA(0x008FB644)
Data_008FB644 NFS_COPY_NAME(data_008FB644) = {
    0x00000000u,
    {0x67231341u, 0x00000184u}, 0x00000001u, {}, 0x5cac5ac5u,
    {0xb824ba4eu, 0x54d8b587u}, 0x7a31f634u, {0x7381d901u, 0xf5053c5fu},
    0x99501fa5u, {0x99dfd0cdu, 0xd4f85de1u}, 0x00000000u, {}, 0x00000000u, {},
    0x00000000u, {}, 0x00000000u, {}, 0x00000000u, {}, 0x00000000u, {},
    0x00000000u, {}, 0x00000000u, {}, 0x00000000u, {}, 0x00000000u, {},
    0x00000000u, {}, 0x00000000u, {}, 0x00000000u, {}, 0x00000000u, {},
    0x00000000u, {}, 0x00000000u, {}, 0x00000000u, {}, 0x00000000u, {},
    0x00000000u, {}, 0x00000000u, {}, 0x00000000u, {}, 0x00000000u, {},
    0x00000000u, {}, 0x00000000u, {}, 0x00000000u, {}, 0x00000000u, {},
    0x00000000u, {}, 0x004fb648u, 0x00000000u, 0x78822408u, 0x67231341u,
    0x00000184u, 0x00000001u, {}, 0x00000000u, 0x5cac5ac5u, 0xc4945d7bu,
    0x4aa1ff15u, 0x5d0a50ceu, 0x2c47140eu, 0xa7291aeeu, 0x828ed911u,
    0x3ee49164u, 0xf602bb00u
};

NFS_COPY_DATA(0x008FB890)
Data_008FB890 NFS_COPY_NAME(data_008FB890) = {
    0x00000000u, {}, {0x004fb7ccu, 0x00000001u, 0x78822408u}, 0x67231341u,
    {0x00000184u, 0x00000001u}, {}, 0x5cac5ac5u, 0xc512e899u, 0x9741db6du,
    0xe133a16bu, 0x44102598u, 0xe70f7e48u, 0xbe65d7f1u, 0xc8c5728cu, 0x00c8b5a6u
};

NFS_COPY_DATA(0x008FBA14)
Data_008FBA14 NFS_COPY_NAME(data_008FBA14) = {
    0x00000000u, {}, {0x004fb950u, 0x00000002u, 0x78822408u}, 0x67231341u,
    {0x00000184u, 0x00000001u}, {}, 0x5cac5ac5u, 0x42aa82a7u, 0x2f23a42cu,
    0x59a9b1a0u, 0x1d878da2u, 0xb374a576u, 0xcf312a98u, 0x81b1420bu, 0x54f4f22eu
};

NFS_COPY_DATA(0x008FBEA0)
Data_008FBEA0 NFS_COPY_NAME(data_008FBEA0) = {
    0x00000000u, {}, {0x004fbddcu, 0x00000005u, 0x78822408u}, 0x67231341u,
    {0x00000184u, 0x00000001u}, {}, 0x5cac5ac5u, 0xb40e16d0u, 0xaaf52235u,
    0x685ea5a4u, 0x7eb34a6bu, 0x0345f677u, 0x54cb3efeu, 0x727c171au, 0x80a5cb2bu
};

NFS_COPY_DATA(0x008FC024)
Data_008FC024 NFS_COPY_NAME(data_008FC024) = {
    0x00000000u, {},
    {
        0x004fbf60u, 0x00000006u, 0x78822408u, 0x67231341u, 0x00000184u,
        0x00000001u
    },
    {},
    {
        0x5cac5ac5u, 0x3c162d3bu, 0x6c0ec286u, 0xced5c1d0u, 0xb33cd549u,
        0x4db82374u, 0x39ce5e67u, 0xf04c6aeeu, 0x69085715u
    },
    {}, {0x004fc0e4u, 0x00000007u, 0x78822408u}, 0x67231341u,
    {0x00000184u, 0x00000001u}, {}, 0x5cac5ac5u, 0x66fbcbc8u, 0x327ef991u,
    0xf1661a16u, 0x75088a23u, 0x49dab0feu, 0xca0f62e5u, 0x720b5914u, 0x3b7e1ff4u
};

NFS_COPY_DATA(0x00901B24)
uint32_t NFS_COPY_NAME(data_00901B24) = 0xffffffffu;

NFS_COPY_DATA(0x009057FC)
uint32_t NFS_COPY_NAME(data_009057FC) = 0x00000000u;

NFS_COPY_DATA(0x0090622C)
NfsCodePtr NFS_COPY_NAME(data_0090622C) = &nfs_code_8168256;

NFS_COPY_DATA(0x00906230)
Data_00906230 NFS_COPY_NAME(data_00906230) = {
    0x00000001u, {0x00009875u, 0x00009873u}
};

NFS_COPY_DATA(0x00906250)
Data_00906250 NFS_COPY_NAME(data_00906250) = {"acos", {}};

NFS_COPY_DATA(0x00906260)
Data_00906260 NFS_COPY_NAME(data_00906260) = {"asin", {}};

NFS_COPY_DATA(0x00906270)
Data_00906270 NFS_COPY_NAME(data_00906270) = {0.5, "pow", 0x00000000u};

NFS_COPY_DATA(0x00906290)
NfsCodePtr NFS_COPY_NAME(data_00906290) =
    reinterpret_cast<NfsCodePtr>(&::nfs::runtime::ThreadExceptionHandlers::ForwardUnhandled);

NFS_COPY_DATA(0x00906300)
uint32_t NFS_COPY_NAME(data_00906300) = 0x00000001u;

NFS_COPY_DATA(0x00906304)
uint32_t NFS_COPY_NAME(data_00906304) = 0x00000001u;

NFS_COPY_DATA(0x00906308)
uint32_t NFS_COPY_NAME(data_00906308) = 0xffffffffu;

NFS_COPY_DATA(0x0090630C)
Group_0090630C NFS_COPY_NAME(group_0090630C) = {0xfd, 0xdd, 0xcd, 0xbd};
NFS_COPY_ALIAS(data_0090630C, group_0090630C, 0);
NFS_COPY_ALIAS(data_0090630D, group_0090630C, 1);
NFS_COPY_ALIAS(data_0090630E, group_0090630C, 2);
NFS_COPY_ALIAS(data_0090630F, group_0090630C, 3);

NFS_COPY_DATA(0x00906770)
Data_00906770 NFS_COPY_NAME(data_00906770) = {
    -1, {},
    {
        {0xc0000005u, 11, 0}, {0xc000001du, 4, 0}, {0xc0000096u, 4, 0},
        {0xc000008du, 8, 0}, {0xc000008eu, 8, 0}, {0xc000008fu, 8, 0},
        {0xc0000090u, 8, 0}, {0xc0000091u, 8, 0}, {0xc0000092u, 8, 0},
        {0xc0000093u, 8, 0},
    }
};

NFS_COPY_DATA(0x009067F8)
uint32_t NFS_COPY_NAME(data_009067F8) = 0x00000003u;

NFS_COPY_DATA(0x009067FC)
uint32_t NFS_COPY_NAME(data_009067FC) = 0x00000007u;

NFS_COPY_DATA(0x00906800)
uint32_t NFS_COPY_NAME(data_00906800) = 0x00000078u;

NFS_COPY_DATA(0x00906804)
Data_00906804 NFS_COPY_NAME(data_00906804) = {
    0x0000000au, {0xffffffffu, 0x00000a80u}, {}
};

static_assert(sizeof(Data_009068F0) == 10);
static_assert(sizeof(Data_009068FA) == 10);
static_assert(sizeof(Group_009068F0) == 20);
NFS_COPY_DATA(0x009068F0)
Group_009068F0 NFS_COPY_NAME(group_009068F0) = {
    {{0xc000000000000000ull, 0xffffu}},
    {{0xc90fdaa22168c235ull, 0x3fffu}}
};
NFS_COPY_ALIAS(data_009068F0, group_009068F0, 0);
NFS_COPY_ALIAS(data_009068FA, group_009068F0, 10);

NFS_COPY_DATA(0x00906904)
Data_00906904 NFS_COPY_NAME(data_00906904) = {
    1.0, 0x08080408u, {0x08080408u, 0x080c0400u, 0x080c0400u}, {}
};

static_assert(sizeof(Data_0090693E) == 20);
NFS_COPY_DATA(0x00906920)
Group_00906920 NFS_COPY_NAME(group_00906920) = {
    {
        {{0x8000000000000000ull, 0x7fffu},
         {0x8000000000000000ull, 0xffffu}},
        {0xdc, 0xa7, 0xd7, 0xb9, 0x85, 0x66, 0x71, 0xb1, 0x0d, 0x40}
    },
    {{0xffff000000000000ull, 0x400du}, {0x0c4336f7u, 0x95f61998u}, {0xfd, 0x3f}},
    {0.5, {}, reinterpret_cast<NfsCodePtr>(&::nfs::runtime::ThreadExceptionHandlers::ForwardUnhandled)}
};
static_assert(sizeof(Data_00906920) == 30);
NFS_COPY_ALIAS(data_00906920, group_00906920, 0);
NFS_COPY_ALIAS(data_0090693E, group_00906920, 30);
NFS_COPY_ALIAS(data_00906952, group_00906920, 50);

NFS_COPY_DATA(0x00906984)
Data_00906984 NFS_COPY_NAME(data_00906984) = {&::nfs::runtime::ThreadExceptionHandlers::Terminate, {}};

NFS_COPY_DATA(0x00906CC0)
Data_00906CC0 NFS_COPY_NAME(data_00906CC0) = {nullptr, {}};

NFS_COPY_DATA(0x00906CD0)
constinit decltype(data_00906CD0) NFS_COPY_NAME(data_00906CD0) =
    &::nfs::runtime::MathErrors::DefaultHandler;

NFS_COPY_DATA(0x00906CD4)
Data_00906CD4 NFS_COPY_NAME(data_00906CD4) = {0x00001b3fu, {}};

NFS_COPY_DATA(0x00906D50)
Data_00906D50 NFS_COPY_NAME(data_00906D50) = {0x0000173fu, {}};

NFS_COPY_DATA(0x00906D60)
Data_00906D60 NFS_COPY_NAME(data_00906D60) = {
    0x00000100u, 0x07000004u, 0x000a0000u, 0x00000d00u
};

NFS_COPY_DATA(0x00906D70)
float NFS_COPY_NAME(data_00906D70) = 0.9375f;

NFS_COPY_DATA(0x00906D74)
float NFS_COPY_NAME(data_00906D74) = 1.0625f;

NFS_COPY_DATA(0x00906D78)
float NFS_COPY_NAME(data_00906D78) = 9.223372e+18f;

NFS_COPY_DATA(0x00906D7C)
Data_00906D7C NFS_COPY_NAME(data_00906D7C) = {
    0x00000100u, 0x07000004u, 0x000a0000u, 0x00000d00u, 0x00000000u, 0x3fee0000u
};

NFS_COPY_DATA(0x00906D94)
NfsDouble NFS_COPY_NAME(data_00906D94) = 1.8446744073709552e+19;

NFS_COPY_DATA(0x00906D9C)
Data_00906D9C NFS_COPY_NAME(data_00906D9C) = {
    5.421010862427522e-20, {0x00000000u, 0x3ff00000u}
};

NFS_COPY_DATA(0x00906DAC)
NfsDouble NFS_COPY_NAME(data_00906DAC) = 0.5;

static_assert(sizeof(Data_00906DB4) == 10);
static_assert(sizeof(Group_00906DB4) == 12);
NFS_COPY_DATA(0x00906DB4)
Group_00906DB4 NFS_COPY_NAME(group_00906DB4) = {
    {{0xffff000000000000ull, 0x7ffeu}}, {}
};
NFS_COPY_ALIAS(data_00906DB4, group_00906DB4, 0);
NFS_COPY_ALIAS(data_00906EBE, group_00906DB4, 10);

NFS_COPY_DATA(0x00906EC0)
NfsDouble NFS_COPY_NAME(data_00906EC0) = __builtin_huge_val();

NFS_COPY_DATA(0x00906EC8)
Data_00906EC8 NFS_COPY_NAME(data_00906EC8) = {0x00000000u, 0xfff80000u};

NFS_COPY_DATA(0x00906ED0)
Data_00906ED0 NFS_COPY_NAME(data_00906ED0) = {
    1.7976931348623157e+308, {0x00000000u, 0x00100000u}
};

NFS_COPY_DATA(0x00906EE0)
NfsDouble NFS_COPY_NAME(data_00906EE0) = -0.0;

NFS_COPY_DATA(0x00906FD0)
Data_00906FD0 NFS_COPY_NAME(data_00906FD0) = {
    0x00000000u, 0x80000000u, 0x00004410u
};

NFS_COPY_DATA(0x00906FDC)
Data_00906FDC NFS_COPY_NAME(data_00906FDC) = {
    0x00000001u, 0x80000000u, 0x00003000u
};

NFS_COPY_DATA(0x00906FE8)
NfsDouble NFS_COPY_NAME(data_00906FE8) = __builtin_huge_val();

NFS_COPY_DATA(0x00906FF0)
Data_00906FF0 NFS_COPY_NAME(data_00906FF0) = {0x00000001u, 0x00000000u};

NFS_COPY_DATA(0x00907258)
uint32_t NFS_COPY_NAME(data_00907258) = 0x00000001u;

NFS_COPY_DATA(0x00907294)
NfsPtr NFS_COPY_NAME(data_00907294) = rdata_008BD9E0_ref;

NFS_COPY_DATA(0x00907390)
uint32_t NFS_COPY_NAME(data_00907390) = 0x00002694u;

NFS_COPY_DATA(0x0090D1F0)
Data_0090D1F0 NFS_COPY_NAME(data_0090D1F0) = {
    "PATHAUTHOR:  Ckondratiuk, Wednesday 02:23PM Jul 13, 2005, V5.01.04", {}
};

NFS_COPY_DATA(0x0090DAD4)
uint32_t NFS_COPY_NAME(data_0090DAD4) = 0x00000000u;

NFS_COPY_DATA(0x0090DAD8)
uint32_t NFS_COPY_NAME(data_0090DAD8) = 0x00000000u;

NFS_COPY_DATA(0x0090DADC)
uint32_t NFS_COPY_NAME(data_0090DADC) = 0x00000000u;

NFS_COPY_DATA(0x0090DAE8)
uint32_t NFS_COPY_NAME(data_0090DAE8) = 0x00000000u;

NFS_COPY_DATA(0x0090DAEC)
uint32_t NFS_COPY_NAME(data_0090DAEC) = 0x00000000u;

NFS_COPY_DATA(0x0090DAFC)
uint32_t NFS_COPY_NAME(data_0090DAFC) = 0x00000000u;

NFS_COPY_DATA(0x0090DB08)
uint32_t NFS_COPY_NAME(data_0090DB08) = 0x00000000u;

NFS_COPY_DATA(0x0090DB0C)
uint32_t NFS_COPY_NAME(data_0090DB0C) = 0x00000000u;

NFS_COPY_DATA(0x0090DB10)
uint32_t NFS_COPY_NAME(data_0090DB10) = 0x00000000u;

NFS_COPY_DATA(0x0090DB14)
uint32_t NFS_COPY_NAME(data_0090DB14) = 0x00000000u;

NFS_COPY_DATA(0x0090DB18)
uint32_t NFS_COPY_NAME(data_0090DB18) = 0x00000000u;

NFS_COPY_DATA(0x0090DB1C)
uint32_t NFS_COPY_NAME(data_0090DB1C) = 0x00000000u;

NFS_COPY_DATA(0x0090DB2C)
uint32_t NFS_COPY_NAME(data_0090DB2C) = 0x00000000u;

NFS_COPY_DATA(0x0090DB30)
uint32_t NFS_COPY_NAME(data_0090DB30) = 0x00000000u;

NFS_COPY_DATA(0x0090DB34)
uint32_t NFS_COPY_NAME(data_0090DB34) = 0x00000000u;

NFS_COPY_DATA(0x0090DB40)
uint32_t NFS_COPY_NAME(data_0090DB40) = 0x00000000u;

NFS_COPY_DATA(0x0090DB44)
uint32_t NFS_COPY_NAME(data_0090DB44) = 0x00000000u;

NFS_COPY_DATA(0x0090DB48)
Data_0090DB48 NFS_COPY_NAME(data_0090DB48) = {0x00000000u, {}};

}  // namespace nfs::copy

namespace nfs::runtime {

NFS_COPY_DATA(0x008F8304)
constinit std::uint32_t NFS_COPY_NAME(frameTimeLimitBits) = 0x40800000u;
NFS_COPY_ALIAS(data_008F8304, frameTimeLimitBits, 0);

}  // namespace nfs::runtime
