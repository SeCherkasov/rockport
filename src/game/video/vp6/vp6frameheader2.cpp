#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// The boolean front of the VP6 frame header parser, called from
// 0x007FC3B4. Belongs next to video/vp6frameheader.cpp.

namespace nfs::video {
namespace {

// 0x0080141B (ParseFrameHeader_80141b, ours): the decoder in esi, nothing
// on the stack, bare `ret`, answer in eax.
NFS_PASS_ESI_CDECL_R(0, int, ParseFrameHeader_8018feCall,
                     ([[maybe_unused]] void* decoder), 0x0080141bu)

}  // namespace

// 0x008018FE, 28 bytes. Parses the frame header (0x0080141B, the decoder
// in esi) and answers 1 for a non-zero answer, else 0. cdecl, one word,
// bare `ret`.
int ParseHeader_8018fe(void* decoder) {
    return ParseFrameHeader_8018feCall(decoder) != 0 ? 1 : 0;
}

}  // namespace nfs::video

NFS_BIND_CODE(0x008018fe, nfs::video::ParseHeader_8018fe);
NFS_DIAGNOSTIC_CODE(0x008018fe, nfs::video::ParseHeader_8018fe);
