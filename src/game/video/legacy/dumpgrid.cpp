#include "core/original_data/shared/text_tokens.h"
#include "game/file/streams/registry.h"
#include "game/string/formatting/formatter.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/video/original_data/objects.h"



// A debug dump: three tables of one grid written to a file, one frame per call.

namespace nfs::video {
namespace {

template <class T>
inline T Read(const void* base, int offset) {
    T value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

template <class T>
inline T ReadAt(unsigned address) {
    unsigned where = address;
    __asm__("" : "+r"(where));
    T value;
    __builtin_memcpy(&value, reinterpret_cast<const void*>(where), sizeof value);
    return value;
}

template <class T>
inline void WriteAt(unsigned address, T value) {
    unsigned where = address;
    __asm__("" : "+r"(where));
    __builtin_memcpy(reinterpret_cast<void*>(where), &value, sizeof value);
}

using CloseFn = int(void*);

}  // namespace

// 0x007FFFF9. cdecl with one stack argument and a bare `ret`; it answers
// nothing its caller reads.
//
// The object describes a grid: its height at +0x22C, its width at +0x230, and
// three planes over it -- two of bytes at +0x6F0 and +0x6F4 and one of pairs of
// words at +0x6F8. Every one of them is written out row by row, and a border of
// three cells on each of the four sides is left out: rows and columns both run
// from three to the size less three.
//
// The file is opened for appending -- the mode at 0x008A2B0C is "a" -- so each
// call adds one more frame to it, and the frame counter at 0x009C1AB0 goes up
// at the end.
//
// The first plane is written only when the word at +0x1DC is one; the other two
// always are. All three are laid out the same way: the row's first cell is the
// width times the row, which is why a grid narrower than seven columns writes
// nothing at all -- the guard on each row is the same unsigned comparison the
// outer loop makes.
void DumpGrid_7ffff9(void* self) {
    const unsigned char* const grid = static_cast<const unsigned char*>(self);

    auto* const file = ::nfs::file::StreamService::OpenDefaultSharing(
        reinterpret_cast<const char*>(NFS_AT(rdata_008C48C4)),
        reinterpret_cast<const char*>(NFS_AT(rdata_008A2AF4, 0x18)));

    ::nfs::str::format::PrintfFormatter::PrintStream(
        file, reinterpret_cast<const char*>(NFS_AT(rdata_008C48B8)),
        ReadAt<unsigned>(NFS_AT(bss_009C1AB0)));

    unsigned row = 3;
    if (Read<unsigned>(grid, 0x22c) - 3u > 3u) {
        do {
            const unsigned width = Read<unsigned>(grid, 0x230);

            if (Read<unsigned>(grid, 0x1dc) == 1u) {
                if (width - 3u > 3u) {
                    unsigned column = 3;
                    do {
                        const unsigned char* const plane =
                            Read<const unsigned char*>(grid, 0x6f0) +
                            Read<unsigned>(grid, 0x230) * row;
                        ::nfs::str::format::PrintfFormatter::PrintStream(
                            file, reinterpret_cast<const char*>(NFS_AT(rdata_0089D748, 0x1c)),
                            static_cast<int>(
                                static_cast<signed char>(plane[column])));
                        ++column;
                    } while (column < Read<unsigned>(grid, 0x230) - 3u);
                }
                ::nfs::str::format::PrintfFormatter::PrintStream(
                    file, reinterpret_cast<const char*>(NFS_AT(rdata_008C48A8, 0xc)));
            }

            if (Read<unsigned>(grid, 0x230) - 3u > 3u) {
                unsigned column = 3;
                do {
                    const unsigned char* const plane =
                        Read<const unsigned char*>(grid, 0x6f4) +
                        Read<unsigned>(grid, 0x230) * row;
                    ::nfs::str::format::PrintfFormatter::PrintStream(
                        file, reinterpret_cast<const char*>(NFS_AT(rdata_0089D748, 0x1c)),
                        static_cast<int>(
                            static_cast<signed char>(plane[column])));
                    ++column;
                } while (column < Read<unsigned>(grid, 0x230) - 3u);
            }
            ::nfs::str::format::PrintfFormatter::PrintStream(
                file, reinterpret_cast<const char*>(NFS_AT(rdata_008C48A8, 0xc)));

            if (Read<unsigned>(grid, 0x230) - 3u > 3u) {
                unsigned column = 3;
                do {
                    const unsigned char* const pair =
                        Read<const unsigned char*>(grid, 0x6f8) +
                        (Read<unsigned>(grid, 0x230) * row + column) * 4u;
                    ::nfs::str::format::PrintfFormatter::PrintStream(
                        file, reinterpret_cast<const char*>(NFS_AT(rdata_008C48A8)),
                        static_cast<int>(Read<short>(pair, 0)),
                        static_cast<int>(Read<short>(pair, 2)));
                    ++column;
                } while (column < Read<unsigned>(grid, 0x230) - 3u);
            }
            ::nfs::str::format::PrintfFormatter::PrintStream(
                file, reinterpret_cast<const char*>(NFS_AT(lineFeedToken)));

            ++row;
        } while (row < Read<unsigned>(grid, 0x22c) - 3u);
    }

    ::nfs::str::format::PrintfFormatter::PrintStream(
        file, reinterpret_cast<const char*>(NFS_AT(lineFeedToken)));
    ::nfs::str::format::PrintfFormatter::PrintStream(
        file, reinterpret_cast<const char*>(NFS_AT(lineFeedToken)));
    ::nfs::file::StreamService::Close(file);

    WriteAt<unsigned>(NFS_AT(bss_009C1AB0), ReadAt<unsigned>(NFS_AT(bss_009C1AB0)) + 1u);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007ffff9, nfs::video::DumpGrid_7ffff9);
NFS_DIAGNOSTIC_CODE(0x007ffff9, nfs::video::DumpGrid_7ffff9);
