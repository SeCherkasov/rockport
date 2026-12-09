#include "core/hook.h"
#include "core/original.h"
#include "game/video/vp6/vp6_block_filter_scratch.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::video {
void Filter_7fd9ea(const unsigned char* source, int* destination, unsigned pitch, unsigned step, unsigned rows, unsigned columns, const int* taps);
void Filter_7fdc4c(const int* source, unsigned char* destination, unsigned pitch, unsigned step, unsigned rows, unsigned columns, const int* taps);
}  // namespace nfs::video



// An 8x8 two-pass two-tap filter of the VP6 decoder built from the two
// passes in video/vp6.cpp. Belongs next to video/vp6.cpp.

namespace nfs::video {
namespace {

// 0x007FD9EA -- first pass, bytes to words, cdecl, seven words.
using PassWideFn = void(const unsigned char* source, int* destination,
                        unsigned pitch, unsigned step, unsigned rows,
                        unsigned columns, const int* taps);
// 0x007FDC4C -- second pass, words to bytes, cdecl, seven words.
using PassNarrowFn = void(const int* source, unsigned char* destination,
                          unsigned pitch, unsigned step, unsigned rows,
                          unsigned columns, const int* taps);

}  // namespace

// 0x007FDCB3, 56 bytes. Filters nine rows of eight across (step 1) from
// `source` into the word buffer 0x009C1950 with `across`, then eight rows
// down (step 8) from it into `destination` with `down`. Cdecl, bare `ret`,
// both calls cleaned together.
void Filter8x8_7fdcb3(const unsigned char* source, unsigned char* destination,
                      unsigned pitch, const int* across, const int* down) {
    int* const middle = Vp6BlockFilterScratch();
    ::nfs::Named<PassWideFn>(&::nfs::video::Filter_7fd9ea)(source, middle, pitch, 1, 9, 8,
                                           across);
    ::nfs::Named<PassNarrowFn>(&::nfs::video::Filter_7fdc4c)(middle, destination, 8, 8, 8, 8,
                                             down);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007fdcb3, nfs::video::Filter8x8_7fdcb3);
NFS_DIAGNOSTIC_CODE(0x007fdcb3, nfs::video::Filter8x8_7fdcb3);
