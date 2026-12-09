#pragma once

#include <cstddef>
#include "game/world/legacy/tsmemorypool.h"
#include "game/world/roads/trackstreamersection.h"


namespace nfs::world {

// TrackStreamer, as its methods read it. Offsets are from the bodies at
// 0x00723820, 0x00723920, 0x00723940, 0x00723AD0, 0x00727C40, 0x00728060,
// 0x0072BC50, 0x0072BF80, 0x0072C070, 0x0072C370, 0x0072DF20, 0x0072FBA0,
// 0x0072FD70, 0x00730460, 0x00730D20, 0x007310B0, 0x00731160, 0x007317A0.
// The static instance spans 0x009AA9D0..0x009AB23B: the constructor at
// 0x0072BC50 ends at +0x868, before the next chunk loader at 0x009AB23C.
// Fields at +0x0, +0x4, +0x14, +0x18, +0x24, +0x188, +0x18C, +0x2C0,
// +0x6C4, +0x838, +0x83C, +0x840, +0x844, +0x848, +0x84C are from the bodies at 0x00723650, 0x007236E0, 0x007239B0,
// 0x00723A50, 0x00727DA0, 0x00727DE0, 0x00727E60, 0x00727EE0, 0x00728170,
// 0x00728620, 0x00728730, 0x0072C2B0, 0x0072DB80, 0x00730390, 0x00730BF0,
// 0x00731040 (their `this` traced to this class in the original:
// constructor, table slot or caller).
struct TrackDiscBundle;
struct TrackRegionArguments;

struct TrackStreamer {
    static TrackStreamer& Current();

    // Native5DBD20 returns the complete unsigned 0/1, not only AL.
    static unsigned NFS_THISCALL IsLoadPending(TrackStreamer* streamer);
    void SetStreamingPosition(unsigned index, const unsigned* position);
    void ClearStreamingPositions();

    TSMemoryPool* InitializeMemoryPool(volatile unsigned& actualBytes);
    void ReleaseMemoryPool();

    unsigned LoadDiscBundle(TrackDiscBundle* bundle);
    void StartLoadingSections();

    static void NFS_THISCALL UpdateRegionSortKeys(TrackStreamer*)
        __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL SubmitRegionIdentifiers(TrackStreamer*)
        __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL AddCurrentSections(TrackStreamer*, short* numbers,
                                                int count, unsigned slot)
        __attribute__((force_align_arg_pointer));
    static int NFS_THISCALL LoadChunk(TrackStreamer*, const void* chunk)
        __attribute__((force_align_arg_pointer));
    static int NFS_THISCALL UnloadChunk(TrackStreamer*, const unsigned* chunk)
        __attribute__((force_align_arg_pointer));
    static int LoadRegisteredChunk(void* chunk) __attribute__((force_align_arg_pointer));
    static int UnloadRegisteredChunk(void* chunk) __attribute__((force_align_arg_pointer));

    void AdvanceLoading();
    void AdvanceLoadingTimed();
    void WaitForLoading();
    void BlockUntilLoaded();

    void InitializeRegion(volatile TrackRegionArguments& incoming);
    void ClearCurrentZones();
    void FlushHibernatingSections();
    void SetLoadingPhase(unsigned phase);
    void RestoreJettisonedSections();

    void ActivateSection(TrackStreamerSectionPrefix* volatile& actualSection);
    unsigned ReleaseSection(TrackStreamerSectionPrefix& section);
    unsigned UnactivateSection(TrackStreamerSectionPrefix& section);
    void SectionLoaded(TrackStreamerSectionPrefix& section);
    unsigned ReleaseOldestSection();
    unsigned ReservePendingSections(int* volatile& actualTotal);
    void ReleaseReservedSections();
    void CompleteDiscBundle(TrackDiscBundle* bundle);

    unsigned char SettleMemoryBudget();
    unsigned JettisonSection(TrackStreamerSectionPrefix* section);
    bool JettisonLeastImportantSection();

    unsigned char* field_0;
    int field_4;
    unsigned char* field_8;
    unsigned char* field_c;
    unsigned char* field_10;
    int field_14;
    unsigned char* field_18;
    unsigned field_1c;
    unsigned field_20;
    int field_24;
    unsigned field_28;
    unsigned field_2c;
    unsigned char field_30;
    unsigned char pad_31[0x3f];
    char field_70;
    unsigned char pad_71[0x3f];
    unsigned char field_b0;
    unsigned char field_b1;
    unsigned char pad_b2[0x2];
    const char* field_b4;
    void* field_b8;
    unsigned field_bc;
    // 0x007238D0 copies seven words from the vectors of the first position.
    unsigned char pad_c0[0x1c];
    unsigned char field_dc;
    unsigned char field_dd;
    unsigned short field_de;
    unsigned short field_e0;
    unsigned char pad_e2[0x2];
    unsigned field_e4;
    unsigned field_e8;
    unsigned field_ec;
    unsigned field_f0;
    unsigned field_f4;
    unsigned field_f8;
    unsigned field_fc;
    unsigned field_100;
    unsigned char field_104;
    unsigned char pad_105[0x3];
    unsigned field_108;
    unsigned field_10c;
    unsigned field_110;
    unsigned char field_114;
    unsigned char pad_115[0x3];
    unsigned field_118;
    unsigned field_11c;
    unsigned field_120;
    // The second position starts 0x64 bytes after the first.
    unsigned char pad_124[0x1c];
    unsigned char field_140;
    unsigned char field_141;
    unsigned short field_142;
    unsigned short field_144;
    unsigned char pad_146[0x2];
    unsigned field_148;
    unsigned field_14c;
    unsigned field_150;
    unsigned field_154;
    unsigned field_158;
    unsigned field_15c;
    unsigned field_160;
    unsigned field_164;
    unsigned char field_168;
    unsigned char pad_169[0x3];
    unsigned field_16c;
    unsigned field_170;
    unsigned field_174;
    unsigned char field_178;
    unsigned char pad_179[0x3];
    unsigned field_17c;
    unsigned field_180;
    unsigned field_184;
    // +0x188 is a loading phase; +0x18C is the accumulated float weight.
    unsigned field_188;
    float field_18c;
    unsigned char field_190;
    unsigned char field_191;
    unsigned char field_192;
    unsigned char field_193;
    // Diagnostic label ends before the clock stored at +0x19C.
    char field_194[8];
    float field_19c;
    unsigned field_1a0;
    unsigned field_1a4;
    unsigned field_1a8;
    unsigned field_1ac;
    void* field_1b0[64];
    unsigned char field_2b0;
    unsigned char field_2b1;
    unsigned char pad_2b2[0x2];
    unsigned field_2b4;
    unsigned field_2b8;
    unsigned char field_2bc;
    unsigned char pad_2bd[0x3];
    int field_2c0;
    void* field_2c4[256];
    int field_6c4;
    TrackStreamerSectionPrefix field_6c8[4];
    int field_838;
    int field_83c;
    // +0x840 is the pool's counted usage; +0x848 is its configured byte size.
    unsigned field_840;
    // 0x0072DA70 reads and clears TSMemoryPool::field_d through this.
    TSMemoryPool* field_844;
    int field_848;
    // Bitmap base; initialized from a fixed root and later rebound to a root.
    void* field_84c;
    unsigned field_850;
    unsigned field_854;
    unsigned field_858;
    unsigned field_85c;
    unsigned field_860;
    unsigned field_864;
    unsigned field_868;

private:
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static TrackStreamer current_;
#endif
};

__attribute__((always_inline)) inline TrackStreamer& TrackStreamer::Current() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return current_;
#else
    return *reinterpret_cast<TrackStreamer*>(0x009AA9D0u);
#endif
}

static_assert(sizeof(TrackStreamer) == 0x86c);
static_assert(offsetof(TrackStreamer, field_0) == 0x0);
static_assert(offsetof(TrackStreamer, field_4) == 0x4);
static_assert(offsetof(TrackStreamer, field_8) == 0x8);
static_assert(offsetof(TrackStreamer, field_c) == 0xc);
static_assert(offsetof(TrackStreamer, field_10) == 0x10);
static_assert(offsetof(TrackStreamer, field_20) == 0x20);
static_assert(offsetof(TrackStreamer, field_14) == 0x14);
static_assert(offsetof(TrackStreamer, field_18) == 0x18);
static_assert(offsetof(TrackStreamer, field_1c) == 0x1c);
static_assert(offsetof(TrackStreamer, field_24) == 0x24);
static_assert(offsetof(TrackStreamer, field_28) == 0x28);
static_assert(offsetof(TrackStreamer, field_30) == 0x30);
static_assert(offsetof(TrackStreamer, field_b0) == 0xb0);
static_assert(offsetof(TrackStreamer, field_b1) == 0xb1);
static_assert(offsetof(TrackStreamer, field_b4) == 0xb4);
static_assert(offsetof(TrackStreamer, field_b8) == 0xb8);
static_assert(offsetof(TrackStreamer, field_bc) == 0xbc);
static_assert(offsetof(TrackStreamer, field_dc) == 0xdc);
static_assert(offsetof(TrackStreamer, field_dd) == 0xdd);
static_assert(offsetof(TrackStreamer, field_de) == 0xde);
static_assert(offsetof(TrackStreamer, field_e0) == 0xe0);
static_assert(offsetof(TrackStreamer, field_e8) == 0xe8);
static_assert(offsetof(TrackStreamer, field_ec) == 0xec);
static_assert(offsetof(TrackStreamer, field_f0) == 0xf0);
static_assert(offsetof(TrackStreamer, field_f4) == 0xf4);
static_assert(offsetof(TrackStreamer, field_f8) == 0xf8);
static_assert(offsetof(TrackStreamer, field_fc) == 0xfc);
static_assert(offsetof(TrackStreamer, field_100) == 0x100);
static_assert(offsetof(TrackStreamer, field_104) == 0x104);
static_assert(offsetof(TrackStreamer, field_108) == 0x108);
static_assert(offsetof(TrackStreamer, field_10c) == 0x10c);
static_assert(offsetof(TrackStreamer, field_110) == 0x110);
static_assert(offsetof(TrackStreamer, field_114) == 0x114);
static_assert(offsetof(TrackStreamer, field_118) == 0x118);
static_assert(offsetof(TrackStreamer, field_11c) == 0x11c);
static_assert(offsetof(TrackStreamer, field_120) == 0x120);
static_assert(offsetof(TrackStreamer, field_140) == 0x140);
static_assert(offsetof(TrackStreamer, field_141) == 0x141);
static_assert(offsetof(TrackStreamer, field_142) == 0x142);
static_assert(offsetof(TrackStreamer, field_144) == 0x144);
static_assert(offsetof(TrackStreamer, field_14c) == 0x14c);
static_assert(offsetof(TrackStreamer, field_150) == 0x150);
static_assert(offsetof(TrackStreamer, field_154) == 0x154);
static_assert(offsetof(TrackStreamer, field_158) == 0x158);
static_assert(offsetof(TrackStreamer, field_15c) == 0x15c);
static_assert(offsetof(TrackStreamer, field_160) == 0x160);
static_assert(offsetof(TrackStreamer, field_164) == 0x164);
static_assert(offsetof(TrackStreamer, field_168) == 0x168);
static_assert(offsetof(TrackStreamer, field_16c) == 0x16c);
static_assert(offsetof(TrackStreamer, field_170) == 0x170);
static_assert(offsetof(TrackStreamer, field_174) == 0x174);
static_assert(offsetof(TrackStreamer, field_178) == 0x178);
static_assert(offsetof(TrackStreamer, field_17c) == 0x17c);
static_assert(offsetof(TrackStreamer, field_180) == 0x180);
static_assert(offsetof(TrackStreamer, field_184) == 0x184);
static_assert(offsetof(TrackStreamer, field_188) == 0x188);
static_assert(offsetof(TrackStreamer, field_18c) == 0x18c);
static_assert(offsetof(TrackStreamer, field_190) == 0x190);
static_assert(offsetof(TrackStreamer, field_191) == 0x191);
static_assert(offsetof(TrackStreamer, field_192) == 0x192);
static_assert(offsetof(TrackStreamer, field_193) == 0x193);
static_assert(offsetof(TrackStreamer, field_1a4) == 0x1a4);
static_assert(offsetof(TrackStreamer, field_2b0) == 0x2b0);
static_assert(offsetof(TrackStreamer, field_2b1) == 0x2b1);
static_assert(offsetof(TrackStreamer, field_2b4) == 0x2b4);
static_assert(offsetof(TrackStreamer, field_2b8) == 0x2b8);
static_assert(offsetof(TrackStreamer, field_2bc) == 0x2bc);
static_assert(offsetof(TrackStreamer, field_2c0) == 0x2c0);
static_assert(offsetof(TrackStreamer, field_2c4) == 0x2c4);
static_assert(offsetof(TrackStreamer, field_6c4) == 0x6c4);
// Fixed inline intervals; these establish storage, not a runtime count bound.
static_assert(sizeof(TrackStreamer::field_1b0) == 0x100);
static_assert(sizeof(TrackStreamer::field_2c4) == 0x400);
static_assert(sizeof(TrackStreamer::field_6c8) == 4 * 0x5c);
static_assert(offsetof(TrackStreamer, field_1b0) +
              sizeof(TrackStreamer::field_1b0) == 0x2b0);
static_assert(offsetof(TrackStreamer, field_2c4) +
              sizeof(TrackStreamer::field_2c4) == 0x6c4);
static_assert(offsetof(TrackStreamer, field_6c8) +
              sizeof(TrackStreamer::field_6c8) == 0x838);
static_assert(offsetof(TrackStreamer, field_838) == 0x838);
static_assert(offsetof(TrackStreamer, field_83c) == 0x83c);
static_assert(offsetof(TrackStreamer, field_840) == 0x840);
static_assert(offsetof(TrackStreamer, field_844) == 0x844);
static_assert(offsetof(TrackStreamer, field_848) == 0x848);
static_assert(offsetof(TrackStreamer, field_84c) == 0x84c);
static_assert(offsetof(TrackStreamer, field_850) == 0x850);
static_assert(offsetof(TrackStreamer, field_854) == 0x854);
static_assert(offsetof(TrackStreamer, field_858) == 0x858);
static_assert(offsetof(TrackStreamer, field_85c) == 0x85c);
static_assert(offsetof(TrackStreamer, field_860) == 0x860);
static_assert(offsetof(TrackStreamer, field_864) == 0x864);
static_assert(offsetof(TrackStreamer, field_868) == 0x868);

static_assert(offsetof(TrackStreamer, field_2c) == 0x2c);
static_assert(offsetof(TrackStreamer, field_e4) == 0xe4);
static_assert(offsetof(TrackStreamer, field_148) == 0x148);
static_assert(offsetof(TrackStreamer, field_194) == 0x194);
static_assert(offsetof(TrackStreamer, field_19c) == 0x19c);
static_assert(offsetof(TrackStreamer, field_1a0) == 0x1a0);
static_assert(offsetof(TrackStreamer, field_1a8) == 0x1a8);
static_assert(offsetof(TrackStreamer, field_1ac) == 0x1ac);

}  // namespace nfs::world

static_assert(offsetof(nfs::world::TrackStreamer, field_70) == 0x70);
static_assert(offsetof(nfs::world::TrackStreamer, field_1b0) == 0x1b0);
static_assert(offsetof(nfs::world::TrackStreamer, field_6c8) == 0x6c8);
