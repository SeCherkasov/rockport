// .data: world.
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
#include "game/world/roads/road_lane_offset_scale.h"
#include "game/world/original_data/objects.h"
#include "game/world/streaming/car_streaming_heap_word.h"
#include "game/world/scenery/scenery_bucket_mode.h"

#include "game/world/weather/rain_settings_storage.h"

namespace nfs::world {

NFS_COPY_DATA(0x008EB33C)
constinit RoadLaneOffsetScaleRecord NFS_COPY_NAME(roadLaneOffsetScale) = {
    0.012208521f, 0x42a3d1ecu
};
NFS_COPY_ALIAS(data_008EB33C, roadLaneOffsetScale, 0);

}  // namespace nfs::world

namespace nfs::world {

NFS_COPY_DATA(0x008F86E4)
constinit unsigned NFS_COPY_NAME(rainUpdatesEnabled) = 1u;
NFS_COPY_ALIAS(data_008F86E4, rainUpdatesEnabled, 0);

NFS_COPY_DATA(0x00904A68)
constinit float NFS_COPY_NAME(rainDropHeightSpan) = 6.0f;
NFS_COPY_ALIAS(data_00904A68, rainDropHeightSpan, 0);

}  // namespace nfs::world

namespace nfs::copy {

NFS_COPY_DATA(0x008EB34C)
constinit PackedRoadSegmentLengthScale NFS_COPY_NAME(packedRoadSegmentLengthScale) = {0.015259022f, {0x428311ecu, 0x3c000000u}};
NFS_COPY_ALIAS(data_008EB34C, packedRoadSegmentLengthScale, 0);

NFS_COPY_CODE(4576752);
NFS_COPY_CODE(5023792);
NFS_COPY_CODE(5024032);
NFS_COPY_REF(bss_009AA4AC);
NFS_COPY_REF(rdata_008A9288);
NFS_COPY_REF(rdata_008B284C);
NFS_COPY_REF(rdata_008B2940);
NFS_COPY_REF(rdata_008B2950);
NFS_COPY_REF(rdata_008B2960);
NFS_COPY_REF(rdata_008B296C);
NFS_COPY_REF(rdata_008B297C);
NFS_COPY_REF(rdata_008B2984);
NFS_COPY_REF(rdata_008B2994);
NFS_COPY_REF(rdata_008B299C);
NFS_COPY_REF(rdata_008B29A4);
NFS_COPY_REF(rdata_008B29B8);
NFS_COPY_REF(rdata_008B29C8);
NFS_COPY_REF(rdata_008B29D4);
NFS_COPY_REF(rdata_008B29DC);
NFS_COPY_REF(rdata_008B29EC);
NFS_COPY_REF(rdata_008B29FC);
NFS_COPY_REF(rdata_008B4274);
NFS_COPY_REF(rdata_008B4294);
NFS_COPY_REF(rdata_008B42B4);
NFS_COPY_REF(rdata_008B42D4);
NFS_COPY_REF(rdata_008B42F4);
NFS_COPY_REF(rdata_008B430C);
NFS_COPY_REF(rdata_008B4324);
NFS_COPY_REF(rdata_008B4344);
NFS_COPY_REF(rdata_008B4364);
NFS_COPY_REF(rdata_008B4380);
NFS_COPY_REF(rdata_008B439C);
NFS_COPY_REF(rdata_008B43B8);
NFS_COPY_REF(rdata_008B43D8);
NFS_COPY_REF(rdata_008B43F8);
NFS_COPY_REF(rdata_008B4418);
NFS_COPY_REF(rdata_008B4438);
NFS_COPY_REF(rdata_008B444C);
NFS_COPY_REF(rdata_008B4464);
NFS_COPY_REF(rdata_008B4478);
NFS_COPY_REF(rdata_008B4484);
NFS_COPY_REF(rdata_008B44A0);
NFS_COPY_REF(rdata_008B44B4);
NFS_COPY_REF(rdata_008B44C8);
NFS_COPY_REF(rdata_008B44DC);
NFS_COPY_REF(rdata_008B44F0);
NFS_COPY_REF(rdata_008B4500);
NFS_COPY_REF(rdata_008B4514);
NFS_COPY_REF(rdata_008B4528);
NFS_COPY_REF(rdata_008B453C);

NFS_COPY_DATA(0x008EB344)
Data_008EB344 NFS_COPY_NAME(data_008EB344) = {0.007629511f, 0x430311ecu};

// The two dispatch records begin at +0x10 and +0x1c and span the
// historical labels. Their handler and next fields must remain adjacent.
struct WorldEffectDispatchStorage {
    Data_008EEADC defaultsAndFirstHandler;
    Data_008EEAF4 firstLinkAndSecondHandler;
    uint32_t secondLink;
};
static_assert(offsetof(WorldEffectDispatchStorage, firstLinkAndSecondHandler) == 0x18);
static_assert(offsetof(WorldEffectDispatchStorage, secondLink) == 0x24);
static_assert(sizeof(WorldEffectDispatchStorage) == 0x28);

NFS_COPY_DATA(0x008EEADC)
WorldEffectDispatchStorage NFS_COPY_NAME(worldEffectDispatchStorage) = {
    {0x42c80000u, {0x00000000u, 0x453b8000u, 0x00000000u, 0x11b47832u},
     &nfs_code_5023792},
    {0x00000000u, 0xfbffb107u, &nfs_code_5024032},
    0x00000000u
};
NFS_COPY_ALIAS(data_008EEADC, worldEffectDispatchStorage, 0);
NFS_COPY_ALIAS(data_008EEAF4, worldEffectDispatchStorage, 0x18);
NFS_COPY_ALIAS(data_008EEB00, worldEffectDispatchStorage, 0x24);

NFS_COPY_DATA(0x008F2928)
Data_008F2928 NFS_COPY_NAME(data_008F2928) = {0x00000001u, 0x00000000u};

NFS_COPY_DATA(0x008F8690)
NfsPtr NFS_COPY_NAME(data_008F8690) = rdata_008A9288_ref;

NFS_COPY_DATA(0x008F9334)
Data_008F9334 NFS_COPY_NAME(data_008F9334) = {
    0x00000001u, {0x42c80000u, 0x47435000u}
};

NFS_COPY_DATA(0x00901B28)
Data_00901B28 NFS_COPY_NAME(data_00901B28) = {
    0x01, {0x00, 0x00, 0x00},
    {0x00800000u, 0x7e800000u, 0x3c000000u, 0x01010000u}, {},
    {
        0x3f800000u, 0x3f800000u, 0xc0966666u, 0x00000000u, 0x3fcccccdu,
        0xc0966666u, 0x00000000u, 0x3fcccccdu
    },
    {}, {0x41c00000u, 0x41c00000u, 0x3f000000u, 0x3f000000u}, {},
    {0x00002525u, 0x00006464u, 0x00000000u}
};

NFS_COPY_DATA(0x009020A8)
Data_009020A8 NFS_COPY_NAME(data_009020A8) = {
    -0.5f, -0.2f, 0.5f, 0.2f, -0.4f, -0.1f, 0.2f, 0.5f, -0.2f, -0.5f
};

NFS_COPY_DATA(0x009020D0)
Data_009020D0 NFS_COPY_NAME(data_009020D0) = {0.4f, {0xbe99999au, 0x3e99999au}};

NFS_COPY_DATA(0x009020DC)
Data_009020DC NFS_COPY_NAME(data_009020DC) = {0.0f, 0xbe4ccccdu};

NFS_COPY_DATA(0x009020E4)
Data_009020E4 NFS_COPY_NAME(data_009020E4) = {
    0.1f,
    {
        rdata_008B29FC_ref, rdata_008B29EC_ref, rdata_008B29DC_ref,
        rdata_008B29D4_ref, rdata_008B29C8_ref, rdata_008B29B8_ref,
        rdata_008B29A4_ref, rdata_008B299C_ref, rdata_008B2994_ref,
        rdata_008B2984_ref, rdata_008B297C_ref, rdata_008B296C_ref,
        rdata_008B2960_ref, rdata_008B2950_ref, rdata_008B2940_ref
    }
};

NFS_COPY_DATA(0x00902140)
uint32_t NFS_COPY_NAME(data_00902140) = 0xffffffffu;

NFS_COPY_DATA(0x00902148)
float NFS_COPY_NAME(data_00902148) = 2.0f;

NFS_COPY_DATA(0x0090214C)
Data_0090214C NFS_COPY_NAME(data_0090214C) = {
    0xffffffffu, {0x42a00000u, 0x43200000u, 0x47c34f80u}, rdata_008B284C_ref
};

NFS_COPY_DATA(0x00902160)
Data_00902160 NFS_COPY_NAME(data_00902160) = {0x00000001u, {}};

NFS_COPY_DATA(0x00903164)
uint32_t NFS_COPY_NAME(data_00903164) = 10;

NFS_COPY_DATA(0x00903190)
uint32_t NFS_COPY_NAME(data_00903190) = 0x3f1eb852u;

NFS_COPY_DATA(0x00903194)
uint32_t NFS_COPY_NAME(data_00903194) = 0x3e9eb852u;

NFS_COPY_DATA(0x00903198)
uint32_t NFS_COPY_NAME(data_00903198) = 0x3fa66666u;

NFS_COPY_DATA(0x0090319C)
uint32_t NFS_COPY_NAME(data_0090319C) = 0x3f3d70a4u;

NFS_COPY_DATA(0x009031A0)
uint32_t NFS_COPY_NAME(data_009031A0) = 0x43540000u;

NFS_COPY_DATA(0x009031A4)
uint32_t NFS_COPY_NAME(data_009031A4) = 0x0000004bu;

NFS_COPY_DATA(0x009031A8)
uint32_t NFS_COPY_NAME(data_009031A8) = 0x00000069u;

NFS_COPY_DATA(0x009031AC)
Data_009031AC NFS_COPY_NAME(data_009031AC) = {
    0x0000006eu, {0x3f1eb852u, 0x3f800000u, 0x3f147ae1u, 0x43650000u}
};

NFS_COPY_DATA(0x009031DC)
float NFS_COPY_NAME(data_009031DC) = 0.02f;

NFS_COPY_DATA(0x009031E0)
Data_009031E0 NFS_COPY_NAME(data_009031E0) = {
    0.04f, {0x3d75c28fu, 0x3dcccccdu, 0x00000046u}
};

NFS_COPY_DATA(0x009031F0)
float NFS_COPY_NAME(data_009031F0) = 10.0f;

NFS_COPY_DATA(0x009031F4)
Data_009031F4 NFS_COPY_NAME(data_009031F4) = {
    bss_009AA4AC_ref, {0x00800000u, 0x7e800000u, 0x01010000u}, {},
    {
        0x3f800000u, 0x3f800000u, 0xc0966666u, 0x00000000u, 0x3fcccccdu,
        0xc0966666u, 0x00000000u, 0x3fcccccdu
    },
    {}, {0x41c00000u, 0x41c00000u, 0x3f000000u, 0x3f000000u}, {},
    {0x00002525u, 0x00006464u}
};

NFS_COPY_DATA(0x00903284)
float NFS_COPY_NAME(data_00903284) = 999.0f;

NFS_COPY_DATA(0x00903288)
float NFS_COPY_NAME(data_00903288) = 999.0f;

NFS_COPY_DATA(0x0090328C)
uint32_t NFS_COPY_NAME(data_0090328C) = 0x000003e7u;

NFS_COPY_DATA(0x00903290)
Data_00903290 NFS_COPY_NAME(data_00903290) = {
    0x3c888889u,
    {0x00000014u, 0x00000002u, 0xffffffffu, 0xffffffffu, 0x00000001u}
};

NFS_COPY_DATA(0x0090330C)
uint32_t NFS_COPY_NAME(data_0090330C) = 0x00000001u;

NFS_COPY_DATA(0x00903310)
Data_00903310 NFS_COPY_NAME(data_00903310) = {0x01, {0x00, 0x00, 0x00}};

NFS_COPY_DATA(0x00903314)
float NFS_COPY_NAME(data_00903314) = 0.5f;

NFS_COPY_DATA(0x00903318)
uint32_t NFS_COPY_NAME(data_00903318) = 0x3e666666u;

NFS_COPY_DATA(0x0090331C)
uint32_t NFS_COPY_NAME(data_0090331C) = 0x3ea3d70au;

NFS_COPY_DATA(0x00903384)
uint32_t NFS_COPY_NAME(data_00903384) = 0xffffffffu;

NFS_COPY_DATA(0x00903388)
Data_00903388 NFS_COPY_NAME(data_00903388) = {
    0xffffffffu, {0x00000000u, 0x3f800000u}, {}, 0xbf800000u, {}, 0x3f800000u,
    {}, 0xbf800000u, {}, 0x3f800000u, {}, 0x3f800000u, {}
};

NFS_COPY_DATA(0x009033F0)
Data_009033F0 NFS_COPY_NAME(data_009033F0) = {
    rdata_008B453C_ref, 0x00000000u, rdata_008B4528_ref, 0x00000000u,
    rdata_008B4514_ref, 0x00000000u, rdata_008B4500_ref, 0x00000000u,
    rdata_008B44F0_ref, 0x00000000u, rdata_008B44DC_ref, 0x00000000u,
    rdata_008B44C8_ref, 0x00000000u, rdata_008B44B4_ref, 0x00000000u,
    rdata_008B44A0_ref, 0x00000000u, rdata_008B4484_ref, 0x00000000u,
    rdata_008B4478_ref, 0x00000000u, rdata_008B4464_ref, 0x00000000u,
    rdata_008B444C_ref, 0x00000000u, rdata_008B4438_ref, 0x00000000u,
    rdata_008B4418_ref, 0x00000000u, rdata_008B43F8_ref, 0x00000000u,
    rdata_008B43D8_ref, 0x00000000u, rdata_008B43B8_ref, 0x00000000u,
    rdata_008B439C_ref, 0x00000000u, rdata_008B4380_ref, 0x00000000u,
    rdata_008B4364_ref, 0x00000000u, rdata_008B4344_ref, 0x00000000u,
    rdata_008B4324_ref, 0x00000000u, rdata_008B430C_ref, 0x00000000u,
    rdata_008B42F4_ref, 0x00000000u, rdata_008B42D4_ref, 0x00000000u,
    rdata_008B42B4_ref, 0x00000000u, rdata_008B4294_ref, 0x00000000u,
    rdata_008B4274_ref, 0x00000000u, 0x00000001u, 0x00000001u, 0x3f800000u
};

NFS_COPY_DATA(0x009034E4)
Data_009034E4 NFS_COPY_NAME(data_009034E4) = {
    13.0f, {0x3d4ccccdu, 0x3dcccccdu, 0x3dcccccdu, 0x3dcccccdu, 0x3dcccccdu}
};

NFS_COPY_DATA(0x009034FC)
float NFS_COPY_NAME(data_009034FC) = 10.0f;

NFS_COPY_DATA(0x00903500)
float NFS_COPY_NAME(data_00903500) = 10.0f;

NFS_COPY_DATA(0x00903504)
float NFS_COPY_NAME(data_00903504) = 4.9f;

NFS_COPY_DATA(0x00903508)
float NFS_COPY_NAME(data_00903508) = 4.9f;

NFS_COPY_DATA(0x0090350C)
float NFS_COPY_NAME(data_0090350C) = 10.0f;

NFS_COPY_DATA(0x00903510)
float NFS_COPY_NAME(data_00903510) = 10.0f;

NFS_COPY_DATA(0x00903514)
float NFS_COPY_NAME(data_00903514) = 4.9f;

NFS_COPY_DATA(0x00903518)
Data_00903518 NFS_COPY_NAME(data_00903518) = {4.9f, {0x00000001u, 0x41200000u}};

NFS_COPY_DATA(0x00903524)
uint32_t NFS_COPY_NAME(data_00903524) = 0x40ccccccu;

NFS_COPY_DATA(0x00903528)
uint32_t NFS_COPY_NAME(data_00903528) = 0x3f800000u;

NFS_COPY_DATA(0x0090352C)
uint32_t NFS_COPY_NAME(data_0090352C) = 0x3f800000u;

NFS_COPY_DATA(0x00903530)
uint32_t NFS_COPY_NAME(data_00903530) = 0x3f800000u;

NFS_COPY_DATA(0x00903540)
float NFS_COPY_NAME(data_00903540) = 3.0f;

NFS_COPY_DATA(0x0090354C)
uint32_t NFS_COPY_NAME(data_0090354C) = 0x00000003u;

NFS_COPY_DATA(0x00903660)
Data_00903660 NFS_COPY_NAME(data_00903660) = {
    0.43f,
    {
        0x00000004u, 0x42b40000u, 0x41200000u, 0x41200000u, 0x41200000u,
        0x00000000u, 0x3f800000u, 0x00b0b0b0u, 0x00000090u, 0x400036b0u,
        0x00000002u
    }
};

NFS_COPY_DATA(0x00903694)
Data_00903694 NFS_COPY_NAME(data_00903694) = {8, {0x00000001u, 0x00000000u}};

NFS_COPY_DATA(0x00904A00)
constinit std::uint32_t NFS_COPY_NAME(carStreamingHeapWord) = 0xffffffffu;
NFS_COPY_ALIAS(data_00904A00, carStreamingHeapWord, 0);

NFS_COPY_DATA(0x00904A04)
Data_00904A04 NFS_COPY_NAME(data_00904A04) = {
    0x00000001u, {0x00000001u, 0x00000001u}
};

NFS_COPY_DATA(0x00904A14)
Data_00904A14 NFS_COPY_NAME(data_00904A14) = {
    0x3f800000u, {0x43af0000u, 0x42c80000u}
};

NFS_COPY_DATA(0x00904A20)
uint32_t NFS_COPY_NAME(data_00904A20) = 0x3ca3d70au;

NFS_COPY_DATA(0x00904A24)
float NFS_COPY_NAME(data_00904A24) = 0.02f;

NFS_COPY_DATA(0x00904A28)
float NFS_COPY_NAME(data_00904A28) = 0.03f;

NFS_COPY_DATA(0x00904A2C)
Data_00904A2C NFS_COPY_NAME(data_00904A2C) = {
    0.35f,
    {
        0x3d4ccccdu, 0x3d4ccccdu, 0x3cf5c28fu, 0x3dcccccdu, 0x3d4ccccdu,
        0x3d4ccccdu, 0x3cf5c28fu, 0x3dcccccdu, 0x3d4ccccdu, 0x3d4ccccdu,
        0x3cf5c28fu, 0x3dcccccdu
    }
};

NFS_COPY_DATA(0x00904A60)
float NFS_COPY_NAME(data_00904A60) = 20.0f;

NFS_COPY_DATA(0x00904A64)
float NFS_COPY_NAME(data_00904A64) = 7.0f;

NFS_COPY_DATA(0x00904A6C)
Data_00904A6C NFS_COPY_NAME(data_00904A6C) = {
    8.0f, {0x3ecccccdu, 0x40000000u, 0x3dcccccdu, 0x3f000000u}
};

NFS_COPY_DATA(0x00904A80)
Data_00904A80 NFS_COPY_NAME(data_00904A80) = {
    0.3f, {0x3f800000u, 0x3ecccccdu, 0x3e99999au}
};

NFS_COPY_DATA(0x00904A90)
uint32_t NFS_COPY_NAME(data_00904A90) = 0x3c23d70au;

NFS_COPY_DATA(0x00904A94)
float NFS_COPY_NAME(data_00904A94) = 0.45f;

NFS_COPY_DATA(0x00904A98)
Data_00904A98 NFS_COPY_NAME(data_00904A98) = {
    0.05f,
    {
        0x3dcccccdu, 0x3dcccccdu, 0x3dcccccdu, 0x3d4ccccdu, 0x3d4ccccdu,
        0x3d4ccccdu, 0x3d4ccccdu, 0x3d4ccccdu, 0x3d4ccccdu, 0x42800000u
    }
};

NFS_COPY_DATA(0x00904AC4)
float NFS_COPY_NAME(data_00904AC4) = 1.0f;

NFS_COPY_DATA(0x00904AC8)
float NFS_COPY_NAME(data_00904AC8) = 10.0f;

NFS_COPY_DATA(0x00904ACC)
uint32_t NFS_COPY_NAME(data_00904ACC) = 0xbcf5c28fu;

NFS_COPY_DATA(0x00904AD0)
uint32_t NFS_COPY_NAME(data_00904AD0) = 0x00000001u;

NFS_COPY_DATA(0x00904AD4)
float NFS_COPY_NAME(data_00904AD4) = 1.0f;

NFS_COPY_DATA(0x00904AD8)
Data_00904AD8 NFS_COPY_NAME(data_00904AD8) = {1.0f, 0x3f800000u};

NFS_COPY_DATA(0x00904AE0)
Data_00904AE0 NFS_COPY_NAME(data_00904AE0) = {0x3f800000u, 0x00000004u};

NFS_COPY_DATA(0x00904AE8)
float NFS_COPY_NAME(data_00904AE8) = 1.5f;

NFS_COPY_DATA(0x00904AEC)
float NFS_COPY_NAME(data_00904AEC) = 45.0f;

NFS_COPY_DATA(0x00904B2C)
float NFS_COPY_NAME(data_00904B2C) = 0.2f;

NFS_COPY_DATA(0x00904B30)
float NFS_COPY_NAME(data_00904B30) = 0.0001f;

NFS_COPY_DATA(0x00904B34)
float NFS_COPY_NAME(data_00904B34) = 0.0025f;

NFS_COPY_DATA(0x00904B38)
float NFS_COPY_NAME(data_00904B38) = 1.0f;

NFS_COPY_DATA(0x00905D48)
Data_00905D48 NFS_COPY_NAME(data_00905D48) = {0x00000064u, 0x00000000u};

NFS_COPY_DATA(0x00903160)
constinit int NFS_COPY_NAME(sceneryBucketRetentionMode) = 1;
NFS_COPY_ALIAS(data_00903160, sceneryBucketRetentionMode, 0);

NFS_COPY_DATA(0x00903690)
constinit unsigned NFS_COPY_NAME(vehicleCompositeSlots) = 0x00000fffu;
NFS_COPY_ALIAS(data_00903690, vehicleCompositeSlots, 0);

}  // namespace nfs::copy
