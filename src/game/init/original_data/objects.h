// The objects of the copy of the original's data owned by `init`, by
// name: one `extern` declaration per label, of the type its definition has
// in bss.cpp, data.cpp, rdata.cpp, in `nfs::copy`. Code names an object
// here instead of its address in the original: `::nfs::copy::data_008EB1A8`
// for the whole object read with its own type, `NFS_AT(data_008EB290, 0x14)`
// for its address plus an offset (core/original.h). The definitions include
// this header, so a declaration that drifts from its definition does not
// compile. Written by scratchpad/item3/gen_copy.py.
#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {
struct __attribute__((packed)) Bss_0091F1F0_00 {
    uint32_t unk_00;
    uint32_t unk_04[2];
};
using Bss_0091F1F0 = Bss_0091F1F0_00[43];
struct __attribute__((packed)) Bss_009203BC {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Bss_00920418 {
    uint32_t unk_00;
    NfsPtr field_04;
    uint32_t field_08;
};
using Bss_00920E38 = float[2];
using Bss_00920E40 = float[2];
struct __attribute__((packed)) Bss_00925834 {
    uint32_t unk_00;
    uint8_t unk_04[20];
};
struct __attribute__((packed)) Bss_00925F40 {
    char text[64];
};
struct __attribute__((packed)) Bss_0092601C {
    uint32_t unk_00;
    uint8_t unk_04[64];
};
struct __attribute__((packed)) Bss_00926118 {
    uint32_t unk_00;
    uint8_t unk_04[4];
};
struct __attribute__((packed)) Bss_009883A4 {
    uint32_t unk_00;
    uint32_t unk_04;
    uint32_t unk_08;
    uint32_t unk_0C;
    uint8_t unk_10[10];
    uint16_t unk_1A;
    uint16_t unk_1C;
    uint16_t unk_1E;
    uint8_t unk_20[4];
};
struct __attribute__((packed)) Group_009AB25C {
    uint16_t bss_009AB25C;
    uint16_t bss_009AB25E;
};
struct __attribute__((packed)) Group_009AB260 {
    uint16_t bss_009AB260;
    uint16_t bss_009AB262;
};
struct __attribute__((packed)) Group_009AB264 {
    uint16_t bss_009AB264;
    uint16_t bss_009AB266;
};
struct __attribute__((packed)) Group_009AB268 {
    uint16_t bss_009AB268;
    uint16_t bss_009AB26A;
};
struct __attribute__((packed)) Group_009AB26C {
    uint16_t bss_009AB26C;
    uint16_t bss_009AB26E;
};
struct __attribute__((packed)) Group_009AB270 {
    uint16_t bss_009AB270;
    uint16_t bss_009AB272;
};
struct __attribute__((packed)) Group_009AB274 {
    uint16_t bss_009AB274;
    uint16_t bss_009AB276;
};
struct __attribute__((packed)) Group_009AB278 {
    uint16_t bss_009AB278;
    uint16_t bss_009AB27A;
};
struct __attribute__((packed)) Group_009AB27C {
    uint16_t bss_009AB27C;
    uint16_t bss_009AB27E;
};
struct __attribute__((packed)) Group_009AB280 {
    uint16_t bss_009AB280;
    uint16_t bss_009AB282;
};
struct __attribute__((packed)) Group_009AB284 {
    uint16_t bss_009AB284;
    uint16_t bss_009AB286;
};
struct __attribute__((packed)) Group_009AB288 {
    uint16_t bss_009AB288;
    uint16_t bss_009AB28A;
};
struct __attribute__((packed)) Group_009AB28C {
    uint16_t bss_009AB28C;
    uint16_t bss_009AB28E;
};
struct __attribute__((packed)) Group_009AB290 {
    uint16_t bss_009AB290;
    uint16_t bss_009AB292;
};
struct __attribute__((packed)) Group_009AB294 {
    uint16_t bss_009AB294;
    uint16_t bss_009AB296;
};
struct __attribute__((packed)) Group_009AB298 {
    uint16_t bss_009AB298;
    uint16_t bss_009AB29A;
};
struct __attribute__((packed)) Group_009AB29C {
    uint16_t bss_009AB29C;
    uint16_t bss_009AB29E;
};
struct __attribute__((packed)) Group_009AB2A0 {
    uint16_t bss_009AB2A0;
    uint16_t bss_009AB2A2;
};
struct __attribute__((packed)) Group_009AB2A4 {
    uint16_t bss_009AB2A4;
    uint16_t bss_009AB2A6;
};
struct __attribute__((packed)) Group_009AB2A8 {
    uint16_t bss_009AB2A8;
    uint16_t bss_009AB2AA;
};
struct __attribute__((packed)) Group_009AB2AC {
    uint16_t bss_009AB2AC;
    uint16_t bss_009AB2AE;
};
struct __attribute__((packed)) Group_009AB2B0 {
    uint16_t bss_009AB2B0;
    uint16_t bss_009AB2B2;
};
struct __attribute__((packed)) Group_009AB2B4 {
    uint16_t bss_009AB2B4;
    uint16_t bss_009AB2B6;
};
struct __attribute__((packed)) Group_009AB2B8 {
    uint16_t bss_009AB2B8;
    uint16_t bss_009AB2BA;
};
struct __attribute__((packed)) Group_009AB2BC {
    uint16_t bss_009AB2BC;
    uint16_t bss_009AB2BE;
};
struct __attribute__((packed)) Group_009AB2C0 {
    uint16_t bss_009AB2C0;
    uint16_t bss_009AB2C2;
};
struct __attribute__((packed)) Group_009AB2C4 {
    uint16_t bss_009AB2C4;
    uint16_t bss_009AB2C6;
};
struct __attribute__((packed)) Group_009AB2C8 {
    uint16_t bss_009AB2C8;
    uint16_t bss_009AB2CA;
};
struct __attribute__((packed)) Group_009AB2CC {
    uint16_t bss_009AB2CC;
    uint16_t bss_009AB2CE;
};
struct __attribute__((packed)) Group_009AB2D0 {
    uint16_t bss_009AB2D0;
    uint16_t bss_009AB2D2;
};
struct __attribute__((packed)) Group_009AB2D4 {
    uint16_t bss_009AB2D4;
    uint16_t bss_009AB2D6;
};
struct __attribute__((packed)) Group_009AB2D8 {
    uint16_t bss_009AB2D8;
    uint16_t bss_009AB2DA;
};
struct __attribute__((packed)) Group_009AB2DC {
    uint16_t bss_009AB2DC;
    uint16_t bss_009AB2DE;
};
struct __attribute__((packed)) Group_009AB2E0 {
    uint16_t bss_009AB2E0;
    uint16_t bss_009AB2E2;
};
struct __attribute__((packed)) Group_009AB2E4 {
    uint16_t bss_009AB2E4;
    uint16_t bss_009AB2E6;
};
struct __attribute__((packed)) Group_009AB2E8 {
    uint16_t bss_009AB2E8;
    uint16_t bss_009AB2EA;
};
struct __attribute__((packed)) Group_009AB2EC {
    uint16_t bss_009AB2EC;
    uint16_t bss_009AB2EE;
};
struct __attribute__((packed)) Group_009AB2F0 {
    uint16_t bss_009AB2F0;
    uint16_t bss_009AB2F2;
};
struct __attribute__((packed)) Group_009AB2F4 {
    uint16_t bss_009AB2F4;
    uint16_t bss_009AB2F6;
};
struct __attribute__((packed)) Group_009AB2F8 {
    uint16_t bss_009AB2F8;
    uint16_t bss_009AB2FA;
};
struct __attribute__((packed)) Group_009AB2FC {
    uint16_t bss_009AB2FC;
    uint16_t bss_009AB2FE;
};
struct __attribute__((packed)) Group_009AB300 {
    uint16_t bss_009AB300;
    uint16_t bss_009AB302;
};
struct __attribute__((packed)) Group_009AB304 {
    uint16_t bss_009AB304;
    uint16_t bss_009AB306;
};
struct __attribute__((packed)) Group_009AB308 {
    uint16_t bss_009AB308;
    uint16_t bss_009AB30A;
};
struct __attribute__((packed)) Group_009AB30C {
    uint16_t bss_009AB30C;
    uint16_t bss_009AB30E;
};
struct __attribute__((packed)) Group_009AB310 {
    uint16_t bss_009AB310;
    uint16_t bss_009AB312;
};
struct __attribute__((packed)) Group_009AB314 {
    uint16_t bss_009AB314;
    uint16_t bss_009AB316;
};
struct __attribute__((packed)) Group_009AB318 {
    uint16_t bss_009AB318;
    uint16_t bss_009AB31A;
};
struct __attribute__((packed)) Group_009AB31C {
    uint16_t bss_009AB31C;
    uint16_t bss_009AB31E;
};
struct __attribute__((packed)) Group_009AB320 {
    uint16_t bss_009AB320;
    uint16_t bss_009AB322;
};
struct __attribute__((packed)) Group_009AB324 {
    uint16_t bss_009AB324;
    uint16_t bss_009AB326;
};
struct __attribute__((packed)) Group_009AB328 {
    uint16_t bss_009AB328;
    uint16_t bss_009AB32A;
};
struct __attribute__((packed)) Group_009AB32C {
    uint16_t bss_009AB32C;
    uint16_t bss_009AB32E;
};
struct __attribute__((packed)) Group_009AB330 {
    uint16_t bss_009AB330;
    uint16_t bss_009AB332;
};
struct __attribute__((packed)) Group_009AB334 {
    uint16_t bss_009AB334;
    uint16_t bss_009AB336;
};
struct __attribute__((packed)) Group_009AB338 {
    uint16_t bss_009AB338;
    uint16_t bss_009AB33A;
};
struct __attribute__((packed)) Group_009AB33C {
    uint16_t bss_009AB33C;
    uint16_t bss_009AB33E;
};
struct __attribute__((packed)) Group_009AB340 {
    uint16_t bss_009AB340;
    uint16_t bss_009AB342;
};
struct __attribute__((packed)) Group_009AB344 {
    uint16_t bss_009AB344;
    uint16_t bss_009AB346;
};
struct __attribute__((packed)) Group_009AB348 {
    uint16_t bss_009AB348;
    uint16_t bss_009AB34A;
};
struct __attribute__((packed)) Group_009AB34C {
    uint16_t bss_009AB34C;
    uint16_t bss_009AB34E;
};
struct __attribute__((packed)) Group_009AB350 {
    uint16_t bss_009AB350;
    uint16_t bss_009AB352;
};
struct __attribute__((packed)) Group_009AB354 {
    uint16_t bss_009AB354;
    uint16_t bss_009AB356;
};
struct __attribute__((packed)) Group_009AB358 {
    uint16_t bss_009AB358;
    uint16_t bss_009AB35A;
};
struct __attribute__((packed)) Group_009AB35C {
    uint16_t bss_009AB35C;
    uint16_t bss_009AB35E;
};
struct __attribute__((packed)) Group_009AB360 {
    uint16_t bss_009AB360;
    uint16_t bss_009AB362;
};
struct __attribute__((packed)) Group_009AB364 {
    uint16_t bss_009AB364;
    uint16_t bss_009AB366;
};
struct __attribute__((packed)) Group_009AB368 {
    uint16_t bss_009AB368;
    uint16_t bss_009AB36A;
};
struct __attribute__((packed)) Group_009AB36C {
    uint16_t bss_009AB36C;
    uint16_t bss_009AB36E;
};
struct __attribute__((packed)) Group_009AB370 {
    uint16_t bss_009AB370;
    uint16_t bss_009AB372;
};
struct __attribute__((packed)) Group_009AB374 {
    uint16_t bss_009AB374;
    uint16_t bss_009AB376;
};
struct __attribute__((packed)) Group_009AB378 {
    uint16_t bss_009AB378;
    uint16_t bss_009AB37A;
};
struct __attribute__((packed)) Group_009AB37C {
    uint16_t bss_009AB37C;
    uint16_t bss_009AB37E;
};
struct __attribute__((packed)) Group_009AB380 {
    uint16_t bss_009AB380;
    uint16_t bss_009AB382;
};
struct __attribute__((packed)) Group_009AB384 {
    uint16_t bss_009AB384;
    uint16_t bss_009AB386;
};
struct __attribute__((packed)) Group_009AB388 {
    uint16_t bss_009AB388;
    uint16_t bss_009AB38A;
};
struct __attribute__((packed)) Group_009AB38C {
    uint16_t bss_009AB38C;
    uint16_t bss_009AB38E;
};
struct __attribute__((packed)) Group_009AB390 {
    uint16_t bss_009AB390;
    uint16_t bss_009AB392;
};
struct __attribute__((packed)) Group_009AB394 {
    uint16_t bss_009AB394;
    uint16_t bss_009AB396;
};
struct __attribute__((packed)) Group_009AB398 {
    uint16_t bss_009AB398;
    uint16_t bss_009AB39A;
};
struct __attribute__((packed)) Group_009AB39C {
    uint16_t bss_009AB39C;
    uint16_t bss_009AB39E;
};
struct __attribute__((packed)) Group_009AB3A0 {
    uint16_t bss_009AB3A0;
    uint16_t bss_009AB3A2;
};
struct __attribute__((packed)) Group_009AB3A4 {
    uint16_t bss_009AB3A4;
    uint16_t bss_009AB3A6;
};
struct __attribute__((packed)) Group_009AB3A8 {
    uint16_t bss_009AB3A8;
    uint16_t bss_009AB3AA;
};
struct __attribute__((packed)) Group_009AB3AC {
    uint16_t bss_009AB3AC;
    uint16_t bss_009AB3AE;
};
struct __attribute__((packed)) Group_009AB3B0 {
    uint16_t bss_009AB3B0;
    uint16_t bss_009AB3B2;
};
struct __attribute__((packed)) Group_009AB3B4 {
    uint16_t bss_009AB3B4;
    uint16_t bss_009AB3B6;
};
struct __attribute__((packed)) Group_009AB3B8 {
    uint16_t bss_009AB3B8;
    uint16_t bss_009AB3BA;
};
struct __attribute__((packed)) Group_009AB3BC {
    uint16_t bss_009AB3BC;
    uint16_t bss_009AB3BE;
};
struct __attribute__((packed)) Group_009AB3C0 {
    uint16_t bss_009AB3C0;
    uint16_t bss_009AB3C2;
};
struct __attribute__((packed)) Group_009AB3C4 {
    uint16_t bss_009AB3C4;
    uint16_t bss_009AB3C6;
};
struct __attribute__((packed)) Group_009AB3C8 {
    uint16_t bss_009AB3C8;
    uint16_t bss_009AB3CA;
};
struct __attribute__((packed)) Group_009AB3CC {
    uint16_t bss_009AB3CC;
    uint16_t bss_009AB3CE;
};
struct __attribute__((packed)) Group_009AB3D0 {
    uint16_t bss_009AB3D0;
    uint16_t bss_009AB3D2;
};
struct __attribute__((packed)) Group_009AB3D4 {
    uint16_t bss_009AB3D4;
    uint16_t bss_009AB3D6;
};
struct __attribute__((packed)) Group_009AB3D8 {
    uint16_t bss_009AB3D8;
    uint16_t bss_009AB3DA;
};
struct __attribute__((packed)) Group_009AB3DC {
    uint16_t bss_009AB3DC;
    uint16_t bss_009AB3DE;
};
struct __attribute__((packed)) Group_009AB3E0 {
    uint16_t bss_009AB3E0;
    uint16_t bss_009AB3E2;
};
struct __attribute__((packed)) Group_009AB3E4 {
    uint16_t bss_009AB3E4;
    uint16_t bss_009AB3E6;
};
struct __attribute__((packed)) Group_009AB3E8 {
    uint16_t bss_009AB3E8;
    uint16_t bss_009AB3EA;
};
struct __attribute__((packed)) Group_009AB3EC {
    uint16_t bss_009AB3EC;
    uint16_t bss_009AB3EE;
};
struct __attribute__((packed)) Group_009AB3F0 {
    uint16_t bss_009AB3F0;
    uint16_t bss_009AB3F2;
};
struct __attribute__((packed)) Group_009AB3F4 {
    uint16_t bss_009AB3F4;
    uint16_t bss_009AB3F6;
};
struct __attribute__((packed)) Group_009AB3F8 {
    uint16_t bss_009AB3F8;
    uint16_t bss_009AB3FA;
};
struct __attribute__((packed)) Group_009AB3FC {
    uint16_t bss_009AB3FC;
    uint16_t bss_009AB3FE;
};
struct __attribute__((packed)) Group_009AB400 {
    uint16_t bss_009AB400;
    uint16_t bss_009AB402;
};
struct __attribute__((packed)) Group_009AB404 {
    uint16_t bss_009AB404;
    uint16_t bss_009AB406;
};
struct __attribute__((packed)) Group_009AB408 {
    uint16_t bss_009AB408;
    uint16_t bss_009AB40A;
};
struct __attribute__((packed)) Group_009AB40C {
    uint16_t bss_009AB40C;
    uint16_t bss_009AB40E;
};
struct __attribute__((packed)) Group_009AB410 {
    uint16_t bss_009AB410;
    uint16_t bss_009AB412;
};
struct __attribute__((packed)) Group_009AB414 {
    uint16_t bss_009AB414;
    uint16_t bss_009AB416;
};
struct __attribute__((packed)) Group_009AB418 {
    uint16_t bss_009AB418;
    uint16_t bss_009AB41A;
};
struct __attribute__((packed)) Group_009AB41C {
    uint16_t bss_009AB41C;
    uint16_t bss_009AB41E;
};
struct __attribute__((packed)) Group_009AB420 {
    uint16_t bss_009AB420;
    uint16_t bss_009AB422;
};
struct __attribute__((packed)) Group_009AB424 {
    uint16_t bss_009AB424;
    uint16_t bss_009AB426;
};
struct __attribute__((packed)) Group_009AB428 {
    uint16_t bss_009AB428;
    uint16_t bss_009AB42A;
};
struct __attribute__((packed)) Group_009AB42C {
    uint16_t bss_009AB42C;
    uint16_t bss_009AB42E;
};
struct __attribute__((packed)) Group_009AB430 {
    uint16_t bss_009AB430;
    uint16_t bss_009AB432;
};
struct __attribute__((packed)) Group_009AB434 {
    uint16_t bss_009AB434;
    uint16_t bss_009AB436;
};
struct __attribute__((packed)) Group_009AB438 {
    uint16_t bss_009AB438;
    uint16_t bss_009AB43A;
};
struct __attribute__((packed)) Group_009AB43C {
    uint16_t bss_009AB43C;
    uint16_t bss_009AB43E;
};
struct __attribute__((packed)) Group_009AB440 {
    uint16_t bss_009AB440;
    uint16_t bss_009AB442;
};
struct __attribute__((packed)) Group_009AB444 {
    uint16_t bss_009AB444;
    uint16_t bss_009AB446;
};
struct __attribute__((packed)) Group_009AB448 {
    uint16_t bss_009AB448;
    uint16_t bss_009AB44A;
};
struct __attribute__((packed)) Group_009AB44C {
    uint16_t bss_009AB44C;
    uint16_t bss_009AB44E;
};
struct __attribute__((packed)) Group_009AB450 {
    uint16_t bss_009AB450;
    uint16_t bss_009AB452;
};
struct __attribute__((packed)) Group_009AB454 {
    uint16_t bss_009AB454;
    uint16_t bss_009AB456;
};
struct __attribute__((packed)) Group_009AB458 {
    uint16_t bss_009AB458;
    uint16_t bss_009AB45A;
};
struct __attribute__((packed)) Group_009AB45C {
    uint16_t bss_009AB45C;
    uint16_t bss_009AB45E;
};
struct __attribute__((packed)) Group_009AB460 {
    uint16_t bss_009AB460;
    uint16_t bss_009AB462;
};
struct __attribute__((packed)) Group_009AB464 {
    uint16_t bss_009AB464;
    uint16_t bss_009AB466;
};
struct __attribute__((packed)) Group_009AB468 {
    uint16_t bss_009AB468;
    uint16_t bss_009AB46A;
};
struct __attribute__((packed)) Group_009AB46C {
    uint16_t bss_009AB46C;
    uint16_t bss_009AB46E;
};
struct __attribute__((packed)) Group_009AB474 {
    uint16_t bss_009AB474;
    uint16_t bss_009AB476;
};
struct __attribute__((packed)) Group_009AB478 {
    uint16_t bss_009AB478;
    uint16_t bss_009AB47A;
};
struct __attribute__((packed)) Group_009AB47C {
    uint16_t bss_009AB47C;
    uint16_t bss_009AB47E;
};
struct __attribute__((packed)) Group_009AB480 {
    uint16_t bss_009AB480;
    uint16_t bss_009AB482;
};
struct __attribute__((packed)) Group_009AB484 {
    uint16_t bss_009AB484;
    uint16_t bss_009AB486;
};
struct __attribute__((packed)) Group_009AB488 {
    uint16_t bss_009AB488;
    uint16_t bss_009AB48A;
};
struct __attribute__((packed)) Group_009AB48C {
    uint16_t bss_009AB48C;
    uint16_t bss_009AB48E;
};
struct __attribute__((packed)) Group_009AB490 {
    uint16_t bss_009AB490;
    uint16_t bss_009AB492;
};
struct __attribute__((packed)) Group_009AB494 {
    uint16_t bss_009AB494;
    uint16_t bss_009AB496;
};
struct __attribute__((packed)) Group_009AB498 {
    uint16_t bss_009AB498;
    uint16_t bss_009AB49A;
};
struct __attribute__((packed)) Group_009AB49C {
    uint16_t bss_009AB49C;
    uint16_t bss_009AB49E;
};
struct __attribute__((packed)) Group_009AB4A0 {
    uint16_t bss_009AB4A0;
    uint16_t bss_009AB4A2;
};
struct __attribute__((packed)) Group_009AB4A4 {
    uint16_t bss_009AB4A4;
    uint16_t bss_009AB4A6;
};
struct __attribute__((packed)) Group_009AB4A8 {
    uint16_t bss_009AB4A8;
    uint16_t bss_009AB4AA;
};
struct __attribute__((packed)) Group_009AB4AC {
    uint16_t bss_009AB4AC;
    uint16_t bss_009AB4AE;
};
struct __attribute__((packed)) Group_009AB4B0 {
    uint16_t bss_009AB4B0;
    uint16_t bss_009AB4B2;
};
struct __attribute__((packed)) Group_009AB4B4 {
    uint16_t bss_009AB4B4;
    uint16_t bss_009AB4B6;
};
struct __attribute__((packed)) Group_009AB4B8 {
    uint16_t bss_009AB4B8;
    uint16_t bss_009AB4BA;
};
struct __attribute__((packed)) Group_009AB4BC {
    uint16_t bss_009AB4BC;
    uint16_t bss_009AB4BE;
};
struct __attribute__((packed)) Group_009AB4C0 {
    uint16_t bss_009AB4C0;
    uint16_t bss_009AB4C2;
};
struct __attribute__((packed)) Group_009AB4C4 {
    uint16_t bss_009AB4C4;
    uint16_t bss_009AB4C6;
};
struct __attribute__((packed)) Group_009AB4C8 {
    uint16_t bss_009AB4C8;
    uint16_t bss_009AB4CA;
};
struct __attribute__((packed)) Group_009AB4CC {
    uint16_t bss_009AB4CC;
    uint16_t bss_009AB4CE;
};
struct __attribute__((packed)) Group_009AB4D0 {
    uint16_t bss_009AB4D0;
    uint16_t bss_009AB4D2;
};
struct __attribute__((packed)) Group_009AB4D4 {
    uint16_t bss_009AB4D4;
    uint16_t bss_009AB4D6;
};
struct __attribute__((packed)) Group_009AB4D8 {
    uint16_t bss_009AB4D8;
    uint16_t bss_009AB4DA;
};
struct __attribute__((packed)) Group_009AB4DC {
    uint16_t bss_009AB4DC;
    uint16_t bss_009AB4DE;
};
struct __attribute__((packed)) Group_009AB4E0 {
    uint16_t bss_009AB4E0;
    uint16_t bss_009AB4E2;
};
struct __attribute__((packed)) Group_009AB4E4 {
    uint16_t bss_009AB4E4;
    uint16_t bss_009AB4E6;
};
struct __attribute__((packed)) Group_009AB4E8 {
    uint16_t bss_009AB4E8;
    uint16_t bss_009AB4EA;
};
struct __attribute__((packed)) Group_009AB4EC {
    uint16_t bss_009AB4EC;
    uint16_t bss_009AB4EE;
};
struct __attribute__((packed)) Group_009AB4F0 {
    uint16_t bss_009AB4F0;
    uint16_t bss_009AB4F2;
};
struct __attribute__((packed)) Group_009AB4F4 {
    uint16_t bss_009AB4F4;
    uint16_t bss_009AB4F6;
};
struct __attribute__((packed)) Group_009AB4F8 {
    uint16_t bss_009AB4F8;
    uint16_t bss_009AB4FA;
};
struct __attribute__((packed)) Group_009AB4FC {
    uint16_t bss_009AB4FC;
    uint16_t bss_009AB4FE;
};
struct __attribute__((packed)) Group_009AB500 {
    uint16_t bss_009AB500;
    uint16_t bss_009AB502;
};
struct __attribute__((packed)) Group_009AB504 {
    uint16_t bss_009AB504;
    uint16_t bss_009AB506;
};
struct __attribute__((packed)) Group_009AB508 {
    uint16_t bss_009AB508;
    uint16_t bss_009AB50A;
};
struct __attribute__((packed)) Group_009AB50C {
    uint16_t bss_009AB50C;
    uint16_t bss_009AB50E;
};
struct __attribute__((packed)) Group_009AB510 {
    uint16_t bss_009AB510;
    uint16_t bss_009AB512;
};
struct __attribute__((packed)) Group_009AB514 {
    uint16_t bss_009AB514;
    uint16_t bss_009AB516;
};
struct __attribute__((packed)) Group_009AB518 {
    uint16_t bss_009AB518;
    uint16_t bss_009AB51A;
};
struct __attribute__((packed)) Group_009AB51C {
    uint16_t bss_009AB51C;
    uint16_t bss_009AB51E;
};
struct __attribute__((packed)) Group_009AB520 {
    uint16_t bss_009AB520;
    uint16_t bss_009AB522;
};
struct __attribute__((packed)) Group_009AB524 {
    uint16_t bss_009AB524;
    uint16_t bss_009AB526;
};
struct __attribute__((packed)) Group_009AB528 {
    uint16_t bss_009AB528;
    uint16_t bss_009AB52A;
};
struct __attribute__((packed)) Group_009AB52C {
    uint16_t bss_009AB52C;
    uint16_t bss_009AB52E;
};
struct __attribute__((packed)) Group_009AB530 {
    uint16_t bss_009AB530;
    uint16_t bss_009AB532;
};
struct __attribute__((packed)) Group_009AB534 {
    uint16_t bss_009AB534;
    uint16_t bss_009AB536;
};
struct __attribute__((packed)) Group_009AB538 {
    uint16_t bss_009AB538;
    uint16_t bss_009AB53A;
};
struct __attribute__((packed)) Group_009AB53C {
    uint16_t bss_009AB53C;
    uint16_t bss_009AB53E;
};
struct __attribute__((packed)) Group_009AB540 {
    uint16_t bss_009AB540;
    uint16_t bss_009AB542;
};
struct __attribute__((packed)) Group_009AB544 {
    uint16_t bss_009AB544;
    uint16_t bss_009AB546;
};
struct __attribute__((packed)) Group_009AB548 {
    uint16_t bss_009AB548;
    uint16_t bss_009AB54A;
};
struct __attribute__((packed)) Group_009AB54C {
    uint16_t bss_009AB54C;
    uint16_t bss_009AB54E;
};
struct __attribute__((packed)) Group_009AB550 {
    uint16_t bss_009AB550;
    uint16_t bss_009AB552;
};
struct __attribute__((packed)) Group_009AB554 {
    uint16_t bss_009AB554;
    uint16_t bss_009AB556;
};
struct __attribute__((packed)) Group_009AB558 {
    uint16_t bss_009AB558;
    uint16_t bss_009AB55A;
};
struct __attribute__((packed)) Group_009AB55C {
    uint16_t bss_009AB55C;
    uint16_t bss_009AB55E;
};
struct __attribute__((packed)) Group_009AB560 {
    uint16_t bss_009AB560;
    uint16_t bss_009AB562;
};
struct __attribute__((packed)) Group_009AB564 {
    uint16_t bss_009AB564;
    uint16_t bss_009AB566;
};
struct __attribute__((packed)) Group_009AB568 {
    uint16_t bss_009AB568;
    uint16_t bss_009AB56A;
};
struct __attribute__((packed)) Group_009AB56C {
    uint16_t bss_009AB56C;
    uint16_t bss_009AB56E;
};
struct __attribute__((packed)) Group_009AB570 {
    uint16_t bss_009AB570;
    uint16_t bss_009AB572;
};
struct __attribute__((packed)) Group_009AB574 {
    uint16_t bss_009AB574;
    uint16_t bss_009AB576;
};
struct __attribute__((packed)) Group_009AB578 {
    uint16_t bss_009AB578;
    uint16_t bss_009AB57A;
};
struct __attribute__((packed)) Group_009AB57C {
    uint16_t bss_009AB57C;
    uint16_t bss_009AB57E;
};
struct __attribute__((packed)) Group_009AB580 {
    uint16_t bss_009AB580;
    uint16_t bss_009AB582;
};
struct __attribute__((packed)) Group_009AB584 {
    uint16_t bss_009AB584;
    uint16_t bss_009AB586;
};
struct __attribute__((packed)) Group_009AB588 {
    uint16_t bss_009AB588;
    uint16_t bss_009AB58A;
};
struct __attribute__((packed)) Group_009AB58C {
    uint16_t bss_009AB58C;
    uint16_t bss_009AB58E;
};
struct __attribute__((packed)) Group_009AB590 {
    uint16_t bss_009AB590;
    uint16_t bss_009AB592;
};
struct __attribute__((packed)) Group_009AB594 {
    uint16_t bss_009AB594;
    uint16_t bss_009AB596;
};
struct __attribute__((packed)) Group_009AB598 {
    uint16_t bss_009AB598;
    uint16_t bss_009AB59A;
};
struct __attribute__((packed)) Group_009AB59C {
    uint16_t bss_009AB59C;
    uint16_t bss_009AB59E;
};
struct __attribute__((packed)) Group_009AB5A0 {
    uint16_t bss_009AB5A0;
    uint16_t bss_009AB5A2;
};
struct __attribute__((packed)) Group_009AB5A4 {
    uint16_t bss_009AB5A4;
    uint16_t bss_009AB5A6;
};
struct __attribute__((packed)) Group_009AB5A8 {
    uint16_t bss_009AB5A8;
    uint16_t bss_009AB5AA;
};
struct __attribute__((packed)) Group_009AB5AC {
    uint16_t bss_009AB5AC;
    uint16_t bss_009AB5AE;
};
struct __attribute__((packed)) Group_009AB5B0 {
    uint16_t bss_009AB5B0;
    uint16_t bss_009AB5B2;
};
struct __attribute__((packed)) Group_009AB5B4 {
    uint16_t bss_009AB5B4;
    uint16_t bss_009AB5B6;
};
struct __attribute__((packed)) Group_009AB5B8 {
    uint16_t bss_009AB5B8;
    uint16_t bss_009AB5BA;
};
struct __attribute__((packed)) Group_009AB5BC {
    uint16_t bss_009AB5BC;
    uint16_t bss_009AB5BE;
};
struct __attribute__((packed)) Group_009AB5C0 {
    uint16_t bss_009AB5C0;
    uint16_t bss_009AB5C2;
};
struct __attribute__((packed)) Group_009AB5C4 {
    uint16_t bss_009AB5C4;
    uint16_t bss_009AB5C6;
};
struct __attribute__((packed)) Group_009AB5C8 {
    uint16_t bss_009AB5C8;
    uint16_t bss_009AB5CA;
};
struct __attribute__((packed)) Group_009AB5CC {
    uint16_t bss_009AB5CC;
    uint16_t bss_009AB5CE;
};
struct __attribute__((packed)) Group_009AB5D0 {
    uint16_t bss_009AB5D0;
    uint16_t bss_009AB5D2;
};
struct __attribute__((packed)) Group_009AB5D4 {
    uint16_t bss_009AB5D4;
    uint16_t bss_009AB5D6;
};
struct __attribute__((packed)) Group_009AB5D8 {
    uint16_t bss_009AB5D8;
    uint16_t bss_009AB5DA;
};
struct __attribute__((packed)) Group_009AB5DC {
    uint16_t bss_009AB5DC;
    uint16_t bss_009AB5DE;
};
struct __attribute__((packed)) Group_009AB5E0 {
    uint16_t bss_009AB5E0;
    uint16_t bss_009AB5E2;
};
struct __attribute__((packed)) Group_009AB5E4 {
    uint16_t bss_009AB5E4;
    uint16_t bss_009AB5E6;
};
struct __attribute__((packed)) Group_009AB5E8 {
    uint16_t bss_009AB5E8;
    uint16_t bss_009AB5EA;
};
struct __attribute__((packed)) Group_009AB5EC {
    uint16_t bss_009AB5EC;
    uint16_t bss_009AB5EE;
};
struct __attribute__((packed)) Group_009AB5F0 {
    uint16_t bss_009AB5F0;
    uint16_t bss_009AB5F2;
};
struct __attribute__((packed)) Group_009AB5F4 {
    uint16_t bss_009AB5F4;
    uint16_t bss_009AB5F6;
};
struct __attribute__((packed)) Group_009AB5F8 {
    uint16_t bss_009AB5F8;
    uint16_t bss_009AB5FA;
};
struct __attribute__((packed)) Group_009AB5FC {
    uint16_t bss_009AB5FC;
    uint16_t bss_009AB5FE;
};
struct __attribute__((packed)) Group_009AB600 {
    uint16_t bss_009AB600;
    uint16_t bss_009AB602;
};
struct __attribute__((packed)) Group_009AB604 {
    uint16_t bss_009AB604;
    uint16_t bss_009AB606;
};
struct __attribute__((packed)) Group_009AB608 {
    uint16_t bss_009AB608;
    uint16_t bss_009AB60A;
};
struct __attribute__((packed)) Group_009AB60C {
    uint16_t bss_009AB60C;
    uint16_t bss_009AB60E;
};
struct __attribute__((packed)) Group_009AB610 {
    uint16_t bss_009AB610;
    uint16_t bss_009AB612;
};
struct __attribute__((packed)) Group_009AB614 {
    uint16_t bss_009AB614;
    uint16_t bss_009AB616;
};
struct __attribute__((packed)) Group_009AB618 {
    uint16_t bss_009AB618;
    uint16_t bss_009AB61A;
};
struct __attribute__((packed)) Group_009AB61C {
    uint16_t bss_009AB61C;
    uint16_t bss_009AB61E;
};
struct __attribute__((packed)) Group_009AB620 {
    uint16_t bss_009AB620;
    uint16_t bss_009AB622;
};
struct __attribute__((packed)) Group_009AB624 {
    uint16_t bss_009AB624;
    uint16_t bss_009AB626;
};
struct __attribute__((packed)) Group_009AB628 {
    uint16_t bss_009AB628;
    uint16_t bss_009AB62A;
};
struct __attribute__((packed)) Group_009AB62C {
    uint16_t bss_009AB62C;
    uint16_t bss_009AB62E;
};
struct __attribute__((packed)) Group_009AB630 {
    uint16_t bss_009AB630;
    uint16_t bss_009AB632;
};
struct __attribute__((packed)) Group_009AB634 {
    uint16_t bss_009AB634;
    uint16_t bss_009AB636;
};
struct __attribute__((packed)) Group_009AB638 {
    uint16_t bss_009AB638;
    uint16_t bss_009AB63A;
};
struct __attribute__((packed)) Group_009AB63C {
    uint16_t bss_009AB63C;
    uint16_t bss_009AB63E;
};
struct __attribute__((packed)) Group_009AB640 {
    uint16_t bss_009AB640;
    uint16_t bss_009AB642;
};
struct __attribute__((packed)) Group_009AB644 {
    uint16_t bss_009AB644;
    uint16_t bss_009AB646;
};
struct __attribute__((packed)) Group_009AB648 {
    uint16_t bss_009AB648;
    uint16_t bss_009AB64A;
};
struct __attribute__((packed)) Group_009AB64C {
    uint16_t bss_009AB64C;
    uint16_t bss_009AB64E;
};
struct __attribute__((packed)) Group_009AB650 {
    uint16_t bss_009AB650;
    uint16_t bss_009AB652;
};
struct __attribute__((packed)) Group_009AB654 {
    uint16_t bss_009AB654;
    uint16_t bss_009AB656;
};
struct __attribute__((packed)) Group_009AB658 {
    uint16_t bss_009AB658;
    uint16_t bss_009AB65A;
};
struct __attribute__((packed)) Group_009AB65C {
    uint16_t bss_009AB65C;
    uint16_t bss_009AB65E;
};
struct __attribute__((packed)) Group_009AB660 {
    uint16_t bss_009AB660;
    uint16_t bss_009AB662;
};
struct __attribute__((packed)) Group_009AB664 {
    uint16_t bss_009AB664;
    uint16_t bss_009AB666;
};
struct __attribute__((packed)) Group_009AB668 {
    uint16_t bss_009AB668;
    uint16_t bss_009AB66A;
};
struct __attribute__((packed)) Group_009AB66C {
    uint16_t bss_009AB66C;
    uint16_t bss_009AB66E;
};
struct __attribute__((packed)) Bss_009AB672 {
    uint16_t unk_00;
    uint8_t unk_02[4];
};
struct __attribute__((packed)) Group_009AB670 {
    uint16_t bss_009AB670;
    Bss_009AB672 bss_009AB672;
};
struct __attribute__((packed)) Bss_009B4128 {
    char value[64];
};
struct __attribute__((packed)) Bss_009B4180 {
    char prefix;
    uint8_t unk_01[67];
};
struct __attribute__((packed)) Data_00905D50 {
    uint8_t unk_00;
    uint8_t unk_01[3];
    uint32_t unk_04;
};
struct __attribute__((packed)) Data_00905E00 {
    uint32_t unk_00;
    uint32_t unk_04[3];
};
struct __attribute__((packed)) Data_0090D9D8 {
    uint8_t unk_00;
    uint8_t unk_01[3];
};
struct __attribute__((packed)) Rdata_0089FBC4 {
    char field_00[22];
    uint8_t unk_16[2];
};
struct __attribute__((packed)) Rdata_008A3414 {
    char field_00[19];
    uint8_t unk_13[1];
};
struct __attribute__((packed)) Rdata_008A671C {
    char field_00[12];
    NfsCodePtr field_0C[2];
};
struct __attribute__((packed)) Rdata_008A697C {
    char field_00[11];
    uint8_t unk_0B[1];
    NfsCodePtr field_0C[2];
};
struct __attribute__((packed)) Rdata_008A6990 {
    char field_00[19];
    uint8_t unk_13[1];
    NfsCodePtr field_14[2];
};
struct __attribute__((packed)) Rdata_008A6CCC {
    char field_00[13];
    uint8_t unk_0D[3];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A6DC0 {
    char field_00[12];
    NfsCodePtr field_0C[2];
};
struct __attribute__((packed)) Rdata_008A7018 {
    char field_00[15];
    uint8_t unk_0F[1];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A705C {
    char field_00[14];
    uint8_t unk_0E[2];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A7084 {
    char field_00[13];
    uint8_t unk_0D[3];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A7150 {
    char field_00[12];
    NfsCodePtr field_0C[2];
};
struct __attribute__((packed)) Rdata_008A717C {
    char field_00[13];
    uint8_t unk_0D[3];
    NfsCodePtr field_10[2];
};
struct __attribute__((packed)) Rdata_008A7244 {
    char field_00[10];
    uint8_t unk_0A[2];
    NfsCodePtr field_0C[2];
};
struct __attribute__((packed)) Rdata_008A74B4 {
    char field_00[21];
    uint8_t unk_15[3];
    NfsCodePtr field_18[2];
};
struct __attribute__((packed)) Rdata_008A76C4 {
    char field_00[9];
    uint8_t unk_09[3];
    NfsCodePtr field_0C[2];
};
struct __attribute__((packed)) Rdata_008A770C {
    char field_00[12];
    NfsCodePtr field_0C[2];
};
struct __attribute__((packed)) Rdata_008A7800 {
    char field_00[13];
    uint8_t unk_0D[2];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A7810 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008A7884 {
    char field_00[9];
    uint8_t unk_09[2];
    uint8_t field_0B;
};
using Rdata_008A7890 = char[8];
struct __attribute__((packed)) Rdata_008A7A44 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008A7A50 {
    char field_00[5];
    uint8_t unk_05[3];
};
struct __attribute__((packed)) Rdata_008A7C90 {
    char field_00[10];
    uint8_t unk_0A[2];
};
using Rdata_008A7CE0 = char[8];
struct __attribute__((packed)) Rdata_008A7CE8 {
    char field_00[9];
    uint8_t unk_09[2];
    uint8_t field_0B;
};
struct __attribute__((packed)) Rdata_008A7CF4 {
    char field_00[13];
    uint8_t unk_0D[2];
    uint8_t field_0F;
};
struct __attribute__((packed)) Rdata_008A7D0C {
    char field_00[6];
    uint8_t unk_06[1];
    uint8_t field_07;
};
struct __attribute__((packed)) Rdata_008A7D14 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008A7D80 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008A7D88 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008A7D90 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A7DA8 {
    char field_00[13];
    uint8_t unk_0D[3];
};
struct __attribute__((packed)) Rdata_008A7EB0 {
    char field_00[22];
    uint8_t unk_16[2];
};
using Rdata_008A7EC8 = NfsCodePtr[24];
struct __attribute__((packed)) Rdata_008A7F28 {
    char field_00[5];
    uint8_t unk_05[3];
};
using Rdata_008A7F30 = NfsCodePtr[10];
struct __attribute__((packed)) Rdata_008A87C8 {
    char field_00[17];
    uint8_t unk_11[3];
};
struct __attribute__((packed)) Rdata_008A87DC {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A87E4 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008A87F0 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A87F8 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A8800 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A880C {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A8818 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008A8824 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008A8830 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008A883C {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Rdata_008A8844 {
    char field_00[8];
    uint32_t unk_08;
    uint32_t unk_0C;
    uint32_t unk_10;
    uint32_t unk_14;
    uint32_t unk_18;
    uint32_t unk_1C;
};
struct __attribute__((packed)) Rdata_008A8864 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A8870 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A887C {
    char field_00[5];
    uint8_t unk_05[3];
};
using Rdata_008A88FC = char[12];
struct __attribute__((packed)) Rdata_008A8908 {
    char field_00[6];
    uint8_t unk_06[2];
};
using Rdata_008A8918 = char[8];
struct __attribute__((packed)) Rdata_008A89D0 {
    char field_00[6];
    uint8_t unk_06[2];
};
struct __attribute__((packed)) Rdata_008A89D8 {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008A8C14 {
    char field_00[24];
};
struct __attribute__((packed)) Rdata_008A8D68 {
    char field_00[29];
    uint8_t unk_1D[3];
};
struct __attribute__((packed)) Rdata_008A8D88 {
    char field_00[39];
    uint8_t unk_27[1];
};
using Rdata_008A8F0C = char[20];
struct __attribute__((packed)) Rdata_008A8F20 {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008A8F3C {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008A8F48 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A8F54 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008A8F60 {
    char field_00[19];
    uint8_t unk_13[1];
};
using Rdata_008A90CC = char[20];
struct __attribute__((packed)) Rdata_008A90E0 {
    char field_00[29];
    uint8_t unk_1D[3];
};
using Rdata_008A9100 = char[20];
using Rdata_008A9114 = char[20];
struct __attribute__((packed)) Rdata_008A91F4 {
    char field_00[25];
    uint8_t unk_19[3];
};
using Rdata_008A9210 = char[28];
struct __attribute__((packed)) Rdata_008B66AC {
    char field_00[15];
    uint8_t unk_0F[1];
};
using Rdata_008B66BC = char[16];
struct __attribute__((packed)) Rdata_008B66CC {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008B66DC {
    char field_00[14];
    uint8_t unk_0E[2];
};
using Rdata_008B66EC = char[16];
struct __attribute__((packed)) Rdata_008B66FC {
    char field_00[17];
    uint8_t unk_11[3];
};
using Rdata_008B6710 = char[16];
struct __attribute__((packed)) Rdata_008B6720 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008B6730 {
    char field_00[18];
    uint8_t unk_12[2];
};
using Rdata_008B6744 = char[16];
struct __attribute__((packed)) Rdata_008B6754 {
    char field_00[13];
    uint8_t unk_0D[3];
};
using Rdata_008B6764 = char[16];
struct __attribute__((packed)) Rdata_008B6774 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008B6780 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008B678C {
    char field_00[9];
    uint8_t unk_09[3];
};
struct __attribute__((packed)) Rdata_008B6798 {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008B67A8 {
    char field_00[9];
    uint8_t unk_09[3];
};
using Rdata_008B67B4 = char[16];
struct __attribute__((packed)) Rdata_008B67C4 {
    char field_00[10];
    uint8_t unk_0A[2];
};
using Rdata_008B67D0 = char[16];
struct __attribute__((packed)) Rdata_008B67E0 {
    char field_00[15];
    uint8_t unk_0F[1];
};
struct __attribute__((packed)) Rdata_008B67F0 {
    char field_00[10];
    uint8_t unk_0A[2];
};
struct __attribute__((packed)) Rdata_008B67FC {
    char field_00[14];
    uint8_t unk_0E[2];
};
struct __attribute__((packed)) Rdata_008B680C {
    char field_00[14];
    uint8_t unk_0E[2];
};
using Rdata_008B681C = char[20];
struct __attribute__((packed)) Rdata_008B6830 {
    char field_00[11];
    uint8_t unk_0B[1];
};
struct __attribute__((packed)) Rdata_008B683C {
    char field_00[18];
    uint8_t unk_12[2];
};
struct __attribute__((packed)) Rdata_008B6850 {
    char field_00[14];
    uint8_t unk_0E[2];
};
using Rdata_008B6860 = char[16];
using Rdata_008B6870 = char[16];
struct __attribute__((packed)) Rdata_008B6880 {
    char field_00[7];
    uint8_t unk_07[1];
};
struct __attribute__((packed)) Group_008D996C {
    uint8_t removed_00[12];  // с 0x008D996C: снято 108 байт (removed.txt)
};
extern NFS_COPY_READONLY Rdata_0089FBC4 rdata_0089FBC4 __asm__("rdata_0089FBC4");
extern NFS_COPY_READONLY Rdata_008A3414 rdata_008A3414 __asm__("rdata_008A3414");
extern NFS_COPY_READONLY Rdata_008A671C rdata_008A671C __asm__("rdata_008A671C");
extern NFS_COPY_READONLY Rdata_008A697C rdata_008A697C __asm__("rdata_008A697C");
extern NFS_COPY_READONLY Rdata_008A6990 rdata_008A6990 __asm__("rdata_008A6990");
extern NFS_COPY_READONLY Rdata_008A6CCC rdata_008A6CCC __asm__("rdata_008A6CCC");
extern NFS_COPY_READONLY Rdata_008A6DC0 rdata_008A6DC0 __asm__("rdata_008A6DC0");
extern NFS_COPY_READONLY Rdata_008A7018 rdata_008A7018 __asm__("rdata_008A7018");
extern NFS_COPY_READONLY Rdata_008A705C rdata_008A705C __asm__("rdata_008A705C");
extern NFS_COPY_READONLY Rdata_008A7084 rdata_008A7084 __asm__("rdata_008A7084");
extern NFS_COPY_READONLY Rdata_008A7150 rdata_008A7150 __asm__("rdata_008A7150");
extern NFS_COPY_READONLY Rdata_008A717C rdata_008A717C __asm__("rdata_008A717C");
extern NFS_COPY_READONLY Rdata_008A7244 rdata_008A7244 __asm__("rdata_008A7244");
extern NFS_COPY_READONLY Rdata_008A74B4 rdata_008A74B4 __asm__("rdata_008A74B4");
extern NFS_COPY_READONLY Rdata_008A76C4 rdata_008A76C4 __asm__("rdata_008A76C4");
extern NFS_COPY_READONLY Rdata_008A770C rdata_008A770C __asm__("rdata_008A770C");
extern NFS_COPY_READONLY Rdata_008A7800 rdata_008A7800 __asm__("rdata_008A7800");
extern NFS_COPY_READONLY Rdata_008A7810 rdata_008A7810 __asm__("rdata_008A7810");
extern NFS_COPY_READONLY Rdata_008A7884 rdata_008A7884 __asm__("rdata_008A7884");
extern NFS_COPY_READONLY Rdata_008A7890 rdata_008A7890 __asm__("rdata_008A7890");
extern NFS_COPY_READONLY Rdata_008A7A44 rdata_008A7A44 __asm__("rdata_008A7A44");
extern NFS_COPY_READONLY Rdata_008A7A50 rdata_008A7A50 __asm__("rdata_008A7A50");
extern NFS_COPY_READONLY float rdata_008A7A58 __asm__("rdata_008A7A58");
extern NFS_COPY_READONLY float rdata_008A7A68 __asm__("rdata_008A7A68");
extern NFS_COPY_READONLY Rdata_008A7C90 rdata_008A7C90 __asm__("rdata_008A7C90");
extern NFS_COPY_READONLY Rdata_008A7CE0 rdata_008A7CE0 __asm__("rdata_008A7CE0");
extern NFS_COPY_READONLY Rdata_008A7CE8 rdata_008A7CE8 __asm__("rdata_008A7CE8");
extern NFS_COPY_READONLY Rdata_008A7CF4 rdata_008A7CF4 __asm__("rdata_008A7CF4");
extern NFS_COPY_READONLY Rdata_008A7D0C rdata_008A7D0C __asm__("rdata_008A7D0C");
extern NFS_COPY_READONLY Rdata_008A7D14 rdata_008A7D14 __asm__("rdata_008A7D14");
extern NFS_COPY_READONLY Rdata_008A7D80 rdata_008A7D80 __asm__("rdata_008A7D80");
extern NFS_COPY_READONLY Rdata_008A7D88 rdata_008A7D88 __asm__("rdata_008A7D88");
extern NFS_COPY_READONLY Rdata_008A7D90 rdata_008A7D90 __asm__("rdata_008A7D90");
extern NFS_COPY_READONLY Rdata_008A7DA8 rdata_008A7DA8 __asm__("rdata_008A7DA8");
extern NFS_COPY_READONLY float rdata_008A7DE0 __asm__("rdata_008A7DE0");
extern NFS_COPY_READONLY Rdata_008A7EB0 rdata_008A7EB0 __asm__("rdata_008A7EB0");
extern NFS_COPY_READONLY Rdata_008A7EC8 rdata_008A7EC8 __asm__("rdata_008A7EC8");
extern NFS_COPY_READONLY Rdata_008A7F28 rdata_008A7F28 __asm__("rdata_008A7F28");
extern NFS_COPY_READONLY Rdata_008A7F30 rdata_008A7F30 __asm__("rdata_008A7F30");
extern NFS_COPY_READONLY Rdata_008A87C8 rdata_008A87C8 __asm__("rdata_008A87C8");
extern NFS_COPY_READONLY Rdata_008A87DC rdata_008A87DC __asm__("rdata_008A87DC");
extern NFS_COPY_READONLY Rdata_008A87E4 rdata_008A87E4 __asm__("rdata_008A87E4");
extern NFS_COPY_READONLY Rdata_008A87F0 rdata_008A87F0 __asm__("rdata_008A87F0");
extern NFS_COPY_READONLY Rdata_008A87F8 rdata_008A87F8 __asm__("rdata_008A87F8");
extern NFS_COPY_READONLY Rdata_008A8800 rdata_008A8800 __asm__("rdata_008A8800");
extern NFS_COPY_READONLY Rdata_008A880C rdata_008A880C __asm__("rdata_008A880C");
extern NFS_COPY_READONLY Rdata_008A8818 rdata_008A8818 __asm__("rdata_008A8818");
extern NFS_COPY_READONLY Rdata_008A8824 rdata_008A8824 __asm__("rdata_008A8824");
extern NFS_COPY_READONLY Rdata_008A8830 rdata_008A8830 __asm__("rdata_008A8830");
extern NFS_COPY_READONLY Rdata_008A883C rdata_008A883C __asm__("rdata_008A883C");
extern NFS_COPY_READONLY Rdata_008A8844 rdata_008A8844 __asm__("rdata_008A8844");
extern NFS_COPY_READONLY Rdata_008A8864 rdata_008A8864 __asm__("rdata_008A8864");
extern NFS_COPY_READONLY Rdata_008A8870 rdata_008A8870 __asm__("rdata_008A8870");
extern NFS_COPY_READONLY Rdata_008A887C rdata_008A887C __asm__("rdata_008A887C");
extern NFS_COPY_READONLY Rdata_008A88FC rdata_008A88FC __asm__("rdata_008A88FC");
extern NFS_COPY_READONLY Rdata_008A8908 rdata_008A8908 __asm__("rdata_008A8908");
extern NFS_COPY_READONLY Rdata_008A8918 rdata_008A8918 __asm__("rdata_008A8918");
extern NFS_COPY_READONLY Rdata_008A89D0 rdata_008A89D0 __asm__("rdata_008A89D0");
extern NFS_COPY_READONLY Rdata_008A89D8 rdata_008A89D8 __asm__("rdata_008A89D8");
extern NFS_COPY_READONLY float rdata_008A8AE4 __asm__("rdata_008A8AE4");
extern NFS_COPY_READONLY Rdata_008A8C14 rdata_008A8C14 __asm__("rdata_008A8C14");
extern NFS_COPY_READONLY Rdata_008A8D68 rdata_008A8D68 __asm__("rdata_008A8D68");
extern NFS_COPY_READONLY Rdata_008A8D88 rdata_008A8D88 __asm__("rdata_008A8D88");
extern NFS_COPY_READONLY Rdata_008A8F0C rdata_008A8F0C __asm__("rdata_008A8F0C");
extern NFS_COPY_READONLY Rdata_008A8F20 rdata_008A8F20 __asm__("rdata_008A8F20");
extern NFS_COPY_READONLY Rdata_008A8F3C rdata_008A8F3C __asm__("rdata_008A8F3C");
extern NFS_COPY_READONLY Rdata_008A8F48 rdata_008A8F48 __asm__("rdata_008A8F48");
extern NFS_COPY_READONLY Rdata_008A8F54 rdata_008A8F54 __asm__("rdata_008A8F54");
extern NFS_COPY_READONLY Rdata_008A8F60 rdata_008A8F60 __asm__("rdata_008A8F60");
extern NFS_COPY_READONLY Rdata_008A90CC rdata_008A90CC __asm__("rdata_008A90CC");
extern NFS_COPY_READONLY Rdata_008A90E0 rdata_008A90E0 __asm__("rdata_008A90E0");
extern NFS_COPY_READONLY Rdata_008A9100 rdata_008A9100 __asm__("rdata_008A9100");
extern NFS_COPY_READONLY Rdata_008A9114 rdata_008A9114 __asm__("rdata_008A9114");
extern NFS_COPY_READONLY Rdata_008A91F4 rdata_008A91F4 __asm__("rdata_008A91F4");
extern NFS_COPY_READONLY Rdata_008A9210 rdata_008A9210 __asm__("rdata_008A9210");
extern NFS_COPY_READONLY Rdata_008B66AC rdata_008B66AC __asm__("rdata_008B66AC");
extern NFS_COPY_READONLY Rdata_008B66BC rdata_008B66BC __asm__("rdata_008B66BC");
extern NFS_COPY_READONLY Rdata_008B66CC rdata_008B66CC __asm__("rdata_008B66CC");
extern NFS_COPY_READONLY Rdata_008B66DC rdata_008B66DC __asm__("rdata_008B66DC");
extern NFS_COPY_READONLY Rdata_008B66EC rdata_008B66EC __asm__("rdata_008B66EC");
extern NFS_COPY_READONLY Rdata_008B66FC rdata_008B66FC __asm__("rdata_008B66FC");
extern NFS_COPY_READONLY Rdata_008B6710 rdata_008B6710 __asm__("rdata_008B6710");
extern NFS_COPY_READONLY Rdata_008B6720 rdata_008B6720 __asm__("rdata_008B6720");
extern NFS_COPY_READONLY Rdata_008B6730 rdata_008B6730 __asm__("rdata_008B6730");
extern NFS_COPY_READONLY Rdata_008B6744 rdata_008B6744 __asm__("rdata_008B6744");
extern NFS_COPY_READONLY Rdata_008B6754 rdata_008B6754 __asm__("rdata_008B6754");
extern NFS_COPY_READONLY Rdata_008B6764 rdata_008B6764 __asm__("rdata_008B6764");
extern NFS_COPY_READONLY Rdata_008B6774 rdata_008B6774 __asm__("rdata_008B6774");
extern NFS_COPY_READONLY Rdata_008B6780 rdata_008B6780 __asm__("rdata_008B6780");
extern NFS_COPY_READONLY Rdata_008B678C rdata_008B678C __asm__("rdata_008B678C");
extern NFS_COPY_READONLY Rdata_008B6798 rdata_008B6798 __asm__("rdata_008B6798");
extern NFS_COPY_READONLY Rdata_008B67A8 rdata_008B67A8 __asm__("rdata_008B67A8");
extern NFS_COPY_READONLY Rdata_008B67B4 rdata_008B67B4 __asm__("rdata_008B67B4");
extern NFS_COPY_READONLY Rdata_008B67C4 rdata_008B67C4 __asm__("rdata_008B67C4");
extern NFS_COPY_READONLY Rdata_008B67D0 rdata_008B67D0 __asm__("rdata_008B67D0");
extern NFS_COPY_READONLY Rdata_008B67E0 rdata_008B67E0 __asm__("rdata_008B67E0");
extern NFS_COPY_READONLY Rdata_008B67F0 rdata_008B67F0 __asm__("rdata_008B67F0");
extern NFS_COPY_READONLY Rdata_008B67FC rdata_008B67FC __asm__("rdata_008B67FC");
extern NFS_COPY_READONLY Rdata_008B680C rdata_008B680C __asm__("rdata_008B680C");
extern NFS_COPY_READONLY Rdata_008B681C rdata_008B681C __asm__("rdata_008B681C");
extern NFS_COPY_READONLY Rdata_008B6830 rdata_008B6830 __asm__("rdata_008B6830");
extern NFS_COPY_READONLY Rdata_008B683C rdata_008B683C __asm__("rdata_008B683C");
extern NFS_COPY_READONLY Rdata_008B6850 rdata_008B6850 __asm__("rdata_008B6850");
extern NFS_COPY_READONLY Rdata_008B6860 rdata_008B6860 __asm__("rdata_008B6860");
extern NFS_COPY_READONLY Rdata_008B6870 rdata_008B6870 __asm__("rdata_008B6870");
extern NFS_COPY_READONLY Rdata_008B6880 rdata_008B6880 __asm__("rdata_008B6880");
extern uint32_t data_008F7EF0 __asm__("data_008F7EF0");
extern uint32_t data_008F7EF4 __asm__("data_008F7EF4");
extern Data_00905D50 data_00905D50 __asm__("data_00905D50");
extern Data_00905E00 data_00905E00 __asm__("data_00905E00");
extern float data_0090D9D4 __asm__("data_0090D9D4");
extern Data_0090D9D8 data_0090D9D8 __asm__("data_0090D9D8");
extern uint32_t bss_0091DD84 __asm__("bss_0091DD84");
extern uint32_t bss_0091E144 __asm__("bss_0091E144");
extern uint32_t bss_0091F154 __asm__("bss_0091F154");
extern uint32_t bss_0091F158 __asm__("bss_0091F158");
extern uint32_t bss_0091F15C __asm__("bss_0091F15C");
extern uint32_t bss_0091F160 __asm__("bss_0091F160");
extern uint32_t bss_0091F164 __asm__("bss_0091F164");
extern uint32_t bss_0091F168 __asm__("bss_0091F168");
extern uint32_t bss_0091F16C __asm__("bss_0091F16C");
extern Bss_0091F1F0 bss_0091F1F0 __asm__("bss_0091F1F0");
extern uint32_t bss_0091F3F4 __asm__("bss_0091F3F4");
extern uint32_t bss_0091F3F8 __asm__("bss_0091F3F8");
extern uint32_t bss_00920398 __asm__("bss_00920398");
extern uint32_t bss_0092039C __asm__("bss_0092039C");
extern uint32_t bss_009203B8 __asm__("bss_009203B8");
extern Bss_009203BC bss_009203BC __asm__("bss_009203BC");
extern uint32_t bss_0092040C __asm__("bss_0092040C");
extern uint32_t bss_00920414 __asm__("bss_00920414");
extern Bss_00920418 bss_00920418 __asm__("bss_00920418");
extern uint32_t bss_00920424 __asm__("bss_00920424");
extern uint32_t bss_00920428 __asm__("bss_00920428");
extern uint32_t bss_00920430 __asm__("bss_00920430");
extern uint32_t bss_0092044C __asm__("bss_0092044C");
extern uint32_t bss_00920458 __asm__("bss_00920458");
extern uint32_t bss_00920460 __asm__("bss_00920460");
extern Bss_00920E38 bss_00920E38 __asm__("bss_00920E38");
extern Bss_00920E40 bss_00920E40 __asm__("bss_00920E40");
extern uint32_t bss_00925828 __asm__("bss_00925828");
extern uint32_t bss_0092582C __asm__("bss_0092582C");
extern uint32_t bss_00925830 __asm__("bss_00925830");
extern Bss_00925834 bss_00925834 __asm__("bss_00925834");
extern NfsPtr bss_009258A0 __asm__("bss_009258A0");
extern float bss_00925964 __asm__("bss_00925964");
extern Bss_00925F40 bss_00925F40 __asm__("bss_00925F40");
extern uint32_t bss_00926018 __asm__("bss_00926018");
extern Bss_0092601C bss_0092601C __asm__("bss_0092601C");
extern uint32_t bss_0092607C __asm__("bss_0092607C");
extern Bss_00926118 bss_00926118 __asm__("bss_00926118");
extern Bss_009883A4 bss_009883A4 __asm__("bss_009883A4");
extern uint16_t bss_009AB25C __asm__("bss_009AB25C");
extern uint16_t bss_009AB25E __asm__("bss_009AB25E");
extern uint16_t bss_009AB260 __asm__("bss_009AB260");
extern uint16_t bss_009AB262 __asm__("bss_009AB262");
extern uint16_t bss_009AB264 __asm__("bss_009AB264");
extern uint16_t bss_009AB266 __asm__("bss_009AB266");
extern uint16_t bss_009AB268 __asm__("bss_009AB268");
extern uint16_t bss_009AB26A __asm__("bss_009AB26A");
extern uint16_t bss_009AB26C __asm__("bss_009AB26C");
extern uint16_t bss_009AB26E __asm__("bss_009AB26E");
extern uint16_t bss_009AB270 __asm__("bss_009AB270");
extern uint16_t bss_009AB272 __asm__("bss_009AB272");
extern uint16_t bss_009AB274 __asm__("bss_009AB274");
extern uint16_t bss_009AB276 __asm__("bss_009AB276");
extern uint16_t bss_009AB278 __asm__("bss_009AB278");
extern uint16_t bss_009AB27A __asm__("bss_009AB27A");
extern uint16_t bss_009AB27C __asm__("bss_009AB27C");
extern uint16_t bss_009AB27E __asm__("bss_009AB27E");
extern uint16_t bss_009AB280 __asm__("bss_009AB280");
extern uint16_t bss_009AB282 __asm__("bss_009AB282");
extern uint16_t bss_009AB284 __asm__("bss_009AB284");
extern uint16_t bss_009AB286 __asm__("bss_009AB286");
extern uint16_t bss_009AB288 __asm__("bss_009AB288");
extern uint16_t bss_009AB28A __asm__("bss_009AB28A");
extern uint16_t bss_009AB28C __asm__("bss_009AB28C");
extern uint16_t bss_009AB28E __asm__("bss_009AB28E");
extern uint16_t bss_009AB290 __asm__("bss_009AB290");
extern uint16_t bss_009AB292 __asm__("bss_009AB292");
extern uint16_t bss_009AB294 __asm__("bss_009AB294");
extern uint16_t bss_009AB296 __asm__("bss_009AB296");
extern uint16_t bss_009AB298 __asm__("bss_009AB298");
extern uint16_t bss_009AB29A __asm__("bss_009AB29A");
extern uint16_t bss_009AB29C __asm__("bss_009AB29C");
extern uint16_t bss_009AB29E __asm__("bss_009AB29E");
extern uint16_t bss_009AB2A0 __asm__("bss_009AB2A0");
extern uint16_t bss_009AB2A2 __asm__("bss_009AB2A2");
extern uint16_t bss_009AB2A4 __asm__("bss_009AB2A4");
extern uint16_t bss_009AB2A6 __asm__("bss_009AB2A6");
extern uint16_t bss_009AB2A8 __asm__("bss_009AB2A8");
extern uint16_t bss_009AB2AA __asm__("bss_009AB2AA");
extern uint16_t bss_009AB2AC __asm__("bss_009AB2AC");
extern uint16_t bss_009AB2AE __asm__("bss_009AB2AE");
extern uint16_t bss_009AB2B0 __asm__("bss_009AB2B0");
extern uint16_t bss_009AB2B2 __asm__("bss_009AB2B2");
extern uint16_t bss_009AB2B4 __asm__("bss_009AB2B4");
extern uint16_t bss_009AB2B6 __asm__("bss_009AB2B6");
extern uint16_t bss_009AB2B8 __asm__("bss_009AB2B8");
extern uint16_t bss_009AB2BA __asm__("bss_009AB2BA");
extern uint16_t bss_009AB2BC __asm__("bss_009AB2BC");
extern uint16_t bss_009AB2BE __asm__("bss_009AB2BE");
extern uint16_t bss_009AB2C0 __asm__("bss_009AB2C0");
extern uint16_t bss_009AB2C2 __asm__("bss_009AB2C2");
extern uint16_t bss_009AB2C4 __asm__("bss_009AB2C4");
extern uint16_t bss_009AB2C6 __asm__("bss_009AB2C6");
extern uint16_t bss_009AB2C8 __asm__("bss_009AB2C8");
extern uint16_t bss_009AB2CA __asm__("bss_009AB2CA");
extern uint16_t bss_009AB2CC __asm__("bss_009AB2CC");
extern uint16_t bss_009AB2CE __asm__("bss_009AB2CE");
extern uint16_t bss_009AB2D0 __asm__("bss_009AB2D0");
extern uint16_t bss_009AB2D2 __asm__("bss_009AB2D2");
extern uint16_t bss_009AB2D4 __asm__("bss_009AB2D4");
extern uint16_t bss_009AB2D6 __asm__("bss_009AB2D6");
extern uint16_t bss_009AB2D8 __asm__("bss_009AB2D8");
extern uint16_t bss_009AB2DA __asm__("bss_009AB2DA");
extern uint16_t bss_009AB2DC __asm__("bss_009AB2DC");
extern uint16_t bss_009AB2DE __asm__("bss_009AB2DE");
extern uint16_t bss_009AB2E0 __asm__("bss_009AB2E0");
extern uint16_t bss_009AB2E2 __asm__("bss_009AB2E2");
extern uint16_t bss_009AB2E4 __asm__("bss_009AB2E4");
extern uint16_t bss_009AB2E6 __asm__("bss_009AB2E6");
extern uint16_t bss_009AB2E8 __asm__("bss_009AB2E8");
extern uint16_t bss_009AB2EA __asm__("bss_009AB2EA");
extern uint16_t bss_009AB2EC __asm__("bss_009AB2EC");
extern uint16_t bss_009AB2EE __asm__("bss_009AB2EE");
extern uint16_t bss_009AB2F0 __asm__("bss_009AB2F0");
extern uint16_t bss_009AB2F2 __asm__("bss_009AB2F2");
extern uint16_t bss_009AB2F4 __asm__("bss_009AB2F4");
extern uint16_t bss_009AB2F6 __asm__("bss_009AB2F6");
extern uint16_t bss_009AB2F8 __asm__("bss_009AB2F8");
extern uint16_t bss_009AB2FA __asm__("bss_009AB2FA");
extern uint16_t bss_009AB2FC __asm__("bss_009AB2FC");
extern uint16_t bss_009AB2FE __asm__("bss_009AB2FE");
extern uint16_t bss_009AB300 __asm__("bss_009AB300");
extern uint16_t bss_009AB302 __asm__("bss_009AB302");
extern uint16_t bss_009AB304 __asm__("bss_009AB304");
extern uint16_t bss_009AB306 __asm__("bss_009AB306");
extern uint16_t bss_009AB308 __asm__("bss_009AB308");
extern uint16_t bss_009AB30A __asm__("bss_009AB30A");
extern uint16_t bss_009AB30C __asm__("bss_009AB30C");
extern uint16_t bss_009AB30E __asm__("bss_009AB30E");
extern uint16_t bss_009AB310 __asm__("bss_009AB310");
extern uint16_t bss_009AB312 __asm__("bss_009AB312");
extern uint16_t bss_009AB314 __asm__("bss_009AB314");
extern uint16_t bss_009AB316 __asm__("bss_009AB316");
extern uint16_t bss_009AB318 __asm__("bss_009AB318");
extern uint16_t bss_009AB31A __asm__("bss_009AB31A");
extern uint16_t bss_009AB31C __asm__("bss_009AB31C");
extern uint16_t bss_009AB31E __asm__("bss_009AB31E");
extern uint16_t bss_009AB320 __asm__("bss_009AB320");
extern uint16_t bss_009AB322 __asm__("bss_009AB322");
extern uint16_t bss_009AB324 __asm__("bss_009AB324");
extern uint16_t bss_009AB326 __asm__("bss_009AB326");
extern uint16_t bss_009AB328 __asm__("bss_009AB328");
extern uint16_t bss_009AB32A __asm__("bss_009AB32A");
extern uint16_t bss_009AB32C __asm__("bss_009AB32C");
extern uint16_t bss_009AB32E __asm__("bss_009AB32E");
extern uint16_t bss_009AB330 __asm__("bss_009AB330");
extern uint16_t bss_009AB332 __asm__("bss_009AB332");
extern uint16_t bss_009AB334 __asm__("bss_009AB334");
extern uint16_t bss_009AB336 __asm__("bss_009AB336");
extern uint16_t bss_009AB338 __asm__("bss_009AB338");
extern uint16_t bss_009AB33A __asm__("bss_009AB33A");
extern uint16_t bss_009AB33C __asm__("bss_009AB33C");
extern uint16_t bss_009AB33E __asm__("bss_009AB33E");
extern uint16_t bss_009AB340 __asm__("bss_009AB340");
extern uint16_t bss_009AB342 __asm__("bss_009AB342");
extern uint16_t bss_009AB344 __asm__("bss_009AB344");
extern uint16_t bss_009AB346 __asm__("bss_009AB346");
extern uint16_t bss_009AB348 __asm__("bss_009AB348");
extern uint16_t bss_009AB34A __asm__("bss_009AB34A");
extern uint16_t bss_009AB34C __asm__("bss_009AB34C");
extern uint16_t bss_009AB34E __asm__("bss_009AB34E");
extern uint16_t bss_009AB350 __asm__("bss_009AB350");
extern uint16_t bss_009AB352 __asm__("bss_009AB352");
extern uint16_t bss_009AB354 __asm__("bss_009AB354");
extern uint16_t bss_009AB356 __asm__("bss_009AB356");
extern uint16_t bss_009AB358 __asm__("bss_009AB358");
extern uint16_t bss_009AB35A __asm__("bss_009AB35A");
extern uint16_t bss_009AB35C __asm__("bss_009AB35C");
extern uint16_t bss_009AB35E __asm__("bss_009AB35E");
extern uint16_t bss_009AB360 __asm__("bss_009AB360");
extern uint16_t bss_009AB362 __asm__("bss_009AB362");
extern uint16_t bss_009AB364 __asm__("bss_009AB364");
extern uint16_t bss_009AB366 __asm__("bss_009AB366");
extern uint16_t bss_009AB368 __asm__("bss_009AB368");
extern uint16_t bss_009AB36A __asm__("bss_009AB36A");
extern uint16_t bss_009AB36C __asm__("bss_009AB36C");
extern uint16_t bss_009AB36E __asm__("bss_009AB36E");
extern uint16_t bss_009AB370 __asm__("bss_009AB370");
extern uint16_t bss_009AB372 __asm__("bss_009AB372");
extern uint16_t bss_009AB374 __asm__("bss_009AB374");
extern uint16_t bss_009AB376 __asm__("bss_009AB376");
extern uint16_t bss_009AB378 __asm__("bss_009AB378");
extern uint16_t bss_009AB37A __asm__("bss_009AB37A");
extern uint16_t bss_009AB37C __asm__("bss_009AB37C");
extern uint16_t bss_009AB37E __asm__("bss_009AB37E");
extern uint16_t bss_009AB380 __asm__("bss_009AB380");
extern uint16_t bss_009AB382 __asm__("bss_009AB382");
extern uint16_t bss_009AB384 __asm__("bss_009AB384");
extern uint16_t bss_009AB386 __asm__("bss_009AB386");
extern uint16_t bss_009AB388 __asm__("bss_009AB388");
extern uint16_t bss_009AB38A __asm__("bss_009AB38A");
extern uint16_t bss_009AB38C __asm__("bss_009AB38C");
extern uint16_t bss_009AB38E __asm__("bss_009AB38E");
extern uint16_t bss_009AB390 __asm__("bss_009AB390");
extern uint16_t bss_009AB392 __asm__("bss_009AB392");
extern uint16_t bss_009AB394 __asm__("bss_009AB394");
extern uint16_t bss_009AB396 __asm__("bss_009AB396");
extern uint16_t bss_009AB398 __asm__("bss_009AB398");
extern uint16_t bss_009AB39A __asm__("bss_009AB39A");
extern uint16_t bss_009AB39C __asm__("bss_009AB39C");
extern uint16_t bss_009AB39E __asm__("bss_009AB39E");
extern uint16_t bss_009AB3A0 __asm__("bss_009AB3A0");
extern uint16_t bss_009AB3A2 __asm__("bss_009AB3A2");
extern uint16_t bss_009AB3A4 __asm__("bss_009AB3A4");
extern uint16_t bss_009AB3A6 __asm__("bss_009AB3A6");
extern uint16_t bss_009AB3A8 __asm__("bss_009AB3A8");
extern uint16_t bss_009AB3AA __asm__("bss_009AB3AA");
extern uint16_t bss_009AB3AC __asm__("bss_009AB3AC");
extern uint16_t bss_009AB3AE __asm__("bss_009AB3AE");
extern uint16_t bss_009AB3B0 __asm__("bss_009AB3B0");
extern uint16_t bss_009AB3B2 __asm__("bss_009AB3B2");
extern uint16_t bss_009AB3B4 __asm__("bss_009AB3B4");
extern uint16_t bss_009AB3B6 __asm__("bss_009AB3B6");
extern uint16_t bss_009AB3B8 __asm__("bss_009AB3B8");
extern uint16_t bss_009AB3BA __asm__("bss_009AB3BA");
extern uint16_t bss_009AB3BC __asm__("bss_009AB3BC");
extern uint16_t bss_009AB3BE __asm__("bss_009AB3BE");
extern uint16_t bss_009AB3C0 __asm__("bss_009AB3C0");
extern uint16_t bss_009AB3C2 __asm__("bss_009AB3C2");
extern uint16_t bss_009AB3C4 __asm__("bss_009AB3C4");
extern uint16_t bss_009AB3C6 __asm__("bss_009AB3C6");
extern uint16_t bss_009AB3C8 __asm__("bss_009AB3C8");
extern uint16_t bss_009AB3CA __asm__("bss_009AB3CA");
extern uint16_t bss_009AB3CC __asm__("bss_009AB3CC");
extern uint16_t bss_009AB3CE __asm__("bss_009AB3CE");
extern uint16_t bss_009AB3D0 __asm__("bss_009AB3D0");
extern uint16_t bss_009AB3D2 __asm__("bss_009AB3D2");
extern uint16_t bss_009AB3D4 __asm__("bss_009AB3D4");
extern uint16_t bss_009AB3D6 __asm__("bss_009AB3D6");
extern uint16_t bss_009AB3D8 __asm__("bss_009AB3D8");
extern uint16_t bss_009AB3DA __asm__("bss_009AB3DA");
extern uint16_t bss_009AB3DC __asm__("bss_009AB3DC");
extern uint16_t bss_009AB3DE __asm__("bss_009AB3DE");
extern uint16_t bss_009AB3E0 __asm__("bss_009AB3E0");
extern uint16_t bss_009AB3E2 __asm__("bss_009AB3E2");
extern uint16_t bss_009AB3E4 __asm__("bss_009AB3E4");
extern uint16_t bss_009AB3E6 __asm__("bss_009AB3E6");
extern uint16_t bss_009AB3E8 __asm__("bss_009AB3E8");
extern uint16_t bss_009AB3EA __asm__("bss_009AB3EA");
extern uint16_t bss_009AB3EC __asm__("bss_009AB3EC");
extern uint16_t bss_009AB3EE __asm__("bss_009AB3EE");
extern uint16_t bss_009AB3F0 __asm__("bss_009AB3F0");
extern uint16_t bss_009AB3F2 __asm__("bss_009AB3F2");
extern uint16_t bss_009AB3F4 __asm__("bss_009AB3F4");
extern uint16_t bss_009AB3F6 __asm__("bss_009AB3F6");
extern uint16_t bss_009AB3F8 __asm__("bss_009AB3F8");
extern uint16_t bss_009AB3FA __asm__("bss_009AB3FA");
extern uint16_t bss_009AB3FC __asm__("bss_009AB3FC");
extern uint16_t bss_009AB3FE __asm__("bss_009AB3FE");
extern uint16_t bss_009AB400 __asm__("bss_009AB400");
extern uint16_t bss_009AB402 __asm__("bss_009AB402");
extern uint16_t bss_009AB404 __asm__("bss_009AB404");
extern uint16_t bss_009AB406 __asm__("bss_009AB406");
extern uint16_t bss_009AB408 __asm__("bss_009AB408");
extern uint16_t bss_009AB40A __asm__("bss_009AB40A");
extern uint16_t bss_009AB40C __asm__("bss_009AB40C");
extern uint16_t bss_009AB40E __asm__("bss_009AB40E");
extern uint16_t bss_009AB410 __asm__("bss_009AB410");
extern uint16_t bss_009AB412 __asm__("bss_009AB412");
extern uint16_t bss_009AB414 __asm__("bss_009AB414");
extern uint16_t bss_009AB416 __asm__("bss_009AB416");
extern uint16_t bss_009AB418 __asm__("bss_009AB418");
extern uint16_t bss_009AB41A __asm__("bss_009AB41A");
extern uint16_t bss_009AB41C __asm__("bss_009AB41C");
extern uint16_t bss_009AB41E __asm__("bss_009AB41E");
extern uint16_t bss_009AB420 __asm__("bss_009AB420");
extern uint16_t bss_009AB422 __asm__("bss_009AB422");
extern uint16_t bss_009AB424 __asm__("bss_009AB424");
extern uint16_t bss_009AB426 __asm__("bss_009AB426");
extern uint16_t bss_009AB428 __asm__("bss_009AB428");
extern uint16_t bss_009AB42A __asm__("bss_009AB42A");
extern uint16_t bss_009AB42C __asm__("bss_009AB42C");
extern uint16_t bss_009AB42E __asm__("bss_009AB42E");
extern uint16_t bss_009AB430 __asm__("bss_009AB430");
extern uint16_t bss_009AB432 __asm__("bss_009AB432");
extern uint16_t bss_009AB434 __asm__("bss_009AB434");
extern uint16_t bss_009AB436 __asm__("bss_009AB436");
extern uint16_t bss_009AB438 __asm__("bss_009AB438");
extern uint16_t bss_009AB43A __asm__("bss_009AB43A");
extern uint16_t bss_009AB43C __asm__("bss_009AB43C");
extern uint16_t bss_009AB43E __asm__("bss_009AB43E");
extern uint16_t bss_009AB440 __asm__("bss_009AB440");
extern uint16_t bss_009AB442 __asm__("bss_009AB442");
extern uint16_t bss_009AB444 __asm__("bss_009AB444");
extern uint16_t bss_009AB446 __asm__("bss_009AB446");
extern uint16_t bss_009AB448 __asm__("bss_009AB448");
extern uint16_t bss_009AB44A __asm__("bss_009AB44A");
extern uint16_t bss_009AB44C __asm__("bss_009AB44C");
extern uint16_t bss_009AB44E __asm__("bss_009AB44E");
extern uint16_t bss_009AB450 __asm__("bss_009AB450");
extern uint16_t bss_009AB452 __asm__("bss_009AB452");
extern uint16_t bss_009AB454 __asm__("bss_009AB454");
extern uint16_t bss_009AB456 __asm__("bss_009AB456");
extern uint16_t bss_009AB458 __asm__("bss_009AB458");
extern uint16_t bss_009AB45A __asm__("bss_009AB45A");
extern uint16_t bss_009AB45C __asm__("bss_009AB45C");
extern uint16_t bss_009AB45E __asm__("bss_009AB45E");
extern uint16_t bss_009AB460 __asm__("bss_009AB460");
extern uint16_t bss_009AB462 __asm__("bss_009AB462");
extern uint16_t bss_009AB464 __asm__("bss_009AB464");
extern uint16_t bss_009AB466 __asm__("bss_009AB466");
extern uint16_t bss_009AB468 __asm__("bss_009AB468");
extern uint16_t bss_009AB46A __asm__("bss_009AB46A");
extern uint16_t bss_009AB46C __asm__("bss_009AB46C");
extern uint16_t bss_009AB46E __asm__("bss_009AB46E");
extern uint16_t bss_009AB474 __asm__("bss_009AB474");
extern uint16_t bss_009AB476 __asm__("bss_009AB476");
extern uint16_t bss_009AB478 __asm__("bss_009AB478");
extern uint16_t bss_009AB47A __asm__("bss_009AB47A");
extern uint16_t bss_009AB47C __asm__("bss_009AB47C");
extern uint16_t bss_009AB47E __asm__("bss_009AB47E");
extern uint16_t bss_009AB480 __asm__("bss_009AB480");
extern uint16_t bss_009AB482 __asm__("bss_009AB482");
extern uint16_t bss_009AB484 __asm__("bss_009AB484");
extern uint16_t bss_009AB486 __asm__("bss_009AB486");
extern uint16_t bss_009AB488 __asm__("bss_009AB488");
extern uint16_t bss_009AB48A __asm__("bss_009AB48A");
extern uint16_t bss_009AB48C __asm__("bss_009AB48C");
extern uint16_t bss_009AB48E __asm__("bss_009AB48E");
extern uint16_t bss_009AB490 __asm__("bss_009AB490");
extern uint16_t bss_009AB492 __asm__("bss_009AB492");
extern uint16_t bss_009AB494 __asm__("bss_009AB494");
extern uint16_t bss_009AB496 __asm__("bss_009AB496");
extern uint16_t bss_009AB498 __asm__("bss_009AB498");
extern uint16_t bss_009AB49A __asm__("bss_009AB49A");
extern uint16_t bss_009AB49C __asm__("bss_009AB49C");
extern uint16_t bss_009AB49E __asm__("bss_009AB49E");
extern uint16_t bss_009AB4A0 __asm__("bss_009AB4A0");
extern uint16_t bss_009AB4A2 __asm__("bss_009AB4A2");
extern uint16_t bss_009AB4A4 __asm__("bss_009AB4A4");
extern uint16_t bss_009AB4A6 __asm__("bss_009AB4A6");
extern uint16_t bss_009AB4A8 __asm__("bss_009AB4A8");
extern uint16_t bss_009AB4AA __asm__("bss_009AB4AA");
extern uint16_t bss_009AB4AC __asm__("bss_009AB4AC");
extern uint16_t bss_009AB4AE __asm__("bss_009AB4AE");
extern uint16_t bss_009AB4B0 __asm__("bss_009AB4B0");
extern uint16_t bss_009AB4B2 __asm__("bss_009AB4B2");
extern uint16_t bss_009AB4B4 __asm__("bss_009AB4B4");
extern uint16_t bss_009AB4B6 __asm__("bss_009AB4B6");
extern uint16_t bss_009AB4B8 __asm__("bss_009AB4B8");
extern uint16_t bss_009AB4BA __asm__("bss_009AB4BA");
extern uint16_t bss_009AB4BC __asm__("bss_009AB4BC");
extern uint16_t bss_009AB4BE __asm__("bss_009AB4BE");
extern uint16_t bss_009AB4C0 __asm__("bss_009AB4C0");
extern uint16_t bss_009AB4C2 __asm__("bss_009AB4C2");
extern uint16_t bss_009AB4C4 __asm__("bss_009AB4C4");
extern uint16_t bss_009AB4C6 __asm__("bss_009AB4C6");
extern uint16_t bss_009AB4C8 __asm__("bss_009AB4C8");
extern uint16_t bss_009AB4CA __asm__("bss_009AB4CA");
extern uint16_t bss_009AB4CC __asm__("bss_009AB4CC");
extern uint16_t bss_009AB4CE __asm__("bss_009AB4CE");
extern uint16_t bss_009AB4D0 __asm__("bss_009AB4D0");
extern uint16_t bss_009AB4D2 __asm__("bss_009AB4D2");
extern uint16_t bss_009AB4D4 __asm__("bss_009AB4D4");
extern uint16_t bss_009AB4D6 __asm__("bss_009AB4D6");
extern uint16_t bss_009AB4D8 __asm__("bss_009AB4D8");
extern uint16_t bss_009AB4DA __asm__("bss_009AB4DA");
extern uint16_t bss_009AB4DC __asm__("bss_009AB4DC");
extern uint16_t bss_009AB4DE __asm__("bss_009AB4DE");
extern uint16_t bss_009AB4E0 __asm__("bss_009AB4E0");
extern uint16_t bss_009AB4E2 __asm__("bss_009AB4E2");
extern uint16_t bss_009AB4E4 __asm__("bss_009AB4E4");
extern uint16_t bss_009AB4E6 __asm__("bss_009AB4E6");
extern uint16_t bss_009AB4E8 __asm__("bss_009AB4E8");
extern uint16_t bss_009AB4EA __asm__("bss_009AB4EA");
extern uint16_t bss_009AB4EC __asm__("bss_009AB4EC");
extern uint16_t bss_009AB4EE __asm__("bss_009AB4EE");
extern uint16_t bss_009AB4F0 __asm__("bss_009AB4F0");
extern uint16_t bss_009AB4F2 __asm__("bss_009AB4F2");
extern uint16_t bss_009AB4F4 __asm__("bss_009AB4F4");
extern uint16_t bss_009AB4F6 __asm__("bss_009AB4F6");
extern uint16_t bss_009AB4F8 __asm__("bss_009AB4F8");
extern uint16_t bss_009AB4FA __asm__("bss_009AB4FA");
extern uint16_t bss_009AB4FC __asm__("bss_009AB4FC");
extern uint16_t bss_009AB4FE __asm__("bss_009AB4FE");
extern uint16_t bss_009AB500 __asm__("bss_009AB500");
extern uint16_t bss_009AB502 __asm__("bss_009AB502");
extern uint16_t bss_009AB504 __asm__("bss_009AB504");
extern uint16_t bss_009AB506 __asm__("bss_009AB506");
extern uint16_t bss_009AB508 __asm__("bss_009AB508");
extern uint16_t bss_009AB50A __asm__("bss_009AB50A");
extern uint16_t bss_009AB50C __asm__("bss_009AB50C");
extern uint16_t bss_009AB50E __asm__("bss_009AB50E");
extern uint16_t bss_009AB510 __asm__("bss_009AB510");
extern uint16_t bss_009AB512 __asm__("bss_009AB512");
extern uint16_t bss_009AB514 __asm__("bss_009AB514");
extern uint16_t bss_009AB516 __asm__("bss_009AB516");
extern uint16_t bss_009AB518 __asm__("bss_009AB518");
extern uint16_t bss_009AB51A __asm__("bss_009AB51A");
extern uint16_t bss_009AB51C __asm__("bss_009AB51C");
extern uint16_t bss_009AB51E __asm__("bss_009AB51E");
extern uint16_t bss_009AB520 __asm__("bss_009AB520");
extern uint16_t bss_009AB522 __asm__("bss_009AB522");
extern uint16_t bss_009AB524 __asm__("bss_009AB524");
extern uint16_t bss_009AB526 __asm__("bss_009AB526");
extern uint16_t bss_009AB528 __asm__("bss_009AB528");
extern uint16_t bss_009AB52A __asm__("bss_009AB52A");
extern uint16_t bss_009AB52C __asm__("bss_009AB52C");
extern uint16_t bss_009AB52E __asm__("bss_009AB52E");
extern uint16_t bss_009AB530 __asm__("bss_009AB530");
extern uint16_t bss_009AB532 __asm__("bss_009AB532");
extern uint16_t bss_009AB534 __asm__("bss_009AB534");
extern uint16_t bss_009AB536 __asm__("bss_009AB536");
extern uint16_t bss_009AB538 __asm__("bss_009AB538");
extern uint16_t bss_009AB53A __asm__("bss_009AB53A");
extern uint16_t bss_009AB53C __asm__("bss_009AB53C");
extern uint16_t bss_009AB53E __asm__("bss_009AB53E");
extern uint16_t bss_009AB540 __asm__("bss_009AB540");
extern uint16_t bss_009AB542 __asm__("bss_009AB542");
extern uint16_t bss_009AB544 __asm__("bss_009AB544");
extern uint16_t bss_009AB546 __asm__("bss_009AB546");
extern uint16_t bss_009AB548 __asm__("bss_009AB548");
extern uint16_t bss_009AB54A __asm__("bss_009AB54A");
extern uint16_t bss_009AB54C __asm__("bss_009AB54C");
extern uint16_t bss_009AB54E __asm__("bss_009AB54E");
extern uint16_t bss_009AB550 __asm__("bss_009AB550");
extern uint16_t bss_009AB552 __asm__("bss_009AB552");
extern uint16_t bss_009AB554 __asm__("bss_009AB554");
extern uint16_t bss_009AB556 __asm__("bss_009AB556");
extern uint16_t bss_009AB558 __asm__("bss_009AB558");
extern uint16_t bss_009AB55A __asm__("bss_009AB55A");
extern uint16_t bss_009AB55C __asm__("bss_009AB55C");
extern uint16_t bss_009AB55E __asm__("bss_009AB55E");
extern uint16_t bss_009AB560 __asm__("bss_009AB560");
extern uint16_t bss_009AB562 __asm__("bss_009AB562");
extern uint16_t bss_009AB564 __asm__("bss_009AB564");
extern uint16_t bss_009AB566 __asm__("bss_009AB566");
extern uint16_t bss_009AB568 __asm__("bss_009AB568");
extern uint16_t bss_009AB56A __asm__("bss_009AB56A");
extern uint16_t bss_009AB56C __asm__("bss_009AB56C");
extern uint16_t bss_009AB56E __asm__("bss_009AB56E");
extern uint16_t bss_009AB570 __asm__("bss_009AB570");
extern uint16_t bss_009AB572 __asm__("bss_009AB572");
extern uint16_t bss_009AB574 __asm__("bss_009AB574");
extern uint16_t bss_009AB576 __asm__("bss_009AB576");
extern uint16_t bss_009AB578 __asm__("bss_009AB578");
extern uint16_t bss_009AB57A __asm__("bss_009AB57A");
extern uint16_t bss_009AB57C __asm__("bss_009AB57C");
extern uint16_t bss_009AB57E __asm__("bss_009AB57E");
extern uint16_t bss_009AB580 __asm__("bss_009AB580");
extern uint16_t bss_009AB582 __asm__("bss_009AB582");
extern uint16_t bss_009AB584 __asm__("bss_009AB584");
extern uint16_t bss_009AB586 __asm__("bss_009AB586");
extern uint16_t bss_009AB588 __asm__("bss_009AB588");
extern uint16_t bss_009AB58A __asm__("bss_009AB58A");
extern uint16_t bss_009AB58C __asm__("bss_009AB58C");
extern uint16_t bss_009AB58E __asm__("bss_009AB58E");
extern uint16_t bss_009AB590 __asm__("bss_009AB590");
extern uint16_t bss_009AB592 __asm__("bss_009AB592");
extern uint16_t bss_009AB594 __asm__("bss_009AB594");
extern uint16_t bss_009AB596 __asm__("bss_009AB596");
extern uint16_t bss_009AB598 __asm__("bss_009AB598");
extern uint16_t bss_009AB59A __asm__("bss_009AB59A");
extern uint16_t bss_009AB59C __asm__("bss_009AB59C");
extern uint16_t bss_009AB59E __asm__("bss_009AB59E");
extern uint16_t bss_009AB5A0 __asm__("bss_009AB5A0");
extern uint16_t bss_009AB5A2 __asm__("bss_009AB5A2");
extern uint16_t bss_009AB5A4 __asm__("bss_009AB5A4");
extern uint16_t bss_009AB5A6 __asm__("bss_009AB5A6");
extern uint16_t bss_009AB5A8 __asm__("bss_009AB5A8");
extern uint16_t bss_009AB5AA __asm__("bss_009AB5AA");
extern uint16_t bss_009AB5AC __asm__("bss_009AB5AC");
extern uint16_t bss_009AB5AE __asm__("bss_009AB5AE");
extern uint16_t bss_009AB5B0 __asm__("bss_009AB5B0");
extern uint16_t bss_009AB5B2 __asm__("bss_009AB5B2");
extern uint16_t bss_009AB5B4 __asm__("bss_009AB5B4");
extern uint16_t bss_009AB5B6 __asm__("bss_009AB5B6");
extern uint16_t bss_009AB5B8 __asm__("bss_009AB5B8");
extern uint16_t bss_009AB5BA __asm__("bss_009AB5BA");
extern uint16_t bss_009AB5BC __asm__("bss_009AB5BC");
extern uint16_t bss_009AB5BE __asm__("bss_009AB5BE");
extern uint16_t bss_009AB5C0 __asm__("bss_009AB5C0");
extern uint16_t bss_009AB5C2 __asm__("bss_009AB5C2");
extern uint16_t bss_009AB5C4 __asm__("bss_009AB5C4");
extern uint16_t bss_009AB5C6 __asm__("bss_009AB5C6");
extern uint16_t bss_009AB5C8 __asm__("bss_009AB5C8");
extern uint16_t bss_009AB5CA __asm__("bss_009AB5CA");
extern uint16_t bss_009AB5CC __asm__("bss_009AB5CC");
extern uint16_t bss_009AB5CE __asm__("bss_009AB5CE");
extern uint16_t bss_009AB5D0 __asm__("bss_009AB5D0");
extern uint16_t bss_009AB5D2 __asm__("bss_009AB5D2");
extern uint16_t bss_009AB5D4 __asm__("bss_009AB5D4");
extern uint16_t bss_009AB5D6 __asm__("bss_009AB5D6");
extern uint16_t bss_009AB5D8 __asm__("bss_009AB5D8");
extern uint16_t bss_009AB5DA __asm__("bss_009AB5DA");
extern uint16_t bss_009AB5DC __asm__("bss_009AB5DC");
extern uint16_t bss_009AB5DE __asm__("bss_009AB5DE");
extern uint16_t bss_009AB5E0 __asm__("bss_009AB5E0");
extern uint16_t bss_009AB5E2 __asm__("bss_009AB5E2");
extern uint16_t bss_009AB5E4 __asm__("bss_009AB5E4");
extern uint16_t bss_009AB5E6 __asm__("bss_009AB5E6");
extern uint16_t bss_009AB5E8 __asm__("bss_009AB5E8");
extern uint16_t bss_009AB5EA __asm__("bss_009AB5EA");
extern uint16_t bss_009AB5EC __asm__("bss_009AB5EC");
extern uint16_t bss_009AB5EE __asm__("bss_009AB5EE");
extern uint16_t bss_009AB5F0 __asm__("bss_009AB5F0");
extern uint16_t bss_009AB5F2 __asm__("bss_009AB5F2");
extern uint16_t bss_009AB5F4 __asm__("bss_009AB5F4");
extern uint16_t bss_009AB5F6 __asm__("bss_009AB5F6");
extern uint16_t bss_009AB5F8 __asm__("bss_009AB5F8");
extern uint16_t bss_009AB5FA __asm__("bss_009AB5FA");
extern uint16_t bss_009AB5FC __asm__("bss_009AB5FC");
extern uint16_t bss_009AB5FE __asm__("bss_009AB5FE");
extern uint16_t bss_009AB600 __asm__("bss_009AB600");
extern uint16_t bss_009AB602 __asm__("bss_009AB602");
extern uint16_t bss_009AB604 __asm__("bss_009AB604");
extern uint16_t bss_009AB606 __asm__("bss_009AB606");
extern uint16_t bss_009AB608 __asm__("bss_009AB608");
extern uint16_t bss_009AB60A __asm__("bss_009AB60A");
extern uint16_t bss_009AB60C __asm__("bss_009AB60C");
extern uint16_t bss_009AB60E __asm__("bss_009AB60E");
extern uint16_t bss_009AB610 __asm__("bss_009AB610");
extern uint16_t bss_009AB612 __asm__("bss_009AB612");
extern uint16_t bss_009AB614 __asm__("bss_009AB614");
extern uint16_t bss_009AB616 __asm__("bss_009AB616");
extern uint16_t bss_009AB618 __asm__("bss_009AB618");
extern uint16_t bss_009AB61A __asm__("bss_009AB61A");
extern uint16_t bss_009AB61C __asm__("bss_009AB61C");
extern uint16_t bss_009AB61E __asm__("bss_009AB61E");
extern uint16_t bss_009AB620 __asm__("bss_009AB620");
extern uint16_t bss_009AB622 __asm__("bss_009AB622");
extern uint16_t bss_009AB624 __asm__("bss_009AB624");
extern uint16_t bss_009AB626 __asm__("bss_009AB626");
extern uint16_t bss_009AB628 __asm__("bss_009AB628");
extern uint16_t bss_009AB62A __asm__("bss_009AB62A");
extern uint16_t bss_009AB62C __asm__("bss_009AB62C");
extern uint16_t bss_009AB62E __asm__("bss_009AB62E");
extern uint16_t bss_009AB630 __asm__("bss_009AB630");
extern uint16_t bss_009AB632 __asm__("bss_009AB632");
extern uint16_t bss_009AB634 __asm__("bss_009AB634");
extern uint16_t bss_009AB636 __asm__("bss_009AB636");
extern uint16_t bss_009AB638 __asm__("bss_009AB638");
extern uint16_t bss_009AB63A __asm__("bss_009AB63A");
extern uint16_t bss_009AB63C __asm__("bss_009AB63C");
extern uint16_t bss_009AB63E __asm__("bss_009AB63E");
extern uint16_t bss_009AB640 __asm__("bss_009AB640");
extern uint16_t bss_009AB642 __asm__("bss_009AB642");
extern uint16_t bss_009AB644 __asm__("bss_009AB644");
extern uint16_t bss_009AB646 __asm__("bss_009AB646");
extern uint16_t bss_009AB648 __asm__("bss_009AB648");
extern uint16_t bss_009AB64A __asm__("bss_009AB64A");
extern uint16_t bss_009AB64C __asm__("bss_009AB64C");
extern uint16_t bss_009AB64E __asm__("bss_009AB64E");
extern uint16_t bss_009AB650 __asm__("bss_009AB650");
extern uint16_t bss_009AB652 __asm__("bss_009AB652");
extern uint16_t bss_009AB654 __asm__("bss_009AB654");
extern uint16_t bss_009AB656 __asm__("bss_009AB656");
extern uint16_t bss_009AB658 __asm__("bss_009AB658");
extern uint16_t bss_009AB65A __asm__("bss_009AB65A");
extern uint16_t bss_009AB65C __asm__("bss_009AB65C");
extern uint16_t bss_009AB65E __asm__("bss_009AB65E");
extern uint16_t bss_009AB660 __asm__("bss_009AB660");
extern uint16_t bss_009AB662 __asm__("bss_009AB662");
extern uint16_t bss_009AB664 __asm__("bss_009AB664");
extern uint16_t bss_009AB666 __asm__("bss_009AB666");
extern uint16_t bss_009AB668 __asm__("bss_009AB668");
extern uint16_t bss_009AB66A __asm__("bss_009AB66A");
extern uint16_t bss_009AB66C __asm__("bss_009AB66C");
extern uint16_t bss_009AB66E __asm__("bss_009AB66E");
extern uint16_t bss_009AB670 __asm__("bss_009AB670");
extern Bss_009AB672 bss_009AB672 __asm__("bss_009AB672");
extern float bss_009B0988 __asm__("bss_009B0988");
extern Bss_009B4128 bss_009B4128 __asm__("bss_009B4128");
extern uint32_t bss_009B4170 __asm__("bss_009B4170");
extern uint32_t bss_009B4178 __asm__("bss_009B4178");
extern Bss_009B4180 bss_009B4180 __asm__("bss_009B4180");

// The same objects as bytes, for NFS_AT: an address of the object and
// nothing said of its type, as the address was before it had a name.
// A file names an object one way or the other, never both: two
// declarations of one symbol are two objects to GCC.
namespace raw {
extern unsigned char rdata_0089FBC4[] __asm__("rdata_0089FBC4");
extern unsigned char rdata_008A3414[] __asm__("rdata_008A3414");
extern unsigned char rdata_008A671C[] __asm__("rdata_008A671C");
extern unsigned char rdata_008A697C[] __asm__("rdata_008A697C");
extern unsigned char rdata_008A6990[] __asm__("rdata_008A6990");
extern unsigned char rdata_008A6CCC[] __asm__("rdata_008A6CCC");
extern unsigned char rdata_008A6DC0[] __asm__("rdata_008A6DC0");
extern unsigned char rdata_008A7018[] __asm__("rdata_008A7018");
extern unsigned char rdata_008A705C[] __asm__("rdata_008A705C");
extern unsigned char rdata_008A7084[] __asm__("rdata_008A7084");
extern unsigned char rdata_008A7150[] __asm__("rdata_008A7150");
extern unsigned char rdata_008A717C[] __asm__("rdata_008A717C");
extern unsigned char rdata_008A7244[] __asm__("rdata_008A7244");
extern unsigned char rdata_008A74B4[] __asm__("rdata_008A74B4");
extern unsigned char rdata_008A76C4[] __asm__("rdata_008A76C4");
extern unsigned char rdata_008A770C[] __asm__("rdata_008A770C");
extern unsigned char rdata_008A7800[] __asm__("rdata_008A7800");
extern unsigned char rdata_008A7810[] __asm__("rdata_008A7810");
extern unsigned char rdata_008A7884[] __asm__("rdata_008A7884");
extern unsigned char rdata_008A7890[] __asm__("rdata_008A7890");
extern unsigned char rdata_008A7A44[] __asm__("rdata_008A7A44");
extern unsigned char rdata_008A7A50[] __asm__("rdata_008A7A50");
extern unsigned char rdata_008A7A58[] __asm__("rdata_008A7A58");
extern unsigned char rdata_008A7A68[] __asm__("rdata_008A7A68");
extern unsigned char rdata_008A7C90[] __asm__("rdata_008A7C90");
extern unsigned char rdata_008A7CE0[] __asm__("rdata_008A7CE0");
extern unsigned char rdata_008A7CE8[] __asm__("rdata_008A7CE8");
extern unsigned char rdata_008A7CF4[] __asm__("rdata_008A7CF4");
extern unsigned char rdata_008A7D0C[] __asm__("rdata_008A7D0C");
extern unsigned char rdata_008A7D14[] __asm__("rdata_008A7D14");
extern unsigned char rdata_008A7D80[] __asm__("rdata_008A7D80");
extern unsigned char rdata_008A7D88[] __asm__("rdata_008A7D88");
extern unsigned char rdata_008A7D90[] __asm__("rdata_008A7D90");
extern unsigned char rdata_008A7DA8[] __asm__("rdata_008A7DA8");
extern unsigned char rdata_008A7DE0[] __asm__("rdata_008A7DE0");
extern unsigned char rdata_008A7EB0[] __asm__("rdata_008A7EB0");
extern unsigned char rdata_008A7EC8[] __asm__("rdata_008A7EC8");
extern unsigned char rdata_008A7F28[] __asm__("rdata_008A7F28");
extern unsigned char rdata_008A7F30[] __asm__("rdata_008A7F30");
extern unsigned char rdata_008A87C8[] __asm__("rdata_008A87C8");
extern unsigned char rdata_008A87DC[] __asm__("rdata_008A87DC");
extern unsigned char rdata_008A87E4[] __asm__("rdata_008A87E4");
extern unsigned char rdata_008A87F0[] __asm__("rdata_008A87F0");
extern unsigned char rdata_008A87F8[] __asm__("rdata_008A87F8");
extern unsigned char rdata_008A8800[] __asm__("rdata_008A8800");
extern unsigned char rdata_008A880C[] __asm__("rdata_008A880C");
extern unsigned char rdata_008A8818[] __asm__("rdata_008A8818");
extern unsigned char rdata_008A8824[] __asm__("rdata_008A8824");
extern unsigned char rdata_008A8830[] __asm__("rdata_008A8830");
extern unsigned char rdata_008A883C[] __asm__("rdata_008A883C");
extern unsigned char rdata_008A8844[] __asm__("rdata_008A8844");
extern unsigned char rdata_008A8864[] __asm__("rdata_008A8864");
extern unsigned char rdata_008A8870[] __asm__("rdata_008A8870");
extern unsigned char rdata_008A887C[] __asm__("rdata_008A887C");
extern unsigned char rdata_008A88FC[] __asm__("rdata_008A88FC");
extern unsigned char rdata_008A8908[] __asm__("rdata_008A8908");
extern unsigned char rdata_008A8918[] __asm__("rdata_008A8918");
extern unsigned char rdata_008A89D0[] __asm__("rdata_008A89D0");
extern unsigned char rdata_008A89D8[] __asm__("rdata_008A89D8");
extern unsigned char rdata_008A8AE4[] __asm__("rdata_008A8AE4");
extern unsigned char rdata_008A8C14[] __asm__("rdata_008A8C14");
extern unsigned char rdata_008A8D68[] __asm__("rdata_008A8D68");
extern unsigned char rdata_008A8D88[] __asm__("rdata_008A8D88");
extern unsigned char rdata_008A8F0C[] __asm__("rdata_008A8F0C");
extern unsigned char rdata_008A8F20[] __asm__("rdata_008A8F20");
extern unsigned char rdata_008A8F3C[] __asm__("rdata_008A8F3C");
extern unsigned char rdata_008A8F48[] __asm__("rdata_008A8F48");
extern unsigned char rdata_008A8F54[] __asm__("rdata_008A8F54");
extern unsigned char rdata_008A8F60[] __asm__("rdata_008A8F60");
extern unsigned char rdata_008A90CC[] __asm__("rdata_008A90CC");
extern unsigned char rdata_008A90E0[] __asm__("rdata_008A90E0");
extern unsigned char rdata_008A9100[] __asm__("rdata_008A9100");
extern unsigned char rdata_008A9114[] __asm__("rdata_008A9114");
extern unsigned char rdata_008A91F4[] __asm__("rdata_008A91F4");
extern unsigned char rdata_008A9210[] __asm__("rdata_008A9210");
extern unsigned char rdata_008B66AC[] __asm__("rdata_008B66AC");
extern unsigned char rdata_008B66BC[] __asm__("rdata_008B66BC");
extern unsigned char rdata_008B66CC[] __asm__("rdata_008B66CC");
extern unsigned char rdata_008B66DC[] __asm__("rdata_008B66DC");
extern unsigned char rdata_008B66EC[] __asm__("rdata_008B66EC");
extern unsigned char rdata_008B66FC[] __asm__("rdata_008B66FC");
extern unsigned char rdata_008B6710[] __asm__("rdata_008B6710");
extern unsigned char rdata_008B6720[] __asm__("rdata_008B6720");
extern unsigned char rdata_008B6730[] __asm__("rdata_008B6730");
extern unsigned char rdata_008B6744[] __asm__("rdata_008B6744");
extern unsigned char rdata_008B6754[] __asm__("rdata_008B6754");
extern unsigned char rdata_008B6764[] __asm__("rdata_008B6764");
extern unsigned char rdata_008B6774[] __asm__("rdata_008B6774");
extern unsigned char rdata_008B6780[] __asm__("rdata_008B6780");
extern unsigned char rdata_008B678C[] __asm__("rdata_008B678C");
extern unsigned char rdata_008B6798[] __asm__("rdata_008B6798");
extern unsigned char rdata_008B67A8[] __asm__("rdata_008B67A8");
extern unsigned char rdata_008B67B4[] __asm__("rdata_008B67B4");
extern unsigned char rdata_008B67C4[] __asm__("rdata_008B67C4");
extern unsigned char rdata_008B67D0[] __asm__("rdata_008B67D0");
extern unsigned char rdata_008B67E0[] __asm__("rdata_008B67E0");
extern unsigned char rdata_008B67F0[] __asm__("rdata_008B67F0");
extern unsigned char rdata_008B67FC[] __asm__("rdata_008B67FC");
extern unsigned char rdata_008B680C[] __asm__("rdata_008B680C");
extern unsigned char rdata_008B681C[] __asm__("rdata_008B681C");
extern unsigned char rdata_008B6830[] __asm__("rdata_008B6830");
extern unsigned char rdata_008B683C[] __asm__("rdata_008B683C");
extern unsigned char rdata_008B6850[] __asm__("rdata_008B6850");
extern unsigned char rdata_008B6860[] __asm__("rdata_008B6860");
extern unsigned char rdata_008B6870[] __asm__("rdata_008B6870");
extern unsigned char rdata_008B6880[] __asm__("rdata_008B6880");
extern unsigned char data_008F7EF0[] __asm__("data_008F7EF0");
extern unsigned char data_008F7EF4[] __asm__("data_008F7EF4");
extern unsigned char data_00905D50[] __asm__("data_00905D50");
extern unsigned char data_00905E00[] __asm__("data_00905E00");
extern unsigned char data_0090D9D4[] __asm__("data_0090D9D4");
extern unsigned char data_0090D9D8[] __asm__("data_0090D9D8");
extern unsigned char bss_0091DD84[] __asm__("bss_0091DD84");
extern unsigned char bss_0091E144[] __asm__("bss_0091E144");
extern unsigned char bss_0091F154[] __asm__("bss_0091F154");
extern unsigned char bss_0091F158[] __asm__("bss_0091F158");
extern unsigned char bss_0091F15C[] __asm__("bss_0091F15C");
extern unsigned char bss_0091F160[] __asm__("bss_0091F160");
extern unsigned char bss_0091F164[] __asm__("bss_0091F164");
extern unsigned char bss_0091F168[] __asm__("bss_0091F168");
extern unsigned char bss_0091F16C[] __asm__("bss_0091F16C");
extern unsigned char bss_0091F1F0[] __asm__("bss_0091F1F0");
extern unsigned char bss_0091F3F4[] __asm__("bss_0091F3F4");
extern unsigned char bss_0091F3F8[] __asm__("bss_0091F3F8");
extern unsigned char bss_00920398[] __asm__("bss_00920398");
extern unsigned char bss_0092039C[] __asm__("bss_0092039C");
extern unsigned char bss_009203B8[] __asm__("bss_009203B8");
extern unsigned char bss_009203BC[] __asm__("bss_009203BC");
extern unsigned char bss_0092040C[] __asm__("bss_0092040C");
extern unsigned char bss_00920414[] __asm__("bss_00920414");
extern unsigned char bss_00920418[] __asm__("bss_00920418");
extern unsigned char bss_00920424[] __asm__("bss_00920424");
extern unsigned char bss_00920428[] __asm__("bss_00920428");
extern unsigned char bss_00920430[] __asm__("bss_00920430");
extern unsigned char bss_0092044C[] __asm__("bss_0092044C");
extern unsigned char bss_00920458[] __asm__("bss_00920458");
extern unsigned char bss_00920460[] __asm__("bss_00920460");
extern unsigned char bss_00920E38[] __asm__("bss_00920E38");
extern unsigned char bss_00920E40[] __asm__("bss_00920E40");
extern unsigned char bss_00925828[] __asm__("bss_00925828");
extern unsigned char bss_0092582C[] __asm__("bss_0092582C");
extern unsigned char bss_00925830[] __asm__("bss_00925830");
extern unsigned char bss_00925834[] __asm__("bss_00925834");
extern unsigned char bss_009258A0[] __asm__("bss_009258A0");
extern unsigned char bss_00925964[] __asm__("bss_00925964");
extern unsigned char bss_00925F40[] __asm__("bss_00925F40");
extern unsigned char bss_00926018[] __asm__("bss_00926018");
extern unsigned char bss_0092601C[] __asm__("bss_0092601C");
extern unsigned char bss_0092607C[] __asm__("bss_0092607C");
extern unsigned char bss_00926118[] __asm__("bss_00926118");
extern unsigned char bss_009883A4[] __asm__("bss_009883A4");
extern unsigned char bss_009AB25C[] __asm__("bss_009AB25C");
extern unsigned char bss_009AB25E[] __asm__("bss_009AB25E");
extern unsigned char bss_009AB260[] __asm__("bss_009AB260");
extern unsigned char bss_009AB262[] __asm__("bss_009AB262");
extern unsigned char bss_009AB264[] __asm__("bss_009AB264");
extern unsigned char bss_009AB266[] __asm__("bss_009AB266");
extern unsigned char bss_009AB268[] __asm__("bss_009AB268");
extern unsigned char bss_009AB26A[] __asm__("bss_009AB26A");
extern unsigned char bss_009AB26C[] __asm__("bss_009AB26C");
extern unsigned char bss_009AB26E[] __asm__("bss_009AB26E");
extern unsigned char bss_009AB270[] __asm__("bss_009AB270");
extern unsigned char bss_009AB272[] __asm__("bss_009AB272");
extern unsigned char bss_009AB274[] __asm__("bss_009AB274");
extern unsigned char bss_009AB276[] __asm__("bss_009AB276");
extern unsigned char bss_009AB278[] __asm__("bss_009AB278");
extern unsigned char bss_009AB27A[] __asm__("bss_009AB27A");
extern unsigned char bss_009AB27C[] __asm__("bss_009AB27C");
extern unsigned char bss_009AB27E[] __asm__("bss_009AB27E");
extern unsigned char bss_009AB280[] __asm__("bss_009AB280");
extern unsigned char bss_009AB282[] __asm__("bss_009AB282");
extern unsigned char bss_009AB284[] __asm__("bss_009AB284");
extern unsigned char bss_009AB286[] __asm__("bss_009AB286");
extern unsigned char bss_009AB288[] __asm__("bss_009AB288");
extern unsigned char bss_009AB28A[] __asm__("bss_009AB28A");
extern unsigned char bss_009AB28C[] __asm__("bss_009AB28C");
extern unsigned char bss_009AB28E[] __asm__("bss_009AB28E");
extern unsigned char bss_009AB290[] __asm__("bss_009AB290");
extern unsigned char bss_009AB292[] __asm__("bss_009AB292");
extern unsigned char bss_009AB294[] __asm__("bss_009AB294");
extern unsigned char bss_009AB296[] __asm__("bss_009AB296");
extern unsigned char bss_009AB298[] __asm__("bss_009AB298");
extern unsigned char bss_009AB29A[] __asm__("bss_009AB29A");
extern unsigned char bss_009AB29C[] __asm__("bss_009AB29C");
extern unsigned char bss_009AB29E[] __asm__("bss_009AB29E");
extern unsigned char bss_009AB2A0[] __asm__("bss_009AB2A0");
extern unsigned char bss_009AB2A2[] __asm__("bss_009AB2A2");
extern unsigned char bss_009AB2A4[] __asm__("bss_009AB2A4");
extern unsigned char bss_009AB2A6[] __asm__("bss_009AB2A6");
extern unsigned char bss_009AB2A8[] __asm__("bss_009AB2A8");
extern unsigned char bss_009AB2AA[] __asm__("bss_009AB2AA");
extern unsigned char bss_009AB2AC[] __asm__("bss_009AB2AC");
extern unsigned char bss_009AB2AE[] __asm__("bss_009AB2AE");
extern unsigned char bss_009AB2B0[] __asm__("bss_009AB2B0");
extern unsigned char bss_009AB2B2[] __asm__("bss_009AB2B2");
extern unsigned char bss_009AB2B4[] __asm__("bss_009AB2B4");
extern unsigned char bss_009AB2B6[] __asm__("bss_009AB2B6");
extern unsigned char bss_009AB2B8[] __asm__("bss_009AB2B8");
extern unsigned char bss_009AB2BA[] __asm__("bss_009AB2BA");
extern unsigned char bss_009AB2BC[] __asm__("bss_009AB2BC");
extern unsigned char bss_009AB2BE[] __asm__("bss_009AB2BE");
extern unsigned char bss_009AB2C0[] __asm__("bss_009AB2C0");
extern unsigned char bss_009AB2C2[] __asm__("bss_009AB2C2");
extern unsigned char bss_009AB2C4[] __asm__("bss_009AB2C4");
extern unsigned char bss_009AB2C6[] __asm__("bss_009AB2C6");
extern unsigned char bss_009AB2C8[] __asm__("bss_009AB2C8");
extern unsigned char bss_009AB2CA[] __asm__("bss_009AB2CA");
extern unsigned char bss_009AB2CC[] __asm__("bss_009AB2CC");
extern unsigned char bss_009AB2CE[] __asm__("bss_009AB2CE");
extern unsigned char bss_009AB2D0[] __asm__("bss_009AB2D0");
extern unsigned char bss_009AB2D2[] __asm__("bss_009AB2D2");
extern unsigned char bss_009AB2D4[] __asm__("bss_009AB2D4");
extern unsigned char bss_009AB2D6[] __asm__("bss_009AB2D6");
extern unsigned char bss_009AB2D8[] __asm__("bss_009AB2D8");
extern unsigned char bss_009AB2DA[] __asm__("bss_009AB2DA");
extern unsigned char bss_009AB2DC[] __asm__("bss_009AB2DC");
extern unsigned char bss_009AB2DE[] __asm__("bss_009AB2DE");
extern unsigned char bss_009AB2E0[] __asm__("bss_009AB2E0");
extern unsigned char bss_009AB2E2[] __asm__("bss_009AB2E2");
extern unsigned char bss_009AB2E4[] __asm__("bss_009AB2E4");
extern unsigned char bss_009AB2E6[] __asm__("bss_009AB2E6");
extern unsigned char bss_009AB2E8[] __asm__("bss_009AB2E8");
extern unsigned char bss_009AB2EA[] __asm__("bss_009AB2EA");
extern unsigned char bss_009AB2EC[] __asm__("bss_009AB2EC");
extern unsigned char bss_009AB2EE[] __asm__("bss_009AB2EE");
extern unsigned char bss_009AB2F0[] __asm__("bss_009AB2F0");
extern unsigned char bss_009AB2F2[] __asm__("bss_009AB2F2");
extern unsigned char bss_009AB2F4[] __asm__("bss_009AB2F4");
extern unsigned char bss_009AB2F6[] __asm__("bss_009AB2F6");
extern unsigned char bss_009AB2F8[] __asm__("bss_009AB2F8");
extern unsigned char bss_009AB2FA[] __asm__("bss_009AB2FA");
extern unsigned char bss_009AB2FC[] __asm__("bss_009AB2FC");
extern unsigned char bss_009AB2FE[] __asm__("bss_009AB2FE");
extern unsigned char bss_009AB300[] __asm__("bss_009AB300");
extern unsigned char bss_009AB302[] __asm__("bss_009AB302");
extern unsigned char bss_009AB304[] __asm__("bss_009AB304");
extern unsigned char bss_009AB306[] __asm__("bss_009AB306");
extern unsigned char bss_009AB308[] __asm__("bss_009AB308");
extern unsigned char bss_009AB30A[] __asm__("bss_009AB30A");
extern unsigned char bss_009AB30C[] __asm__("bss_009AB30C");
extern unsigned char bss_009AB30E[] __asm__("bss_009AB30E");
extern unsigned char bss_009AB310[] __asm__("bss_009AB310");
extern unsigned char bss_009AB312[] __asm__("bss_009AB312");
extern unsigned char bss_009AB314[] __asm__("bss_009AB314");
extern unsigned char bss_009AB316[] __asm__("bss_009AB316");
extern unsigned char bss_009AB318[] __asm__("bss_009AB318");
extern unsigned char bss_009AB31A[] __asm__("bss_009AB31A");
extern unsigned char bss_009AB31C[] __asm__("bss_009AB31C");
extern unsigned char bss_009AB31E[] __asm__("bss_009AB31E");
extern unsigned char bss_009AB320[] __asm__("bss_009AB320");
extern unsigned char bss_009AB322[] __asm__("bss_009AB322");
extern unsigned char bss_009AB324[] __asm__("bss_009AB324");
extern unsigned char bss_009AB326[] __asm__("bss_009AB326");
extern unsigned char bss_009AB328[] __asm__("bss_009AB328");
extern unsigned char bss_009AB32A[] __asm__("bss_009AB32A");
extern unsigned char bss_009AB32C[] __asm__("bss_009AB32C");
extern unsigned char bss_009AB32E[] __asm__("bss_009AB32E");
extern unsigned char bss_009AB330[] __asm__("bss_009AB330");
extern unsigned char bss_009AB332[] __asm__("bss_009AB332");
extern unsigned char bss_009AB334[] __asm__("bss_009AB334");
extern unsigned char bss_009AB336[] __asm__("bss_009AB336");
extern unsigned char bss_009AB338[] __asm__("bss_009AB338");
extern unsigned char bss_009AB33A[] __asm__("bss_009AB33A");
extern unsigned char bss_009AB33C[] __asm__("bss_009AB33C");
extern unsigned char bss_009AB33E[] __asm__("bss_009AB33E");
extern unsigned char bss_009AB340[] __asm__("bss_009AB340");
extern unsigned char bss_009AB342[] __asm__("bss_009AB342");
extern unsigned char bss_009AB344[] __asm__("bss_009AB344");
extern unsigned char bss_009AB346[] __asm__("bss_009AB346");
extern unsigned char bss_009AB348[] __asm__("bss_009AB348");
extern unsigned char bss_009AB34A[] __asm__("bss_009AB34A");
extern unsigned char bss_009AB34C[] __asm__("bss_009AB34C");
extern unsigned char bss_009AB34E[] __asm__("bss_009AB34E");
extern unsigned char bss_009AB350[] __asm__("bss_009AB350");
extern unsigned char bss_009AB352[] __asm__("bss_009AB352");
extern unsigned char bss_009AB354[] __asm__("bss_009AB354");
extern unsigned char bss_009AB356[] __asm__("bss_009AB356");
extern unsigned char bss_009AB358[] __asm__("bss_009AB358");
extern unsigned char bss_009AB35A[] __asm__("bss_009AB35A");
extern unsigned char bss_009AB35C[] __asm__("bss_009AB35C");
extern unsigned char bss_009AB35E[] __asm__("bss_009AB35E");
extern unsigned char bss_009AB360[] __asm__("bss_009AB360");
extern unsigned char bss_009AB362[] __asm__("bss_009AB362");
extern unsigned char bss_009AB364[] __asm__("bss_009AB364");
extern unsigned char bss_009AB366[] __asm__("bss_009AB366");
extern unsigned char bss_009AB368[] __asm__("bss_009AB368");
extern unsigned char bss_009AB36A[] __asm__("bss_009AB36A");
extern unsigned char bss_009AB36C[] __asm__("bss_009AB36C");
extern unsigned char bss_009AB36E[] __asm__("bss_009AB36E");
extern unsigned char bss_009AB370[] __asm__("bss_009AB370");
extern unsigned char bss_009AB372[] __asm__("bss_009AB372");
extern unsigned char bss_009AB374[] __asm__("bss_009AB374");
extern unsigned char bss_009AB376[] __asm__("bss_009AB376");
extern unsigned char bss_009AB378[] __asm__("bss_009AB378");
extern unsigned char bss_009AB37A[] __asm__("bss_009AB37A");
extern unsigned char bss_009AB37C[] __asm__("bss_009AB37C");
extern unsigned char bss_009AB37E[] __asm__("bss_009AB37E");
extern unsigned char bss_009AB380[] __asm__("bss_009AB380");
extern unsigned char bss_009AB382[] __asm__("bss_009AB382");
extern unsigned char bss_009AB384[] __asm__("bss_009AB384");
extern unsigned char bss_009AB386[] __asm__("bss_009AB386");
extern unsigned char bss_009AB388[] __asm__("bss_009AB388");
extern unsigned char bss_009AB38A[] __asm__("bss_009AB38A");
extern unsigned char bss_009AB38C[] __asm__("bss_009AB38C");
extern unsigned char bss_009AB38E[] __asm__("bss_009AB38E");
extern unsigned char bss_009AB390[] __asm__("bss_009AB390");
extern unsigned char bss_009AB392[] __asm__("bss_009AB392");
extern unsigned char bss_009AB394[] __asm__("bss_009AB394");
extern unsigned char bss_009AB396[] __asm__("bss_009AB396");
extern unsigned char bss_009AB398[] __asm__("bss_009AB398");
extern unsigned char bss_009AB39A[] __asm__("bss_009AB39A");
extern unsigned char bss_009AB39C[] __asm__("bss_009AB39C");
extern unsigned char bss_009AB39E[] __asm__("bss_009AB39E");
extern unsigned char bss_009AB3A0[] __asm__("bss_009AB3A0");
extern unsigned char bss_009AB3A2[] __asm__("bss_009AB3A2");
extern unsigned char bss_009AB3A4[] __asm__("bss_009AB3A4");
extern unsigned char bss_009AB3A6[] __asm__("bss_009AB3A6");
extern unsigned char bss_009AB3A8[] __asm__("bss_009AB3A8");
extern unsigned char bss_009AB3AA[] __asm__("bss_009AB3AA");
extern unsigned char bss_009AB3AC[] __asm__("bss_009AB3AC");
extern unsigned char bss_009AB3AE[] __asm__("bss_009AB3AE");
extern unsigned char bss_009AB3B0[] __asm__("bss_009AB3B0");
extern unsigned char bss_009AB3B2[] __asm__("bss_009AB3B2");
extern unsigned char bss_009AB3B4[] __asm__("bss_009AB3B4");
extern unsigned char bss_009AB3B6[] __asm__("bss_009AB3B6");
extern unsigned char bss_009AB3B8[] __asm__("bss_009AB3B8");
extern unsigned char bss_009AB3BA[] __asm__("bss_009AB3BA");
extern unsigned char bss_009AB3BC[] __asm__("bss_009AB3BC");
extern unsigned char bss_009AB3BE[] __asm__("bss_009AB3BE");
extern unsigned char bss_009AB3C0[] __asm__("bss_009AB3C0");
extern unsigned char bss_009AB3C2[] __asm__("bss_009AB3C2");
extern unsigned char bss_009AB3C4[] __asm__("bss_009AB3C4");
extern unsigned char bss_009AB3C6[] __asm__("bss_009AB3C6");
extern unsigned char bss_009AB3C8[] __asm__("bss_009AB3C8");
extern unsigned char bss_009AB3CA[] __asm__("bss_009AB3CA");
extern unsigned char bss_009AB3CC[] __asm__("bss_009AB3CC");
extern unsigned char bss_009AB3CE[] __asm__("bss_009AB3CE");
extern unsigned char bss_009AB3D0[] __asm__("bss_009AB3D0");
extern unsigned char bss_009AB3D2[] __asm__("bss_009AB3D2");
extern unsigned char bss_009AB3D4[] __asm__("bss_009AB3D4");
extern unsigned char bss_009AB3D6[] __asm__("bss_009AB3D6");
extern unsigned char bss_009AB3D8[] __asm__("bss_009AB3D8");
extern unsigned char bss_009AB3DA[] __asm__("bss_009AB3DA");
extern unsigned char bss_009AB3DC[] __asm__("bss_009AB3DC");
extern unsigned char bss_009AB3DE[] __asm__("bss_009AB3DE");
extern unsigned char bss_009AB3E0[] __asm__("bss_009AB3E0");
extern unsigned char bss_009AB3E2[] __asm__("bss_009AB3E2");
extern unsigned char bss_009AB3E4[] __asm__("bss_009AB3E4");
extern unsigned char bss_009AB3E6[] __asm__("bss_009AB3E6");
extern unsigned char bss_009AB3E8[] __asm__("bss_009AB3E8");
extern unsigned char bss_009AB3EA[] __asm__("bss_009AB3EA");
extern unsigned char bss_009AB3EC[] __asm__("bss_009AB3EC");
extern unsigned char bss_009AB3EE[] __asm__("bss_009AB3EE");
extern unsigned char bss_009AB3F0[] __asm__("bss_009AB3F0");
extern unsigned char bss_009AB3F2[] __asm__("bss_009AB3F2");
extern unsigned char bss_009AB3F4[] __asm__("bss_009AB3F4");
extern unsigned char bss_009AB3F6[] __asm__("bss_009AB3F6");
extern unsigned char bss_009AB3F8[] __asm__("bss_009AB3F8");
extern unsigned char bss_009AB3FA[] __asm__("bss_009AB3FA");
extern unsigned char bss_009AB3FC[] __asm__("bss_009AB3FC");
extern unsigned char bss_009AB3FE[] __asm__("bss_009AB3FE");
extern unsigned char bss_009AB400[] __asm__("bss_009AB400");
extern unsigned char bss_009AB402[] __asm__("bss_009AB402");
extern unsigned char bss_009AB404[] __asm__("bss_009AB404");
extern unsigned char bss_009AB406[] __asm__("bss_009AB406");
extern unsigned char bss_009AB408[] __asm__("bss_009AB408");
extern unsigned char bss_009AB40A[] __asm__("bss_009AB40A");
extern unsigned char bss_009AB40C[] __asm__("bss_009AB40C");
extern unsigned char bss_009AB40E[] __asm__("bss_009AB40E");
extern unsigned char bss_009AB410[] __asm__("bss_009AB410");
extern unsigned char bss_009AB412[] __asm__("bss_009AB412");
extern unsigned char bss_009AB414[] __asm__("bss_009AB414");
extern unsigned char bss_009AB416[] __asm__("bss_009AB416");
extern unsigned char bss_009AB418[] __asm__("bss_009AB418");
extern unsigned char bss_009AB41A[] __asm__("bss_009AB41A");
extern unsigned char bss_009AB41C[] __asm__("bss_009AB41C");
extern unsigned char bss_009AB41E[] __asm__("bss_009AB41E");
extern unsigned char bss_009AB420[] __asm__("bss_009AB420");
extern unsigned char bss_009AB422[] __asm__("bss_009AB422");
extern unsigned char bss_009AB424[] __asm__("bss_009AB424");
extern unsigned char bss_009AB426[] __asm__("bss_009AB426");
extern unsigned char bss_009AB428[] __asm__("bss_009AB428");
extern unsigned char bss_009AB42A[] __asm__("bss_009AB42A");
extern unsigned char bss_009AB42C[] __asm__("bss_009AB42C");
extern unsigned char bss_009AB42E[] __asm__("bss_009AB42E");
extern unsigned char bss_009AB430[] __asm__("bss_009AB430");
extern unsigned char bss_009AB432[] __asm__("bss_009AB432");
extern unsigned char bss_009AB434[] __asm__("bss_009AB434");
extern unsigned char bss_009AB436[] __asm__("bss_009AB436");
extern unsigned char bss_009AB438[] __asm__("bss_009AB438");
extern unsigned char bss_009AB43A[] __asm__("bss_009AB43A");
extern unsigned char bss_009AB43C[] __asm__("bss_009AB43C");
extern unsigned char bss_009AB43E[] __asm__("bss_009AB43E");
extern unsigned char bss_009AB440[] __asm__("bss_009AB440");
extern unsigned char bss_009AB442[] __asm__("bss_009AB442");
extern unsigned char bss_009AB444[] __asm__("bss_009AB444");
extern unsigned char bss_009AB446[] __asm__("bss_009AB446");
extern unsigned char bss_009AB448[] __asm__("bss_009AB448");
extern unsigned char bss_009AB44A[] __asm__("bss_009AB44A");
extern unsigned char bss_009AB44C[] __asm__("bss_009AB44C");
extern unsigned char bss_009AB44E[] __asm__("bss_009AB44E");
extern unsigned char bss_009AB450[] __asm__("bss_009AB450");
extern unsigned char bss_009AB452[] __asm__("bss_009AB452");
extern unsigned char bss_009AB454[] __asm__("bss_009AB454");
extern unsigned char bss_009AB456[] __asm__("bss_009AB456");
extern unsigned char bss_009AB458[] __asm__("bss_009AB458");
extern unsigned char bss_009AB45A[] __asm__("bss_009AB45A");
extern unsigned char bss_009AB45C[] __asm__("bss_009AB45C");
extern unsigned char bss_009AB45E[] __asm__("bss_009AB45E");
extern unsigned char bss_009AB460[] __asm__("bss_009AB460");
extern unsigned char bss_009AB462[] __asm__("bss_009AB462");
extern unsigned char bss_009AB464[] __asm__("bss_009AB464");
extern unsigned char bss_009AB466[] __asm__("bss_009AB466");
extern unsigned char bss_009AB468[] __asm__("bss_009AB468");
extern unsigned char bss_009AB46A[] __asm__("bss_009AB46A");
extern unsigned char bss_009AB46C[] __asm__("bss_009AB46C");
extern unsigned char bss_009AB46E[] __asm__("bss_009AB46E");
extern unsigned char bss_009AB474[] __asm__("bss_009AB474");
extern unsigned char bss_009AB476[] __asm__("bss_009AB476");
extern unsigned char bss_009AB478[] __asm__("bss_009AB478");
extern unsigned char bss_009AB47A[] __asm__("bss_009AB47A");
extern unsigned char bss_009AB47C[] __asm__("bss_009AB47C");
extern unsigned char bss_009AB47E[] __asm__("bss_009AB47E");
extern unsigned char bss_009AB480[] __asm__("bss_009AB480");
extern unsigned char bss_009AB482[] __asm__("bss_009AB482");
extern unsigned char bss_009AB484[] __asm__("bss_009AB484");
extern unsigned char bss_009AB486[] __asm__("bss_009AB486");
extern unsigned char bss_009AB488[] __asm__("bss_009AB488");
extern unsigned char bss_009AB48A[] __asm__("bss_009AB48A");
extern unsigned char bss_009AB48C[] __asm__("bss_009AB48C");
extern unsigned char bss_009AB48E[] __asm__("bss_009AB48E");
extern unsigned char bss_009AB490[] __asm__("bss_009AB490");
extern unsigned char bss_009AB492[] __asm__("bss_009AB492");
extern unsigned char bss_009AB494[] __asm__("bss_009AB494");
extern unsigned char bss_009AB496[] __asm__("bss_009AB496");
extern unsigned char bss_009AB498[] __asm__("bss_009AB498");
extern unsigned char bss_009AB49A[] __asm__("bss_009AB49A");
extern unsigned char bss_009AB49C[] __asm__("bss_009AB49C");
extern unsigned char bss_009AB49E[] __asm__("bss_009AB49E");
extern unsigned char bss_009AB4A0[] __asm__("bss_009AB4A0");
extern unsigned char bss_009AB4A2[] __asm__("bss_009AB4A2");
extern unsigned char bss_009AB4A4[] __asm__("bss_009AB4A4");
extern unsigned char bss_009AB4A6[] __asm__("bss_009AB4A6");
extern unsigned char bss_009AB4A8[] __asm__("bss_009AB4A8");
extern unsigned char bss_009AB4AA[] __asm__("bss_009AB4AA");
extern unsigned char bss_009AB4AC[] __asm__("bss_009AB4AC");
extern unsigned char bss_009AB4AE[] __asm__("bss_009AB4AE");
extern unsigned char bss_009AB4B0[] __asm__("bss_009AB4B0");
extern unsigned char bss_009AB4B2[] __asm__("bss_009AB4B2");
extern unsigned char bss_009AB4B4[] __asm__("bss_009AB4B4");
extern unsigned char bss_009AB4B6[] __asm__("bss_009AB4B6");
extern unsigned char bss_009AB4B8[] __asm__("bss_009AB4B8");
extern unsigned char bss_009AB4BA[] __asm__("bss_009AB4BA");
extern unsigned char bss_009AB4BC[] __asm__("bss_009AB4BC");
extern unsigned char bss_009AB4BE[] __asm__("bss_009AB4BE");
extern unsigned char bss_009AB4C0[] __asm__("bss_009AB4C0");
extern unsigned char bss_009AB4C2[] __asm__("bss_009AB4C2");
extern unsigned char bss_009AB4C4[] __asm__("bss_009AB4C4");
extern unsigned char bss_009AB4C6[] __asm__("bss_009AB4C6");
extern unsigned char bss_009AB4C8[] __asm__("bss_009AB4C8");
extern unsigned char bss_009AB4CA[] __asm__("bss_009AB4CA");
extern unsigned char bss_009AB4CC[] __asm__("bss_009AB4CC");
extern unsigned char bss_009AB4CE[] __asm__("bss_009AB4CE");
extern unsigned char bss_009AB4D0[] __asm__("bss_009AB4D0");
extern unsigned char bss_009AB4D2[] __asm__("bss_009AB4D2");
extern unsigned char bss_009AB4D4[] __asm__("bss_009AB4D4");
extern unsigned char bss_009AB4D6[] __asm__("bss_009AB4D6");
extern unsigned char bss_009AB4D8[] __asm__("bss_009AB4D8");
extern unsigned char bss_009AB4DA[] __asm__("bss_009AB4DA");
extern unsigned char bss_009AB4DC[] __asm__("bss_009AB4DC");
extern unsigned char bss_009AB4DE[] __asm__("bss_009AB4DE");
extern unsigned char bss_009AB4E0[] __asm__("bss_009AB4E0");
extern unsigned char bss_009AB4E2[] __asm__("bss_009AB4E2");
extern unsigned char bss_009AB4E4[] __asm__("bss_009AB4E4");
extern unsigned char bss_009AB4E6[] __asm__("bss_009AB4E6");
extern unsigned char bss_009AB4E8[] __asm__("bss_009AB4E8");
extern unsigned char bss_009AB4EA[] __asm__("bss_009AB4EA");
extern unsigned char bss_009AB4EC[] __asm__("bss_009AB4EC");
extern unsigned char bss_009AB4EE[] __asm__("bss_009AB4EE");
extern unsigned char bss_009AB4F0[] __asm__("bss_009AB4F0");
extern unsigned char bss_009AB4F2[] __asm__("bss_009AB4F2");
extern unsigned char bss_009AB4F4[] __asm__("bss_009AB4F4");
extern unsigned char bss_009AB4F6[] __asm__("bss_009AB4F6");
extern unsigned char bss_009AB4F8[] __asm__("bss_009AB4F8");
extern unsigned char bss_009AB4FA[] __asm__("bss_009AB4FA");
extern unsigned char bss_009AB4FC[] __asm__("bss_009AB4FC");
extern unsigned char bss_009AB4FE[] __asm__("bss_009AB4FE");
extern unsigned char bss_009AB500[] __asm__("bss_009AB500");
extern unsigned char bss_009AB502[] __asm__("bss_009AB502");
extern unsigned char bss_009AB504[] __asm__("bss_009AB504");
extern unsigned char bss_009AB506[] __asm__("bss_009AB506");
extern unsigned char bss_009AB508[] __asm__("bss_009AB508");
extern unsigned char bss_009AB50A[] __asm__("bss_009AB50A");
extern unsigned char bss_009AB50C[] __asm__("bss_009AB50C");
extern unsigned char bss_009AB50E[] __asm__("bss_009AB50E");
extern unsigned char bss_009AB510[] __asm__("bss_009AB510");
extern unsigned char bss_009AB512[] __asm__("bss_009AB512");
extern unsigned char bss_009AB514[] __asm__("bss_009AB514");
extern unsigned char bss_009AB516[] __asm__("bss_009AB516");
extern unsigned char bss_009AB518[] __asm__("bss_009AB518");
extern unsigned char bss_009AB51A[] __asm__("bss_009AB51A");
extern unsigned char bss_009AB51C[] __asm__("bss_009AB51C");
extern unsigned char bss_009AB51E[] __asm__("bss_009AB51E");
extern unsigned char bss_009AB520[] __asm__("bss_009AB520");
extern unsigned char bss_009AB522[] __asm__("bss_009AB522");
extern unsigned char bss_009AB524[] __asm__("bss_009AB524");
extern unsigned char bss_009AB526[] __asm__("bss_009AB526");
extern unsigned char bss_009AB528[] __asm__("bss_009AB528");
extern unsigned char bss_009AB52A[] __asm__("bss_009AB52A");
extern unsigned char bss_009AB52C[] __asm__("bss_009AB52C");
extern unsigned char bss_009AB52E[] __asm__("bss_009AB52E");
extern unsigned char bss_009AB530[] __asm__("bss_009AB530");
extern unsigned char bss_009AB532[] __asm__("bss_009AB532");
extern unsigned char bss_009AB534[] __asm__("bss_009AB534");
extern unsigned char bss_009AB536[] __asm__("bss_009AB536");
extern unsigned char bss_009AB538[] __asm__("bss_009AB538");
extern unsigned char bss_009AB53A[] __asm__("bss_009AB53A");
extern unsigned char bss_009AB53C[] __asm__("bss_009AB53C");
extern unsigned char bss_009AB53E[] __asm__("bss_009AB53E");
extern unsigned char bss_009AB540[] __asm__("bss_009AB540");
extern unsigned char bss_009AB542[] __asm__("bss_009AB542");
extern unsigned char bss_009AB544[] __asm__("bss_009AB544");
extern unsigned char bss_009AB546[] __asm__("bss_009AB546");
extern unsigned char bss_009AB548[] __asm__("bss_009AB548");
extern unsigned char bss_009AB54A[] __asm__("bss_009AB54A");
extern unsigned char bss_009AB54C[] __asm__("bss_009AB54C");
extern unsigned char bss_009AB54E[] __asm__("bss_009AB54E");
extern unsigned char bss_009AB550[] __asm__("bss_009AB550");
extern unsigned char bss_009AB552[] __asm__("bss_009AB552");
extern unsigned char bss_009AB554[] __asm__("bss_009AB554");
extern unsigned char bss_009AB556[] __asm__("bss_009AB556");
extern unsigned char bss_009AB558[] __asm__("bss_009AB558");
extern unsigned char bss_009AB55A[] __asm__("bss_009AB55A");
extern unsigned char bss_009AB55C[] __asm__("bss_009AB55C");
extern unsigned char bss_009AB55E[] __asm__("bss_009AB55E");
extern unsigned char bss_009AB560[] __asm__("bss_009AB560");
extern unsigned char bss_009AB562[] __asm__("bss_009AB562");
extern unsigned char bss_009AB564[] __asm__("bss_009AB564");
extern unsigned char bss_009AB566[] __asm__("bss_009AB566");
extern unsigned char bss_009AB568[] __asm__("bss_009AB568");
extern unsigned char bss_009AB56A[] __asm__("bss_009AB56A");
extern unsigned char bss_009AB56C[] __asm__("bss_009AB56C");
extern unsigned char bss_009AB56E[] __asm__("bss_009AB56E");
extern unsigned char bss_009AB570[] __asm__("bss_009AB570");
extern unsigned char bss_009AB572[] __asm__("bss_009AB572");
extern unsigned char bss_009AB574[] __asm__("bss_009AB574");
extern unsigned char bss_009AB576[] __asm__("bss_009AB576");
extern unsigned char bss_009AB578[] __asm__("bss_009AB578");
extern unsigned char bss_009AB57A[] __asm__("bss_009AB57A");
extern unsigned char bss_009AB57C[] __asm__("bss_009AB57C");
extern unsigned char bss_009AB57E[] __asm__("bss_009AB57E");
extern unsigned char bss_009AB580[] __asm__("bss_009AB580");
extern unsigned char bss_009AB582[] __asm__("bss_009AB582");
extern unsigned char bss_009AB584[] __asm__("bss_009AB584");
extern unsigned char bss_009AB586[] __asm__("bss_009AB586");
extern unsigned char bss_009AB588[] __asm__("bss_009AB588");
extern unsigned char bss_009AB58A[] __asm__("bss_009AB58A");
extern unsigned char bss_009AB58C[] __asm__("bss_009AB58C");
extern unsigned char bss_009AB58E[] __asm__("bss_009AB58E");
extern unsigned char bss_009AB590[] __asm__("bss_009AB590");
extern unsigned char bss_009AB592[] __asm__("bss_009AB592");
extern unsigned char bss_009AB594[] __asm__("bss_009AB594");
extern unsigned char bss_009AB596[] __asm__("bss_009AB596");
extern unsigned char bss_009AB598[] __asm__("bss_009AB598");
extern unsigned char bss_009AB59A[] __asm__("bss_009AB59A");
extern unsigned char bss_009AB59C[] __asm__("bss_009AB59C");
extern unsigned char bss_009AB59E[] __asm__("bss_009AB59E");
extern unsigned char bss_009AB5A0[] __asm__("bss_009AB5A0");
extern unsigned char bss_009AB5A2[] __asm__("bss_009AB5A2");
extern unsigned char bss_009AB5A4[] __asm__("bss_009AB5A4");
extern unsigned char bss_009AB5A6[] __asm__("bss_009AB5A6");
extern unsigned char bss_009AB5A8[] __asm__("bss_009AB5A8");
extern unsigned char bss_009AB5AA[] __asm__("bss_009AB5AA");
extern unsigned char bss_009AB5AC[] __asm__("bss_009AB5AC");
extern unsigned char bss_009AB5AE[] __asm__("bss_009AB5AE");
extern unsigned char bss_009AB5B0[] __asm__("bss_009AB5B0");
extern unsigned char bss_009AB5B2[] __asm__("bss_009AB5B2");
extern unsigned char bss_009AB5B4[] __asm__("bss_009AB5B4");
extern unsigned char bss_009AB5B6[] __asm__("bss_009AB5B6");
extern unsigned char bss_009AB5B8[] __asm__("bss_009AB5B8");
extern unsigned char bss_009AB5BA[] __asm__("bss_009AB5BA");
extern unsigned char bss_009AB5BC[] __asm__("bss_009AB5BC");
extern unsigned char bss_009AB5BE[] __asm__("bss_009AB5BE");
extern unsigned char bss_009AB5C0[] __asm__("bss_009AB5C0");
extern unsigned char bss_009AB5C2[] __asm__("bss_009AB5C2");
extern unsigned char bss_009AB5C4[] __asm__("bss_009AB5C4");
extern unsigned char bss_009AB5C6[] __asm__("bss_009AB5C6");
extern unsigned char bss_009AB5C8[] __asm__("bss_009AB5C8");
extern unsigned char bss_009AB5CA[] __asm__("bss_009AB5CA");
extern unsigned char bss_009AB5CC[] __asm__("bss_009AB5CC");
extern unsigned char bss_009AB5CE[] __asm__("bss_009AB5CE");
extern unsigned char bss_009AB5D0[] __asm__("bss_009AB5D0");
extern unsigned char bss_009AB5D2[] __asm__("bss_009AB5D2");
extern unsigned char bss_009AB5D4[] __asm__("bss_009AB5D4");
extern unsigned char bss_009AB5D6[] __asm__("bss_009AB5D6");
extern unsigned char bss_009AB5D8[] __asm__("bss_009AB5D8");
extern unsigned char bss_009AB5DA[] __asm__("bss_009AB5DA");
extern unsigned char bss_009AB5DC[] __asm__("bss_009AB5DC");
extern unsigned char bss_009AB5DE[] __asm__("bss_009AB5DE");
extern unsigned char bss_009AB5E0[] __asm__("bss_009AB5E0");
extern unsigned char bss_009AB5E2[] __asm__("bss_009AB5E2");
extern unsigned char bss_009AB5E4[] __asm__("bss_009AB5E4");
extern unsigned char bss_009AB5E6[] __asm__("bss_009AB5E6");
extern unsigned char bss_009AB5E8[] __asm__("bss_009AB5E8");
extern unsigned char bss_009AB5EA[] __asm__("bss_009AB5EA");
extern unsigned char bss_009AB5EC[] __asm__("bss_009AB5EC");
extern unsigned char bss_009AB5EE[] __asm__("bss_009AB5EE");
extern unsigned char bss_009AB5F0[] __asm__("bss_009AB5F0");
extern unsigned char bss_009AB5F2[] __asm__("bss_009AB5F2");
extern unsigned char bss_009AB5F4[] __asm__("bss_009AB5F4");
extern unsigned char bss_009AB5F6[] __asm__("bss_009AB5F6");
extern unsigned char bss_009AB5F8[] __asm__("bss_009AB5F8");
extern unsigned char bss_009AB5FA[] __asm__("bss_009AB5FA");
extern unsigned char bss_009AB5FC[] __asm__("bss_009AB5FC");
extern unsigned char bss_009AB5FE[] __asm__("bss_009AB5FE");
extern unsigned char bss_009AB600[] __asm__("bss_009AB600");
extern unsigned char bss_009AB602[] __asm__("bss_009AB602");
extern unsigned char bss_009AB604[] __asm__("bss_009AB604");
extern unsigned char bss_009AB606[] __asm__("bss_009AB606");
extern unsigned char bss_009AB608[] __asm__("bss_009AB608");
extern unsigned char bss_009AB60A[] __asm__("bss_009AB60A");
extern unsigned char bss_009AB60C[] __asm__("bss_009AB60C");
extern unsigned char bss_009AB60E[] __asm__("bss_009AB60E");
extern unsigned char bss_009AB610[] __asm__("bss_009AB610");
extern unsigned char bss_009AB612[] __asm__("bss_009AB612");
extern unsigned char bss_009AB614[] __asm__("bss_009AB614");
extern unsigned char bss_009AB616[] __asm__("bss_009AB616");
extern unsigned char bss_009AB618[] __asm__("bss_009AB618");
extern unsigned char bss_009AB61A[] __asm__("bss_009AB61A");
extern unsigned char bss_009AB61C[] __asm__("bss_009AB61C");
extern unsigned char bss_009AB61E[] __asm__("bss_009AB61E");
extern unsigned char bss_009AB620[] __asm__("bss_009AB620");
extern unsigned char bss_009AB622[] __asm__("bss_009AB622");
extern unsigned char bss_009AB624[] __asm__("bss_009AB624");
extern unsigned char bss_009AB626[] __asm__("bss_009AB626");
extern unsigned char bss_009AB628[] __asm__("bss_009AB628");
extern unsigned char bss_009AB62A[] __asm__("bss_009AB62A");
extern unsigned char bss_009AB62C[] __asm__("bss_009AB62C");
extern unsigned char bss_009AB62E[] __asm__("bss_009AB62E");
extern unsigned char bss_009AB630[] __asm__("bss_009AB630");
extern unsigned char bss_009AB632[] __asm__("bss_009AB632");
extern unsigned char bss_009AB634[] __asm__("bss_009AB634");
extern unsigned char bss_009AB636[] __asm__("bss_009AB636");
extern unsigned char bss_009AB638[] __asm__("bss_009AB638");
extern unsigned char bss_009AB63A[] __asm__("bss_009AB63A");
extern unsigned char bss_009AB63C[] __asm__("bss_009AB63C");
extern unsigned char bss_009AB63E[] __asm__("bss_009AB63E");
extern unsigned char bss_009AB640[] __asm__("bss_009AB640");
extern unsigned char bss_009AB642[] __asm__("bss_009AB642");
extern unsigned char bss_009AB644[] __asm__("bss_009AB644");
extern unsigned char bss_009AB646[] __asm__("bss_009AB646");
extern unsigned char bss_009AB648[] __asm__("bss_009AB648");
extern unsigned char bss_009AB64A[] __asm__("bss_009AB64A");
extern unsigned char bss_009AB64C[] __asm__("bss_009AB64C");
extern unsigned char bss_009AB64E[] __asm__("bss_009AB64E");
extern unsigned char bss_009AB650[] __asm__("bss_009AB650");
extern unsigned char bss_009AB652[] __asm__("bss_009AB652");
extern unsigned char bss_009AB654[] __asm__("bss_009AB654");
extern unsigned char bss_009AB656[] __asm__("bss_009AB656");
extern unsigned char bss_009AB658[] __asm__("bss_009AB658");
extern unsigned char bss_009AB65A[] __asm__("bss_009AB65A");
extern unsigned char bss_009AB65C[] __asm__("bss_009AB65C");
extern unsigned char bss_009AB65E[] __asm__("bss_009AB65E");
extern unsigned char bss_009AB660[] __asm__("bss_009AB660");
extern unsigned char bss_009AB662[] __asm__("bss_009AB662");
extern unsigned char bss_009AB664[] __asm__("bss_009AB664");
extern unsigned char bss_009AB666[] __asm__("bss_009AB666");
extern unsigned char bss_009AB668[] __asm__("bss_009AB668");
extern unsigned char bss_009AB66A[] __asm__("bss_009AB66A");
extern unsigned char bss_009AB66C[] __asm__("bss_009AB66C");
extern unsigned char bss_009AB66E[] __asm__("bss_009AB66E");
extern unsigned char bss_009AB670[] __asm__("bss_009AB670");
extern unsigned char bss_009AB672[] __asm__("bss_009AB672");
extern unsigned char bss_009B0988[] __asm__("bss_009B0988");
extern unsigned char bss_009B4128[] __asm__("bss_009B4128");
extern unsigned char bss_009B4170[] __asm__("bss_009B4170");
extern unsigned char bss_009B4178[] __asm__("bss_009B4178");
extern unsigned char bss_009B4180[] __asm__("bss_009B4180");
}  // namespace raw

// The original's address of each label: the label is the address.
namespace at {
inline constexpr unsigned rdata_0089FBC4 = 0x0089FBC4u;
inline constexpr unsigned rdata_008A3414 = 0x008A3414u;
inline constexpr unsigned rdata_008A671C = 0x008A671Cu;
inline constexpr unsigned rdata_008A697C = 0x008A697Cu;
inline constexpr unsigned rdata_008A6990 = 0x008A6990u;
inline constexpr unsigned rdata_008A6CCC = 0x008A6CCCu;
inline constexpr unsigned rdata_008A6DC0 = 0x008A6DC0u;
inline constexpr unsigned rdata_008A7018 = 0x008A7018u;
inline constexpr unsigned rdata_008A705C = 0x008A705Cu;
inline constexpr unsigned rdata_008A7084 = 0x008A7084u;
inline constexpr unsigned rdata_008A7150 = 0x008A7150u;
inline constexpr unsigned rdata_008A717C = 0x008A717Cu;
inline constexpr unsigned rdata_008A7244 = 0x008A7244u;
inline constexpr unsigned rdata_008A74B4 = 0x008A74B4u;
inline constexpr unsigned rdata_008A76C4 = 0x008A76C4u;
inline constexpr unsigned rdata_008A770C = 0x008A770Cu;
inline constexpr unsigned rdata_008A7800 = 0x008A7800u;
inline constexpr unsigned rdata_008A7810 = 0x008A7810u;
inline constexpr unsigned rdata_008A7884 = 0x008A7884u;
inline constexpr unsigned rdata_008A7890 = 0x008A7890u;
inline constexpr unsigned rdata_008A7A44 = 0x008A7A44u;
inline constexpr unsigned rdata_008A7A50 = 0x008A7A50u;
inline constexpr unsigned rdata_008A7A58 = 0x008A7A58u;
inline constexpr unsigned rdata_008A7A68 = 0x008A7A68u;
inline constexpr unsigned rdata_008A7C90 = 0x008A7C90u;
inline constexpr unsigned rdata_008A7CE0 = 0x008A7CE0u;
inline constexpr unsigned rdata_008A7CE8 = 0x008A7CE8u;
inline constexpr unsigned rdata_008A7CF4 = 0x008A7CF4u;
inline constexpr unsigned rdata_008A7D0C = 0x008A7D0Cu;
inline constexpr unsigned rdata_008A7D14 = 0x008A7D14u;
inline constexpr unsigned rdata_008A7D80 = 0x008A7D80u;
inline constexpr unsigned rdata_008A7D88 = 0x008A7D88u;
inline constexpr unsigned rdata_008A7D90 = 0x008A7D90u;
inline constexpr unsigned rdata_008A7DA8 = 0x008A7DA8u;
inline constexpr unsigned rdata_008A7DE0 = 0x008A7DE0u;
inline constexpr unsigned rdata_008A7EB0 = 0x008A7EB0u;
inline constexpr unsigned rdata_008A7EC8 = 0x008A7EC8u;
inline constexpr unsigned rdata_008A7F28 = 0x008A7F28u;
inline constexpr unsigned rdata_008A7F30 = 0x008A7F30u;
inline constexpr unsigned rdata_008A87C8 = 0x008A87C8u;
inline constexpr unsigned rdata_008A87DC = 0x008A87DCu;
inline constexpr unsigned rdata_008A87E4 = 0x008A87E4u;
inline constexpr unsigned rdata_008A87F0 = 0x008A87F0u;
inline constexpr unsigned rdata_008A87F8 = 0x008A87F8u;
inline constexpr unsigned rdata_008A8800 = 0x008A8800u;
inline constexpr unsigned rdata_008A880C = 0x008A880Cu;
inline constexpr unsigned rdata_008A8818 = 0x008A8818u;
inline constexpr unsigned rdata_008A8824 = 0x008A8824u;
inline constexpr unsigned rdata_008A8830 = 0x008A8830u;
inline constexpr unsigned rdata_008A883C = 0x008A883Cu;
inline constexpr unsigned rdata_008A8844 = 0x008A8844u;
inline constexpr unsigned rdata_008A8864 = 0x008A8864u;
inline constexpr unsigned rdata_008A8870 = 0x008A8870u;
inline constexpr unsigned rdata_008A887C = 0x008A887Cu;
inline constexpr unsigned rdata_008A88FC = 0x008A88FCu;
inline constexpr unsigned rdata_008A8908 = 0x008A8908u;
inline constexpr unsigned rdata_008A8918 = 0x008A8918u;
inline constexpr unsigned rdata_008A89D0 = 0x008A89D0u;
inline constexpr unsigned rdata_008A89D8 = 0x008A89D8u;
inline constexpr unsigned rdata_008A8AE4 = 0x008A8AE4u;
inline constexpr unsigned rdata_008A8C14 = 0x008A8C14u;
inline constexpr unsigned rdata_008A8D68 = 0x008A8D68u;
inline constexpr unsigned rdata_008A8D88 = 0x008A8D88u;
inline constexpr unsigned rdata_008A8F0C = 0x008A8F0Cu;
inline constexpr unsigned rdata_008A8F20 = 0x008A8F20u;
inline constexpr unsigned rdata_008A8F3C = 0x008A8F3Cu;
inline constexpr unsigned rdata_008A8F48 = 0x008A8F48u;
inline constexpr unsigned rdata_008A8F54 = 0x008A8F54u;
inline constexpr unsigned rdata_008A8F60 = 0x008A8F60u;
inline constexpr unsigned rdata_008A90CC = 0x008A90CCu;
inline constexpr unsigned rdata_008A90E0 = 0x008A90E0u;
inline constexpr unsigned rdata_008A9100 = 0x008A9100u;
inline constexpr unsigned rdata_008A9114 = 0x008A9114u;
inline constexpr unsigned rdata_008A91F4 = 0x008A91F4u;
inline constexpr unsigned rdata_008A9210 = 0x008A9210u;
inline constexpr unsigned rdata_008B66AC = 0x008B66ACu;
inline constexpr unsigned rdata_008B66BC = 0x008B66BCu;
inline constexpr unsigned rdata_008B66CC = 0x008B66CCu;
inline constexpr unsigned rdata_008B66DC = 0x008B66DCu;
inline constexpr unsigned rdata_008B66EC = 0x008B66ECu;
inline constexpr unsigned rdata_008B66FC = 0x008B66FCu;
inline constexpr unsigned rdata_008B6710 = 0x008B6710u;
inline constexpr unsigned rdata_008B6720 = 0x008B6720u;
inline constexpr unsigned rdata_008B6730 = 0x008B6730u;
inline constexpr unsigned rdata_008B6744 = 0x008B6744u;
inline constexpr unsigned rdata_008B6754 = 0x008B6754u;
inline constexpr unsigned rdata_008B6764 = 0x008B6764u;
inline constexpr unsigned rdata_008B6774 = 0x008B6774u;
inline constexpr unsigned rdata_008B6780 = 0x008B6780u;
inline constexpr unsigned rdata_008B678C = 0x008B678Cu;
inline constexpr unsigned rdata_008B6798 = 0x008B6798u;
inline constexpr unsigned rdata_008B67A8 = 0x008B67A8u;
inline constexpr unsigned rdata_008B67B4 = 0x008B67B4u;
inline constexpr unsigned rdata_008B67C4 = 0x008B67C4u;
inline constexpr unsigned rdata_008B67D0 = 0x008B67D0u;
inline constexpr unsigned rdata_008B67E0 = 0x008B67E0u;
inline constexpr unsigned rdata_008B67F0 = 0x008B67F0u;
inline constexpr unsigned rdata_008B67FC = 0x008B67FCu;
inline constexpr unsigned rdata_008B680C = 0x008B680Cu;
inline constexpr unsigned rdata_008B681C = 0x008B681Cu;
inline constexpr unsigned rdata_008B6830 = 0x008B6830u;
inline constexpr unsigned rdata_008B683C = 0x008B683Cu;
inline constexpr unsigned rdata_008B6850 = 0x008B6850u;
inline constexpr unsigned rdata_008B6860 = 0x008B6860u;
inline constexpr unsigned rdata_008B6870 = 0x008B6870u;
inline constexpr unsigned rdata_008B6880 = 0x008B6880u;
inline constexpr unsigned data_008F7EF0 = 0x008F7EF0u;
inline constexpr unsigned data_008F7EF4 = 0x008F7EF4u;
inline constexpr unsigned data_00905D50 = 0x00905D50u;
inline constexpr unsigned data_00905E00 = 0x00905E00u;
inline constexpr unsigned data_0090D9D4 = 0x0090D9D4u;
inline constexpr unsigned data_0090D9D8 = 0x0090D9D8u;
inline constexpr unsigned bss_0091DD84 = 0x0091DD84u;
inline constexpr unsigned bss_0091E144 = 0x0091E144u;
inline constexpr unsigned bss_0091F154 = 0x0091F154u;
inline constexpr unsigned bss_0091F158 = 0x0091F158u;
inline constexpr unsigned bss_0091F15C = 0x0091F15Cu;
inline constexpr unsigned bss_0091F160 = 0x0091F160u;
inline constexpr unsigned bss_0091F164 = 0x0091F164u;
inline constexpr unsigned bss_0091F168 = 0x0091F168u;
inline constexpr unsigned bss_0091F16C = 0x0091F16Cu;
inline constexpr unsigned bss_0091F1F0 = 0x0091F1F0u;
inline constexpr unsigned bss_0091F3F4 = 0x0091F3F4u;
inline constexpr unsigned bss_0091F3F8 = 0x0091F3F8u;
inline constexpr unsigned bss_00920398 = 0x00920398u;
inline constexpr unsigned bss_0092039C = 0x0092039Cu;
inline constexpr unsigned bss_009203B8 = 0x009203B8u;
inline constexpr unsigned bss_009203BC = 0x009203BCu;
inline constexpr unsigned bss_0092040C = 0x0092040Cu;
inline constexpr unsigned bss_00920414 = 0x00920414u;
inline constexpr unsigned bss_00920418 = 0x00920418u;
inline constexpr unsigned bss_00920424 = 0x00920424u;
inline constexpr unsigned bss_00920428 = 0x00920428u;
inline constexpr unsigned bss_00920430 = 0x00920430u;
inline constexpr unsigned bss_0092044C = 0x0092044Cu;
inline constexpr unsigned bss_00920458 = 0x00920458u;
inline constexpr unsigned bss_00920460 = 0x00920460u;
inline constexpr unsigned bss_00920E38 = 0x00920E38u;
inline constexpr unsigned bss_00920E40 = 0x00920E40u;
inline constexpr unsigned bss_00925828 = 0x00925828u;
inline constexpr unsigned bss_0092582C = 0x0092582Cu;
inline constexpr unsigned bss_00925830 = 0x00925830u;
inline constexpr unsigned bss_00925834 = 0x00925834u;
inline constexpr unsigned bss_009258A0 = 0x009258A0u;
inline constexpr unsigned bss_00925964 = 0x00925964u;
inline constexpr unsigned bss_00925F40 = 0x00925F40u;
inline constexpr unsigned bss_00926018 = 0x00926018u;
inline constexpr unsigned bss_0092601C = 0x0092601Cu;
inline constexpr unsigned bss_0092607C = 0x0092607Cu;
inline constexpr unsigned bss_00926118 = 0x00926118u;
inline constexpr unsigned bss_009883A4 = 0x009883A4u;
inline constexpr unsigned bss_009AB25C = 0x009AB25Cu;
inline constexpr unsigned bss_009AB25E = 0x009AB25Eu;
inline constexpr unsigned bss_009AB260 = 0x009AB260u;
inline constexpr unsigned bss_009AB262 = 0x009AB262u;
inline constexpr unsigned bss_009AB264 = 0x009AB264u;
inline constexpr unsigned bss_009AB266 = 0x009AB266u;
inline constexpr unsigned bss_009AB268 = 0x009AB268u;
inline constexpr unsigned bss_009AB26A = 0x009AB26Au;
inline constexpr unsigned bss_009AB26C = 0x009AB26Cu;
inline constexpr unsigned bss_009AB26E = 0x009AB26Eu;
inline constexpr unsigned bss_009AB270 = 0x009AB270u;
inline constexpr unsigned bss_009AB272 = 0x009AB272u;
inline constexpr unsigned bss_009AB274 = 0x009AB274u;
inline constexpr unsigned bss_009AB276 = 0x009AB276u;
inline constexpr unsigned bss_009AB278 = 0x009AB278u;
inline constexpr unsigned bss_009AB27A = 0x009AB27Au;
inline constexpr unsigned bss_009AB27C = 0x009AB27Cu;
inline constexpr unsigned bss_009AB27E = 0x009AB27Eu;
inline constexpr unsigned bss_009AB280 = 0x009AB280u;
inline constexpr unsigned bss_009AB282 = 0x009AB282u;
inline constexpr unsigned bss_009AB284 = 0x009AB284u;
inline constexpr unsigned bss_009AB286 = 0x009AB286u;
inline constexpr unsigned bss_009AB288 = 0x009AB288u;
inline constexpr unsigned bss_009AB28A = 0x009AB28Au;
inline constexpr unsigned bss_009AB28C = 0x009AB28Cu;
inline constexpr unsigned bss_009AB28E = 0x009AB28Eu;
inline constexpr unsigned bss_009AB290 = 0x009AB290u;
inline constexpr unsigned bss_009AB292 = 0x009AB292u;
inline constexpr unsigned bss_009AB294 = 0x009AB294u;
inline constexpr unsigned bss_009AB296 = 0x009AB296u;
inline constexpr unsigned bss_009AB298 = 0x009AB298u;
inline constexpr unsigned bss_009AB29A = 0x009AB29Au;
inline constexpr unsigned bss_009AB29C = 0x009AB29Cu;
inline constexpr unsigned bss_009AB29E = 0x009AB29Eu;
inline constexpr unsigned bss_009AB2A0 = 0x009AB2A0u;
inline constexpr unsigned bss_009AB2A2 = 0x009AB2A2u;
inline constexpr unsigned bss_009AB2A4 = 0x009AB2A4u;
inline constexpr unsigned bss_009AB2A6 = 0x009AB2A6u;
inline constexpr unsigned bss_009AB2A8 = 0x009AB2A8u;
inline constexpr unsigned bss_009AB2AA = 0x009AB2AAu;
inline constexpr unsigned bss_009AB2AC = 0x009AB2ACu;
inline constexpr unsigned bss_009AB2AE = 0x009AB2AEu;
inline constexpr unsigned bss_009AB2B0 = 0x009AB2B0u;
inline constexpr unsigned bss_009AB2B2 = 0x009AB2B2u;
inline constexpr unsigned bss_009AB2B4 = 0x009AB2B4u;
inline constexpr unsigned bss_009AB2B6 = 0x009AB2B6u;
inline constexpr unsigned bss_009AB2B8 = 0x009AB2B8u;
inline constexpr unsigned bss_009AB2BA = 0x009AB2BAu;
inline constexpr unsigned bss_009AB2BC = 0x009AB2BCu;
inline constexpr unsigned bss_009AB2BE = 0x009AB2BEu;
inline constexpr unsigned bss_009AB2C0 = 0x009AB2C0u;
inline constexpr unsigned bss_009AB2C2 = 0x009AB2C2u;
inline constexpr unsigned bss_009AB2C4 = 0x009AB2C4u;
inline constexpr unsigned bss_009AB2C6 = 0x009AB2C6u;
inline constexpr unsigned bss_009AB2C8 = 0x009AB2C8u;
inline constexpr unsigned bss_009AB2CA = 0x009AB2CAu;
inline constexpr unsigned bss_009AB2CC = 0x009AB2CCu;
inline constexpr unsigned bss_009AB2CE = 0x009AB2CEu;
inline constexpr unsigned bss_009AB2D0 = 0x009AB2D0u;
inline constexpr unsigned bss_009AB2D2 = 0x009AB2D2u;
inline constexpr unsigned bss_009AB2D4 = 0x009AB2D4u;
inline constexpr unsigned bss_009AB2D6 = 0x009AB2D6u;
inline constexpr unsigned bss_009AB2D8 = 0x009AB2D8u;
inline constexpr unsigned bss_009AB2DA = 0x009AB2DAu;
inline constexpr unsigned bss_009AB2DC = 0x009AB2DCu;
inline constexpr unsigned bss_009AB2DE = 0x009AB2DEu;
inline constexpr unsigned bss_009AB2E0 = 0x009AB2E0u;
inline constexpr unsigned bss_009AB2E2 = 0x009AB2E2u;
inline constexpr unsigned bss_009AB2E4 = 0x009AB2E4u;
inline constexpr unsigned bss_009AB2E6 = 0x009AB2E6u;
inline constexpr unsigned bss_009AB2E8 = 0x009AB2E8u;
inline constexpr unsigned bss_009AB2EA = 0x009AB2EAu;
inline constexpr unsigned bss_009AB2EC = 0x009AB2ECu;
inline constexpr unsigned bss_009AB2EE = 0x009AB2EEu;
inline constexpr unsigned bss_009AB2F0 = 0x009AB2F0u;
inline constexpr unsigned bss_009AB2F2 = 0x009AB2F2u;
inline constexpr unsigned bss_009AB2F4 = 0x009AB2F4u;
inline constexpr unsigned bss_009AB2F6 = 0x009AB2F6u;
inline constexpr unsigned bss_009AB2F8 = 0x009AB2F8u;
inline constexpr unsigned bss_009AB2FA = 0x009AB2FAu;
inline constexpr unsigned bss_009AB2FC = 0x009AB2FCu;
inline constexpr unsigned bss_009AB2FE = 0x009AB2FEu;
inline constexpr unsigned bss_009AB300 = 0x009AB300u;
inline constexpr unsigned bss_009AB302 = 0x009AB302u;
inline constexpr unsigned bss_009AB304 = 0x009AB304u;
inline constexpr unsigned bss_009AB306 = 0x009AB306u;
inline constexpr unsigned bss_009AB308 = 0x009AB308u;
inline constexpr unsigned bss_009AB30A = 0x009AB30Au;
inline constexpr unsigned bss_009AB30C = 0x009AB30Cu;
inline constexpr unsigned bss_009AB30E = 0x009AB30Eu;
inline constexpr unsigned bss_009AB310 = 0x009AB310u;
inline constexpr unsigned bss_009AB312 = 0x009AB312u;
inline constexpr unsigned bss_009AB314 = 0x009AB314u;
inline constexpr unsigned bss_009AB316 = 0x009AB316u;
inline constexpr unsigned bss_009AB318 = 0x009AB318u;
inline constexpr unsigned bss_009AB31A = 0x009AB31Au;
inline constexpr unsigned bss_009AB31C = 0x009AB31Cu;
inline constexpr unsigned bss_009AB31E = 0x009AB31Eu;
inline constexpr unsigned bss_009AB320 = 0x009AB320u;
inline constexpr unsigned bss_009AB322 = 0x009AB322u;
inline constexpr unsigned bss_009AB324 = 0x009AB324u;
inline constexpr unsigned bss_009AB326 = 0x009AB326u;
inline constexpr unsigned bss_009AB328 = 0x009AB328u;
inline constexpr unsigned bss_009AB32A = 0x009AB32Au;
inline constexpr unsigned bss_009AB32C = 0x009AB32Cu;
inline constexpr unsigned bss_009AB32E = 0x009AB32Eu;
inline constexpr unsigned bss_009AB330 = 0x009AB330u;
inline constexpr unsigned bss_009AB332 = 0x009AB332u;
inline constexpr unsigned bss_009AB334 = 0x009AB334u;
inline constexpr unsigned bss_009AB336 = 0x009AB336u;
inline constexpr unsigned bss_009AB338 = 0x009AB338u;
inline constexpr unsigned bss_009AB33A = 0x009AB33Au;
inline constexpr unsigned bss_009AB33C = 0x009AB33Cu;
inline constexpr unsigned bss_009AB33E = 0x009AB33Eu;
inline constexpr unsigned bss_009AB340 = 0x009AB340u;
inline constexpr unsigned bss_009AB342 = 0x009AB342u;
inline constexpr unsigned bss_009AB344 = 0x009AB344u;
inline constexpr unsigned bss_009AB346 = 0x009AB346u;
inline constexpr unsigned bss_009AB348 = 0x009AB348u;
inline constexpr unsigned bss_009AB34A = 0x009AB34Au;
inline constexpr unsigned bss_009AB34C = 0x009AB34Cu;
inline constexpr unsigned bss_009AB34E = 0x009AB34Eu;
inline constexpr unsigned bss_009AB350 = 0x009AB350u;
inline constexpr unsigned bss_009AB352 = 0x009AB352u;
inline constexpr unsigned bss_009AB354 = 0x009AB354u;
inline constexpr unsigned bss_009AB356 = 0x009AB356u;
inline constexpr unsigned bss_009AB358 = 0x009AB358u;
inline constexpr unsigned bss_009AB35A = 0x009AB35Au;
inline constexpr unsigned bss_009AB35C = 0x009AB35Cu;
inline constexpr unsigned bss_009AB35E = 0x009AB35Eu;
inline constexpr unsigned bss_009AB360 = 0x009AB360u;
inline constexpr unsigned bss_009AB362 = 0x009AB362u;
inline constexpr unsigned bss_009AB364 = 0x009AB364u;
inline constexpr unsigned bss_009AB366 = 0x009AB366u;
inline constexpr unsigned bss_009AB368 = 0x009AB368u;
inline constexpr unsigned bss_009AB36A = 0x009AB36Au;
inline constexpr unsigned bss_009AB36C = 0x009AB36Cu;
inline constexpr unsigned bss_009AB36E = 0x009AB36Eu;
inline constexpr unsigned bss_009AB370 = 0x009AB370u;
inline constexpr unsigned bss_009AB372 = 0x009AB372u;
inline constexpr unsigned bss_009AB374 = 0x009AB374u;
inline constexpr unsigned bss_009AB376 = 0x009AB376u;
inline constexpr unsigned bss_009AB378 = 0x009AB378u;
inline constexpr unsigned bss_009AB37A = 0x009AB37Au;
inline constexpr unsigned bss_009AB37C = 0x009AB37Cu;
inline constexpr unsigned bss_009AB37E = 0x009AB37Eu;
inline constexpr unsigned bss_009AB380 = 0x009AB380u;
inline constexpr unsigned bss_009AB382 = 0x009AB382u;
inline constexpr unsigned bss_009AB384 = 0x009AB384u;
inline constexpr unsigned bss_009AB386 = 0x009AB386u;
inline constexpr unsigned bss_009AB388 = 0x009AB388u;
inline constexpr unsigned bss_009AB38A = 0x009AB38Au;
inline constexpr unsigned bss_009AB38C = 0x009AB38Cu;
inline constexpr unsigned bss_009AB38E = 0x009AB38Eu;
inline constexpr unsigned bss_009AB390 = 0x009AB390u;
inline constexpr unsigned bss_009AB392 = 0x009AB392u;
inline constexpr unsigned bss_009AB394 = 0x009AB394u;
inline constexpr unsigned bss_009AB396 = 0x009AB396u;
inline constexpr unsigned bss_009AB398 = 0x009AB398u;
inline constexpr unsigned bss_009AB39A = 0x009AB39Au;
inline constexpr unsigned bss_009AB39C = 0x009AB39Cu;
inline constexpr unsigned bss_009AB39E = 0x009AB39Eu;
inline constexpr unsigned bss_009AB3A0 = 0x009AB3A0u;
inline constexpr unsigned bss_009AB3A2 = 0x009AB3A2u;
inline constexpr unsigned bss_009AB3A4 = 0x009AB3A4u;
inline constexpr unsigned bss_009AB3A6 = 0x009AB3A6u;
inline constexpr unsigned bss_009AB3A8 = 0x009AB3A8u;
inline constexpr unsigned bss_009AB3AA = 0x009AB3AAu;
inline constexpr unsigned bss_009AB3AC = 0x009AB3ACu;
inline constexpr unsigned bss_009AB3AE = 0x009AB3AEu;
inline constexpr unsigned bss_009AB3B0 = 0x009AB3B0u;
inline constexpr unsigned bss_009AB3B2 = 0x009AB3B2u;
inline constexpr unsigned bss_009AB3B4 = 0x009AB3B4u;
inline constexpr unsigned bss_009AB3B6 = 0x009AB3B6u;
inline constexpr unsigned bss_009AB3B8 = 0x009AB3B8u;
inline constexpr unsigned bss_009AB3BA = 0x009AB3BAu;
inline constexpr unsigned bss_009AB3BC = 0x009AB3BCu;
inline constexpr unsigned bss_009AB3BE = 0x009AB3BEu;
inline constexpr unsigned bss_009AB3C0 = 0x009AB3C0u;
inline constexpr unsigned bss_009AB3C2 = 0x009AB3C2u;
inline constexpr unsigned bss_009AB3C4 = 0x009AB3C4u;
inline constexpr unsigned bss_009AB3C6 = 0x009AB3C6u;
inline constexpr unsigned bss_009AB3C8 = 0x009AB3C8u;
inline constexpr unsigned bss_009AB3CA = 0x009AB3CAu;
inline constexpr unsigned bss_009AB3CC = 0x009AB3CCu;
inline constexpr unsigned bss_009AB3CE = 0x009AB3CEu;
inline constexpr unsigned bss_009AB3D0 = 0x009AB3D0u;
inline constexpr unsigned bss_009AB3D2 = 0x009AB3D2u;
inline constexpr unsigned bss_009AB3D4 = 0x009AB3D4u;
inline constexpr unsigned bss_009AB3D6 = 0x009AB3D6u;
inline constexpr unsigned bss_009AB3D8 = 0x009AB3D8u;
inline constexpr unsigned bss_009AB3DA = 0x009AB3DAu;
inline constexpr unsigned bss_009AB3DC = 0x009AB3DCu;
inline constexpr unsigned bss_009AB3DE = 0x009AB3DEu;
inline constexpr unsigned bss_009AB3E0 = 0x009AB3E0u;
inline constexpr unsigned bss_009AB3E2 = 0x009AB3E2u;
inline constexpr unsigned bss_009AB3E4 = 0x009AB3E4u;
inline constexpr unsigned bss_009AB3E6 = 0x009AB3E6u;
inline constexpr unsigned bss_009AB3E8 = 0x009AB3E8u;
inline constexpr unsigned bss_009AB3EA = 0x009AB3EAu;
inline constexpr unsigned bss_009AB3EC = 0x009AB3ECu;
inline constexpr unsigned bss_009AB3EE = 0x009AB3EEu;
inline constexpr unsigned bss_009AB3F0 = 0x009AB3F0u;
inline constexpr unsigned bss_009AB3F2 = 0x009AB3F2u;
inline constexpr unsigned bss_009AB3F4 = 0x009AB3F4u;
inline constexpr unsigned bss_009AB3F6 = 0x009AB3F6u;
inline constexpr unsigned bss_009AB3F8 = 0x009AB3F8u;
inline constexpr unsigned bss_009AB3FA = 0x009AB3FAu;
inline constexpr unsigned bss_009AB3FC = 0x009AB3FCu;
inline constexpr unsigned bss_009AB3FE = 0x009AB3FEu;
inline constexpr unsigned bss_009AB400 = 0x009AB400u;
inline constexpr unsigned bss_009AB402 = 0x009AB402u;
inline constexpr unsigned bss_009AB404 = 0x009AB404u;
inline constexpr unsigned bss_009AB406 = 0x009AB406u;
inline constexpr unsigned bss_009AB408 = 0x009AB408u;
inline constexpr unsigned bss_009AB40A = 0x009AB40Au;
inline constexpr unsigned bss_009AB40C = 0x009AB40Cu;
inline constexpr unsigned bss_009AB40E = 0x009AB40Eu;
inline constexpr unsigned bss_009AB410 = 0x009AB410u;
inline constexpr unsigned bss_009AB412 = 0x009AB412u;
inline constexpr unsigned bss_009AB414 = 0x009AB414u;
inline constexpr unsigned bss_009AB416 = 0x009AB416u;
inline constexpr unsigned bss_009AB418 = 0x009AB418u;
inline constexpr unsigned bss_009AB41A = 0x009AB41Au;
inline constexpr unsigned bss_009AB41C = 0x009AB41Cu;
inline constexpr unsigned bss_009AB41E = 0x009AB41Eu;
inline constexpr unsigned bss_009AB420 = 0x009AB420u;
inline constexpr unsigned bss_009AB422 = 0x009AB422u;
inline constexpr unsigned bss_009AB424 = 0x009AB424u;
inline constexpr unsigned bss_009AB426 = 0x009AB426u;
inline constexpr unsigned bss_009AB428 = 0x009AB428u;
inline constexpr unsigned bss_009AB42A = 0x009AB42Au;
inline constexpr unsigned bss_009AB42C = 0x009AB42Cu;
inline constexpr unsigned bss_009AB42E = 0x009AB42Eu;
inline constexpr unsigned bss_009AB430 = 0x009AB430u;
inline constexpr unsigned bss_009AB432 = 0x009AB432u;
inline constexpr unsigned bss_009AB434 = 0x009AB434u;
inline constexpr unsigned bss_009AB436 = 0x009AB436u;
inline constexpr unsigned bss_009AB438 = 0x009AB438u;
inline constexpr unsigned bss_009AB43A = 0x009AB43Au;
inline constexpr unsigned bss_009AB43C = 0x009AB43Cu;
inline constexpr unsigned bss_009AB43E = 0x009AB43Eu;
inline constexpr unsigned bss_009AB440 = 0x009AB440u;
inline constexpr unsigned bss_009AB442 = 0x009AB442u;
inline constexpr unsigned bss_009AB444 = 0x009AB444u;
inline constexpr unsigned bss_009AB446 = 0x009AB446u;
inline constexpr unsigned bss_009AB448 = 0x009AB448u;
inline constexpr unsigned bss_009AB44A = 0x009AB44Au;
inline constexpr unsigned bss_009AB44C = 0x009AB44Cu;
inline constexpr unsigned bss_009AB44E = 0x009AB44Eu;
inline constexpr unsigned bss_009AB450 = 0x009AB450u;
inline constexpr unsigned bss_009AB452 = 0x009AB452u;
inline constexpr unsigned bss_009AB454 = 0x009AB454u;
inline constexpr unsigned bss_009AB456 = 0x009AB456u;
inline constexpr unsigned bss_009AB458 = 0x009AB458u;
inline constexpr unsigned bss_009AB45A = 0x009AB45Au;
inline constexpr unsigned bss_009AB45C = 0x009AB45Cu;
inline constexpr unsigned bss_009AB45E = 0x009AB45Eu;
inline constexpr unsigned bss_009AB460 = 0x009AB460u;
inline constexpr unsigned bss_009AB462 = 0x009AB462u;
inline constexpr unsigned bss_009AB464 = 0x009AB464u;
inline constexpr unsigned bss_009AB466 = 0x009AB466u;
inline constexpr unsigned bss_009AB468 = 0x009AB468u;
inline constexpr unsigned bss_009AB46A = 0x009AB46Au;
inline constexpr unsigned bss_009AB46C = 0x009AB46Cu;
inline constexpr unsigned bss_009AB46E = 0x009AB46Eu;
inline constexpr unsigned bss_009AB474 = 0x009AB474u;
inline constexpr unsigned bss_009AB476 = 0x009AB476u;
inline constexpr unsigned bss_009AB478 = 0x009AB478u;
inline constexpr unsigned bss_009AB47A = 0x009AB47Au;
inline constexpr unsigned bss_009AB47C = 0x009AB47Cu;
inline constexpr unsigned bss_009AB47E = 0x009AB47Eu;
inline constexpr unsigned bss_009AB480 = 0x009AB480u;
inline constexpr unsigned bss_009AB482 = 0x009AB482u;
inline constexpr unsigned bss_009AB484 = 0x009AB484u;
inline constexpr unsigned bss_009AB486 = 0x009AB486u;
inline constexpr unsigned bss_009AB488 = 0x009AB488u;
inline constexpr unsigned bss_009AB48A = 0x009AB48Au;
inline constexpr unsigned bss_009AB48C = 0x009AB48Cu;
inline constexpr unsigned bss_009AB48E = 0x009AB48Eu;
inline constexpr unsigned bss_009AB490 = 0x009AB490u;
inline constexpr unsigned bss_009AB492 = 0x009AB492u;
inline constexpr unsigned bss_009AB494 = 0x009AB494u;
inline constexpr unsigned bss_009AB496 = 0x009AB496u;
inline constexpr unsigned bss_009AB498 = 0x009AB498u;
inline constexpr unsigned bss_009AB49A = 0x009AB49Au;
inline constexpr unsigned bss_009AB49C = 0x009AB49Cu;
inline constexpr unsigned bss_009AB49E = 0x009AB49Eu;
inline constexpr unsigned bss_009AB4A0 = 0x009AB4A0u;
inline constexpr unsigned bss_009AB4A2 = 0x009AB4A2u;
inline constexpr unsigned bss_009AB4A4 = 0x009AB4A4u;
inline constexpr unsigned bss_009AB4A6 = 0x009AB4A6u;
inline constexpr unsigned bss_009AB4A8 = 0x009AB4A8u;
inline constexpr unsigned bss_009AB4AA = 0x009AB4AAu;
inline constexpr unsigned bss_009AB4AC = 0x009AB4ACu;
inline constexpr unsigned bss_009AB4AE = 0x009AB4AEu;
inline constexpr unsigned bss_009AB4B0 = 0x009AB4B0u;
inline constexpr unsigned bss_009AB4B2 = 0x009AB4B2u;
inline constexpr unsigned bss_009AB4B4 = 0x009AB4B4u;
inline constexpr unsigned bss_009AB4B6 = 0x009AB4B6u;
inline constexpr unsigned bss_009AB4B8 = 0x009AB4B8u;
inline constexpr unsigned bss_009AB4BA = 0x009AB4BAu;
inline constexpr unsigned bss_009AB4BC = 0x009AB4BCu;
inline constexpr unsigned bss_009AB4BE = 0x009AB4BEu;
inline constexpr unsigned bss_009AB4C0 = 0x009AB4C0u;
inline constexpr unsigned bss_009AB4C2 = 0x009AB4C2u;
inline constexpr unsigned bss_009AB4C4 = 0x009AB4C4u;
inline constexpr unsigned bss_009AB4C6 = 0x009AB4C6u;
inline constexpr unsigned bss_009AB4C8 = 0x009AB4C8u;
inline constexpr unsigned bss_009AB4CA = 0x009AB4CAu;
inline constexpr unsigned bss_009AB4CC = 0x009AB4CCu;
inline constexpr unsigned bss_009AB4CE = 0x009AB4CEu;
inline constexpr unsigned bss_009AB4D0 = 0x009AB4D0u;
inline constexpr unsigned bss_009AB4D2 = 0x009AB4D2u;
inline constexpr unsigned bss_009AB4D4 = 0x009AB4D4u;
inline constexpr unsigned bss_009AB4D6 = 0x009AB4D6u;
inline constexpr unsigned bss_009AB4D8 = 0x009AB4D8u;
inline constexpr unsigned bss_009AB4DA = 0x009AB4DAu;
inline constexpr unsigned bss_009AB4DC = 0x009AB4DCu;
inline constexpr unsigned bss_009AB4DE = 0x009AB4DEu;
inline constexpr unsigned bss_009AB4E0 = 0x009AB4E0u;
inline constexpr unsigned bss_009AB4E2 = 0x009AB4E2u;
inline constexpr unsigned bss_009AB4E4 = 0x009AB4E4u;
inline constexpr unsigned bss_009AB4E6 = 0x009AB4E6u;
inline constexpr unsigned bss_009AB4E8 = 0x009AB4E8u;
inline constexpr unsigned bss_009AB4EA = 0x009AB4EAu;
inline constexpr unsigned bss_009AB4EC = 0x009AB4ECu;
inline constexpr unsigned bss_009AB4EE = 0x009AB4EEu;
inline constexpr unsigned bss_009AB4F0 = 0x009AB4F0u;
inline constexpr unsigned bss_009AB4F2 = 0x009AB4F2u;
inline constexpr unsigned bss_009AB4F4 = 0x009AB4F4u;
inline constexpr unsigned bss_009AB4F6 = 0x009AB4F6u;
inline constexpr unsigned bss_009AB4F8 = 0x009AB4F8u;
inline constexpr unsigned bss_009AB4FA = 0x009AB4FAu;
inline constexpr unsigned bss_009AB4FC = 0x009AB4FCu;
inline constexpr unsigned bss_009AB4FE = 0x009AB4FEu;
inline constexpr unsigned bss_009AB500 = 0x009AB500u;
inline constexpr unsigned bss_009AB502 = 0x009AB502u;
inline constexpr unsigned bss_009AB504 = 0x009AB504u;
inline constexpr unsigned bss_009AB506 = 0x009AB506u;
inline constexpr unsigned bss_009AB508 = 0x009AB508u;
inline constexpr unsigned bss_009AB50A = 0x009AB50Au;
inline constexpr unsigned bss_009AB50C = 0x009AB50Cu;
inline constexpr unsigned bss_009AB50E = 0x009AB50Eu;
inline constexpr unsigned bss_009AB510 = 0x009AB510u;
inline constexpr unsigned bss_009AB512 = 0x009AB512u;
inline constexpr unsigned bss_009AB514 = 0x009AB514u;
inline constexpr unsigned bss_009AB516 = 0x009AB516u;
inline constexpr unsigned bss_009AB518 = 0x009AB518u;
inline constexpr unsigned bss_009AB51A = 0x009AB51Au;
inline constexpr unsigned bss_009AB51C = 0x009AB51Cu;
inline constexpr unsigned bss_009AB51E = 0x009AB51Eu;
inline constexpr unsigned bss_009AB520 = 0x009AB520u;
inline constexpr unsigned bss_009AB522 = 0x009AB522u;
inline constexpr unsigned bss_009AB524 = 0x009AB524u;
inline constexpr unsigned bss_009AB526 = 0x009AB526u;
inline constexpr unsigned bss_009AB528 = 0x009AB528u;
inline constexpr unsigned bss_009AB52A = 0x009AB52Au;
inline constexpr unsigned bss_009AB52C = 0x009AB52Cu;
inline constexpr unsigned bss_009AB52E = 0x009AB52Eu;
inline constexpr unsigned bss_009AB530 = 0x009AB530u;
inline constexpr unsigned bss_009AB532 = 0x009AB532u;
inline constexpr unsigned bss_009AB534 = 0x009AB534u;
inline constexpr unsigned bss_009AB536 = 0x009AB536u;
inline constexpr unsigned bss_009AB538 = 0x009AB538u;
inline constexpr unsigned bss_009AB53A = 0x009AB53Au;
inline constexpr unsigned bss_009AB53C = 0x009AB53Cu;
inline constexpr unsigned bss_009AB53E = 0x009AB53Eu;
inline constexpr unsigned bss_009AB540 = 0x009AB540u;
inline constexpr unsigned bss_009AB542 = 0x009AB542u;
inline constexpr unsigned bss_009AB544 = 0x009AB544u;
inline constexpr unsigned bss_009AB546 = 0x009AB546u;
inline constexpr unsigned bss_009AB548 = 0x009AB548u;
inline constexpr unsigned bss_009AB54A = 0x009AB54Au;
inline constexpr unsigned bss_009AB54C = 0x009AB54Cu;
inline constexpr unsigned bss_009AB54E = 0x009AB54Eu;
inline constexpr unsigned bss_009AB550 = 0x009AB550u;
inline constexpr unsigned bss_009AB552 = 0x009AB552u;
inline constexpr unsigned bss_009AB554 = 0x009AB554u;
inline constexpr unsigned bss_009AB556 = 0x009AB556u;
inline constexpr unsigned bss_009AB558 = 0x009AB558u;
inline constexpr unsigned bss_009AB55A = 0x009AB55Au;
inline constexpr unsigned bss_009AB55C = 0x009AB55Cu;
inline constexpr unsigned bss_009AB55E = 0x009AB55Eu;
inline constexpr unsigned bss_009AB560 = 0x009AB560u;
inline constexpr unsigned bss_009AB562 = 0x009AB562u;
inline constexpr unsigned bss_009AB564 = 0x009AB564u;
inline constexpr unsigned bss_009AB566 = 0x009AB566u;
inline constexpr unsigned bss_009AB568 = 0x009AB568u;
inline constexpr unsigned bss_009AB56A = 0x009AB56Au;
inline constexpr unsigned bss_009AB56C = 0x009AB56Cu;
inline constexpr unsigned bss_009AB56E = 0x009AB56Eu;
inline constexpr unsigned bss_009AB570 = 0x009AB570u;
inline constexpr unsigned bss_009AB572 = 0x009AB572u;
inline constexpr unsigned bss_009AB574 = 0x009AB574u;
inline constexpr unsigned bss_009AB576 = 0x009AB576u;
inline constexpr unsigned bss_009AB578 = 0x009AB578u;
inline constexpr unsigned bss_009AB57A = 0x009AB57Au;
inline constexpr unsigned bss_009AB57C = 0x009AB57Cu;
inline constexpr unsigned bss_009AB57E = 0x009AB57Eu;
inline constexpr unsigned bss_009AB580 = 0x009AB580u;
inline constexpr unsigned bss_009AB582 = 0x009AB582u;
inline constexpr unsigned bss_009AB584 = 0x009AB584u;
inline constexpr unsigned bss_009AB586 = 0x009AB586u;
inline constexpr unsigned bss_009AB588 = 0x009AB588u;
inline constexpr unsigned bss_009AB58A = 0x009AB58Au;
inline constexpr unsigned bss_009AB58C = 0x009AB58Cu;
inline constexpr unsigned bss_009AB58E = 0x009AB58Eu;
inline constexpr unsigned bss_009AB590 = 0x009AB590u;
inline constexpr unsigned bss_009AB592 = 0x009AB592u;
inline constexpr unsigned bss_009AB594 = 0x009AB594u;
inline constexpr unsigned bss_009AB596 = 0x009AB596u;
inline constexpr unsigned bss_009AB598 = 0x009AB598u;
inline constexpr unsigned bss_009AB59A = 0x009AB59Au;
inline constexpr unsigned bss_009AB59C = 0x009AB59Cu;
inline constexpr unsigned bss_009AB59E = 0x009AB59Eu;
inline constexpr unsigned bss_009AB5A0 = 0x009AB5A0u;
inline constexpr unsigned bss_009AB5A2 = 0x009AB5A2u;
inline constexpr unsigned bss_009AB5A4 = 0x009AB5A4u;
inline constexpr unsigned bss_009AB5A6 = 0x009AB5A6u;
inline constexpr unsigned bss_009AB5A8 = 0x009AB5A8u;
inline constexpr unsigned bss_009AB5AA = 0x009AB5AAu;
inline constexpr unsigned bss_009AB5AC = 0x009AB5ACu;
inline constexpr unsigned bss_009AB5AE = 0x009AB5AEu;
inline constexpr unsigned bss_009AB5B0 = 0x009AB5B0u;
inline constexpr unsigned bss_009AB5B2 = 0x009AB5B2u;
inline constexpr unsigned bss_009AB5B4 = 0x009AB5B4u;
inline constexpr unsigned bss_009AB5B6 = 0x009AB5B6u;
inline constexpr unsigned bss_009AB5B8 = 0x009AB5B8u;
inline constexpr unsigned bss_009AB5BA = 0x009AB5BAu;
inline constexpr unsigned bss_009AB5BC = 0x009AB5BCu;
inline constexpr unsigned bss_009AB5BE = 0x009AB5BEu;
inline constexpr unsigned bss_009AB5C0 = 0x009AB5C0u;
inline constexpr unsigned bss_009AB5C2 = 0x009AB5C2u;
inline constexpr unsigned bss_009AB5C4 = 0x009AB5C4u;
inline constexpr unsigned bss_009AB5C6 = 0x009AB5C6u;
inline constexpr unsigned bss_009AB5C8 = 0x009AB5C8u;
inline constexpr unsigned bss_009AB5CA = 0x009AB5CAu;
inline constexpr unsigned bss_009AB5CC = 0x009AB5CCu;
inline constexpr unsigned bss_009AB5CE = 0x009AB5CEu;
inline constexpr unsigned bss_009AB5D0 = 0x009AB5D0u;
inline constexpr unsigned bss_009AB5D2 = 0x009AB5D2u;
inline constexpr unsigned bss_009AB5D4 = 0x009AB5D4u;
inline constexpr unsigned bss_009AB5D6 = 0x009AB5D6u;
inline constexpr unsigned bss_009AB5D8 = 0x009AB5D8u;
inline constexpr unsigned bss_009AB5DA = 0x009AB5DAu;
inline constexpr unsigned bss_009AB5DC = 0x009AB5DCu;
inline constexpr unsigned bss_009AB5DE = 0x009AB5DEu;
inline constexpr unsigned bss_009AB5E0 = 0x009AB5E0u;
inline constexpr unsigned bss_009AB5E2 = 0x009AB5E2u;
inline constexpr unsigned bss_009AB5E4 = 0x009AB5E4u;
inline constexpr unsigned bss_009AB5E6 = 0x009AB5E6u;
inline constexpr unsigned bss_009AB5E8 = 0x009AB5E8u;
inline constexpr unsigned bss_009AB5EA = 0x009AB5EAu;
inline constexpr unsigned bss_009AB5EC = 0x009AB5ECu;
inline constexpr unsigned bss_009AB5EE = 0x009AB5EEu;
inline constexpr unsigned bss_009AB5F0 = 0x009AB5F0u;
inline constexpr unsigned bss_009AB5F2 = 0x009AB5F2u;
inline constexpr unsigned bss_009AB5F4 = 0x009AB5F4u;
inline constexpr unsigned bss_009AB5F6 = 0x009AB5F6u;
inline constexpr unsigned bss_009AB5F8 = 0x009AB5F8u;
inline constexpr unsigned bss_009AB5FA = 0x009AB5FAu;
inline constexpr unsigned bss_009AB5FC = 0x009AB5FCu;
inline constexpr unsigned bss_009AB5FE = 0x009AB5FEu;
inline constexpr unsigned bss_009AB600 = 0x009AB600u;
inline constexpr unsigned bss_009AB602 = 0x009AB602u;
inline constexpr unsigned bss_009AB604 = 0x009AB604u;
inline constexpr unsigned bss_009AB606 = 0x009AB606u;
inline constexpr unsigned bss_009AB608 = 0x009AB608u;
inline constexpr unsigned bss_009AB60A = 0x009AB60Au;
inline constexpr unsigned bss_009AB60C = 0x009AB60Cu;
inline constexpr unsigned bss_009AB60E = 0x009AB60Eu;
inline constexpr unsigned bss_009AB610 = 0x009AB610u;
inline constexpr unsigned bss_009AB612 = 0x009AB612u;
inline constexpr unsigned bss_009AB614 = 0x009AB614u;
inline constexpr unsigned bss_009AB616 = 0x009AB616u;
inline constexpr unsigned bss_009AB618 = 0x009AB618u;
inline constexpr unsigned bss_009AB61A = 0x009AB61Au;
inline constexpr unsigned bss_009AB61C = 0x009AB61Cu;
inline constexpr unsigned bss_009AB61E = 0x009AB61Eu;
inline constexpr unsigned bss_009AB620 = 0x009AB620u;
inline constexpr unsigned bss_009AB622 = 0x009AB622u;
inline constexpr unsigned bss_009AB624 = 0x009AB624u;
inline constexpr unsigned bss_009AB626 = 0x009AB626u;
inline constexpr unsigned bss_009AB628 = 0x009AB628u;
inline constexpr unsigned bss_009AB62A = 0x009AB62Au;
inline constexpr unsigned bss_009AB62C = 0x009AB62Cu;
inline constexpr unsigned bss_009AB62E = 0x009AB62Eu;
inline constexpr unsigned bss_009AB630 = 0x009AB630u;
inline constexpr unsigned bss_009AB632 = 0x009AB632u;
inline constexpr unsigned bss_009AB634 = 0x009AB634u;
inline constexpr unsigned bss_009AB636 = 0x009AB636u;
inline constexpr unsigned bss_009AB638 = 0x009AB638u;
inline constexpr unsigned bss_009AB63A = 0x009AB63Au;
inline constexpr unsigned bss_009AB63C = 0x009AB63Cu;
inline constexpr unsigned bss_009AB63E = 0x009AB63Eu;
inline constexpr unsigned bss_009AB640 = 0x009AB640u;
inline constexpr unsigned bss_009AB642 = 0x009AB642u;
inline constexpr unsigned bss_009AB644 = 0x009AB644u;
inline constexpr unsigned bss_009AB646 = 0x009AB646u;
inline constexpr unsigned bss_009AB648 = 0x009AB648u;
inline constexpr unsigned bss_009AB64A = 0x009AB64Au;
inline constexpr unsigned bss_009AB64C = 0x009AB64Cu;
inline constexpr unsigned bss_009AB64E = 0x009AB64Eu;
inline constexpr unsigned bss_009AB650 = 0x009AB650u;
inline constexpr unsigned bss_009AB652 = 0x009AB652u;
inline constexpr unsigned bss_009AB654 = 0x009AB654u;
inline constexpr unsigned bss_009AB656 = 0x009AB656u;
inline constexpr unsigned bss_009AB658 = 0x009AB658u;
inline constexpr unsigned bss_009AB65A = 0x009AB65Au;
inline constexpr unsigned bss_009AB65C = 0x009AB65Cu;
inline constexpr unsigned bss_009AB65E = 0x009AB65Eu;
inline constexpr unsigned bss_009AB660 = 0x009AB660u;
inline constexpr unsigned bss_009AB662 = 0x009AB662u;
inline constexpr unsigned bss_009AB664 = 0x009AB664u;
inline constexpr unsigned bss_009AB666 = 0x009AB666u;
inline constexpr unsigned bss_009AB668 = 0x009AB668u;
inline constexpr unsigned bss_009AB66A = 0x009AB66Au;
inline constexpr unsigned bss_009AB66C = 0x009AB66Cu;
inline constexpr unsigned bss_009AB66E = 0x009AB66Eu;
inline constexpr unsigned bss_009AB670 = 0x009AB670u;
inline constexpr unsigned bss_009AB672 = 0x009AB672u;
inline constexpr unsigned bss_009B0988 = 0x009B0988u;
inline constexpr unsigned bss_009B4128 = 0x009B4128u;
inline constexpr unsigned bss_009B4170 = 0x009B4170u;
inline constexpr unsigned bss_009B4178 = 0x009B4178u;
inline constexpr unsigned bss_009B4180 = 0x009B4180u;
}  // namespace at

}  // namespace nfs::copy
