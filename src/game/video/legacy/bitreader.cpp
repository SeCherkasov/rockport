#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/video/decoder/mad_bitstream.h"
#include "game/video/original_data/objects.h"

// The bit reader of the block decoder (the three globals DecodeBlock_7fb750
// in video/decodeblock.cpp keeps in registers): bits consumed from the shift
// register and the register refilled sixteen at a time.

namespace nfs::video {

constinit const unsigned short* detail::madBitstreamCursor{};

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The count in ecx; eax and edx are not arguments.
void NFS_REGPARM3 Skip_7facf0Body([[maybe_unused]] unsigned unused_eax,
                                  [[maybe_unused]] unsigned unused_edx,
                                  unsigned count) {
    NFS_OBJ(bss_009C0A30, .field_00) <<= (count & 31u);
    Global<int>(NFS_AT(bss_009BFE28)) -= static_cast<int>(count);
    if (Global<int>(NFS_AT(bss_009BFE28)) < 0x10) {
        const unsigned short* const cursor = MadBitstreamCursor();
        const unsigned word = *cursor;
        const unsigned shift =
            static_cast<unsigned>(0x10 - Global<int>(NFS_AT(bss_009BFE28)));
        Global<int>(NFS_AT(bss_009BFE28)) += 0x10;
        NFS_OBJ(bss_009C0A30, .field_00) |= word << (shift & 31u);
        MadBitstreamCursor() = cursor + 1;
    }
}

}  // namespace

// 0x007FACF0, 61 bytes. The shift register 0x009C0A30 moves left by the
// count in ecx (`shl [..],cl`) and the live-bit count 0x009BFE28 drops by
// it; below sixteen (signed, `jge`) the next word at the cursor 0x009C1840
// is ORed in under the live bits, the count grows by sixteen and the cursor
// by one word. Nothing on the stack, bare `ret`, no answer. edx is never
// written, and 0x007FAD2D loads its answer from edx across the call
// (0x007FAD35..0x007FAD49), so edx is kept.
NFS_KEEP_EDX_REGPARM3_R(0, void, Skip_7facf0,
                        (unsigned, unsigned, unsigned), Skip_7facf0Body)

}  // namespace nfs::video

NFS_BIND_CODE(0x007facf0, nfs::video::Skip_7facf0);
NFS_DIAGNOSTIC_CODE(0x007facf0, nfs::video::Skip_7facf0);
