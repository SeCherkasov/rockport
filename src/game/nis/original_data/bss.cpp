// Zero-filled .data: nis.
//
// The original's zero-filled tail of .data, one definition per object of the `make
// globals` map, at the place the linker gives it: every object is in its
// own subsection `.obss$0x<address>`, which cmake/win32_layout.ld
// concatenates sorted by name, that is by the original's address, each
// aligned to four as the original laid them out. The symbol is the
// object's label: `nfs_data_N` resolves to it (tools/nfsre/datanames.py),
// and `make datasrc` compares the built executable with the original image
// object by object, a pointer by what it points at. `field_XX` has a type
// the original's own reads prove (tools/nfsre/datatypes.py); `unk_XX` is a
// word or byte nothing proves a type for. Only the self-boot executable
// builds this file: the ASI module reads the same bytes inside speed.exe.

#define NFS_COPY_DEFINITIONS
#include "game/nis/original_data/nis_road_noise_gate.h"
#include "game/nis/original_data/objects.h"
#include "game/nis/registry.h"

namespace nfs::copy {

NFS_COPY_BSS(0x009B09B0)
constinit uint32_t NFS_COPY_NAME(nisRoadNoiseGate) = {};
NFS_COPY_ALIAS(bss_009B09B0, nisRoadNoiseGate, 0);

}  // namespace nfs::copy

namespace nfs::nis {
NFS_COPY_BSS(0x00913F30)
SequenceEntryArray sequenceEntries = {};
}

NFS_COPY_ALIAS(bss_00913F30, nisSequenceEntries, 0x0);
NFS_COPY_ALIAS(bss_00913F34, nisSequenceEntries, 0x4);
NFS_COPY_ALIAS(bss_00913F38, nisSequenceEntries, 0x8);
NFS_COPY_ALIAS(bss_00913F3C, nisSequenceEntries, 0xc);
NFS_COPY_ALIAS(bss_00913F40, nisSequenceEntries, 0x10);
NFS_COPY_ALIAS(bss_00913F44, nisSequenceEntries, 0x14);
NFS_COPY_ALIAS(bss_00913F48, nisSequenceEntries, 0x18);
NFS_COPY_ALIAS(bss_00913F4C, nisSequenceEntries, 0x1c);
NFS_COPY_ALIAS(bss_00913F50, nisSequenceEntries, 0x20);
NFS_COPY_ALIAS(bss_00913F54, nisSequenceEntries, 0x24);
NFS_COPY_ALIAS(bss_00913F58, nisSequenceEntries, 0x28);
NFS_COPY_ALIAS(bss_00913F5C, nisSequenceEntries, 0x2c);
NFS_COPY_ALIAS(bss_00913F60, nisSequenceEntries, 0x30);
NFS_COPY_ALIAS(bss_00913F64, nisSequenceEntries, 0x34);
NFS_COPY_ALIAS(bss_00913F68, nisSequenceEntries, 0x38);
NFS_COPY_ALIAS(bss_00913F6C, nisSequenceEntries, 0x3c);
NFS_COPY_ALIAS(bss_00913F70, nisSequenceEntries, 0x40);
NFS_COPY_ALIAS(bss_00913F74, nisSequenceEntries, 0x44);
NFS_COPY_ALIAS(bss_00913F78, nisSequenceEntries, 0x48);
NFS_COPY_ALIAS(bss_00913F7C, nisSequenceEntries, 0x4c);
NFS_COPY_ALIAS(bss_00913F80, nisSequenceEntries, 0x50);
NFS_COPY_ALIAS(bss_00913F84, nisSequenceEntries, 0x54);
NFS_COPY_ALIAS(bss_00913F88, nisSequenceEntries, 0x58);
NFS_COPY_ALIAS(bss_00913F8C, nisSequenceEntries, 0x5c);
NFS_COPY_ALIAS(bss_00913F90, nisSequenceEntries, 0x60);
NFS_COPY_ALIAS(bss_00913F94, nisSequenceEntries, 0x64);
NFS_COPY_ALIAS(bss_00913F98, nisSequenceEntries, 0x68);
NFS_COPY_ALIAS(bss_00913F9C, nisSequenceEntries, 0x6c);
NFS_COPY_ALIAS(bss_00913FA0, nisSequenceEntries, 0x70);
NFS_COPY_ALIAS(bss_00913FA4, nisSequenceEntries, 0x74);
NFS_COPY_ALIAS(bss_00913FA8, nisSequenceEntries, 0x78);
NFS_COPY_ALIAS(bss_00913FAC, nisSequenceEntries, 0x7c);
NFS_COPY_ALIAS(bss_00913FB0, nisSequenceEntries, 0x80);
NFS_COPY_ALIAS(bss_00913FB4, nisSequenceEntries, 0x84);
NFS_COPY_ALIAS(bss_00913FB8, nisSequenceEntries, 0x88);
NFS_COPY_ALIAS(bss_00913FBC, nisSequenceEntries, 0x8c);
NFS_COPY_ALIAS(bss_00913FC0, nisSequenceEntries, 0x90);
NFS_COPY_ALIAS(bss_00913FC4, nisSequenceEntries, 0x94);
NFS_COPY_ALIAS(bss_00913FC8, nisSequenceEntries, 0x98);
NFS_COPY_ALIAS(bss_00913FCC, nisSequenceEntries, 0x9c);
NFS_COPY_ALIAS(bss_00913FD0, nisSequenceEntries, 0xa0);
NFS_COPY_ALIAS(bss_00913FD4, nisSequenceEntries, 0xa4);
NFS_COPY_ALIAS(bss_00913FD8, nisSequenceEntries, 0xa8);
NFS_COPY_ALIAS(bss_00913FDC, nisSequenceEntries, 0xac);
NFS_COPY_ALIAS(bss_00913FE0, nisSequenceEntries, 0xb0);
NFS_COPY_ALIAS(bss_00913FE4, nisSequenceEntries, 0xb4);
NFS_COPY_ALIAS(bss_00913FE8, nisSequenceEntries, 0xb8);
NFS_COPY_ALIAS(bss_00913FEC, nisSequenceEntries, 0xbc);
NFS_COPY_ALIAS(bss_00913FF0, nisSequenceEntries, 0xc0);
NFS_COPY_ALIAS(bss_00913FF4, nisSequenceEntries, 0xc4);
NFS_COPY_ALIAS(bss_00913FF8, nisSequenceEntries, 0xc8);
NFS_COPY_ALIAS(bss_00913FFC, nisSequenceEntries, 0xcc);
NFS_COPY_ALIAS(bss_00914000, nisSequenceEntries, 0xd0);
NFS_COPY_ALIAS(bss_00914004, nisSequenceEntries, 0xd4);
NFS_COPY_ALIAS(bss_00914008, nisSequenceEntries, 0xd8);
NFS_COPY_ALIAS(bss_0091400C, nisSequenceEntries, 0xdc);
NFS_COPY_ALIAS(bss_00914010, nisSequenceEntries, 0xe0);
NFS_COPY_ALIAS(bss_00914014, nisSequenceEntries, 0xe4);
NFS_COPY_ALIAS(bss_00914018, nisSequenceEntries, 0xe8);
NFS_COPY_ALIAS(bss_0091401C, nisSequenceEntries, 0xec);
NFS_COPY_ALIAS(bss_00914020, nisSequenceEntries, 0xf0);
NFS_COPY_ALIAS(bss_00914024, nisSequenceEntries, 0xf4);
NFS_COPY_ALIAS(bss_00914028, nisSequenceEntries, 0xf8);
NFS_COPY_ALIAS(bss_0091402C, nisSequenceEntries, 0xfc);
NFS_COPY_ALIAS(bss_00914030, nisSequenceEntries, 0x100);
NFS_COPY_ALIAS(bss_00914034, nisSequenceEntries, 0x104);
NFS_COPY_ALIAS(bss_00914038, nisSequenceEntries, 0x108);
NFS_COPY_ALIAS(bss_0091403C, nisSequenceEntries, 0x10c);
NFS_COPY_ALIAS(bss_00914040, nisSequenceEntries, 0x110);
NFS_COPY_ALIAS(bss_00914044, nisSequenceEntries, 0x114);
NFS_COPY_ALIAS(bss_00914048, nisSequenceEntries, 0x118);
NFS_COPY_ALIAS(bss_0091404C, nisSequenceEntries, 0x11c);
NFS_COPY_ALIAS(bss_00914050, nisSequenceEntries, 0x120);
NFS_COPY_ALIAS(bss_00914054, nisSequenceEntries, 0x124);
NFS_COPY_ALIAS(bss_00914058, nisSequenceEntries, 0x128);
NFS_COPY_ALIAS(bss_0091405C, nisSequenceEntries, 0x12c);
NFS_COPY_ALIAS(bss_00914060, nisSequenceEntries, 0x130);
NFS_COPY_ALIAS(bss_00914064, nisSequenceEntries, 0x134);
NFS_COPY_ALIAS(bss_00914068, nisSequenceEntries, 0x138);
NFS_COPY_ALIAS(bss_0091406C, nisSequenceEntries, 0x13c);
NFS_COPY_ALIAS(bss_00914070, nisSequenceEntries, 0x140);
NFS_COPY_ALIAS(bss_00914074, nisSequenceEntries, 0x144);
NFS_COPY_ALIAS(bss_00914078, nisSequenceEntries, 0x148);
NFS_COPY_ALIAS(bss_0091407C, nisSequenceEntries, 0x14c);
NFS_COPY_ALIAS(bss_00914080, nisSequenceEntries, 0x150);
NFS_COPY_ALIAS(bss_00914084, nisSequenceEntries, 0x154);
NFS_COPY_ALIAS(bss_00914088, nisSequenceEntries, 0x158);
NFS_COPY_ALIAS(bss_0091408C, nisSequenceEntries, 0x15c);
NFS_COPY_ALIAS(bss_00914090, nisSequenceEntries, 0x160);
NFS_COPY_ALIAS(bss_00914094, nisSequenceEntries, 0x164);
NFS_COPY_ALIAS(bss_00914098, nisSequenceEntries, 0x168);
NFS_COPY_ALIAS(bss_0091409C, nisSequenceEntries, 0x16c);
NFS_COPY_ALIAS(bss_009140A0, nisSequenceEntries, 0x170);
NFS_COPY_ALIAS(bss_009140A4, nisSequenceEntries, 0x174);
NFS_COPY_ALIAS(bss_009140A8, nisSequenceEntries, 0x178);
NFS_COPY_ALIAS(bss_009140AC, nisSequenceEntries, 0x17c);
NFS_COPY_ALIAS(bss_009140B0, nisSequenceEntries, 0x180);
NFS_COPY_ALIAS(bss_009140B4, nisSequenceEntries, 0x184);
NFS_COPY_ALIAS(bss_009140B8, nisSequenceEntries, 0x188);
NFS_COPY_ALIAS(bss_009140BC, nisSequenceEntries, 0x18c);
NFS_COPY_ALIAS(bss_009140C0, nisSequenceEntries, 0x190);
NFS_COPY_ALIAS(bss_009140C4, nisSequenceEntries, 0x194);
NFS_COPY_ALIAS(bss_009140C8, nisSequenceEntries, 0x198);
NFS_COPY_ALIAS(bss_009140CC, nisSequenceEntries, 0x19c);
NFS_COPY_ALIAS(bss_009140D0, nisSequenceEntries, 0x1a0);
NFS_COPY_ALIAS(bss_009140D4, nisSequenceEntries, 0x1a4);
NFS_COPY_ALIAS(bss_009140D8, nisSequenceEntries, 0x1a8);
NFS_COPY_ALIAS(bss_009140DC, nisSequenceEntries, 0x1ac);
NFS_COPY_ALIAS(bss_009140E0, nisSequenceEntries, 0x1b0);
NFS_COPY_ALIAS(bss_009140E4, nisSequenceEntries, 0x1b4);
NFS_COPY_ALIAS(bss_009140E8, nisSequenceEntries, 0x1b8);
NFS_COPY_ALIAS(bss_009140EC, nisSequenceEntries, 0x1bc);
NFS_COPY_ALIAS(bss_009140F0, nisSequenceEntries, 0x1c0);
NFS_COPY_ALIAS(bss_009140F4, nisSequenceEntries, 0x1c4);
NFS_COPY_ALIAS(bss_009140F8, nisSequenceEntries, 0x1c8);
NFS_COPY_ALIAS(bss_009140FC, nisSequenceEntries, 0x1cc);
NFS_COPY_ALIAS(bss_00914100, nisSequenceEntries, 0x1d0);
NFS_COPY_ALIAS(bss_00914104, nisSequenceEntries, 0x1d4);
NFS_COPY_ALIAS(bss_00914108, nisSequenceEntries, 0x1d8);
NFS_COPY_ALIAS(bss_0091410C, nisSequenceEntries, 0x1dc);
NFS_COPY_ALIAS(bss_00914110, nisSequenceEntries, 0x1e0);
NFS_COPY_ALIAS(bss_00914114, nisSequenceEntries, 0x1e4);
NFS_COPY_ALIAS(bss_00914118, nisSequenceEntries, 0x1e8);
NFS_COPY_ALIAS(bss_0091411C, nisSequenceEntries, 0x1ec);
NFS_COPY_ALIAS(bss_00914120, nisSequenceEntries, 0x1f0);
NFS_COPY_ALIAS(bss_00914124, nisSequenceEntries, 0x1f4);
NFS_COPY_ALIAS(bss_00914128, nisSequenceEntries, 0x1f8);
NFS_COPY_ALIAS(bss_0091412C, nisSequenceEntries, 0x1fc);
NFS_COPY_ALIAS(bss_00914130, nisSequenceEntries, 0x200);
NFS_COPY_ALIAS(bss_00914134, nisSequenceEntries, 0x204);
NFS_COPY_ALIAS(bss_00914138, nisSequenceEntries, 0x208);
NFS_COPY_ALIAS(bss_0091413C, nisSequenceEntries, 0x20c);
NFS_COPY_ALIAS(bss_00914140, nisSequenceEntries, 0x210);
NFS_COPY_ALIAS(bss_00914144, nisSequenceEntries, 0x214);
NFS_COPY_ALIAS(bss_00914148, nisSequenceEntries, 0x218);
NFS_COPY_ALIAS(bss_0091414C, nisSequenceEntries, 0x21c);
NFS_COPY_ALIAS(bss_00914150, nisSequenceEntries, 0x220);
NFS_COPY_ALIAS(bss_00914154, nisSequenceEntries, 0x224);
NFS_COPY_ALIAS(bss_00914158, nisSequenceEntries, 0x228);
NFS_COPY_ALIAS(bss_0091415C, nisSequenceEntries, 0x22c);
NFS_COPY_ALIAS(bss_00914160, nisSequenceEntries, 0x230);
NFS_COPY_ALIAS(bss_00914164, nisSequenceEntries, 0x234);
NFS_COPY_ALIAS(bss_00914168, nisSequenceEntries, 0x238);
NFS_COPY_ALIAS(bss_0091416C, nisSequenceEntries, 0x23c);
NFS_COPY_ALIAS(bss_00914170, nisSequenceEntries, 0x240);
NFS_COPY_ALIAS(bss_00914174, nisSequenceEntries, 0x244);
NFS_COPY_ALIAS(bss_00914178, nisSequenceEntries, 0x248);
NFS_COPY_ALIAS(bss_0091417C, nisSequenceEntries, 0x24c);
NFS_COPY_ALIAS(bss_00914180, nisSequenceEntries, 0x250);
NFS_COPY_ALIAS(bss_00914184, nisSequenceEntries, 0x254);
NFS_COPY_ALIAS(bss_00914188, nisSequenceEntries, 0x258);
NFS_COPY_ALIAS(bss_0091418C, nisSequenceEntries, 0x25c);
NFS_COPY_ALIAS(bss_00914190, nisSequenceEntries, 0x260);
NFS_COPY_ALIAS(bss_00914194, nisSequenceEntries, 0x264);
NFS_COPY_ALIAS(bss_00914198, nisSequenceEntries, 0x268);
NFS_COPY_ALIAS(bss_0091419C, nisSequenceEntries, 0x26c);
NFS_COPY_ALIAS(bss_009141A0, nisSequenceEntries, 0x270);
NFS_COPY_ALIAS(bss_009141A4, nisSequenceEntries, 0x274);
NFS_COPY_ALIAS(bss_009141A8, nisSequenceEntries, 0x278);
NFS_COPY_ALIAS(bss_009141AC, nisSequenceEntries, 0x27c);
NFS_COPY_ALIAS(bss_009141B0, nisSequenceEntries, 0x280);
NFS_COPY_ALIAS(bss_009141B4, nisSequenceEntries, 0x284);
NFS_COPY_ALIAS(bss_009141B8, nisSequenceEntries, 0x288);
NFS_COPY_ALIAS(bss_009141BC, nisSequenceEntries, 0x28c);
NFS_COPY_ALIAS(bss_009141C0, nisSequenceEntries, 0x290);
NFS_COPY_ALIAS(bss_009141C4, nisSequenceEntries, 0x294);
NFS_COPY_ALIAS(bss_009141C8, nisSequenceEntries, 0x298);
NFS_COPY_ALIAS(bss_009141CC, nisSequenceEntries, 0x29c);
NFS_COPY_ALIAS(bss_009141D0, nisSequenceEntries, 0x2a0);
NFS_COPY_ALIAS(bss_009141D4, nisSequenceEntries, 0x2a4);
NFS_COPY_ALIAS(bss_009141D8, nisSequenceEntries, 0x2a8);
NFS_COPY_ALIAS(bss_009141DC, nisSequenceEntries, 0x2ac);
NFS_COPY_ALIAS(bss_009141E0, nisSequenceEntries, 0x2b0);
NFS_COPY_ALIAS(bss_009141E4, nisSequenceEntries, 0x2b4);
NFS_COPY_ALIAS(bss_009141E8, nisSequenceEntries, 0x2b8);
NFS_COPY_ALIAS(bss_009141EC, nisSequenceEntries, 0x2bc);
NFS_COPY_ALIAS(bss_009141F0, nisSequenceEntries, 0x2c0);
NFS_COPY_ALIAS(bss_009141F4, nisSequenceEntries, 0x2c4);
NFS_COPY_ALIAS(bss_009141F8, nisSequenceEntries, 0x2c8);
NFS_COPY_ALIAS(bss_009141FC, nisSequenceEntries, 0x2cc);
NFS_COPY_ALIAS(bss_00914200, nisSequenceEntries, 0x2d0);
NFS_COPY_ALIAS(bss_00914204, nisSequenceEntries, 0x2d4);
NFS_COPY_ALIAS(bss_00914208, nisSequenceEntries, 0x2d8);
NFS_COPY_ALIAS(bss_0091420C, nisSequenceEntries, 0x2dc);
NFS_COPY_ALIAS(bss_00914210, nisSequenceEntries, 0x2e0);
NFS_COPY_ALIAS(bss_00914214, nisSequenceEntries, 0x2e4);
NFS_COPY_ALIAS(bss_00914218, nisSequenceEntries, 0x2e8);
NFS_COPY_ALIAS(bss_0091421C, nisSequenceEntries, 0x2ec);
NFS_COPY_ALIAS(bss_00914220, nisSequenceEntries, 0x2f0);
NFS_COPY_ALIAS(bss_00914224, nisSequenceEntries, 0x2f4);
NFS_COPY_ALIAS(bss_00914228, nisSequenceEntries, 0x2f8);
NFS_COPY_ALIAS(bss_0091422C, nisSequenceEntries, 0x2fc);
NFS_COPY_ALIAS(bss_00914230, nisSequenceEntries, 0x300);
NFS_COPY_ALIAS(bss_00914234, nisSequenceEntries, 0x304);
NFS_COPY_ALIAS(bss_00914238, nisSequenceEntries, 0x308);
NFS_COPY_ALIAS(bss_0091423C, nisSequenceEntries, 0x30c);
NFS_COPY_ALIAS(bss_00914240, nisSequenceEntries, 0x310);
NFS_COPY_ALIAS(bss_00914244, nisSequenceEntries, 0x314);
NFS_COPY_ALIAS(bss_00914248, nisSequenceEntries, 0x318);
NFS_COPY_ALIAS(bss_0091424C, nisSequenceEntries, 0x31c);
NFS_COPY_ALIAS(bss_00914250, nisSequenceEntries, 0x320);
NFS_COPY_ALIAS(bss_00914254, nisSequenceEntries, 0x324);
NFS_COPY_ALIAS(bss_00914258, nisSequenceEntries, 0x328);
NFS_COPY_ALIAS(bss_0091425C, nisSequenceEntries, 0x32c);


namespace nfs::copy {

NFS_COPY_BSS(0x00925854)
Group_00925854 NFS_COPY_NAME(group_00925854) = {};
NFS_COPY_ALIAS(bss_00925854, group_00925854, 0);
NFS_COPY_ALIAS(bss_00925855, group_00925854, 1);

NFS_COPY_BSS(0x009260A4)
uint32_t NFS_COPY_NAME(bss_009260A4) = {};

}  // namespace nfs::copy
