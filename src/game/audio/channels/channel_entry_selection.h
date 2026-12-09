#pragma once

#include "core/original.h"

namespace nfs::audio {
// Prefix of a variable-length CSIS entry. Its trailing WORDs name sub-records
// in units of four bytes; no allocation size is implied by this view.
struct ChannelSelectionEntry {
    unsigned short key;
    unsigned char mode;
    unsigned char unk_03[3];
    unsigned char count;
    unsigned char unk_07;
    unsigned char repeatCeiling;
    unsigned char unk_09;
    unsigned char flags;
    unsigned char unk_0b;
};
static_assert(sizeof(ChannelSelectionEntry) == 0xc);

class ChannelEntrySelection final {
public:
    static int Choose(int* requestWords);
    // Header in EAX, channel in EDI; returns the signed budget percentage.
    static int BudgetLoad() __attribute__((naked, noipa));
    static unsigned Weight(unsigned char code);
    static void BuildOrder(const ChannelSelectionEntry* entry, unsigned char* order);
    static int NFS_REGPARM3 BelowRepeatCeiling(int unusedEax,
        const ChannelSelectionEntry* entry, unsigned channel);
    static int NFS_REGPARM3 AllowsMode(int unusedEax, int unusedEdx,
        const ChannelSelectionEntry* entry, int mode);

private:
    static unsigned SumSpanLengths(void* nativeCells, unsigned count, unsigned channel)
        __attribute__((noipa, force_align_arg_pointer));
};
} // namespace nfs::audio
