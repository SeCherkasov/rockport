#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/video/original_data/objects.h"

// The colour words the movie player's row routines work with. Belongs next
// to video/blenddispatch.cpp (0x007F95C3, its one caller) and
// video/tableorder.cpp (0x007F94CC, the table flip it calls first).

namespace nfs::video {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x007F94CC -- flips two tables over when the word at 0x009BFE18 is not the
// one it is handed; the argument arrives in edi (`cmp ds:0x9bfe18,edi` at
// 0x007F94CC), nothing on the stack, bare `ret`.
NFS_PASS_EDI_CDECL_R(0, void, FlipTables_7f9533Call,
                     ([[maybe_unused]] int wanted), 0x007f94ccu);

}  // namespace

// 0x007F9533, 144 bytes. Puts the tables in order one (0x007F94CC with edi
// = 1), clears the word at 0x009BEE0C, and fills the colour words for one of
// two pixel layouts: `wide` set gives the pair 0x00060603 / 0x00F800FC /
// 0x00040402 / 0x01000008, clear gives 0x00060606 / 0x01F800F8 / 0x00040404
// / 0x00800004; 0x009BEE00 and 0x009BEE04 get 0xF800 either way. cdecl,
// one stack word, bare `ret`.
void Setup_7f9533(int wide) {
    FlipTables_7f9533Call(1);
    NFS_OBJ(bss_009BEE08, .field_04) = 0;
    unsigned shift;
    if (wide != 0) {
        NFS_OBJ(bss_009BEDF8) = 0x00060603u;
        NFS_OBJ(bss_009BEDFC) = 0x00060603u;
        Global<unsigned>(NFS_AT(bss_009BDDE0)) = 0x00f800fcu;
        Global<unsigned>(NFS_AT(bss_009BDDE0, 0x4)) = 0x00f800fcu;
        NFS_OBJ(bss_009BEE08, .field_00) = 0x00040402u;
        shift = 0x01000008u;
    } else {
        NFS_OBJ(bss_009BEDF8) = 0x00060606u;
        NFS_OBJ(bss_009BEDFC) = 0x00060606u;
        Global<unsigned>(NFS_AT(bss_009BDDE0)) = 0x01f800f8u;
        Global<unsigned>(NFS_AT(bss_009BDDE0, 0x4)) = 0x01f800f8u;
        NFS_OBJ(bss_009BEE08, .field_00) = 0x00040404u;
        shift = 0x00800004u;
    }
    Global<unsigned>(NFS_AT(bss_009BDDE8, 0x4)) = shift;
    Global<unsigned>(NFS_AT(bss_009BDDE8)) = shift;
    Global<unsigned>(NFS_AT(bss_009BEE00)) = 0x0000f800u;
    Global<unsigned>(NFS_AT(bss_009BEE00, 0x4)) = 0x0000f800u;
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007f9533, nfs::video::Setup_7f9533);
NFS_DIAGNOSTIC_CODE(0x007f9533, nfs::video::Setup_7f9533);
