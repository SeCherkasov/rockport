#include "core/original.h"
#include "game/nis/sequence_names.h"
#include "game/nis/registry.h"

#include "core/hook.h"
#include "game/string/string.h"
#include "game/nis/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Building the named-sequence table, and finding an entry in it.
//
// The builder is 2,349 bytes for the same reason the shader table constructor
// is 4,888: 68 entries written out one after another with no loop. Two things
// about reading it back out of the disassembly are worth recording, because
// both would have produced a table that compiles, runs, and is wrong.
//
// The first is that twenty of the 68 bit values are not written as immediates.
// MSVC noticed the same constant recurring and parked it in ebx, esi, edi or
// ebp, so those stores read `mov [addr], ebx` and carry no number at all. A
// pass that only looks at immediate stores finds 48 of 68 and silently leaves
// twenty entries at zero.
//
// The second is that the name strings cannot be recovered by looking the text
// up: "IntroNis01" exists twice in the image, once in .rdata at 0x00898AE8 and
// once in .data at 0x008EC218, and only the first is the one this table points
// at. The addresses below are the ones the original pushes, taken from the
// instruction stream. All 68 are distinct and all 68 are in .rdata.
//
// The names are therefore given as addresses rather than as literals of our
// own. That is deliberate: the pointer stored here is the pointer the rest of
// the game will see, and handing it a different one — even to identical text —
// changes something we have not checked nothing depends on.

namespace nfs::nis {
namespace {

// Sequence name and bit in the original table order.
struct Seed {
    const char* name;
    unsigned bit;
};

constexpr unsigned LineIndex(ArrestLine line) {
    return static_cast<unsigned>(line);
}

const Seed kSeeds[kEntryCount] = {
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_00898AF4)), 0x00040000 },   // [ 0] GenericStart
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_00898AE8)), 0x00000001 },   // [ 1] IntroNis01
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_00898ADC)), 0x00000002 },   // [ 2] IntroNis02
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_00898AD0)), 0x00000004 },   // [ 3] IntroNis03
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_00898AC4)), 0x00000008 },   // [ 4] IntroNis04
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_00898AB8)), 0x00000010 },   // [ 5] IntroNis05
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_00898AAC)), 0x00000020 },   // [ 6] IntroNis06
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_00898AA0)), 0x00000040 },   // [ 7] IntroNis07
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_00898A94)), 0x00000080 },   // [ 8] IntroNis08
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_00898A88)), 0x00000100 },   // [ 9] IntroNis09
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_00898A7C)), 0x00000200 },   // [10] IntroNis10
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_00898A70)), 0x00001000 },   // [11] Flythrough
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_00898A64)), 0x00004000 },   // [12] IntroNisDD
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_00898A54)), 0x00080000 },   // [13] IntroNisDDEnd
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_00898A44)), 0x00020000 },   // [14] IntroNisToll01
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_00898A38)), 0x00002000 },   // [15] GarageEnter
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_00898A2C)), 0x00002000 },   // [16] GarageExit
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_00898A1C)), 0x00008000 },   // [17] OPMRivalIntro
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_00898A0C)), 0x00000001 },   // [18] IntroNisBL01
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_008989FC)), 0x00000002 },   // [19] IntroNisBL02
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_008989EC)), 0x00000004 },   // [20] IntroNisBL03
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_008989DC)), 0x00000008 },   // [21] IntroNisBL04
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_008989CC)), 0x00000010 },   // [22] IntroNisBL05
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_008989BC)), 0x00000020 },   // [23] IntroNisBL06
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_008989AC)), 0x00000020 },   // [24] IntroNisBL06End
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089899C)), 0x00000040 },   // [25] IntroNisBL07
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089898C)), 0x00000040 },   // [26] IntroNisBL07End
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089897C)), 0x00000080 },   // [27] IntroNisBL08
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089896C)), 0x00000100 },   // [28] IntroNisBL09
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089895C)), 0x00000200 },   // [29] IntroNisBL10
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089894C)), 0x00000400 },   // [30] IntroNisBL11
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089893C)), 0x00000800 },   // [31] IntroNisBL12
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089892C)), 0x00001000 },   // [32] IntroNisBL13
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089891C)), 0x00002000 },   // [33] IntroNisBL14
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089890C)), 0x00004000 },   // [34] IntroNisBL15
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_008988FC)), 0x00008000 },   // [35] IntroNisBL16
    { (*kArrestLineNames)[LineIndex(ArrestLine::F02)], 0x00000080 },   // [36] ArrestF02
    { (*kArrestLineNames)[LineIndex(ArrestLine::F06)], 0x00000100 },   // [37] ArrestF06
    { (*kArrestLineNames)[LineIndex(ArrestLine::F07)], 0x00000200 },   // [38] ArrestF07
    { (*kArrestLineNames)[LineIndex(ArrestLine::F14)], 0x00000400 },   // [39] ArrestF14
    { (*kArrestLineNames)[LineIndex(ArrestLine::F18)], 0x00004000 },   // [40] ArrestF18
    { (*kArrestLineNames)[LineIndex(ArrestLine::F23)], 0x00000800 },   // [41] ArrestF23
    { (*kArrestLineNames)[LineIndex(ArrestLine::M01)], 0x00000001 },   // [42] ArrestM01
    { (*kArrestLineNames)[LineIndex(ArrestLine::M04)], 0x00000002 },   // [43] ArrestM04
    { (*kArrestLineNames)[LineIndex(ArrestLine::M06)], 0x00000004 },   // [44] ArrestM06
    { (*kArrestLineNames)[LineIndex(ArrestLine::M07)], 0x00008000 },   // [45] ArrestM07
    { (*kArrestLineNames)[LineIndex(ArrestLine::M14)], 0x00000008 },   // [46] ArrestM14
    { (*kArrestLineNames)[LineIndex(ArrestLine::M16)], 0x00000010 },   // [47] ArrestM16
    { (*kArrestLineNames)[LineIndex(ArrestLine::M19)], 0x00000020 },   // [48] ArrestM19
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_008988F0)), 0x00000040 },   // [49] ArrestM23
    { (*kArrestLineNames)[LineIndex(ArrestLine::F02b)], 0x00000080 },   // [50] ArrestF02b
    { (*kArrestLineNames)[LineIndex(ArrestLine::F06b)], 0x00000100 },   // [51] ArrestF06b
    { (*kArrestLineNames)[LineIndex(ArrestLine::F07b)], 0x00000200 },   // [52] ArrestF07b
    { (*kArrestLineNames)[LineIndex(ArrestLine::F14b)], 0x00000400 },   // [53] ArrestF14b
    { (*kArrestLineNames)[LineIndex(ArrestLine::F18b)], 0x00004000 },   // [54] ArrestF18b
    { (*kArrestLineNames)[LineIndex(ArrestLine::F23b)], 0x00000800 },   // [55] ArrestF23b
    { (*kArrestLineNames)[LineIndex(ArrestLine::M01b)], 0x00000001 },   // [56] ArrestM01b
    { (*kArrestLineNames)[LineIndex(ArrestLine::M04b)], 0x00000002 },   // [57] ArrestM04b
    { (*kArrestLineNames)[LineIndex(ArrestLine::M06b)], 0x00000004 },   // [58] ArrestM06b
    { (*kArrestLineNames)[LineIndex(ArrestLine::M07b)], 0x00008000 },   // [59] ArrestM07b
    { (*kArrestLineNames)[LineIndex(ArrestLine::M14b)], 0x00000008 },   // [60] ArrestM14b
    { (*kArrestLineNames)[LineIndex(ArrestLine::M16b)], 0x00000010 },   // [61] ArrestM16b
    { (*kArrestLineNames)[LineIndex(ArrestLine::M19b)], 0x00000020 },   // [62] ArrestM19b
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_008988E4)), 0x00000040 },   // [63] ArrestM23b
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_008988D8)), 0x00020000 },   // [64] EndingNis01
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_008988CC)), 0x00040000 },   // [65] EndingNis02
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_008988C0)), 0x00080000 },   // [66] EndingNis03
    { reinterpret_cast<const char*>(NFS_AT_INT(rdata_008988B4)), 0x00100000 },   // [67] EndingNis04
};

}  // namespace

void BuildTable() {
    auto& table = SequenceEntries();
    for (unsigned i = 0; i < kEntryCount; ++i) {
        const char* const name = kSeeds[i].name;
        table[i].name = name;
        table[i].bit = kSeeds[i].bit;
        table[i].hash = str::Hash(name);
    }
}

// Returns the index, or -1. The original walks to a hardcoded end address
// rather than counting, and it enters the loop through a jump rather than
// testing first — so a table of zero entries would run once past the end. It
// cannot be zero, so that path does not exist; the shape is kept anyway.
int FindByHash(unsigned hash) {
    auto& table = SequenceEntries();
    int index = 0;
    for (Entry* entry = table; entry < table + kEntryCount; ++entry, ++index) {
        if (entry->hash == hash) {
            return index;
        }
    }
    return -1;
}

}  // namespace nfs::nis

NFS_BIND_CODE(0x004dfe30, nfs::nis::BuildTable);
NFS_DIAGNOSTIC_CODE(0x004dfe30, nfs::nis::BuildTable);
NFS_BIND_CODE(0x004e0760, nfs::nis::FindByHash);
NFS_DIAGNOSTIC_CODE(0x004e0760, nfs::nis::FindByHash);
