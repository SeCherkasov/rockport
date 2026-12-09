#pragma once

namespace nfs::attrib {

// Counts include the header. DepN/ExpN data starts at +0x0c; StrN/PtrN at +0x08.
struct SubChunk {
    unsigned tag;
    unsigned size;
    unsigned count;
};
inline constexpr unsigned kTagDepN = 0x4465704e;
inline constexpr unsigned kTagPtrN = 0x5074724e;
inline constexpr unsigned kTagStrN = 0x5374724e;
inline constexpr unsigned kTagExpN = 0x4578704e;

struct DiskExport {
    unsigned key;
    unsigned type_key;
    unsigned name_offset;
    unsigned size;
    unsigned data_offset;
};
static_assert(sizeof(DiskExport) == 0x14);

inline DiskExport* DiskExports(SubChunk* chunk) {
    return reinterpret_cast<DiskExport*>(chunk + 1);
}

struct Relocation {
    unsigned offset;
    unsigned short opcode;
    unsigned short index;
    unsigned value;
};
static_assert(sizeof(Relocation) == 0x0c);

}  // namespace nfs::attrib
