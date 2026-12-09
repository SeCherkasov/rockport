#include "game/audio/speech/cell_call_range.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/legacy/audiomem.h"
#include "game/memory/allocation/heap.h"
#include "game/memory/legacy/memory.h"
#include "game/string/string.h"

// DecodeRange, zSpeech.obj.

namespace nfs::sweep28 {
// ---------------------------------------------------------------------------
// 0x00701540  440 bytes. A value in 0x0a..0x69 is split into the seventeen
// bands the original spells out one comparison at a time, and answered as a
// pair of bit masks: which band, and which step inside it. Everything outside
// the range is refused and the pair is left alone.
bool DecodeRange_701540(int value, unsigned* out) {
    return audio::DecodeCellCallRange(value,out);
}

}  // namespace nfs::sweep28

NFS_BIND_CODE(0x00701540, nfs::sweep28::DecodeRange_701540);
NFS_DIAGNOSTIC_CODE(0x00701540, nfs::sweep28::DecodeRange_701540);
