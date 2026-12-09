#pragma once

#include <cstddef>

#include "core/original.h"
#include "game/audio/streams/time_stretch_stream_handler.h"

namespace nfs::audio {

// The overlap workspace and quantization state belong to TimeStretchStreamState.
// Native working arguments are borrowed: buffers may alias those caller words.
class TimeStretchBlockProcessor final {
public:
    static int RequiredInput(TimeStretchStreamState* state, int wanted);
    static int Fill(TimeStretchStreamState* state, int wanted, float* source,
                    unsigned char* output);

    // stepAndScale holds two mutable DWORDs, including the F32 publication slot.
    static int QuantizeShift(float* error, unsigned char** cursor,
                             volatile unsigned* stepAndScale);
    // The final arguments contain addresses, reread after copy publications.
    static void Splice(TimeStretchStreamState* state, int shift,
                       volatile unsigned& cursorAddress);
    static int TakeOverlap(TimeStretchStreamState* state, unsigned char** output,
                           volatile unsigned& wantedAddress);

    // Native ECX shift and four borrowed caller words; buffers may alias them.
    static unsigned NFS_REGPARM3 CrossfadeOverlap(unsigned, unsigned, int shift,
        const float* first, const float* next, float* output, int count);

private:
    static unsigned CrossfadeIncoming(int shift, volatile unsigned* arguments);
    static int RequiredInputIncoming(volatile unsigned* arguments);
    static int FillIncoming(volatile unsigned* arguments);
};

static_assert(offsetof(TimeStretchStreamState, scale) == 0x24);
static_assert(offsetof(TimeStretchStreamState, error) == 0x28);
static_assert(offsetof(TimeStretchStreamState, blockSize) == 0x2c);
static_assert(offsetof(TimeStretchStreamState, inputAvailable) == 0x30);
static_assert(offsetof(TimeStretchStreamState, tailCount) == 0x34);
static_assert(offsetof(TimeStretchStreamState, outputAvailable) == 0x38);
static_assert(offsetof(TimeStretchStreamState, unk_3c) == 0x3c);
static_assert(offsetof(TimeStretchStreamState, workspace) == 0x40);

} // namespace nfs::audio
