#include "game/video/vp6/vp6_block_routines.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"

namespace nfs::video {

constinit uint32_t Vp6BlockRoutines::primaryInverseTransforms_[kInverseTransformSlotCount]{};
constinit uint32_t Vp6BlockRoutines::secondaryInverseTransforms_[kInverseTransformSlotCount]{};

uint32_t* Vp6BlockRoutines::SecondaryInverseTransformWords() {
    return secondaryInverseTransforms_;
}

namespace {

// Fills the 65 words of a routine table: entries 0..1 with `low`, 2..10
// with `middle`, the rest with `high` (byte offsets up to 4, up to 0x28,
// unsigned `ja`; the loop runs while the offset is at most 0x100).
void FillRoutineTable(uint32_t* words, unsigned low, unsigned middle,
                      unsigned high) {
    unsigned char* const table = ::nfs::OpaqueAt(reinterpret_cast<unsigned>(words));
    for (unsigned offset = 0; offset <= 0x100u; offset += 4) {
        if (offset <= 4) {
            ::nfs::StoreWord(table, offset, low);
        } else if (offset <= 0x28) {
            ::nfs::StoreWord(table, offset, middle);
        } else {
            ::nfs::StoreWord(table, offset, high);
        }
    }
}

}  // namespace

// 0x0080673D, 709 bytes. Chooses the second set of video block routines by
// the same processor probe as 0x00801939 (0x008066BB, answers in a ladder:
// the third tested first, then the first). Each family fills the two
// 65-word tables at 0x009C6840 and 0x009C6960 and eleven single slots from
// 0x009C6800 to 0x009C6A6C; every path then sets 0x009C6808 to 0x00816888.
// Called by 0x007FD789's body. Cdecl, no arguments, bare `ret`.
void Vp6BlockRoutines::Select() {
    int first = 0;
    int second = 0;
    int third = 0;
    ReadFeatures(&first, &second, &third);
    if (third != 0) {
        FillRoutineTable(PrimaryInverseTransformWords(), CodeAddress(0x008191c8u),
                         CodeAddress(0x00818dc7u), CodeAddress(0x008188ceu));
        FillRoutineTable(SecondaryInverseTransformWords(), CodeAddress(0x008191c8u),
                         CodeAddress(0x0081523du), CodeAddress(0x008148f7u));
        ::nfs::StoreWordAt(NFS_AT(bss_009C6A6C), CodeAddress(0x008187ecu));
        ::nfs::StoreWordAt(NFS_AT(bss_009C6A64), CodeAddress(0x0081882au));
        ::nfs::StoreWordAt(NFS_AT(bss_009C6820), CodeAddress(0x0081886fu));
        ::nfs::StoreWordAt(NFS_AT(bss_009C6810), CodeAddress(0x0081681du));
        ::nfs::StoreWordAt(NFS_AT(bss_009C6814), CodeAddress(0x008168b1u));
        ::nfs::StoreWordAt(NFS_AT(bss_009C6818), CodeAddress(0x00816905u));
        ::nfs::StoreWordAt(NFS_AT(bss_009C6A68), CodeAddress(0x0081697cu));
        ::nfs::StoreWordAt(NFS_AT(bss_009C6824), CodeAddress(0x0081693au));
        ::nfs::StoreWordAt(NFS_AT(bss_009C680C), CodeAddress(0x00816820u));
        ::nfs::StoreWordAt(NFS_AT(bss_009C6800), CodeAddress(0x00818542u));
        ::nfs::StoreWordAt(NFS_AT(bss_009C681C), CodeAddress(0x00818638u));
    } else if (first != 0) {
        FillRoutineTable(SecondaryInverseTransformWords(), CodeAddress(0x008158f9u),
                         CodeAddress(0x0081523du), CodeAddress(0x008148f7u));
        FillRoutineTable(PrimaryInverseTransformWords(), CodeAddress(0x008158f9u),
                         CodeAddress(0x0081603fu), CodeAddress(0x0081594eu));
        ::nfs::StoreWordAt(NFS_AT(bss_009C6A6C), CodeAddress(0x0081801fu));
        ::nfs::StoreWordAt(NFS_AT(bss_009C6A64), CodeAddress(0x00818056u));
        ::nfs::StoreWordAt(NFS_AT(bss_009C6820), CodeAddress(0x008180a1u));
        ::nfs::StoreWordAt(NFS_AT(bss_009C6810), CodeAddress(0x0081681du));
        ::nfs::StoreWordAt(NFS_AT(bss_009C6814), CodeAddress(0x008168b1u));
        ::nfs::StoreWordAt(NFS_AT(bss_009C6818), CodeAddress(0x00816905u));
        ::nfs::StoreWordAt(NFS_AT(bss_009C6A68), CodeAddress(0x0081697cu));
        ::nfs::StoreWordAt(NFS_AT(bss_009C6824), CodeAddress(0x0081693au));
        ::nfs::StoreWordAt(NFS_AT(bss_009C680C), CodeAddress(0x00816820u));
        ::nfs::StoreWordAt(NFS_AT(bss_009C6800), CodeAddress(0x00817cc0u));
        ::nfs::StoreWordAt(NFS_AT(bss_009C681C), CodeAddress(0x00817db4u));
    } else {
        FillRoutineTable(SecondaryInverseTransformWords(), CodeAddress(0x0081785eu),
                         CodeAddress(0x008175a4u), CodeAddress(0x0081712fu));
        FillRoutineTable(PrimaryInverseTransformWords(), CodeAddress(0x0081785eu),
                         CodeAddress(0x008175a4u), CodeAddress(0x0081712fu));
        ::nfs::StoreWordAt(NFS_AT(bss_009C6810), CodeAddress(0x007fd579u));
        ::nfs::StoreWordAt(NFS_AT(bss_009C6A6C), CodeAddress(0x00816ac6u));
        ::nfs::StoreWordAt(NFS_AT(bss_009C6A64), CodeAddress(0x00816b52u));
        ::nfs::StoreWordAt(NFS_AT(bss_009C6820), CodeAddress(0x00816beeu));
        ::nfs::StoreWordAt(NFS_AT(bss_009C6814), CodeAddress(0x007fd57au));
        ::nfs::StoreWordAt(NFS_AT(bss_009C6818), CodeAddress(0x007fd61eu));
        ::nfs::StoreWordAt(NFS_AT(bss_009C6A68), CodeAddress(0x00816cd4u));
        ::nfs::StoreWordAt(NFS_AT(bss_009C6824), CodeAddress(0x007fd67du));
        ::nfs::StoreWordAt(NFS_AT(bss_009C680C), CodeAddress(0x007fd6fbu));
        ::nfs::StoreWordAt(NFS_AT(bss_009C6800), CodeAddress(0x007fdcebu));
        ::nfs::StoreWordAt(NFS_AT(bss_009C681C), CodeAddress(0x007fdae8u));
    }
    ::nfs::StoreWordAt(NFS_AT(bss_009C6808), CodeAddress(0x00816888u));
}

}  // namespace nfs::video

NFS_BIND_CODE(0x0080673d, nfs::video::Vp6BlockRoutines::Select);
NFS_DIAGNOSTIC_CODE(0x0080673d, nfs::video::Vp6BlockRoutines::Select);
